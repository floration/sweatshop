#include "qcommon/base.h"
#include "entities/projectile.h"

// s.radius is who it's tied to

static constexpr float string_length = 70.0f;

static void Pop( edict_t * ent ) {
	SpawnFX( ent, NONE, "loadout/balloon/pop", "loadout/balloon/pop" );
	G_FreeEdict( ent );
}

static void ThinkTied( edict_t * ent ) {
	constexpr float rise_speed = 190.0f;
	constexpr float lift = 1500.0f;

	edict_t * victim = ent->enemy;
	if( !IsLivingEnemy( ent->r.owner, victim ) || level.time >= ent->timeout ) {
		Pop( ent );
		return;
	}
	ent->nextThink = NextTick();

	if( victim->groundentity != NULL ) {
		victim->groundentity = NULL;
		victim->velocity.z = Max2( victim->velocity.z, 200.0f );
	}
	if( victim->velocity.z < rise_speed ) {
		victim->velocity.z = Min2( rise_speed, victim->velocity.z + ( GRAVITY + lift ) * FRAMETIME );
	}

	ent->s.origin = victim->s.origin + Vec3( 0.0f, 0.0f, string_length );
	GClip_LinkEntity( ent );
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	constexpr Time float_time = Milliseconds( 2800 );

	if( !CanHit( ent, other ) ) {
		return;
	}

	bool enemy = IsLivingEnemy( ent->r.owner, other );
	if( other->takedamage ) {
		Vec3 dir = SafeNormalize( ent->velocity );
		G_Damage( other, ent, ent->r.owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, 0.0f, 0, Weapon_Balloon );
	}
	if( !enemy || G_IsDead( other ) ) {
		Pop( ent );
		return;
	}

	// one each is plenty
	for( int i = server_gs.maxclients + 1; i < game.numentities; i++ ) {
		edict_t * balloon = &game.edicts[ i ];
		if( balloon != ent && balloon->r.inuse && balloon->s.type == ET_BALLOON && balloon->s.radius == ENTNUM( other ) ) {
			G_FreeEdict( balloon );
		}
	}

	StopMoving( ent );
	ent->enemy = other;
	ent->s.radius = ENTNUM( other );
	ent->timeStamp = level.time;
	ent->timeout = level.time + float_time;
	ent->think = ThinkTied;
	ent->nextThink = NextTick();
	SpawnFX( ent, NONE, EMPTY_HASH, "loadout/balloon/inflate" );
}

static void Fire( const Shot & shot ) {
	edict_t * balloon = FireProjectile( shot, WeaponProjectileStats( shot ) );
	if( !balloon->r.inuse ) {
		return;
	}
	balloon->s.type = ET_BALLOON;
	balloon->classname = "balloon";
	balloon->movetype = MOVETYPE_BOUNCE;
	balloon->s.radius = 0;
	balloon->touch = Touch;
	balloon->stop = Pop;
	balloon->think = Pop;
}

struct BalloonClient {
	s64 tied_at;
};

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	Vec4 color = cl->TeamColor( ent->current.team );
	BalloonClient * balloon = EntityData< BalloonClient >( ent );
	float t = ToSeconds( cl->now );

	if( ent->current.radius == 0 ) {
		balloon->tied_at = 0;
		cl->DrawModelAt( "loadout/balloon/projectile", Mat4Translation( ent->interpolated.origin ) * Mat4Rotation( EulerDegrees3( t * 500.0f, 0.0f, 0.0f ) ) * Mat4Scale( 0.3f ), color );
		cl->DrawTrail( ent, "loadout/balloon/trail", NONE, 8.0f );
		return;
	}

	if( balloon->tied_at == 0 || balloon->tied_at > cl->server_time ) {
		balloon->tied_at = cl->server_time;
	}
	float inflate = Min2( 1.0f, float( cl->server_time - balloon->tied_at ) / 400.0f );
	float strain = Clamp01( ( float( cl->server_time - balloon->tied_at ) - 2200.0f ) / 600.0f ); // about to go

	Vec3 victim = cl->EntityPosition( ent->current.radius );
	Vec3 sway = Vec3( sinf( t * 2.1f ), cosf( t * 1.7f ), 0.0f ) * 7.0f;
	Vec3 origin = victim + Vec3( 0.0f, 0.0f, string_length + 14.0f ) + sway;
	float size = Lerp( 0.3f, inflate, 1.0f ) * ( 1.0f + strain * ( 0.18f + 0.06f * sinf( t * 60.0f ) ) );
	cl->DrawModelAt( "loadout/balloon/projectile", Mat4Translation( origin ) * Mat4Rotation( EulerDegrees3( sway.x, t * 40.0f, sway.y ) ) * Mat4Scale( size ), color );
	cl->DrawBeam( victim + Vec3( 0.0f, 0.0f, 24.0f ), origin - Vec3( 0.0f, 0.0f, 17.0f * size ), 1.0f, Vec4( 1.0f ), "yoyo_string" );
}

REGISTER_WEAPON( Weapon_Balloon, Fire );
REGISTER_ENTITY( .type = ET_BALLOON, .draw = Draw );
