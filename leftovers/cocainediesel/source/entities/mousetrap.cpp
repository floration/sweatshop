#include "qcommon/base.h"
#include "entities/projectile.h"

// s.radius is what it's up to

enum TrapState {
	Trap_Flying,
	Trap_Armed,
	Trap_Shut,
};

static void ThinkShut( edict_t * ent ) {
	edict_t * victim = ent->enemy;
	if( level.time >= ent->timeout ) {
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	if( IsLivingEnemy( ent->r.owner, victim ) && Length( victim->s.origin - ent->s.origin ) < 110.0f ) {
		victim->velocity.x = 0.0f;
		victim->velocity.y = 0.0f;
		victim->velocity.z = Min2( victim->velocity.z, 0.0f );
	}
}

static void Shut( edict_t * ent, edict_t * victim ) {
	constexpr Time hold_time = Milliseconds( 1300 );

	ent->enemy = victim;
	ent->s.radius = Trap_Shut;
	ent->timeout = level.time + hold_time;
	ent->think = ThinkShut;
	ent->nextThink = NextTick();
	SpawnFX( ent, ent->s.origin2, "loadout/mousetrap/snap", "loadout/mousetrap/snap" );
	G_Damage( victim, ent, ent->r.owner, Vec3( 0.0f ), Vec3( 0.0f, 0.0f, 1.0f ), ent->s.origin, ent->projectileInfo.maxDamage, 0.0f, 0, Weapon_Mousetrap );
}

static void ThinkArmed( edict_t * ent ) {
	constexpr float trigger_radius = 26.0f;

	if( level.time >= ent->timeout ) {
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	MinMax3 trigger = MinMax3( ent->s.origin - Vec3( trigger_radius ), ent->s.origin + Vec3( trigger_radius ) );
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		if( IsLivingEnemy( ent->r.owner, target ) && BoundsOverlap( trigger, EntityBounds( ServerCollisionModelStorage(), &target->s ) + target->s.origin ) ) {
			Shut( ent, target );
			return;
		}
	}
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	constexpr Time arm_time = Milliseconds( 350 );
	constexpr Time lifetime = Seconds( 30 );
	constexpr int max_traps = 3;

	if( !CanHit( ent, other ) ) {
		return;
	}

	bool enemy = IsLivingEnemy( ent->r.owner, other );
	if( other->takedamage && !enemy ) {
		G_FreeEdict( ent );
		return;
	}

	StopMoving( ent );
	ent->s.origin2 = enemy ? Vec3( 0.0f, 0.0f, 1.0f ) : normal;
	ent->s.angles = VecToAngles( ent->s.origin2 );
	ent->timeStamp = level.time;
	if( enemy ) {
		ent->s.origin = other->s.origin + Vec3( 0.0f, 0.0f, EntityBounds( ServerCollisionModelStorage(), &other->s ).mins.z + 1.0f );
		Shut( ent, other );
	}
	else {
		ent->s.radius = Trap_Armed;
		ent->timeout = level.time + lifetime;
		ent->think = ThinkArmed;
		ent->nextThink = level.time + arm_time;
		SpawnFX( ent, normal, EMPTY_HASH, "loadout/mousetrap/arm" );
	}
	GClip_LinkEntity( ent );
	RemoveOldest( ET_MOUSETRAP, ent->r.owner, max_traps );
}

static void Fire( const Shot & shot ) {
	edict_t * trap = FireProjectile( shot, WeaponProjectileStats( shot ) );
	if( !trap->r.inuse ) {
		return;
	}
	trap->s.type = ET_MOUSETRAP;
	trap->classname = "mousetrap";
	trap->movetype = MOVETYPE_BOUNCE;
	trap->s.radius = Trap_Flying;
	trap->touch = Touch;
	trap->stop = G_FreeEdict;
}

struct TrapClient {
	s64 shut_at;
};

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	Vec4 color = cl->TeamColor( ent->current.team );
	Vec3 origin = ent->interpolated.origin;
	TrapClient * trap = EntityData< TrapClient >( ent );
	float t = ToSeconds( cl->now );

	EulerDegrees3 angles = ent->current.angles;
	if( ent->current.radius == Trap_Flying ) {
		angles = EulerDegrees3( t * 700.0f, ent->current.angles.yaw, 0.0f );
	}
	Mat3x4 transform = Mat4Translation( origin ) * Mat4Rotation( angles );

	// the jaws are hinged in the middle, 0 is flat on the floor and 90 is shut
	float jaw = 0.0f;
	if( ent->current.radius == Trap_Shut ) {
		if( trap->shut_at == 0 || trap->shut_at > cl->server_time ) {
			trap->shut_at = cl->server_time;
		}
		jaw = 80.0f * Min2( 1.0f, float( cl->server_time - trap->shut_at ) / 60.0f );
	}
	else {
		trap->shut_at = 0;
	}

	cl->DrawModelAt( "loadout/mousetrap/base", transform, color );
	cl->DrawModelAt( "loadout/mousetrap/jaw", transform * Mat4Rotation( EulerDegrees3( 0.0f, jaw, 0.0f ) ), color );
	cl->DrawModelAt( "loadout/mousetrap/jaw", transform * Mat4Rotation( EulerDegrees3( 0.0f, 0.0f, 180.0f ) ) * Mat4Rotation( EulerDegrees3( 0.0f, jaw, 0.0f ) ), color );

	if( ent->current.radius == Trap_Armed ) {
		cl->DrawLight( origin + ent->current.origin2 * 8.0f, color.xyz(), 1500.0f + 1000.0f * sinf( t * 5.0f ) );
	}
}

REGISTER_WEAPON( Weapon_Mousetrap, Fire );
REGISTER_ENTITY( .type = ET_MOUSETRAP, .draw = Draw );
