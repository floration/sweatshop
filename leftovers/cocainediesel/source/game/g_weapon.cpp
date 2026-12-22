/*
Copyright (C) 1997-2001 Id Software, Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

*/

#include "qcommon/base.h"
#include "entities/projectile.h"

// weapons that don't have projectiles, the rest are in source/entities

// returns who got hit
static edict_t * HitWithSpread( const Shot & shot, float damage, float knockback ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( shot.weapon, shot.alt );

	Vec3 dir, right, up;
	AngleVectors( shot.angles, &dir, &right, &up );

	for( int i = 0; i < fire->projectile_count; i++ ) {
		Vec2 s = FixedSpreadPattern( i, fire->spread );
		Vec3 end = shot.start + ( dir + right * s.x + up * s.y ) * fire->range;

		trace_t trace = G_Trace4D( shot.start, MinMax3( 0.0f ), end, shot.self, SolidMask_Shot, shot.time_delta );
		if( trace.HitSomething() && game.edicts[ trace.ent ].takedamage ) {
			edict_t * victim = &game.edicts[ trace.ent ];
			G_Damage( victim, shot.self, shot.self, dir, dir, trace.endpos, damage, knockback, 0, shot.weapon );
			return victim;
		}
	}

	return NULL;
}

static void Heal( edict_t * ent, float amount ) {
	if( ent->r.client != NULL && !G_IsDead( ent ) ) {
		ent->health = Min2( ent->max_health, ent->health + amount );
	}
}

static void FireLeech( const Shot & shot ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( shot.weapon, shot.alt );
	Vec3 dir;
	AngleVectors( shot.angles, &dir, NULL, NULL );

	// check before hitting them, you should get paid for the last hit too
	bool enemy[ MAX_CLIENTS + 1 ] = { };
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		enemy[ i + 1 ] = IsLivingEnemy( shot.self, PLAYERENT( i ) );
	}

	const edict_t * victim = HitWithSpread( shot, fire->damage, fire->knockback );
	if( victim == NULL || ENTNUM( victim ) > MAX_CLIENTS || !enemy[ ENTNUM( victim ) ] ) {
		return;
	}

	Heal( shot.self, fire->damage * 0.5f );
	SpawnBeam( CenterOfMass( victim ), shot.self->s.origin + Vec3( 0.0f, 0.0f, 12.0f ), NULL, shot.self->s.team, "leech_beam", 5.0f, Milliseconds( 220 ) );
	SpawnFX( victim, -dir, "loadout/leech/drain", "loadout/leech/drain" );
}

REGISTER_WEAPON( Weapon_Leech, FireLeech );

static void FireMagnet( const Shot & shot ) {
	constexpr float cone_cos = 0.93f;
	const WeaponDef::Fire * fire = GetWeaponDefFire( shot.weapon, shot.alt );

	Vec3 dir;
	AngleVectors( shot.angles, &dir, NULL, NULL );

	bool got_someone = false;
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( shot.self, target ) ) {
			continue;
		}

		Vec3 to_target = CenterOfMass( target ) - shot.start;
		float distance = Length( to_target );
		if( distance > fire->range || ( distance > 60.0f && Dot( to_target / distance, dir ) < cone_cos ) || !HasLineOfSight( shot.start, target, shot.self ) ) {
			continue;
		}

		// stop dragging before they end up behind us
		Vec3 pull = -to_target / Max2( distance, 1.0f ) * Lerp( 250.0f, Clamp01( distance / 700.0f ), 1150.0f );
		pull.z = Max2( pull.z, 0.0f ) + 230.0f;
		target->velocity = pull;
		target->groundentity = NULL;

		SpawnBeam( shot.start, CenterOfMass( target ), shot.self, shot.self->s.team, "magnet_beam", 22.0f, Milliseconds( 350 ) );
		SpawnFX( target, NONE, "loadout/magnet/grab", "loadout/magnet/grab" );
		G_Damage( target, shot.self, shot.self, Vec3( 0.0f ), dir, target->s.origin, fire->damage, 0.0f, 0, shot.weapon );
		got_someone = true;
	}

	if( got_someone || shot.self->r.client == NULL ) {
		return;
	}

	trace_t trace = G_Trace( shot.start, MinMax3( 0.0f ), shot.start + dir * float( fire->range ), shot.self, SolidMask_Opaque );
	if( trace.HitNothing() || trace.fraction * fire->range < 80.0f ) {
		return;
	}

	shot.self->velocity = dir * 950.0f + Vec3( 0.0f, 0.0f, 170.0f );
	shot.self->groundentity = NULL;
	SpawnBeam( shot.start, trace.endpos, shot.self, shot.self->s.team, "magnet_beam", 14.0f, Milliseconds( 350 ) );
	G_PositionedSound( trace.endpos, "loadout/magnet/grab" );
}

