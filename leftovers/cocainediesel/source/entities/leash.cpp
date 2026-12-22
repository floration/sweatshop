#include "qcommon/base.h"
#include "entities/projectile.h"

// a stake with a bit of elastic on it. s.radius is who's tied to it, s.origin2 is the way it's sticking out of the wall

static constexpr float rope_length = 130.0f;

static void ThinkTied( edict_t * ent ) {
	constexpr float stretch = 16.0f;
	constexpr Time damage_interval = Milliseconds( 300 );

	edict_t * victim = ent->enemy;
	if( !IsLivingEnemy( ent->r.owner, victim ) || level.time >= ent->timeout ) {
		SpawnFX( ent, NONE, "loadout/leash/snap", "loadout/leash/snap" );
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	Vec3 to_stake = ent->s.origin - CenterOfMass( victim );
	float distance = Length( to_stake );
	if( distance <= rope_length ) {
		return;
	}

	Vec3 dir = to_stake / distance;
	float slack = distance - rope_length;
	float away = -Dot( victim->velocity, dir );
	if( away > 0.0f ) {
		victim->velocity += dir * away * Min2( 1.0f, 12.0f * FRAMETIME );
	}
	victim->velocity += dir * Min2( slack * stretch, 3200.0f ) * FRAMETIME;
	if( slack > 40.0f && victim->groundentity != NULL ) { // friction would win otherwise
		victim->velocity += dir * Min2( slack * 6.0f, 500.0f );
		victim->velocity.z = Max2( victim->velocity.z, 150.0f );
		victim->groundentity = NULL;
	}

	if( slack > 15.0f && level.time >= ent->pain_debounce_time ) {
		ent->pain_debounce_time = level.time + damage_interval;
		G_Damage( victim, ent, ent->r.owner, Vec3( 0.0f ), dir, CenterOfMass( victim ), 4.0f, 0.0f, 0, Weapon_Leash );
	}
}

static void Tie( edict_t * ent, edict_t * victim ) {
	constexpr Time leash_time = Milliseconds( 4500 );

	ent->enemy = victim;
	ent->s.radius = ENTNUM( victim );
	ent->timeout = level.time + leash_time;
	ent->think = ThinkTied;
	ent->nextThink = NextTick();
	SpawnFX( ent, NONE, EMPTY_HASH, "loadout/leash/tie" );
}

static void ThinkWaiting( edict_t * ent ) {
	if( level.time >= ent->timeout ) {
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	edict_t * victim = FindNearestEnemy( ent->r.owner, ent->s.origin + ent->s.origin2 * 6.0f, rope_length );
	if( victim != NULL ) {
		Tie( ent, victim );
	}
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	constexpr Time wait_time = Seconds( 12 );
	constexpr int max_stakes = 2;

	if( !CanHit( ent, other ) ) {
		return;
	}

	edict_t * owner = ent->r.owner;
	Vec3 dir = SafeNormalize( ent->velocity );
	bool enemy = IsLivingEnemy( owner, other );

	if( other->takedamage ) {
		G_Damage( other, ent, owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, 0.0f, 0, Weapon_Leash );
		if( !enemy || G_IsDead( other ) ) {
			G_FreeEdict( ent );
			return;
		}

		// nail it into whatever is behind or under them
		trace_t trace = G_Trace( ent->s.origin, MinMax3( 0.0f ), ent->s.origin + SafeNormalize( dir - Vec3( 0.0f, 0.0f, 0.8f ) ) * 220.0f, other, SolidMask_Opaque );
		if( trace.HitNothing() ) {
			trace = G_Trace( trace.endpos, MinMax3( 0.0f ), trace.endpos - Vec3( 0.0f, 0.0f, 300.0f ), other, SolidMask_Opaque );
		}
		ent->s.origin = trace.endpos;
		normal = trace.HitSomething() ? trace.normal : Vec3( 0.0f, 0.0f, 1.0f );
	}

	StopMoving( ent );
	ent->s.origin2 = normal;
	ent->s.angles = VecToAngles( normal );
	ent->timeStamp = level.time;
	SpawnFX( ent, normal, "loadout/leash/hit", "loadout/leash/hit" );
	if( enemy ) {
		Tie( ent, other );
	}
	else {
		ent->timeout = level.time + wait_time;
		ent->think = ThinkWaiting;
		ent->nextThink = NextTick();
	}
	GClip_LinkEntity( ent );
	RemoveOldest( ET_LEASH, owner, max_stakes );
}

static void Fire( const Shot & shot ) {
	edict_t * stake = FireProjectile( shot, WeaponProjectileStats( shot ) );
	if( !stake->r.inuse ) {
		return;
	}
	stake->s.type = ET_LEASH;
	stake->classname = "leash";
	stake->movetype = MOVETYPE_BOUNCE;
	stake->s.model = "loadout/leash/projectile";
	stake->s.angles = VecToAngles( -SafeNormalize( stake->velocity ) ); // spike first
	stake->s.radius = 0;
	stake->s.origin2 = Vec3( 0.0f );
	stake->touch = Touch;
	stake->stop = G_FreeEdict;
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	Vec4 color = cl->TeamColor( ent->current.team );
	Vec3 origin = ent->interpolated.origin;
	bool flying = ent->current.origin2 == Vec3( 0.0f );

	cl->DrawModelAt( "loadout/leash/projectile", Mat4Translation( origin ) * Mat4Rotation( ent->current.angles ), color );
	if( flying ) {
		DrawProjectile( ent, cl, { .trail = "loadout/leash/trail", .trail_width = 6.0f, .light = 3000.0f, .model = false } );
		return;
	}

	Vec3 knot = origin + ent->current.origin2 * 11.0f;
	cl->DrawLight( knot, color.xyz(), 4500.0f );
	if( ent->current.radius != 0 ) {
		Vec3 victim = cl->EntityPosition( ent->current.radius );
		float slack = Clamp01( Length( victim - knot ) / rope_length );
		// hangs down when it's loose, goes thin when it isn't
		Vec3 middle = ( knot + victim ) * 0.5f - Vec3( 0.0f, 0.0f, ( 1.0f - slack ) * 40.0f );
		float width = Lerp( 5.0f, slack, 2.5f );
		cl->DrawBeam( knot, middle, width, Vec4( color.xyz(), 1.0f ), "leash_rope" );
		cl->DrawBeam( middle, victim, width, Vec4( color.xyz(), 1.0f ), "leash_rope" );
	}
}

REGISTER_WEAPON( Weapon_Leash, Fire );
REGISTER_ENTITY( .type = ET_LEASH, .draw = Draw );
