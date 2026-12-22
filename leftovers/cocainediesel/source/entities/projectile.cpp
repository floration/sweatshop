#include "qcommon/base.h"
#include "entities/projectile.h"

bool CanHit( const edict_t * projectile, const edict_t * target ) {
	if( target == world )
		return true;
	if( target == projectile->r.owner )
		return false;

	constexpr Time projectile_ignore_teammates_time = Milliseconds( 50 );
	if( projectile->s.team != Team_None && projectile->s.team == target->s.team && level.time - projectile->timeStamp < projectile_ignore_teammates_time )
		return false;

	return true;
}

// things that FireProjectile made and that are still flying around
bool IsLiveProjectile( const edict_t * ent ) {
	return ent->r.inuse && ent->r.client == NULL && ent->r.owner != NULL && ent->touch != NULL
		&& ent->projectileInfo.maxDamage > 0.0f && ent->velocity != Vec3( 0.0f )
		&& ( ent->movetype == MOVETYPE_LINEARPROJECTILE || ent->movetype == MOVETYPE_BOUNCE || ent->movetype == MOVETYPE_BOUNCEGRENADE );
}

bool IsLivingEnemy( const edict_t * attacker, const edict_t * target ) {
	return target->r.inuse && target->r.client != NULL && target != attacker && target->takedamage && !G_IsDead( target ) && !G_IsTeamDamage( &target->s, &attacker->s );
}

Vec3 CenterOfMass( const edict_t * ent ) {
	return ent->s.origin + Center( EntityBounds( ServerCollisionModelStorage(), &ent->s ) );
}

bool HasLineOfSight( Vec3 start, const edict_t * target, const edict_t * ignore ) {
	trace_t trace = G_Trace( start, MinMax3( 0.0f ), CenterOfMass( target ), ignore, SolidMask_Shot );
	return trace.HitNothing() || trace.ent == ENTNUM( target );
}

edict_t * FindEnemy( const edict_t * owner, Vec3 origin, Vec3 dir, float range, float min_cos ) {
	edict_t * best = NULL;
	float best_cos = min_cos;
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( owner, target ) )
			continue;

		Vec3 to_target = CenterOfMass( target ) - origin;
		float distance = Length( to_target );
		if( distance > range )
			continue;

		float c = distance < 40.0f ? 1.0f : Dot( to_target / distance, dir );
		if( c > best_cos && HasLineOfSight( origin, target, owner ) ) {
			best = target;
			best_cos = c;
		}
	}
	return best;
}

edict_t * FindNearestEnemy( const edict_t * owner, Vec3 origin, float range ) {
	edict_t * best = NULL;
	float best_distance = range;
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( owner, target ) )
			continue;

		float distance = Length( CenterOfMass( target ) - origin );
		if( distance < best_distance && HasLineOfSight( origin, target, owner ) ) {
			best = target;
			best_distance = distance;
		}
	}
	return best;
}

// returns true once it's pointing the right way
bool TurnTowards( Vec3 * dir, Vec3 wish, float max_radians ) {
	float angle = acosf( Clamp( -1.0f, Dot( *dir, wish ), 1.0f ) );
	if( angle <= max_radians ) {
		*dir = wish;
		return true;
	}

	Vec3 sideways = wish - *dir * Dot( *dir, wish );
	if( LengthSquared( sideways ) < 0.0001f ) { // exactly behind us, any direction will do
		sideways = Cross( *dir, Abs( dir->z ) < 0.9f ? Vec3( 0.0f, 0.0f, 1.0f ) : Vec3( 1.0f, 0.0f, 0.0f ) );
	}
	*dir = SafeNormalize( *dir * cosf( max_radians ) + SafeNormalize( sideways ) * sinf( max_radians ) );
	return false;
}

void SpawnBeam( Vec3 start, Vec3 end, const edict_t * gun, Team team, StringHash material, float width, Time duration ) {
	edict_t * event = G_SpawnEvent( EV_BEAM, ToMilliseconds( duration ), start );
	event->s.origin2 = end;
	event->s.ownerNum = gun != NULL && gun->r.client != NULL ? ENTNUM( gun ) : 0;
	event->s.team = team;
	event->s.material = material;
	event->s.radius = int( width );
}

Vec3 EyePosition( const edict_t * ent ) {
	float height = ent->r.client != NULL ? ent->r.client->ps.viewheight : 0.0f;
	return ent->s.origin + Vec3( 0.0f, 0.0f, height );
}

