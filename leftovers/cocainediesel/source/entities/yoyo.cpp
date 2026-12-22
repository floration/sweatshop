#include "qcommon/base.h"
#include "entities/projectile.h"

// goes out, comes back. hold the button and it stays wherever you're looking

static void ComeBack( edict_t * ent ) {
	ent->count = 1;
}

static void Think( edict_t * ent ) {
	constexpr Time max_sleep_time = Milliseconds( 2500 );
	constexpr float return_speed = 1900.0f;
	constexpr Time hit_cooldown = Milliseconds( 320 );

	edict_t * owner = ent->r.owner;
	if( !owner->r.inuse || G_IsDead( owner ) || G_ISGHOSTING( owner ) ) {
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	const WeaponDef::Fire * fire = GetWeaponDefFire( Weapon_Yoyo, false );
	Time age = level.time - ent->timeStamp;
	Time flight_time = Milliseconds( fire->range * 1000 / fire->speed );
	if( age > flight_time && ( age > max_sleep_time || !IsHoldingFire( owner, Weapon_Yoyo ) ) ) {
		ComeBack( ent );
	}

	Vec3 eye = EyePosition( owner );
	Vec3 start = ent->s.origin;
	Vec3 goal = eye - Vec3( 0.0f, 0.0f, 10.0f );
	float speed = return_speed;
	if( ent->count == 0 ) {
		Vec3 dir = AimDirection( owner );
		trace_t trace = G_Trace( eye, MinMax3( 4.0f ), eye + dir * float( fire->range ), owner, SolidMask_Opaque );
		goal = trace.endpos;
		speed = fire->speed;
	}

	Vec3 to_goal = goal - start;
	float distance = Length( to_goal );
	float step = speed * FRAMETIME;
	if( distance <= step ) {
		if( ent->count != 0 ) {
			G_FreeEdict( ent );
			return;
		}
		ent->s.origin = goal;
	}
	else {
		ent->s.origin = start + to_goal / distance * step;
	}

	CutThroughPlayers( ent, start, ent->s.origin, 9.0f, hit_cooldown, "loadout/yoyo/hit" );
	GClip_LinkEntity( ent );
}

static void Fire( const Shot & shot ) {
	if( CountOwned( ET_YOYO, shot.self ) > 0 ) {
		return;
	}

	edict_t * yoyo = FireProjectile( shot, WeaponProjectileStats( shot ) );
	yoyo->s.type = ET_YOYO;
	yoyo->classname = "yoyo";
	StopMoving( yoyo );
	yoyo->s.origin = shot.start;
	yoyo->s.model = "loadout/yoyo/projectile";
	yoyo->s.sound = "loadout/yoyo/spin";
	yoyo->think = Think;
	yoyo->nextThink = NextTick();
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	Vec3 origin = ent->interpolated.origin;
	float t = ToSeconds( cl->now );
	Vec4 color = cl->TeamColor( ent->current.team );
	Vec3 hand = cl->MuzzlePosition( ent->current.ownerNum );

	EulerDegrees3 angles = VecToAngles( SafeNormalize( origin - hand ) );
	angles.pitch += t * 1700.0f;
	cl->DrawModelAt( "loadout/yoyo/projectile", Mat4Translation( origin ) * Mat4Rotation( angles ), color );
	cl->DrawBeam( hand, origin, 1.2f, Vec4( 1.0f ), "yoyo_string" );
	cl->DrawTrail( ent, "loadout/yoyo/trail", NONE, 14.0f );
	cl->DrawLight( origin, color.xyz(), 7000.0f );
	cl->LoopSound( ent );
}

REGISTER_WEAPON( Weapon_Yoyo, Fire );
REGISTER_ENTITY( .type = ET_YOYO, .draw = Draw );
