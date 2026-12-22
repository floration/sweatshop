#include "qcommon/base.h"
#include "game/g_local.h"

// they pop out when you step on them, unless they're always out
// s.radius is 1 if they're always out, s.linearMovementTimeStamp is when they got stepped on

constexpr s64 arm_time = 100; // jump to primed
constexpr s64 extend_time = 1000;
constexpr s64 extended_time = 1050;
constexpr s64 retract_time = 1500;
constexpr s64 retracted_time = 2000;

static void Rearm( edict_t * self ) {
	self->s.linearMovementTimeStamp = 0;
}

static void Deploy( edict_t * self ) {
	s64 deployed_for = svs.gametime - self->s.linearMovementTimeStamp;

	if( deployed_for < retract_time ) {
		Vec3 up;
		AngleVectors( self->s.angles, NULL, NULL, &up );
		KillBox( self, WorldDamage_Spike, up * 30.0f );
		self->nextThink = NextTick();
	}
	else {
		self->think = Rearm;
		self->nextThink = level.time + Milliseconds( retracted_time - retract_time );
	}
}

static void Touch( edict_t * self, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( other->s.type != ET_PLAYER )
		return;

	if( self->s.radius == 1 ) {
		G_Damage( other, self, self, Vec3( 0.0f ), Vec3( 0.0f ), other->s.origin, 10000, 0, 0, WorldDamage_Spike );
		return;
	}

	if( self->s.linearMovementTimeStamp == 0 ) {
		self->nextThink = level.time + Milliseconds( extend_time );
		self->think = Deploy;
		self->s.linearMovementTimeStamp = Max2( s64( 1 ), svs.gametime );
	}
}

static void SpawnSpikes( edict_t * spikes, float size, StringHash model, StringHash base_model ) {
	spikes->s.svflags &= ~SVF_NOCLIENT;
	spikes->s.radius = spikes->spawnflags & 1;

	Vec3 forward, right, up;
	AngleVectors( spikes->s.angles, &forward, &right, &up );

	MinMax3 bounds = MinMax3::Empty();
	bounds = Union( bounds, -( forward + right ) * size + up * 48.0f );
	bounds = Union( bounds, ( forward + right ) * size );

	spikes->s.override_collision_model = CollisionModelAABB( bounds );
	spikes->s.solidity = Solid_Trigger;
	spikes->s.model = model;
	spikes->s.type = ET_SPIKES;
	spikes->touch = Touch;
	GClip_LinkEntity( spikes );

	edict_t * base = G_Spawn();
	base->s.svflags &= ~SVF_NOCLIENT;
	base->s.origin = spikes->s.origin;
	base->s.angles = spikes->s.angles;
	base->s.model = base_model;
	GClip_LinkEntity( base );
}

static void SpawnOne( edict_t * ent, const spawn_temp_t * st ) {
	SpawnSpikes( ent, 8.0f, "models/spikes/spike", "models/spikes/spike_base" );
}

static void SpawnLots( edict_t * ent, const spawn_temp_t * st ) {
	SpawnSpikes( ent, 64.0f, "models/spikes/spikes", "models/spikes/spikes_base" );
}

static void LerpSpikes( ClientEntity * ent, const EntityClient * cl ) {
	constexpr float retracted = -48.0f;
	constexpr float primed = -36.0f;
	constexpr float extended = 0.0f;

	const SyncEntityState & s = ent->current;
	float position = retracted;

	if( s.radius == 1 ) {
		position = extended;
	}
	else if( s.linearMovementTimeStamp != 0 ) {
		s64 now = Lerp( cl->prev_snapshot_time, cl->lerp_frac, cl->snapshot_time );
		s64 delta = now - s.linearMovementTimeStamp;
		if( delta <= 0 ) {
			position = retracted;
		}
		else if( delta < extend_time ) {
			position = Lerp( retracted, Unlerp01( s64( 0 ), delta, arm_time ), primed );
		}
		else if( delta < extended_time ) {
			position = Lerp( primed, Unlerp01( extend_time, delta, extended_time ), extended );
		}
		else {
			position = Lerp( extended, Unlerp01( retract_time, delta, retracted_time ), retracted );
		}
	}

	cl->Lerp( ent );

	Vec3 up;
	AngleVectors( s.angles, NULL, NULL, &up );
	AnglesToAxis( s.angles, ent->interpolated.axis );
	ent->interpolated.origin = s.origin + up * position;
	ent->interpolated.origin2 = ent->interpolated.origin;
}

static void Snapshot( ClientEntity * ent, const EntityClient * cl ) {
	if( ent->current.linearMovementTimeStamp == 0 )
		return;

	s64 prev = cl->prev_snapshot_time - ent->current.linearMovementTimeStamp;
	s64 now = cl->snapshot_time - ent->current.linearMovementTimeStamp;

	if( prev <= 0 && now >= 0 ) {
		cl->PlayEntitySound( ent, "sounds/spikes/arm" );
	}
	else if( prev < extend_time && now >= extend_time ) {
		cl->PlayEntitySound( ent, "sounds/spikes/deploy" );
	}
	else if( prev < extended_time && now >= extended_time ) {
		cl->PlayEntitySound( ent, "sounds/spikes/glint" );
	}
	else if( prev < retract_time && now >= retract_time ) {
		cl->PlayEntitySound( ent, "sounds/spikes/retract" );
	}
}

REGISTER_ENTITY( .classname = "spike", .spawn = SpawnOne );
REGISTER_ENTITY( .type = ET_SPIKES, .classname = "spikes", .spawn = SpawnLots, .snapshot = Snapshot, .lerp = LerpSpikes, .draw = DrawEntityModelOnly );
