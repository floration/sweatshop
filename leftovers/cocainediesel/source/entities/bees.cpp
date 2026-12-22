#include "qcommon/base.h"
#include "entities/projectile.h"

// each one stings a few times before it's done

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	constexpr int max_stings = 3;

	if( !CanHit( ent, other ) || !IsLivingEnemy( ent->r.owner, other ) || level.time < ent->pain_debounce_time ) {
		return;
	}

	Vec3 dir = SafeNormalize( ent->velocity );
	SpawnFX( ent, normal, "loadout/bees/sting", "loadout/bees/sting" );
	G_Damage( other, ent, ent->r.owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, Weapon_Bees );

	ent->count++;
	if( ent->count >= max_stings ) {
		G_FreeEdict( ent );
		return;
	}
	ent->pain_debounce_time = level.time + Milliseconds( 450 );
}

static void Think( edict_t * ent ) {
	constexpr float smell_range = 1500.0f;
	constexpr float turn = 3.6f;

	if( level.time >= ent->timeout ) {
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	float speed = GetWeaponDefFire( Weapon_Bees, false )->speed;
	Vec3 wish = SafeNormalize( ent->velocity );
	const edict_t * target = FindNearestEnemy( ent->r.owner, ent->s.origin, smell_range );
	if( target != NULL ) {
		wish = SafeNormalize( CenterOfMass( target ) + Vec3( 0.0f, 0.0f, 12.0f ) - ent->s.origin );
		if( level.time < ent->pain_debounce_time ) { // back off for another go
			wish = SafeNormalize( Vec3( 0.0f, 0.0f, 0.7f ) - wish );
		}
	}

	// buzz about
	float t = ToSeconds( level.time ) * 9.0f + ENTNUM( ent ) * 2.4f;
	wish += Vec3( sinf( t ), cosf( t * 1.3f ), sinf( t * 0.8f + 1.0f ) ) * 0.45f;

	ent->velocity += ( SafeNormalize( wish ) * speed - ent->velocity ) * Min2( 1.0f, turn * FRAMETIME );
	ent->s.angles = VecToAngles( SafeNormalize( ent->velocity ) );
}

static void Fire( const Shot & shot ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( Weapon_Bees, shot.alt );
	for( int i = 0; i < fire->projectile_count; i++ ) {
		ProjectileStats stats = WeaponProjectileStats( shot );
		stats.spread = UniformSampleInsideCircle( &svs.rng ) * fire->spread;

		edict_t * bee = FireProjectile( shot, stats );
		if( !bee->r.inuse ) {
			continue;
		}
		bee->s.type = ET_BEE;
		bee->classname = "bee";
		bee->movetype = MOVETYPE_BOUNCE;
		bee->s.model = "loadout/bees/projectile";
		bee->s.sound = "loadout/bees/buzz";
		bee->touch = Touch;
		bee->think = Think;
		bee->nextThink = NextTick();
	}
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	Vec3 origin = ent->interpolated.origin;
	Vec4 color = cl->TeamColor( ent->current.team );
	float t = ToSeconds( cl->now );
	Mat3x4 transform = Mat4Translation( origin ) * Mat4Rotation( ent->current.angles );
	cl->DrawModelAt( "loadout/bees/projectile", transform, color );
	float flap = 50.0f * sinf( t * 95.0f + ent->current.number );
	cl->DrawModelAt( "loadout/bees/wing", transform * Mat4Rotation( EulerDegrees3( 0.0f, 0.0f, flap ) ), color );
	cl->DrawModelAt( "loadout/bees/wing", transform * Mat4Scale( Vec3( 1.0f, -1.0f, 1.0f ) ) * Mat4Rotation( EulerDegrees3( 0.0f, 0.0f, flap ) ), color );
	DrawProjectile( ent, cl, { .trail = "loadout/bees/trail", .trail_width = 3.0f, .color = Vec4( 1.0f, 0.75f, 0.1f, 0.35f ), .light = 1500.0f, .model = false } );
}

REGISTER_WEAPON( Weapon_Bees, Fire );
REGISTER_ENTITY( .type = ET_BEE, .draw = Draw );
