#include "qcommon/base.h"
#include "entities/projectile.h"

// 1, 2, 4, 8. s.radius is how many times it's split

static constexpr int max_splits = 3;
static constexpr Time split_interval = Milliseconds( 110 );

static void FireShard( const Shot & shot, int splits );

static void Expire( edict_t * ent ) {
	SpawnFX( ent, NONE, "loadout/splitter/hit", EMPTY_HASH );
	G_FreeEdict( ent );
}

static void Split( edict_t * ent ) {
	constexpr float angle = 0.045f; // radians

	Vec3 dir = SafeNormalize( ent->velocity );
	Vec3 right, up;
	AngleVectors( VecToAngles( dir ), NULL, &right, &up );
	Vec3 sideways = ent->s.radius % 2 == 0 ? right : up;

	SpawnFX( ent, dir, "loadout/splitter/split", ent->s.radius == 0 ? StringHash( "loadout/splitter/split" ) : EMPTY_HASH );
	for( float sign : { -1.0f, 1.0f } ) {
		FireShard( Shot {
			.self = ent->r.owner,
			.start = ent->s.origin,
			.angles = VecToAngles( SafeNormalize( dir + sideways * angle * sign ) ),
			.time_delta = ent->timeDelta,
			.weapon = Weapon_Splitter,
		}, ent->s.radius + 1 );
	}
	G_FreeEdict( ent );
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( !CanHit( ent, other ) ) {
		return;
	}

	if( other->takedamage ) {
		Vec3 dir = SafeNormalize( ent->velocity );
		G_Damage( other, ent, ent->r.owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, Weapon_Splitter );
	}
	SpawnFX( ent, normal, "loadout/splitter/hit", "loadout/_sounds/bullet_impact" );
	G_FreeEdict( ent );
}

static void FireShard( const Shot & shot, int splits ) {
	if( !shot.self->r.inuse ) {
		return;
	}

	edict_t * shard = FireLinearProjectile( shot, WeaponProjectileStats( shot, false ) );
	shard->s.type = ET_SPLITTER;
	shard->classname = "splitter";
	shard->s.model = "loadout/splitter/projectile";
	shard->s.radius = splits;
	shard->touch = Touch;
	if( splits < max_splits ) {
		shard->think = Split;
		shard->nextThink = level.time + split_interval;
	}
	else {
		shard->think = Expire;
	}
}

static void Fire( const Shot & shot ) {
	FireShard( shot, 0 );
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	static constexpr Vec3 colors[] = { Vec3( 1.0f, 0.85f, 0.1f ), Vec3( 1.0f, 0.5f, 0.05f ), Vec3( 1.0f, 0.2f, 0.1f ), Vec3( 1.0f, 0.1f, 0.35f ) };
	int splits = Clamp( 0, ent->current.radius, max_splits );
	Vec3 color = colors[ splits ];
	float size = 1.15f - 0.17f * splits;

	cl->DrawModelAt( "loadout/splitter/projectile", Mat4Translation( ent->interpolated.origin ) * Mat4Rotation( ent->current.angles ) * Mat4Scale( size ), Vec4( color, 1.0f ) );
	DrawProjectile( ent, cl, { .trail = "loadout/splitter/trail", .trail_width = 9.0f * size, .color = Vec4( color, 0.5f ), .light = 6000.0f * size, .model = false } );
}

REGISTER_WEAPON( Weapon_Splitter, Fire );
REGISTER_ENTITY( .type = ET_SPLITTER, .draw = Draw );
