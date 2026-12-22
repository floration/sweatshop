#include "qcommon/base.h"
#include "entities/projectile.h"

// s.radius is 1 once it's a puddle

static constexpr float puddle_radius = 105.0f;

static void ThinkPuddle( edict_t * ent ) {
	constexpr float puddle_height = 45.0f;
	constexpr float stickiness = 13.0f;
	constexpr Time damage_interval = Milliseconds( 400 );

	if( level.time >= ent->timeout ) {
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();

	bool do_damage = level.time >= ent->pain_debounce_time;
	if( do_damage ) {
		ent->pain_debounce_time = level.time + damage_interval;
	}

	Vec3 normal = ent->s.origin2;
	for( int i = 0; i < server_gs.maxclients; i++ ) {
		edict_t * target = PLAYERENT( i );
		if( !IsLivingEnemy( ent->r.owner, target ) )
			continue;

		// closest bit of them to the puddle
		MinMax3 bounds = EntityBounds( ServerCollisionModelStorage(), &target->s ) + target->s.origin;
		Vec3 closest = Vec3(
			Clamp( bounds.mins.x, ent->s.origin.x, bounds.maxs.x ),
			Clamp( bounds.mins.y, ent->s.origin.y, bounds.maxs.y ),
			Clamp( bounds.mins.z, ent->s.origin.z, bounds.maxs.z )
		);
		Vec3 offset = closest - ent->s.origin;
		float height = Dot( offset, normal );
		if( Abs( height ) > puddle_height || Length( offset - normal * height ) > puddle_radius )
			continue;

		target->velocity *= Max2( 0.0f, 1.0f - stickiness * FRAMETIME );
		target->velocity.z = Min2( target->velocity.z, 60.0f );
		if( do_damage ) {
			G_Damage( target, ent, ent->r.owner, Vec3( 0.0f ), Vec3( 0.0f, 0.0f, 1.0f ), target->s.origin, 2.0f, 0.0f, 0, Weapon_Glue );
		}
	}
}

static void Splat( edict_t * ent, Vec3 origin, Vec3 normal ) {
	constexpr Time puddle_time = Seconds( 7 );
	constexpr int max_puddles = 5;

	StopMoving( ent );
	ent->s.origin = origin;
	ent->s.origin2 = normal;
	ent->s.angles = VecToAngles( normal );
	ent->s.radius = 1;
	ent->timeStamp = level.time;
	ent->timeout = level.time + puddle_time;
	ent->think = ThinkPuddle;
	ent->nextThink = NextTick();
	SpawnFX( ent, normal, "loadout/glue/splat", "loadout/glue/splat" );
	GClip_LinkEntity( ent );
	RemoveOldest( ET_GLUE, ent->r.owner, max_puddles );
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( !CanHit( ent, other ) ) {
		return;
	}

	if( other->takedamage ) {
		Vec3 dir = SafeNormalize( ent->velocity );
		G_Damage( other, ent, ent->r.owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, 0.0f, 0, Weapon_Glue );

		// drip down onto the floor under them
		trace_t trace = G_Trace( ent->s.origin, MinMax3( 0.0f ), ent->s.origin - Vec3( 0.0f, 0.0f, 150.0f ), other, SolidMask_Opaque );
		if( trace.HitNothing() || trace.GotNowhere() ) {
			SpawnFX( ent, normal, "loadout/glue/splat", "loadout/glue/splat" );
			G_FreeEdict( ent );
			return;
		}
		Splat( ent, trace.endpos, trace.normal );
		return;
	}

	Splat( ent, ent->s.origin, normal );
}

static void Fire( const Shot & shot ) {
	edict_t * glob = FireProjectile( shot, WeaponProjectileStats( shot ) );
	if( !glob->r.inuse ) {
		return;
	}
	glob->s.type = ET_GLUE;
	glob->classname = "glue";
	glob->movetype = MOVETYPE_BOUNCE;
	glob->s.radius = 0;
	glob->touch = Touch;
	glob->stop = G_FreeEdict;
}

struct GlueClient {
	s64 landed_at;
};

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	constexpr Vec3 slime = Vec3( 0.45f, 1.0f, 0.1f );
	Vec3 origin = ent->interpolated.origin;
	float t = ToSeconds( cl->now );
	GlueClient * glue = EntityData< GlueClient >( ent );

	if( ent->current.radius == 0 ) {
		glue->landed_at = 0;
		Vec3 wobble = Vec3( 1.0f + 0.2f * sinf( t * 21.0f ), 1.0f + 0.2f * sinf( t * 25.0f ), 1.0f + 0.2f * sinf( t * 17.0f ) );
		cl->DrawModelAt( "loadout/glue/glob", Mat4Translation( origin ) * Mat4Scale( wobble * 9.0f ), Vec4( 1.0f ) );
		cl->DrawTrail( ent, "loadout/glue/trail", Vec4( slime, 0.6f ), 0.0f );
		cl->DrawLight( origin, slime, 6000.0f );
		return;
	}

	if( glue->landed_at == 0 || glue->landed_at > cl->server_time ) {
		glue->landed_at = cl->server_time;
	}
	float grow = Min2( 1.0f, float( cl->server_time - glue->landed_at ) / 280.0f );
	float size = puddle_radius * ( 1.0f - Square( 1.0f - grow ) );
	float thickness = 6.0f + 0.8f * sinf( t * 2.0f + ent->current.number );
	cl->DrawModelAt( "loadout/glue/puddle", Mat4Translation( origin ) * Mat4Rotation( ent->current.angles ) * Mat4Scale( Vec3( thickness, size, size ) ), Vec4( 1.0f ) );
	cl->DrawLight( origin + ent->current.origin2 * 20.0f, slime, 9000.0f );
}

REGISTER_WEAPON( Weapon_Glue, Fire );
REGISTER_ENTITY( .type = ET_GLUE, .draw = Draw );
