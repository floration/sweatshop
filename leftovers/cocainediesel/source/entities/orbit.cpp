#include "qcommon/base.h"
#include "entities/projectile.h"

// blades go around you while you hold the button, then all go where you're looking.
// s.radius is 0 while they're orbiting

static constexpr int num_slots = 6;

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( !CanHit( ent, other ) ) {
		return;
	}

	if( other->takedamage ) {
		Vec3 dir = SafeNormalize( ent->velocity );
		G_Damage( other, ent, ent->r.owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, Weapon_Orbit );
	}
	SpawnFX( ent, normal, "loadout/orbit/hit", "loadout/orbit/hit" );
	G_FreeEdict( ent );
}

static void Launch( edict_t * ent ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( Weapon_Orbit, false );
	const edict_t * owner = ent->r.owner;
	Vec3 eye = EyePosition( owner );
	Vec3 aim = AimDirection( owner );
	trace_t trace = G_Trace( eye, MinMax3( 0.0f ), eye + aim * 5000.0f, owner, SolidMask_Shot );
	Vec3 dir = SafeNormalize( trace.endpos - ent->s.origin );
	if( Dot( dir, aim ) < 0.7f ) { // nose against a wall
		dir = aim;
	}

	// don't start on the other side of a wall
	trace_t behind_wall = G_Trace( eye, MinMax3( 0.0f ), ent->s.origin, owner, SolidMask_Opaque );
	if( behind_wall.HitSomething() ) {
		ent->s.origin = behind_wall.endpos;
	}

	ent->movetype = MOVETYPE_BOUNCE;
	ent->s.solidity = SolidMask_Shot | Solid_Fence;
	ent->s.radius = 1;
	ent->projectileInfo.maxDamage = fire->damage;
	ent->velocity = dir * float( fire->speed );
	ent->s.angles = VecToAngles( dir );
	ent->timeStamp = level.time;
	ent->touch = Touch;
	ent->stop = G_FreeEdict;
	ent->think = G_FreeEdict;
	ent->nextThink = level.time + Milliseconds( fire->range );
	SpawnFX( ent, dir, EMPTY_HASH, "loadout/orbit/launch" );
	GClip_LinkEntity( ent );
}

static void BlockProjectiles( edict_t * ent, Vec3 start, Vec3 end ) {
	constexpr float block_radius = 26.0f;
	for( int i = server_gs.maxclients + 1; i < game.numentities; i++ ) {
		edict_t * projectile = &game.edicts[ i ];
		if( !IsLiveProjectile( projectile ) || projectile->r.owner == ent->r.owner || G_IsTeamDamage( &projectile->s, &ent->s ) )
			continue;

		// how close did they get to each other during this tick
		Vec3 a = projectile->s.origin - end;
		Vec3 b = a - projectile->velocity * FRAMETIME + end - start;
		float t = LengthSquared( b - a ) < 0.01f ? 0.0f : Clamp01( -Dot( a, b - a ) / LengthSquared( b - a ) );
		if( Length( a + ( b - a ) * t ) < block_radius ) {
			SpawnFX( ent, NONE, "loadout/orbit/block", "loadout/orbit/block" );
			G_FreeEdict( projectile );
			G_FreeEdict( ent );
			return;
		}
	}
}

static void ThinkOrbit( edict_t * ent ) {
	constexpr float orbit_radius = 62.0f;
	constexpr float orbit_speed = 7.5f; // radians/s
	constexpr Time max_orbit_time = Seconds( 6 );
	constexpr Time launch_stagger = Milliseconds( 45 );

	edict_t * owner = ent->r.owner;
	if( !owner->r.inuse || G_IsDead( owner ) || G_ISGHOSTING( owner ) ) {
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	if( ent->wait == Time { } && ( level.time - ent->timeStamp > max_orbit_time || !IsHoldingFire( owner, Weapon_Orbit ) ) ) {
		ent->wait = level.time + launch_stagger * ent->count;
	}
	if( ent->wait != Time { } && level.time >= ent->wait ) {
		Launch( ent );
		return;
	}

	Vec3 start = ent->s.origin;
	float angle = ToSeconds( level.time ) * orbit_speed + ent->count * PI * 2.0f / num_slots;
	ent->s.origin = CenterOfMass( owner ) + Vec3( cosf( angle ), sinf( angle ), 0.0f ) * orbit_radius + Vec3( 0.0f, 0.0f, 8.0f + 9.0f * sinf( angle * 2.0f ) );
	ent->s.angles = EulerDegrees3( 0.0f, Degrees( angle ) + 90.0f, 0.0f );
	GClip_LinkEntity( ent );

	CutThroughPlayers( ent, start, ent->s.origin, 14.0f, Milliseconds( 500 ), "loadout/orbit/hit" );
	BlockProjectiles( ent, start, ent->s.origin );
}

static void Fire( const Shot & shot ) {
	bool taken[ num_slots ] = { };
	for( int i = server_gs.maxclients + 1; i < game.numentities; i++ ) {
		const edict_t * blade = &game.edicts[ i ];
		if( blade->r.inuse && blade->s.type == ET_ORBIT && blade->r.owner == shot.self && blade->s.radius == 0 ) {
			taken[ blade->count ] = true;
		}
	}

	int slot = 0;
	while( slot < num_slots && taken[ slot ] ) {
		slot++;
	}
	if( slot == num_slots ) {
		return;
	}

	edict_t * blade = FireProjectile( shot, WeaponProjectileStats( shot ) );
	blade->s.type = ET_ORBIT;
	blade->classname = "orbit";
	StopMoving( blade );
	blade->s.origin = CenterOfMass( shot.self );
	blade->s.model = "loadout/orbit/projectile";
	blade->s.radius = 0;
	blade->projectileInfo.maxDamage = GetWeaponDefFire( Weapon_Orbit, false )->min_damage;
	blade->count = slot;
	blade->wait = Time { };
	blade->think = ThinkOrbit;
	blade->nextThink = NextTick();
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	Vec4 color = cl->TeamColor( ent->current.team );
	float t = ToSeconds( cl->now );
	bool orbiting = ent->current.radius == 0;
	EulerDegrees3 angles = ent->current.angles;
	angles.roll = t * ( orbiting ? 200.0f : 1400.0f );
	cl->DrawModelAt( "loadout/orbit/projectile", Mat4Translation( ent->interpolated.origin ) * Mat4Rotation( orbiting ? ent->current.angles : angles ), color );
	DrawProjectile( ent, cl, { .trail = "loadout/orbit/trail", .trail_width = orbiting ? 7.0f : 12.0f, .light = 5000.0f, .model = false } );
}

REGISTER_WEAPON( Weapon_Orbit, Fire );
REGISTER_ENTITY( .type = ET_ORBIT, .draw = Draw );
