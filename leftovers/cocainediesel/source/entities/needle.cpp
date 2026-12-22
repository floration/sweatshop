#include "qcommon/base.h"
#include "entities/projectile.h"

// crystals home in on whoever is near the crosshair and stay lodged in them for a
// moment. enough from the same person at the same time detonate

struct LodgedNeedles {
	int attacker;
	int count;
	Time last_hit;
};

static LodgedNeedles lodged_needles[ MAX_CLIENTS ];

static void ResetLodgedNeedles() {
	memset( lodged_needles, 0, sizeof( lodged_needles ) );
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	constexpr int needles_to_burst = 7;
	constexpr Time lodged_time = Milliseconds( 1500 );

	if( !CanHit( ent, other ) ) {
		return;
	}

	Vec3 dir = SafeNormalize( ent->velocity );
	edict_t * owner = ent->r.owner;
	bool stuck_in_player = IsLivingEnemy( owner, other );
	SpawnFX( ent, normal, "loadout/needle/hit", stuck_in_player ? StringHash( "loadout/needle/embed" ) : StringHash( "loadout/_sounds/bullet_impact" ) );

	if( other->takedamage ) {
		G_Damage( other, ent, owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, Weapon_Needle );
	}

	if( stuck_in_player ) {
		LodgedNeedles * lodged = &lodged_needles[ PLAYERNUM( other ) ];
		if( lodged->attacker != ENTNUM( owner ) || level.time - lodged->last_hit > lodged_time || G_IsDead( other ) ) {
			*lodged = { };
		}

		lodged->attacker = ENTNUM( owner );
		lodged->last_hit = level.time;
		lodged->count++;

		if( lodged->count >= needles_to_burst && !G_IsDead( other ) ) {
			*lodged = { };

			ent->s.origin = CenterOfMass( other );
			ent->projectileInfo.maxDamage = 45.0f;
			ent->projectileInfo.minDamage = 10.0f;
			ent->projectileInfo.maxKnockback = 70.0f;
			ent->projectileInfo.minKnockback = 20.0f;
			ent->projectileInfo.radius = 120;

			// damage the victim directly so the blast always connects
			G_Damage( other, ent, owner, Vec3( 0.0f, 0.0f, 1.0f ), dir, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, Weapon_Needle );
			G_RadiusDamage( ent, owner, NONE, other, Weapon_Needle );
			SpawnFX( ent, NONE, "loadout/needle/burst", "loadout/needle/burst" );
		}
	}

	G_FreeEdict( ent );
}

static void Think( edict_t * ent ) {
	constexpr float homing_range = 1000.0f;
	constexpr float homing_cos = 0.94f; // 20 degrees
	constexpr float turn_rate = 2.4f; // radians/s

	if( level.time >= ent->timeout ) {
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	float speed = Length( ent->velocity );
	if( speed < 1.0f ) {
		return;
	}
	Vec3 dir = ent->velocity / speed;

	const edict_t * best = NULL;
	float best_cos = homing_cos;
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		const edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( ent->r.owner, target ) ) {
			continue;
		}

		Vec3 to_target = CenterOfMass( target ) - ent->s.origin;
		float distance = Length( to_target );
		if( distance > homing_range || distance < 1.0f ) {
			continue;
		}

		float c = Dot( to_target / distance, dir );
		if( c > best_cos && HasLineOfSight( ent->s.origin, target, ent ) ) {
			best = target;
			best_cos = c;
		}
	}

	if( best != NULL ) {
		Vec3 wish = Normalize( CenterOfMass( best ) - ent->s.origin );
		float angle = acosf( Clamp( -1.0f, best_cos, 1.0f ) );
		float t = angle < 0.001f ? 1.0f : Min2( 1.0f, turn_rate * FRAMETIME / angle );
		dir = SafeNormalize( Lerp( dir, t, wish ) );
		ent->velocity = dir * speed;
	}

	ent->s.angles = VecToAngles( dir );
}

static void Fire( const Shot & shot ) {
	edict_t * needle = FireProjectile( shot, WeaponProjectileStats( shot ) );
	needle->s.type = ET_NEEDLE;
	needle->classname = "needle";
	needle->s.model = "loadout/needle/projectile";
	needle->s.sound = "loadout/_sounds/bullet_whiz";
	needle->movetype = MOVETYPE_BOUNCE;
	needle->s.angles = VecToAngles( SafeNormalize( needle->velocity ) );
	needle->touch = Touch;
	needle->stop = G_FreeEdict;
	needle->think = Think;
	needle->nextThink = NextTick();
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	DrawProjectile( ent, cl, {
		.trail = "loadout/needle/trail",
		.trail_width = 7.0f,
		.color = Vec4( 1.0f, 0.12f, 0.62f, 0.5f ),
		.light = 5000.0f,
	} );
}

REGISTER_WEAPON( Weapon_Needle, Fire );
REGISTER_ENTITY( .type = ET_NEEDLE, .new_level = ResetLodgedNeedles, .draw = Draw );