Vec3 AimDirection( const edict_t * ent ) {
	Vec3 dir;
	AngleVectors( ent->r.client != NULL ? EulerDegrees3( ent->r.client->ps.viewangles ) : ent->s.angles, &dir, NULL, NULL );
	return dir;
}

bool IsHoldingFire( const edict_t * ent, WeaponType weapon ) {
	if( !ent->r.inuse || ent->r.client == NULL || G_IsDead( ent ) || G_ISGHOSTING( ent ) )
		return false;
	const SyncPlayerState * ps = &ent->r.client->ps;
	return ps->weapon == weapon && !ps->using_gadget && HasAllBits( ent->r.client->ucmd.buttons, Button_Attack1 );
}

int CountOwned( EntityType type, const edict_t * owner ) {
	int n = 0;
	for( int i = server_gs.maxclients + 1; i < game.numentities; i++ ) {
		const edict_t * ent = &game.edicts[ i ];
		if( ent->r.inuse && ent->s.type == type && ent->r.owner == owner ) {
			n++;
		}
	}
	return n;
}

void RemoveOldest( EntityType type, const edict_t * owner, int max ) {
	while( CountOwned( type, owner ) > max ) {
		edict_t * oldest = NULL;
		for( int i = server_gs.maxclients + 1; i < game.numentities; i++ ) {
			edict_t * ent = &game.edicts[ i ];
			if( ent->r.inuse && ent->s.type == type && ent->r.owner == owner && ( oldest == NULL || ent->timeStamp < oldest->timeStamp ) ) {
				oldest = ent;
			}
		}
		G_FreeEdict( oldest );
	}
}

static bool PassesThrough( Vec3 start, Vec3 end, const edict_t * player, float radius ) {
	MinMax3 bounds = EntityBounds( ServerCollisionModelStorage(), &player->s ) + player->s.origin;
	bounds.mins -= Vec3( radius );
	bounds.maxs += Vec3( radius );

	constexpr int steps = 4;
	for( int i = 0; i <= steps; i++ ) {
		Vec3 p = Lerp( start, float( i ) / steps, end );
		if( p.x >= bounds.mins.x && p.y >= bounds.mins.y && p.z >= bounds.mins.z && p.x <= bounds.maxs.x && p.y <= bounds.maxs.y && p.z <= bounds.maxs.z )
			return true;
	}
	return false;
}

int CutThroughPlayers( edict_t * ent, Vec3 start, Vec3 end, float radius, Time cooldown, StringHash hit_fx ) {
	using HitTimes = u32[ MAX_CLIENTS ];
	static_assert( sizeof( HitTimes ) <= ENTITY_DATA_SIZE );
	u32 * last_hit = ( u32 * ) ent->data;
	u32 now = u32( ToMilliseconds( level.time ) );

	int hits = 0;
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( ent->r.owner, target ) || !PassesThrough( start, end, target, radius ) )
			continue;
		if( last_hit[ i ] != 0 && now - last_hit[ i ] < ToMilliseconds( cooldown ) )
			continue;
		last_hit[ i ] = Max2( now, u32( 1 ) );

		Vec3 dir = SafeNormalize( end - start );
		if( dir == Vec3( 0.0f ) ) {
			dir = SafeNormalize( CenterOfMass( target ) - end );
		}
		edict_t * fx = G_SpawnEvent( EV_FX, DirToU64( -dir ), end );
		fx->s.team = ent->s.team;
		fx->s.model = hit_fx;
		fx->s.model2 = hit_fx;
		G_Damage( target, ent, ent->r.owner, dir, dir, end, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, ent->projectileInfo.damage_type );
		hits++;
	}
	return hits;
}

void StopMoving( edict_t * ent ) {
	ent->movetype = MOVETYPE_NONE;
	ent->velocity = Vec3( 0.0f );
	ent->avelocity = EulerDegrees3( 0.0f, 0.0f, 0.0f );
	ent->s.solidity = Solid_NotSolid;
	ent->s.linearMovement = false;
	ent->s.sound = EMPTY_HASH;
	ent->touch = NULL;
	ent->stop = NULL;
	GClip_LinkEntity( ent );
}

void SpawnFX( const edict_t * ent, Optional< Vec3 > normal, StringHash vfx, StringHash sfx ) {
	edict_t * event = G_SpawnEvent( EV_FX, DirToU64( Default( normal, Vec3( 0.0f ) ) ), ent->s.origin );
	event->s.team = ent->s.team;
	event->s.model = vfx;
	event->s.model2 = sfx;
}

