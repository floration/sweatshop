#include "qcommon/base.h"
#include "entities/projectile.h"

// gets heavy once it starts falling, hurts more the further it fell

struct Anvil {
	int highest_point;
};

static void LaunchGroundedPlayers( const edict_t * attacker, Vec3 origin, float radius, float speed ) {
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( attacker, target ) || target->groundentity == NULL ) {
			continue;
		}
		if( Length( target->s.origin - origin ) > radius ) {
			continue;
		}
		target->velocity.z = Max2( target->velocity.z, speed );
		target->groundentity = NULL;
	}
}

static void Slam( edict_t * ent, edict_t * other, Vec3 normal ) {
	constexpr float full_damage_fall = 500.0f;

	float fell = float( EntityData< Anvil >( ent )->highest_point ) - ent->s.origin.z;
	float scale = 1.0f + Clamp01( fell / full_damage_fall );
	ent->projectileInfo.maxDamage *= scale;
	ent->projectileInfo.minDamage *= scale;
	ent->projectileInfo.explosion_vfx = "loadout/anvil/slam";
	ent->projectileInfo.explosion_sfx = "loadout/anvil/slam";

	if( other != NULL && other->takedamage ) { // bonk
		ent->projectileInfo.maxDamage += 25.0f;
	}

	Vec3 origin = ent->s.origin;
	edict_t * owner = ent->r.owner;
	float radius = ent->projectileInfo.radius;

	Explode( ent, other, normal );
	LaunchGroundedPlayers( owner, origin, radius, 360.0f );
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( CanHit( ent, other ) ) {
		Slam( ent, other, normal );
	}
}

static void Stop( edict_t * ent ) {
	Slam( ent, NULL, Vec3( 0.0f, 0.0f, 1.0f ) );
}

static void Think( edict_t * ent ) {
	if( level.time >= ent->timeout || ent->s.origin.z < -2048.0f ) { // fell out of the map
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	Anvil * anvil = EntityData< Anvil >( ent );
	anvil->highest_point = Max2( anvil->highest_point, int( ent->s.origin.z ) );
	if( ent->velocity.z < 0.0f ) {
		if( ent->gravity_scale < 3.0f ) {
			ent->s.sound = "loadout/anvil/whistle";
		}
		ent->gravity_scale = 3.5f;
	}
}

static void Fire( const Shot & shot ) {
	edict_t * ent = FireProjectile( shot, WeaponProjectileStats( shot ) );
	ent->s.type = ET_ANVIL;
	ent->classname = "anvil";
	ent->s.model = "loadout/anvil/projectile";
	ent->movetype = MOVETYPE_BOUNCE;
	ent->velocity.z += 160.0f; // it's a lob
	ent->s.angles = EulerDegrees3( 0.0f, shot.angles.yaw, 0.0f );
	ent->avelocity = EulerDegrees3( 140.0f, 40.0f, 0.0f );
	ent->touch = Touch;
	ent->stop = Stop;
	ent->think = Think;
	ent->nextThink = NextTick();

	EntityData< Anvil >( ent )->highest_point = int( shot.start.z );
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	DrawProjectile( ent, cl, {
		.trail = "loadout/anvil/trail",
		.trail_width = 0.0f,
		.color = Vec4( 1.0f, 0.42f, 0.05f, 0.5f ),
		.light = 7000.0f,
	} );
}

REGISTER_WEAPON( Weapon_Anvil, Fire );
REGISTER_ENTITY( .type = ET_ANVIL, .draw = Draw );