REGISTER_WEAPON( Weapon_Magnet, FireMagnet );

static void FireTesla( const Shot & shot ) {
	constexpr float cone_cos = 0.88f;
	constexpr float jump_range = 380.0f;
	constexpr int max_jumps = 3;
	const WeaponDef::Fire * fire = GetWeaponDefFire( shot.weapon, shot.alt );

	Vec3 dir, right, up;
	AngleVectors( shot.angles, &dir, &right, &up );

	edict_t * target = FindEnemy( shot.self, shot.start, dir, fire->range, cone_cos );
	if( target == NULL ) {
		// spit some sparks at the scenery
		Vec2 spread = UniformSampleInsideCircle( &svs.rng ) * 0.22f;
		Vec3 end = shot.start + SafeNormalize( dir + right * spread.x + up * spread.y ) * RandomUniformFloat( &svs.rng, 180.0f, 380.0f );
		trace_t trace = G_Trace( shot.start, MinMax3( 0.0f ), end, shot.self, SolidMask_Shot );
		SpawnBeam( shot.start, trace.endpos, shot.self, shot.self->s.team, "tesla_beam", 10.0f, Milliseconds( 90 ) );
		return;
	}

	bool zapped[ MAX_CLIENTS + 1 ] = { };
	Vec3 from = shot.start;
	const edict_t * source = shot.self;
	for( int i = 0; i < max_jumps && target != NULL; i++ ) {
		Vec3 pos = CenterOfMass( target );
		Vec3 zap_dir = SafeNormalize( pos - from );
		SpawnBeam( from, pos, i == 0 ? shot.self : NULL, shot.self->s.team, "tesla_beam", i == 0 ? 18.0f : 12.0f, Milliseconds( 120 ) );
		SpawnFX( target, -zap_dir, "loadout/tesla/zap", "loadout/tesla/zap" );
		zapped[ ENTNUM( target ) ] = true;
		G_Damage( target, shot.self, shot.self, zap_dir, zap_dir, pos, i == 0 ? fire->damage : fire->min_damage, fire->knockback, 0, shot.weapon );

		from = pos;
		source = target;
		target = NULL;

		float best = jump_range;
		for( int j = 0; j < server_gs.maxclients; j++ ) {
			edict_t * next = PLAYERENT( j );
			float distance = Length( CenterOfMass( next ) - from );
			if( IsLivingEnemy( shot.self, next ) && !zapped[ ENTNUM( next ) ] && distance < best && HasLineOfSight( from, next, source ) ) {
				target = next;
				best = distance;
			}
		}
	}
}

REGISTER_WEAPON( Weapon_Tesla, FireTesla );

static void FirePrism( const Shot & shot ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( shot.weapon, shot.alt );

	Vec3 dir;
	AngleVectors( shot.angles, &dir, NULL, NULL );

	PrismSegment segments[ PRISM_MAX_SEGMENTS ];
	int n = GS_TracePrism( &server_gs, shot.start, dir, fire->range, ENTNUM( shot.self ), shot.time_delta, segments );

	const PrismSegment & last = segments[ n - 1 ];
	if( last.trace.HitSomething() && game.edicts[ last.trace.ent ].takedamage ) {
		float damage = Lerp( float( fire->min_damage ), float( n - 1 ) / float( PRISM_MAX_SEGMENTS - 1 ), float( fire->damage ) );
		int dmgflags = IsHeadshot( last.trace.ent, last.trace.endpos, shot.time_delta ) ? DAMAGE_HEADSHOT : 0;
		G_Damage( &game.edicts[ last.trace.ent ], shot.self, shot.self, last.dir, last.dir, last.trace.endpos, damage, fire->knockback, dmgflags, shot.weapon );
	}
}

REGISTER_WEAPON( Weapon_Prism, FirePrism );