void Explode( edict_t * ent, edict_t * other, Optional< Vec3 > normal ) {
	if( other != NULL && other->takedamage ) {
		Vec3 push_dir;
		G_SplashFrac4D( other, ent->s.origin, ent->projectileInfo.radius, &push_dir, NULL, ent->timeDelta );
		G_Damage( other, ent, ent->r.owner, push_dir, ent->velocity, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, ent->projectileInfo.damage_type );
	}

	G_RadiusDamage( ent, ent->r.owner, normal, other, ent->projectileInfo.damage_type );

	StringHash vfx = ent->projectileInfo.explosion_vfx;
	StringHash sfx = ent->projectileInfo.explosion_sfx;
	SpawnFX( ent, normal, vfx, sfx );

	G_FreeEdict( ent );
}

void ExplodeOnTouch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( CanHit( ent, other ) ) {
		Explode( ent, other, normal );
	}
}

void HitOrStickToWall( edict_t * ent, edict_t * other, DamageType weapon, StringHash player_fx, StringHash wall_fx ) {
	if( other->takedamage ) {
		G_Damage( other, ent, ent->r.owner, ent->velocity, ent->velocity, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, weapon );
		ent->enemy = other;

		SpawnFX( ent, -SafeNormalize( ent->velocity ), player_fx, player_fx );

		G_FreeEdict( ent );
	}
	else {
		ent->s.type = ET_GENERIC;
		ent->movetype = MOVETYPE_NONE;
		ent->s.sound = EMPTY_HASH;
		ent->avelocity = EulerDegrees3( 0.0f, 0.0f, 0.0f );
		ent->s.linearMovement = false;

		SpawnFX( ent, -SafeNormalize( ent->velocity ), wall_fx, wall_fx );

		ent->velocity = Vec3( 0.0f );
	}
}

bool BounceProjectile( edict_t * ent, edict_t * other, Vec3 normal, u32 max_bounces, StringHash hit_fx, StringHash bounce_fx ) {
	if( !CanHit( ent, other ) ) {
		return false;
	}

	if( other->takedamage ) {
		SpawnFX( ent, normal, hit_fx, hit_fx );
		G_Damage( other, ent, ent->r.owner, ent->velocity, ent->velocity, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, ent->projectileInfo.damage_type );
		G_FreeEdict( ent );
		return false;
	}

	SpawnFX( ent, normal, bounce_fx, bounce_fx );

	return ent->num_bounces >= max_bounces;
}

void SweepProjectile( edict_t * ent ) {
	Vec3 end = ent->s.origin;
	ent->s.origin -= ent->velocity * FRAMETIME;

	// don't hang when you shoot a teammate
	for( int i = 0; i < 5; i++ ) {
		trace_t trace = G_Trace4D( ent->s.origin, MinMax3( 2.0f ), end, ent, SolidMask_Player, ent->timeDelta );
		ent->s.origin = trace.endpos;

		if( trace.HitNothing() )
			break;

		ExplodeOnTouch( ent, &game.edicts[ trace.ent ], trace.normal, trace.solidity );
		if( !ent->r.inuse )
			return;

		if( ent->s.origin == end )
			break;
	}

	ent->s.origin = end;
}

void TouchSweptProjectile( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	ent->think( ent );
	if( ent->r.inuse ) {
		ExplodeOnTouch( ent, other, normal, solid_mask );
	}
}

// move it out of the shooter's face
static void PrestepProjectile( edict_t * projectile, float distance ) {
	if( distance == 0.0f || projectile->velocity == Vec3( 0.0f ) ) {
		return;
	}

	Vec3 dir = Normalize( projectile->velocity );
	Vec3 dest = projectile->s.origin + dir * distance;

	SolidBits solid_mask = EntitySolidity( ServerCollisionModelStorage(), &projectile->s );
	MinMax3 bounds = EntityBounds( ServerCollisionModelStorage(), &projectile->s );
	trace_t trace = G_Trace4D( projectile->s.origin, bounds, dest, projectile->r.owner, solid_mask, projectile->timeDelta );

	projectile->s.origin = trace.endpos;

	GClip_LinkEntity( projectile );
	SV_Impact( projectile, trace );
}

