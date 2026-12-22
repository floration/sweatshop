#include "qcommon/base.h"
#include "entities/projectile.h"

// ghosts. they don't care about walls

static void Think( edict_t * ent ) {
	constexpr float homing_range = 900.0f;
	constexpr float homing_cos = 0.8f;
	constexpr float turn_rate = 1.1f;

	if( level.time >= ent->timeout ) {
		SpawnFX( ent, NONE, "loadout/haunt/fade", EMPTY_HASH );
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	Vec3 dir = ent->moveinfo.movedir;

	// lean towards people, line of sight doesn't matter
	const edict_t * best = NULL;
	float best_cos = homing_cos;
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		const edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( ent->r.owner, target ) )
			continue;
		Vec3 to_target = CenterOfMass( target ) - ent->s.origin;
		float distance = Length( to_target );
		if( distance > homing_range || distance < 1.0f )
			continue;
		float c = Dot( to_target / distance, dir );
		if( c > best_cos ) {
			best = target;
			best_cos = c;
		}
	}
	if( best != NULL ) {
		TurnTowards( &dir, SafeNormalize( CenterOfMass( best ) - ent->s.origin ), turn_rate * FRAMETIME );
	}

	Vec3 start = ent->s.origin;
	ent->moveinfo.movedir = dir;
	ent->s.angles = VecToAngles( dir );
	ent->s.origin += dir * ent->speed * FRAMETIME;
	GClip_LinkEntity( ent );

	if( CutThroughPlayers( ent, start, ent->s.origin, 8.0f, Seconds( 10 ), "loadout/haunt/hit" ) > 0 ) {
		G_FreeEdict( ent );
	}
}

static void Fire( const Shot & shot ) {
	edict_t * haunt = FireProjectile( shot, WeaponProjectileStats( shot ) );
	if( !haunt->r.inuse ) {
		return;
	}
	haunt->moveinfo.movedir = SafeNormalize( haunt->velocity );
	haunt->speed = Length( haunt->velocity );
	haunt->s.type = ET_HAUNT;
	haunt->classname = "haunt";
	StopMoving( haunt );
	haunt->s.model = "loadout/haunt/projectile";
	haunt->s.sound = "loadout/haunt/moan";
	haunt->think = Think;
	haunt->nextThink = NextTick();
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	float t = ToSeconds( cl->now );
	Vec3 origin = ent->interpolated.origin + Vec3( 0.0f, 0.0f, 3.0f * sinf( t * 9.0f + ent->current.number ) );
	EulerDegrees3 angles = ent->current.angles;
	angles.roll = 18.0f * sinf( t * 6.0f );
	cl->DrawModelAt( "loadout/haunt/projectile", Mat4Translation( origin ) * Mat4Rotation( angles ), cl->TeamColor( ent->current.team ) );
	DrawProjectile( ent, cl, { .trail = "loadout/haunt/trail", .trail_width = 0.0f, .color = Vec4( 0.55f, 1.0f, 0.7f, 0.5f ), .light = 9000.0f, .model = false } );
}

REGISTER_WEAPON( Weapon_Haunt, Fire );
REGISTER_ENTITY( .type = ET_HAUNT, .draw = Draw );