static void FireLongshot( const Shot & shot ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( shot.weapon, shot.alt );
	const gclient_t * client = shot.self->r.client; // map shooters don't have one

	Vec3 dir, right, up;
	AngleVectors( shot.angles, &dir, &right, &up );

	Vec2 spread = Vec2( 0.0f );
	if( client != NULL ) {
		spread = RandomSpreadPattern( client->ucmd.entropy, fire->spread + ZoomSpreadness( client->ps.zoom_time, shot.weapon, shot.alt ) );
	}

	trace_t trace, wallbang, fence;
	GS_TraceBullet( &server_gs, &trace, &wallbang, &fence, shot.start, dir, right, up, spread, fire->range, ENTNUM( shot.self ), shot.time_delta );
	if( trace.HitSomething() && game.edicts[ trace.ent ].takedamage ) {
		float damage = LongshotDamage( Length( trace.endpos - shot.start ) );
		int dmgflags = IsHeadshot( trace.ent, trace.endpos, shot.time_delta ) ? DAMAGE_HEADSHOT : 0;
		if( wallbang.HitSomething() ) {
			dmgflags |= DAMAGE_WALLBANG;
			damage *= fire->wallbang_damage_scale;
		}

		G_Damage( &game.edicts[ trace.ent ], shot.self, shot.self, dir, dir, trace.endpos, damage, fire->knockback, dmgflags, shot.weapon );
	}

	if( fence.HitSomething() ) {
		G_PositionedSound( fence.contact, "loadout/_sounds/fence_rattle" );
	}
}

REGISTER_WEAPON( Weapon_Longshot, FireLongshot );


// lance: the beam goes through everybody in the way and kicks like a mule

static void FireLance( const Shot & shot ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( Weapon_Lance, false );

	float charge = LanceCharge( shot.parm );
	float damage = Lerp( float( fire->min_damage ), charge, float( fire->damage ) );
	float knockback = Lerp( float( fire->min_knockback ), charge, float( fire->knockback ) );

	Vec3 dir;
	AngleVectors( shot.angles, &dir, NULL, NULL );
	Vec3 end = shot.start + dir * fire->range;
	Vec3 from = shot.start;
	const edict_t * ignore = shot.self;

	while( ignore != NULL ) {
		trace_t trace = G_Trace4D( from, MinMax3( 0.0f ), end, ignore, SolidMask_Shot, shot.time_delta );
		ignore = NULL;
		if( trace.HitNothing() ) {
			break;
		}

		edict_t * hit = &game.edicts[ trace.ent ];
		bool keep_going = hit->r.client != NULL;
		if( hit->takedamage ) {
			int dmgflags = IsHeadshot( trace.ent, trace.endpos, shot.time_delta ) ? DAMAGE_HEADSHOT : 0;
			G_Damage( hit, shot.self, shot.self, dir, dir, trace.endpos, damage, knockback, dmgflags, Weapon_Lance );
		}

		if( keep_going ) {
			from = trace.endpos;
			ignore = hit;
		}
	}

	shot.self->velocity -= dir * Lerp( 40.0f, charge, 430.0f );
}

REGISTER_WEAPON( Weapon_Lance, FireLance );

// hammer: shockwave in a cone. sends projectiles back where you're looking,
// and swinging at a wall or the floor launches you off it

static void ReflectProjectile( edict_t * ent, edict_t * new_owner, Vec3 dir ) {
	float speed = Max2( Length( ent->velocity ) * 1.3f, 700.0f );

	ent->r.owner = new_owner;
	ent->s.ownerNum = new_owner->s.number;
	ent->s.team = new_owner->s.team;
	ent->enemy = NULL;
	ent->groundentity = NULL;
	ent->timeStamp = level.time;
	ent->timeDelta = 0;
	ent->velocity = dir * speed;
	ent->s.angles = VecToAngles( dir );

	if( ent->s.linearMovement ) {
		ent->s.linearMovementBegin = ent->s.origin;
		ent->s.linearMovementVelocity = ent->velocity;
		ent->s.linearMovementTimeStamp = svs.gametime;
		ent->s.linearMovementTimeDelta = 0;
	}

	SpawnFX( ent, dir, "loadout/hammer/reflect", "loadout/hammer/reflect" );
}

