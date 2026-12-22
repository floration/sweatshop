#include "qcommon/base.h"
#include "entities/projectile.h"

// flies wherever its owner is looking

static void Think( edict_t * ent ) {
	constexpr float turn_rate = 5.0f; // radians/s

	if( level.time >= ent->timeout ) {
		Explode( ent, NULL, NONE );
		return;
	}
	ent->nextThink = NextTick();

	float speed = Length( ent->velocity );
	if( speed < 1.0f ) {
		return;
	}
	Vec3 dir = ent->velocity / speed;

	const edict_t * owner = ent->r.owner;
	if( owner->r.inuse && owner->r.client != NULL && !G_IsDead( owner ) && !G_ISGHOSTING( owner ) ) {
		Vec3 eye = EyePosition( owner );
		Vec3 aim = AimDirection( owner );
		trace_t trace = G_Trace( eye, MinMax3( 0.0f ), eye + aim * 5000.0f, owner, SolidMask_Shot );

		// it's gone past whatever we're pointing at, keep it in front of the crosshair
		float along = Dot( ent->s.origin - eye, aim );
		Vec3 goal = trace.endpos;
		if( along + 60.0f > Length( goal - eye ) ) {
			goal = eye + aim * ( along + 400.0f );
		}
		TurnTowards( &dir, SafeNormalize( goal - ent->s.origin ), turn_rate * FRAMETIME );
	}

	ent->velocity = dir * speed;
	ent->s.angles = VecToAngles( dir );
}

static void Fire( const Shot & shot ) {
	edict_t * serpent = FireProjectile( shot, WeaponProjectileStats( shot ) );
	serpent->s.type = ET_SERPENT;
	serpent->classname = "serpent";
	serpent->movetype = MOVETYPE_BOUNCE;
	serpent->s.model = "loadout/serpent/projectile";
	serpent->s.sound = "loadout/serpent/hiss";
	serpent->projectileInfo.explosion_vfx = "loadout/serpent/explode";
	serpent->projectileInfo.explosion_sfx = "loadout/serpent/explode";
	serpent->touch = ExplodeOnTouch;
	serpent->think = Think;
	serpent->nextThink = NextTick();
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	constexpr int segments = 9;
	constexpr float spacing = 9.0f;

	Vec3 origin = ent->interpolated.origin;
	Vec4 color = cl->TeamColor( ent->current.team );
	float t = ToSeconds( cl->now ) * 14.0f;

	Vec3 dir, right, up;
	AngleVectors( ent->current.angles, &dir, &right, &up );

	Vec3 previous = origin;
	for( int i = 0; i < segments; i++ ) {
		float sway = Min2( 1.0f, i * 0.35f );
		float phase = t - i * 0.75f;
		Vec3 position = origin - dir * ( i * spacing ) + ( right * sinf( phase ) * 8.0f + up * cosf( phase * 0.7f ) * 3.0f ) * sway;
		Vec3 facing = i == 0 ? dir : SafeNormalize( previous - position );
		float size = i == 0 ? 1.0f : 1.0f - 0.07f * i;
		cl->DrawModelAt( i == 0 ? StringHash( "loadout/serpent/projectile" ) : StringHash( "loadout/serpent/segment" ),
			Mat4Translation( position ) * Mat4Rotation( VecToAngles( facing ) ) * Mat4Scale( size ), color );
		previous = position;
	}

	DrawProjectile( ent, cl, { .trail = "loadout/serpent/trail", .trail_width = 0.0f, .light = 16000.0f, .model = false } );
}

REGISTER_WEAPON( Weapon_Serpent, Fire );
REGISTER_ENTITY( .type = ET_SERPENT, .draw = Draw );
