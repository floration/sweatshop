#include "qcommon/base.h"
#include "entities/projectile.h"

// swaps places with whoever it hits

static void MoveTo( edict_t * ent, Vec3 origin ) {
	ent->s.origin = origin;
	ent->s.teleported = true;
	ent->groundentity = NULL;
	if( ent->r.client != NULL ) {
		ent->r.client->ps.pmove.origin = origin;
	}
}

static bool Fits( const edict_t * ent ) {
	MinMax3 bounds = EntityBounds( ServerCollisionModelStorage(), &ent->s );
	trace_t trace = G_Trace( ent->s.origin, bounds, ent->s.origin, ent, Solid_World | Solid_PlayerClip );
	return trace.HitNothing();
}

static void Swap( edict_t * a, edict_t * b ) {
	Vec3 origin_a = a->s.origin;
	Vec3 origin_b = b->s.origin;

	GClip_UnlinkEntity( a );
	GClip_UnlinkEntity( b );
	MoveTo( a, origin_b );
	MoveTo( b, origin_a );
	if( !Fits( a ) || !Fits( b ) ) { // someone big and someone small
		MoveTo( a, origin_a );
		MoveTo( b, origin_b );
	}
	GClip_LinkEntity( a );
	GClip_LinkEntity( b );
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( !CanHit( ent, other ) ) {
		return;
	}

	edict_t * owner = ent->r.owner;
	Vec3 dir = SafeNormalize( ent->velocity );
	bool swap = IsLivingEnemy( owner, other ) && owner->r.inuse && owner->r.client != NULL && !G_IsDead( owner ) && !G_ISGHOSTING( owner );

	if( other->takedamage ) {
		G_Damage( other, ent, owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, 0.0f, 0, ent->projectileInfo.damage_type );
	}

	if( swap && !G_IsDead( other ) && !G_IsDead( owner ) ) {
		Swap( owner, other );
		SpawnBeam( CenterOfMass( owner ), CenterOfMass( other ), NULL, owner->s.team, "swapper_beam", 26.0f, Milliseconds( 400 ) );
		SpawnFX( owner, NONE, "loadout/swapper/swap", "loadout/swapper/swap" );
		SpawnFX( other, NONE, "loadout/swapper/swap", "loadout/swapper/swap" );
	}
	else {
		SpawnFX( ent, normal, "loadout/swapper/hit", "loadout/_sounds/bullet_impact" );
	}

	G_FreeEdict( ent );
}

static void Fire( const Shot & shot ) {
	edict_t * bolt = FireProjectile( shot, WeaponProjectileStats( shot ) );
	bolt->s.type = ET_SWAPPER;
	bolt->classname = "swapper";
	bolt->movetype = MOVETYPE_BOUNCE;
	bolt->s.sound = "loadout/_sounds/bullet_whiz";
	bolt->touch = Touch;
	bolt->stop = G_FreeEdict;
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	// two orbs going around each other
	float t = ToSeconds( cl->now ) * 22.0f;
	Vec3 right, up;
	Vec3 dir = SafeNormalize( ent->velocity );
	if( dir == Vec3( 0.0f ) ) {
		dir = Vec3( 1.0f, 0.0f, 0.0f );
	}
	OrthonormalBasis( dir, &right, &up );
	Vec3 offset = ( right * cosf( t ) + up * sinf( t ) ) * 6.0f;
	cl->DrawModelAt( "loadout/swapper/orb_a", Mat4Translation( ent->interpolated.origin + offset ), Vec4( 1.0f ) );
	cl->DrawModelAt( "loadout/swapper/orb_b", Mat4Translation( ent->interpolated.origin - offset ), Vec4( 1.0f ) );
	DrawProjectile( ent, cl, { .trail = "loadout/swapper/trail", .trail_width = 10.0f, .color = Vec4( 0.6f, 0.4f, 1.0f, 0.5f ), .light = 9000.0f, .model = false } );
}

REGISTER_WEAPON( Weapon_Swapper, Fire );
REGISTER_ENTITY( .type = ET_SWAPPER, .draw = Draw );