static void FireHammer( const Shot & shot ) {
	constexpr float cone_cos = 0.6f;
	constexpr float reflect_radius = 230.0f;
	constexpr float reflect_cos = 0.4f;

	const WeaponDef::Fire * fire = GetWeaponDefFire( Weapon_Hammer, shot.alt );

	Vec3 dir;
	AngleVectors( shot.angles, &dir, NULL, NULL );

	for( int i = server_gs.maxclients + 1; i < game.numentities; i++ ) {
		edict_t * projectile = &game.edicts[ i ];
		if( !IsLiveProjectile( projectile ) || projectile->r.owner == shot.self || G_IsTeamDamage( &projectile->s, &shot.self->s ) ) {
			continue;
		}

		Vec3 to_projectile = projectile->s.origin - shot.start;
		float distance = Length( to_projectile );
		if( distance < reflect_radius && ( distance < 40.0f || Dot( to_projectile / distance, dir ) > reflect_cos ) ) {
			ReflectProjectile( projectile, shot.self, dir );
		}
	}

	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( shot.self, target ) ) {
			continue;
		}

		Vec3 to_target = CenterOfMass( target ) - shot.start;
		float distance = Length( to_target );
		if( distance > fire->range + 20.0f || ( distance > 50.0f && Dot( to_target / distance, dir ) < cone_cos ) || !HasLineOfSight( shot.start, target, shot.self ) ) {
			continue;
		}

		float damage = Lerp( float( fire->damage ), Clamp01( distance / fire->range ), float( fire->min_damage ) );
		Vec3 push = SafeNormalize( dir + Vec3( 0.0f, 0.0f, 0.35f ) );
		G_Damage( target, shot.self, shot.self, push, dir, target->s.origin, damage, fire->knockback, 0, Weapon_Hammer );
	}

	trace_t trace = G_Trace( shot.start, MinMax3( 0.0f ), shot.start + dir * 110.0f, shot.self, Solid_World );
	if( trace.HitSomething() ) {
		shot.self->velocity -= dir * 520.0f;
		shot.self->groundentity = NULL;
	}
}

REGISTER_WEAPON( Weapon_Hammer, FireHammer );

// bastion landing on people
void G_BastionSlam( edict_t * ent ) {
	constexpr float radius = 210.0f;

	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( ent, target ) ) {
			continue;
		}

		Vec3 to_target = target->s.origin - ent->s.origin;
		float distance = Length( to_target );
		if( distance > radius || !HasLineOfSight( CenterOfMass( ent ), target, ent ) ) {
			continue;
		}

		Vec3 push = SafeNormalize( Vec3( to_target.xy(), 0.0f ) ) + Vec3( 0.0f, 0.0f, 1.2f );
		G_Damage( target, ent, ent, push, SafeNormalize( to_target ), target->s.origin, Lerp( 40.0f, distance / radius, 15.0f ), 90.0f, DAMAGE_RADIUS, WorldDamage_Crush );
		target->groundentity = NULL;
	}
}

void G_FireWeapon( edict_t * ent, u64 parm ) {
	WeaponType weapon = WeaponType( parm & 0xFF );
	FireCallback fire = FindWeaponFireCallback( weapon );
	if( fire == NULL ) {
		return;
	}

	Shot shot = {
		.self = ent,
		.start = ent->s.origin,
		.angles = ent->s.angles,
		.weapon = weapon,
		.alt = ( ( parm >> 8 ) & 0xFF ) != 0,
		.parm = parm,
	};

	if( ent->r.client != NULL ) {
		shot.start.z += ent->r.client->ps.viewheight;
		shot.angles = ent->r.client->ps.viewangles;
		shot.time_delta = ent->r.client->timeDelta;
	}

	fire( shot );
}

void G_UseGadget( edict_t * ent, GadgetType gadget, u64 parm, bool dead ) {
	FireCallback use = FindGadgetUseCallback( gadget );
	if( use == NULL || ( dead && !GetGadgetDef( gadget )->drop_on_death ) ) {
		return;
	}

	use( Shot {
		.self = ent,
		.start = ent->s.origin + Vec3( 0.0f, 0.0f, ent->r.client->ps.viewheight ),
		.angles = ent->r.client->ps.viewangles,
		.time_delta = ent->r.client->timeDelta,
		.charge_time = parm,
		.dead = dead,
	} );
}
