#include "qcommon/base.h"
#include "entities/projectile.h"

// point at something and a rock lands on it. s.origin2 is where it's going

static constexpr Time fall_time = Milliseconds( 900 );
static constexpr float fall_height = 1500.0f;

static void Think( edict_t * ent ) {
	float t = Min2( 1.0f, ToSeconds( level.time - ent->timeStamp ) / ToSeconds( fall_time ) );
	Vec3 impact = ent->s.origin2;
	Vec3 start = ent->moveinfo.start_origin;
	ent->s.origin = Lerp( start, t * t, impact );
	GClip_LinkEntity( ent );

	if( t >= 1.0f ) {
		ent->s.origin = impact + ent->moveinfo.movedir * 4.0f;
		ent->velocity = Vec3( 0.0f, 0.0f, -1.0f );
		Explode( ent, NULL, ent->moveinfo.movedir );
		return;
	}
	ent->nextThink = NextTick();
}

static void Fire( const Shot & shot ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( Weapon_Meteor, shot.alt );
	Vec3 dir;
	AngleVectors( shot.angles, &dir, NULL, NULL );

	trace_t trace = G_Trace4D( shot.start, MinMax3( 0.0f ), shot.start + dir * float( fire->range ), shot.self, SolidMask_Shot, shot.time_delta );
	Vec3 target = trace.endpos;
	Vec3 normal = trace.HitSomething() ? trace.normal : Vec3( 0.0f, 0.0f, 1.0f );
	if( trace.HitNothing() || game.edicts[ trace.ent ].takedamage ) {
		// aimed at a person or the sky, land on the floor under that
		trace_t down = G_Trace( target, MinMax3( 0.0f ), target - Vec3( 0.0f, 0.0f, 2000.0f ), shot.self, SolidMask_Opaque );
		if( down.HitSomething() ) {
			target = down.endpos;
			normal = down.normal;
		}
	}

	edict_t * meteor = FireProjectile( shot, WeaponProjectileStats( shot ) );
	meteor->s.type = ET_METEOR;
	meteor->classname = "meteor";
	StopMoving( meteor );

	// a bit sideways looks better than straight down. ceilings don't stop it
	Vec2 lean = UniformSampleInsideCircle( &svs.rng ) * 350.0f;
	meteor->moveinfo.start_origin = target + Vec3( lean, fall_height );
	meteor->moveinfo.movedir = normal;
	meteor->s.origin = meteor->moveinfo.start_origin;
	meteor->s.origin2 = target;
	meteor->s.angles = VecToAngles( normal );
	meteor->s.svflags |= SVF_BROADCAST; // it's up in the sky but you need to see the warning
	meteor->s.model = "loadout/meteor/projectile";
	meteor->projectileInfo.explosion_vfx = "loadout/meteor/impact";
	meteor->projectileInfo.explosion_sfx = "loadout/meteor/impact";
	meteor->timeDelta = 0;
	meteor->think = Think;
	meteor->nextThink = NextTick();
	GClip_LinkEntity( meteor );

	edict_t * sound = G_SpawnEvent( EV_SOUND_ORIGIN, StringHash( "loadout/meteor/incoming" ).hash, target );
	sound->s.team = shot.self->s.team;
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	constexpr Vec3 lava = Vec3( 1.0f, 0.35f, 0.05f );
	Vec3 origin = ent->interpolated.origin;
	Vec3 target = ent->current.origin2;
	float t = ToSeconds( cl->now );

	cl->DrawModelAt( "loadout/meteor/projectile", Mat4Translation( origin ) * Mat4Rotation( EulerDegrees3( t * 340.0f, t * 210.0f, 0.0f ) ), Vec4( 1.0f ) );
	cl->DrawTrail( ent, "loadout/meteor/trail", Vec4( lava, 0.7f ), 44.0f );
	cl->DrawLight( origin, lava, 60000.0f );

	// ring that closes in as it gets closer
	float height = Clamp01( ( origin.z - target.z ) / fall_height );
	float radius = Lerp( 45.0f, height, float( GetWeaponDefFire( Weapon_Meteor, false )->splash_radius ) );
	Mat3x4 rotation = Mat4Rotation( ent->current.angles );
	cl->DrawModelAt( "loadout/meteor/ring", Mat4Translation( target ) * rotation * Mat4Scale( Vec3( 1.0f, radius, radius ) ), Vec4( 1.0f ) );
	cl->DrawLight( target, lava, 22000.0f * ( 1.3f - height ) );
}

REGISTER_WEAPON( Weapon_Meteor, Fire );
REGISTER_ENTITY( .type = ET_METEOR, .draw = Draw );
