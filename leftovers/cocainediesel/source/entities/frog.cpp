#include "qcommon/base.h"
#include "entities/projectile.h"

static void GoOff( edict_t * ent ) {
	Explode( ent, NULL, NONE );
}

static void Land( edict_t * ent ) {
	ent->pain_debounce_time = level.time + Milliseconds( 170 );
}

static void Hop( edict_t * ent ) {
	constexpr float see_range = 1600.0f;
	constexpr float hop_height = 330.0f;
	constexpr float max_hop_speed = 520.0f;

	Vec3 eyes = ent->s.origin + Vec3( 0.0f, 0.0f, 14.0f );
	const edict_t * target = FindNearestEnemy( ent->r.owner, eyes, see_range );

	Vec3 velocity;
	if( target != NULL ) {
		// land on them if it's close enough
		Vec3 to_target = target->s.origin + target->velocity * 0.35f - ent->s.origin;
		float airtime = 2.0f * hop_height / GRAVITY;
		Vec2 flat = to_target.xy() / airtime;
		float speed = Length( flat );
		if( speed > max_hop_speed ) {
			flat *= max_hop_speed / speed;
		}
		velocity = Vec3( flat, hop_height + Clamp( 0.0f, to_target.z * 1.2f, 180.0f ) );
	}
	else {
		float yaw = Radians( ent->s.angles.yaw + RandomUniformFloat( &svs.rng, -50.0f, 50.0f ) );
		velocity = Vec3( cosf( yaw ) * 260.0f, sinf( yaw ) * 260.0f, hop_height );
	}

	ent->velocity = velocity;
	ent->groundentity = NULL;
	ent->s.angles = EulerDegrees3( 0.0f, VecToAngles( Vec3( velocity.xy(), 0.0f ) ).yaw, 0.0f );
	G_AddEvent( ent, EV_SOUND_ENT, StringHash( "loadout/frog/ribbit" ).hash, true );
}

static void Think( edict_t * ent ) {
	constexpr float trigger_radius = 48.0f;

	if( level.time >= ent->timeout ) {
		GoOff( ent );
		return;
	}
	ent->nextThink = NextTick();

	for( int i = 0; i < server_gs.maxclients; i++ ) {
		const edict_t * target = PLAYERENT( i );
		if( IsLivingEnemy( ent->r.owner, target ) && Length( CenterOfMass( target ) - ent->s.origin ) < trigger_radius ) {
			GoOff( ent );
			return;
		}
	}

	if( ent->groundentity != NULL && level.time >= ent->pain_debounce_time ) {
		Hop( ent );
	}
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( CanHit( ent, other ) && other->takedamage && IsLivingEnemy( ent->r.owner, other ) ) {
		Explode( ent, other, normal );
		return;
	}

	if( !other->takedamage && normal.z < 0.7f ) { // hit a wall, turn around
		ent->s.origin += normal;
		ent->s.angles = EulerDegrees3( 0.0f, VecToAngles( Vec3( normal.xy(), 0.0f ) ).yaw, 0.0f );
	}
}

static void Fire( const Shot & shot ) {
	constexpr int max_frogs = 4;

	edict_t * frog = FireProjectile( shot, WeaponProjectileStats( shot ) );
	if( !frog->r.inuse ) {
		return;
	}
	frog->s.type = ET_FROG;
	frog->classname = "frog";
	frog->movetype = MOVETYPE_BOUNCE;
	frog->s.model = "loadout/frog/projectile";
	frog->s.override_collision_model = CollisionModelAABB( MinMax3( Vec3( -5.0f, -5.0f, 0.0f ), Vec3( 5.0f, 5.0f, 8.0f ) ) );
	frog->s.angles = EulerDegrees3( 0.0f, shot.angles.yaw, 0.0f );
	frog->projectileInfo.explosion_vfx = "loadout/frog/explode";
	frog->projectileInfo.explosion_sfx = "loadout/frog/explode";
	frog->touch = Touch;
	frog->stop = Land;
	frog->think = Think;
	frog->nextThink = NextTick();
	RemoveOldest( ET_FROG, shot.self, max_frogs );
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	Vec4 color = cl->TeamColor( ent->current.team );
	float t = ToSeconds( cl->now );

	// stretch going up, squash on the floor
	float vz = ent->velocity.z;
	bool airborne = Length( ent->velocity ) > 40.0f;
	float stretch = airborne ? 1.0f + Min2( 0.35f, Abs( vz ) / 900.0f ) : 0.85f + 0.06f * sinf( t * 18.0f );
	EulerDegrees3 angles = ent->interpolated.origin == ent->trail_origin ? ent->current.angles : EulerDegrees3( airborne ? Clamp( -35.0f, -vz * 0.09f, 35.0f ) : 0.0f, ent->current.angles.yaw, 0.0f );
	angles.yaw = ent->current.angles.yaw;

	cl->DrawModelAt( "loadout/frog/projectile", Mat4Translation( ent->interpolated.origin ) * Mat4Rotation( angles ) * Mat4Scale( Vec3( 1.0f / sqrtf( stretch ), 1.0f / sqrtf( stretch ), stretch ) ), color );
	cl->DrawLight( ent->interpolated.origin + Vec3( 0.0f, 0.0f, 14.0f ), color.xyz(), 3000.0f );
	if( airborne ) {
		cl->DrawTrail( ent, "loadout/frog/trail", NONE, 0.0f );
	}
}

REGISTER_WEAPON( Weapon_Frog, Fire );
REGISTER_ENTITY( .type = ET_FROG, .draw = Draw );
