#include "qcommon/base.h"
#include "entities/projectile.h"

// s.radius is how many times it's bounced

static constexpr int max_bounces = 10;

static void Think( edict_t * ent ) {
	if( level.time >= ent->timeout ) {
		SpawnFX( ent, NONE, "loadout/pinball/hit", "loadout/pinball/bounce" );
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	// just came off a wall, cheat a bit if there's someone nearly in the way
	if( ent->count != 0 ) {
		ent->count = 0;
		float speed = Length( ent->velocity );
		if( speed > 1.0f ) {
			Vec3 dir = ent->velocity / speed;
			const edict_t * target = FindEnemy( ent->r.owner, ent->s.origin, dir, 1200.0f, 0.86f );
			if( target != NULL ) {
				ent->velocity = SafeNormalize( CenterOfMass( target ) - ent->s.origin ) * speed;
			}
		}
	}
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	constexpr float damage_per_bounce = 8.0f;
	constexpr float max_speed = 2800.0f;

	if( !CanHit( ent, other ) ) {
		return;
	}

	if( other->takedamage ) {
		SpawnFX( ent, normal, "loadout/pinball/hit", "loadout/pinball/hit" );
		Vec3 dir = SafeNormalize( ent->velocity );
		G_Damage( other, ent, ent->r.owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, ent->projectileInfo.damage_type );
		G_FreeEdict( ent );
		return;
	}

	SpawnFX( ent, normal, "loadout/pinball/bounce", "loadout/pinball/bounce" );
	ent->s.radius++;
	if( ent->s.radius >= max_bounces ) {
		G_FreeEdict( ent );
		return;
	}

	ent->projectileInfo.maxDamage += damage_per_bounce;
	ent->projectileInfo.maxKnockback += 12.0f;
	float speed = Length( ent->velocity );
	if( speed > 1.0f ) {
		ent->velocity *= Min2( 1.22f, max_speed / speed );
	}
	ent->count = 1;
}

static void Fire( const Shot & shot ) {
	edict_t * ball = FireProjectile( shot, WeaponProjectileStats( shot ) );
	if( !ball->r.inuse ) {
		return;
	}
	ball->s.type = ET_PINBALL;
	ball->classname = "pinball";
	ball->movetype = MOVETYPE_BOUNCE;
	ball->s.model = "loadout/pinball/projectile";
	ball->s.radius = 0;
	ball->touch = Touch;
	ball->stop = G_FreeEdict;
	ball->think = Think;
	ball->nextThink = NextTick();
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	// goes from cold steel to white hot
	float heat = Min2( 1.0f, float( ent->current.radius ) / 6.0f );
	Vec3 color = Lerp( Vec3( 0.25f, 0.5f, 1.0f ), heat, Vec3( 1.0f, 0.3f, 0.05f ) );
	Vec3 origin = ent->interpolated.origin;
	float t = ToSeconds( cl->now );

	cl->DrawModelAt( "loadout/pinball/projectile", Mat4Translation( origin ) * Mat4Rotation( EulerDegrees3( t * 700.0f, t * 330.0f, 0.0f ) ), Vec4( color, 1.0f ) );
	if( heat > 0.0f ) {
		cl->DrawModelAt( "loadout/pinball/glow", Mat4Translation( origin ) * Mat4Scale( 0.6f + heat * 0.65f ), Vec4( color, 1.0f ) );
	}
	DrawProjectile( ent, cl, { .trail = "loadout/pinball/trail", .trail_width = 6.0f + heat * 10.0f, .color = Vec4( color, 0.5f ), .light = 4000.0f + heat * 20000.0f, .model = false } );
}

REGISTER_WEAPON( Weapon_Pinball, Fire );
REGISTER_ENTITY( .type = ET_PINBALL, .draw = Draw );
