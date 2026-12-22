#include "qcommon/base.h"
#include "entities/projectile.h"

// every shot leaves an echo behind that fires it again from the same place

static constexpr Time echo_interval = Milliseconds( 350 );

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( !CanHit( ent, other ) ) {
		return;
	}

	if( other->takedamage ) {
		G_Damage( other, ent, ent->r.owner, ent->velocity, ent->velocity, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, ent->projectileInfo.damage_type );
	}
	SpawnFX( ent, normal, "loadout/echo/hit", "loadout/_sounds/bullet_impact" );
	G_FreeEdict( ent );
}

static void FireBullet( const Shot & shot ) {
	edict_t * bullet = FireLinearProjectile( shot, WeaponProjectileStats( shot, false ) );
	bullet->s.type = ET_ECHO_BULLET;
	bullet->classname = "echo_bullet";
	bullet->s.model = "loadout/echo/projectile";
	bullet->s.sound = "loadout/_sounds/bullet_whiz";
	bullet->touch = Touch;
}

static void Replay( edict_t * ent ) {
	if( !ent->r.owner->r.inuse ) {
		G_FreeEdict( ent );
		return;
	}

	SpawnFX( ent, AimDirection( ent ), "loadout/echo/replay", "loadout/echo/replay" );
	FireBullet( Shot {
		.self = ent->r.owner,
		.start = ent->s.origin,
		.angles = ent->s.angles,
		.weapon = Weapon_Echo,
	} );

	ent->count--;
	if( ent->count == 0 ) {
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = level.time + echo_interval;
}

static void Fire( const Shot & shot ) {
	FireBullet( shot );

	edict_t * echo = G_Spawn();
	echo->s.type = ET_ECHO;
	echo->classname = "echo";
	echo->s.origin = shot.start;
	echo->s.angles = shot.angles;
	echo->s.team = shot.self->s.team;
	echo->r.owner = shot.self;
	echo->s.ownerNum = ENTNUM( shot.self );
	echo->s.solidity = Solid_NotSolid;
	echo->s.svflags &= ~SVF_NOCLIENT;
	echo->movetype = MOVETYPE_NONE;
	echo->timeStamp = level.time;
	echo->count = 2;
	echo->think = Replay;
	echo->nextThink = level.time + echo_interval;
	GClip_LinkEntity( echo );
}

static void DrawEcho( ClientEntity * ent, const EntityClient * cl ) {
	Vec3 dir, right, up;
	AngleVectors( ent->current.angles, &dir, &right, &up );

	float t = ToSeconds( cl->now );
	Vec3 wobble = up * sinf( t * 19.0f ) + right * sinf( t * 23.0f );
	Vec3 origin = ent->interpolated.origin + dir * 14.0f + right * 5.0f - up * 7.0f + wobble * 0.6f;
	cl->DrawModelAt( "loadout/echo/ghost", Mat4Translation( origin ) * Mat4Rotation( ent->current.angles ) * Mat4Scale( 0.45f ), cl->TeamColor( ent->current.team ) );
	cl->DrawLight( origin, Vec3( 0.2f, 1.0f, 0.75f ), 5000.0f );
}

static void DrawBullet( ClientEntity * ent, const EntityClient * cl ) {
	DrawProjectile( ent, cl, { .trail = "loadout/echo/trail", .trail_width = 7.0f, .color = Vec4( 0.2f, 1.0f, 0.75f, 0.5f ), .light = 6000.0f } );
}

REGISTER_WEAPON( Weapon_Echo, Fire );
REGISTER_ENTITY( .type = ET_ECHO, .draw = DrawEcho );
REGISTER_ENTITY( .type = ET_ECHO_BULLET, .draw = DrawBullet );