ProjectileStats WeaponProjectileStats( const Shot & shot, bool spread ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( shot.weapon, shot.alt );
	const gclient_t * client = shot.self->r.client; // map shooters don't have one

	Vec2 spread_offset = Vec2( 0.0f );
	if( spread ) {
		const WeaponDef::Properties * prop = GetWeaponDefProperties( shot.weapon );

		float spreadness = fire->spread;
		if( prop->unzoom_spread > 0.0f && client != NULL ) {
			float frac = 1.0f - float( client->ps.zoom_time ) / float( ZOOMTIME );
			spreadness += frac * atanf( Radians( prop->unzoom_spread ) );
		}

		u16 entropy = client != NULL ? client->ucmd.entropy : u16( Random32( &svs.rng ) );
		spread_offset = RandomSpreadPattern( entropy, spreadness );
	}

	return ProjectileStats {
		.min_damage = fire->min_damage,
		.max_damage = fire->damage,
		.min_knockback = fire->min_knockback,
		.max_knockback = fire->knockback,
		.speed = fire->speed,
		.timeout = Milliseconds( fire->range ),
		.gravity_scale = fire->gravity_scale,
		.restitution = fire->restitution,
		.spread = spread_offset,
		.splash_radius = fire->splash_radius,
		.damage_type = DamageType( shot.weapon, shot.alt ),
		.fencebang = fire->projectile_fencebang,
	};
}

ProjectileStats GadgetProjectileStats( GadgetType gadget ) {
	const GadgetDef * def = GetGadgetDef( gadget );

	return ProjectileStats {
		.min_damage = def->min_damage,
		.max_damage = def->damage,
		.min_knockback = def->min_knockback,
		.max_knockback = def->knockback,
		.speed = def->speed,
		.timeout = Milliseconds( def->timeout ),
		.gravity_scale = def->gravity_scale,
		.restitution = def->restitution,
		.spread = Vec2( 0.0f ),
		.splash_radius = def->splash_radius,
		.damage_type = gadget,
	};
}

edict_t * FireProjectile( const Shot & shot, const ProjectileStats & stats ) {
	edict_t * projectile = G_Spawn();
	projectile->s.origin = shot.start;
	projectile->s.angles = shot.angles;
	projectile->s.team = shot.self->s.team;
	projectile->r.owner = shot.self;
	projectile->s.ownerNum = shot.self->s.number;

	projectile->think = G_FreeEdict;
	projectile->nextThink = level.time + stats.timeout;
	projectile->timeout = level.time + stats.timeout;
	projectile->timeStamp = level.time;

	Vec3 dir, right, up;
	AngleVectors( shot.angles, &dir, &right, &up );
	projectile->velocity = ( dir + right * stats.spread.x + up * stats.spread.y ) * stats.speed;
	projectile->movetype = MOVETYPE_LINEARPROJECTILE;
	projectile->gravity_scale = stats.gravity_scale;
	projectile->restitution = stats.restitution;
	projectile->timeDelta = shot.time_delta;

	projectile->s.override_collision_model = CollisionModelAABB( MinMax3( Vec3( 0.0f ), Vec3( 0.0f ) ) );
	projectile->s.solidity = SolidMask_Shot | ( stats.fencebang ? Solid_NotSolid : Solid_Fence );
	projectile->s.svflags &= ~SVF_NOCLIENT;

	projectile->projectileInfo.minDamage = stats.min_damage;
	projectile->projectileInfo.maxDamage = stats.max_damage;
	projectile->projectileInfo.minKnockback = stats.min_knockback;
	projectile->projectileInfo.maxKnockback = stats.max_knockback;
	projectile->projectileInfo.radius = stats.splash_radius;
	projectile->projectileInfo.damage_type = stats.damage_type;

	PrestepProjectile( projectile, g_projectile_prestep->number );

	return projectile;
}

edict_t * FireLinearProjectile( const Shot & shot, const ProjectileStats & stats ) {
	edict_t * projectile = FireProjectile( shot, stats );

	projectile->s.linearMovement = true;
	projectile->s.linearMovementBegin = projectile->s.origin;
	projectile->s.linearMovementVelocity = projectile->velocity;
	projectile->s.linearMovementTimeStamp = svs.gametime;
	projectile->s.linearMovementTimeDelta = Min2( Abs( shot.time_delta ), 255 );

	return projectile;
}

void DrawProjectile( ClientEntity * ent, const EntityClient * cl, const ProjectileLook & look ) {
	Vec3 light_color = look.color.exists ? look.color.value.xyz() : cl->TeamColor( ent->current.team ).xyz();

	if( look.model ) {
		cl->DrawModel( ent );
	}
	cl->DrawTrail( ent, look.trail, look.color, look.trail_width );
	if( look.light > 0.0f ) {
		cl->DrawLight( ent->interpolated.origin, light_color, look.light );
	}
	cl->LoopSound( ent );
}
