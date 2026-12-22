#include "qcommon/base.h"
#include "entities/projectile.h"

// a slow orb that opens into a black hole. s.radius is 1 while it's open

static constexpr float pull_radius = 340.0f;

static void ThinkOpen( edict_t * ent ) {
	constexpr Time open_time = Milliseconds( 2600 );
	constexpr float damage_radius = 130.0f;
	constexpr float swallow_radius = 90.0f;
	constexpr Time damage_interval = Milliseconds( 250 );

	edict_t * owner = ent->r.owner;

	if( level.time - ent->timeStamp >= open_time ) {
		ent->projectileInfo.explosion_vfx = "loadout/cyclone/collapse";
		ent->projectileInfo.explosion_sfx = "loadout/cyclone/collapse";
		Explode( ent, NULL, NONE );
		return;
	}
	ent->nextThink = NextTick();

	bool do_damage = level.time >= ent->pain_debounce_time;
	if( do_damage ) {
		ent->pain_debounce_time = level.time + damage_interval;
	}

	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		bool is_owner = target == owner && target->r.inuse && target->movetype == MOVETYPE_PLAYER && !G_IsDead( target );
		if( !is_owner && !IsLivingEnemy( owner, target ) ) {
			continue;
		}

		Vec3 to_center = ent->s.origin - CenterOfMass( target );
		float distance = Length( to_center );
		if( distance > pull_radius || !HasLineOfSight( ent->s.origin, target, ent ) ) {
			continue;
		}

		float frac = 1.0f - distance / pull_radius;
		Vec3 dir = SafeNormalize( to_center );

		// ground friction beats any sensible pull so get people off the floor first
		if( target->groundentity != NULL && !is_owner ) {
			target->velocity.z = Max2( target->velocity.z, 200.0f );
			target->groundentity = NULL;
		}

		float pull = Lerp( 900.0f, frac, 2600.0f ) * ( is_owner ? 0.4f : 1.0f );
		target->velocity += dir * pull * FRAMETIME;
		if( distance < damage_radius ) { // stop people slingshotting out the other side
			target->velocity *= Max2( 0.0f, 1.0f - 3.0f * FRAMETIME );
		}

		if( do_damage && !is_owner && distance < damage_radius ) {
			G_Damage( target, ent, owner, Vec3( 0.0f ), -dir, target->s.origin, 3.0f, 0.0f, 0, Weapon_Cyclone );
		}
	}

	for( int i = server_gs.maxclients + 1; i < game.numentities; i++ ) {
		edict_t * projectile = &game.edicts[ i ];
		if( projectile != ent && IsLiveProjectile( projectile ) && projectile->r.owner != owner && !G_IsTeamDamage( &projectile->s, &ent->s ) && Length( projectile->s.origin - ent->s.origin ) < swallow_radius ) {
			SpawnFX( projectile, NONE, "loadout/needle/hit", EMPTY_HASH );
			G_FreeEdict( projectile );
		}
	}
}

static void Open( edict_t * ent ) {
	ent->movetype = MOVETYPE_NONE;
	ent->velocity = Vec3( 0.0f );
	ent->s.solidity = Solid_NotSolid;
	ent->s.radius = 1;
	ent->s.sound = "loadout/cyclone/loop";
	ent->touch = NULL;
	ent->stop = NULL;
	ent->timeStamp = level.time;
	ent->think = ThinkOpen;
	ent->nextThink = NextTick();
	GClip_LinkEntity( ent );
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( !CanHit( ent, other ) ) {
		return;
	}

	// back off from the wall so it isn't half buried
	trace_t trace = G_Trace( ent->s.origin, MinMax3( 0.0f ), ent->s.origin + normal * 60.0f, ent, Solid_World );
	ent->s.origin = trace.endpos;
	Open( ent );
}

static void Fire( const Shot & shot ) {
	edict_t * orb = FireProjectile( shot, WeaponProjectileStats( shot ) );
	orb->s.type = ET_CYCLONE;
	orb->classname = "cyclone";
	orb->s.model = "loadout/cyclone/projectile";
	orb->movetype = MOVETYPE_BOUNCE;
	orb->s.radius = 0;
	orb->touch = Touch;
	orb->stop = Open;
	orb->think = Open;
}

struct CycloneClient {
	s64 opened_at;
};

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	constexpr Vec3 violet = Vec3( 0.35f, 0.15f, 1.0f );

	Vec3 origin = ent->interpolated.origin;
	bool open = ent->current.radius == 1;
	float t = ToSeconds( cl->now );

	// remember when it opened so the growing animation is smooth
	CycloneClient * cyclone = EntityData< CycloneClient >( ent );
	if( !open ) {
		cyclone->opened_at = 0;
	}
	else if( cyclone->opened_at == 0 || cyclone->opened_at > cl->server_time ) { // rewound a demo
		cyclone->opened_at = cl->server_time;
	}

	float size = 11.0f;
	if( open ) {
		float grow = Min2( 1.0f, float( cl->server_time - cyclone->opened_at ) / 350.0f );
		grow = 1.0f - Square( 1.0f - grow );
		size = Lerp( 11.0f, grow, 62.0f ) * ( 1.0f + 0.04f * sinf( t * 17.0f ) );
	}

	Vec4 color = cl->TeamColor( ent->current.team );
	cl->DrawModelAt( "loadout/cyclone/projectile", Mat4Translation( origin ) * Mat4Scale( size ), color );

	Mat3x4 ring_rotation = AnglesToMat3x4( EulerDegrees3( 25.0f * sinf( t * 1.3f ), t * ( open ? 260.0f : 420.0f ), 20.0f * cosf( t * 1.7f ) ) );
	float ring_size = open ? size * 0.72f : size * 0.8f;
	cl->DrawModelAt( "loadout/cyclone/ring", Mat4Translation( origin ) * ring_rotation * Mat4Scale( ring_size ), color );

	cl->DrawLight( origin, violet, open ? 90000.0f : 14000.0f );
	cl->LoopSound( ent );

	if( !open ) {
		cl->DoVisualEffect( "loadout/cyclone/trail", origin, ent->trail_origin );
		return;
	}

	cl->DoVisualEffect( "loadout/cyclone/swirl", origin, Vec3::Z( 1.0f ) );

	// debris getting sucked in, each one flies towards the middle
	float spawn = 110.0f * cl->dt;
	while( spawn > 0.0f && Probability( cl->rng, Min2( 1.0f, spawn ) ) ) {
		Vec3 offset = UniformSampleOnSphere( cl->rng );
		offset.z *= 0.6f;
		float distance = RandomUniformFloat( cl->rng, 0.55f, 0.7f ) * pull_radius;
		Vec3 tangent = SafeNormalize( Cross( Vec3( 0.0f, 0.0f, 1.0f ), offset ) );
		cl->DoVisualEffect( "loadout/cyclone/suck", origin + offset * distance, SafeNormalize( -offset + tangent * 0.35f ) );
		spawn -= 1.0f;
	}
}

REGISTER_WEAPON( Weapon_Cyclone, Fire );
REGISTER_ENTITY( .type = ET_CYCLONE, .draw = Draw );
