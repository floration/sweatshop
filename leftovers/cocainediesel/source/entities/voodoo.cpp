#include "qcommon/base.h"
#include "entities/projectile.h"

// stick a doll on someone and they get hurt when you do. s.radius is who's got it

static constexpr float doll_height = 62.0f;

static void ThinkStuck( edict_t * ent ) {
	edict_t * victim = ent->enemy;
	if( !ent->r.owner->r.inuse || G_IsDead( ent->r.owner ) || !IsLivingEnemy( ent->r.owner, victim ) || level.time >= ent->timeout ) {
		SpawnFX( ent, NONE, "loadout/voodoo/fade", EMPTY_HASH );
		G_FreeEdict( ent );
		return;
	}
	ent->nextThink = NextTick();
	ent->s.origin = victim->s.origin + Vec3( 0.0f, 0.0f, doll_height );
	GClip_LinkEntity( ent );
}

void G_VoodooShareDamage( edict_t * victim, float damage ) {
	constexpr float share = 0.75f;

	// two people with dolls on each other would go forever
	static bool sharing = false;
	if( sharing ) {
		return;
	}
	sharing = true;
	defer { sharing = false; };

	for( int i = server_gs.maxclients + 1; i < game.numentities; i++ ) {
		edict_t * doll = &game.edicts[ i ];
		if( !doll->r.inuse || doll->s.type != ET_VOODOO || doll->s.radius == 0 || doll->r.owner != victim || !IsLivingEnemy( victim, doll->enemy ) )
			continue;

		edict_t * target = doll->enemy;
		Vec3 dir = SafeNormalize( target->s.origin - victim->s.origin );
		SpawnBeam( CenterOfMass( victim ), CenterOfMass( target ), NULL, victim->s.team, "voodoo_beam", 14.0f, Milliseconds( 350 ) );
		SpawnFX( target, NONE, "loadout/voodoo/hurt", "loadout/voodoo/hurt" );
		G_Damage( target, doll, victim, Vec3( 0.0f ), dir, CenterOfMass( target ), damage * share, 0.0f, 0, Weapon_Voodoo );
		return; // only one doll each and that might have freed all sorts of things
	}
}

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	constexpr Time curse_time = Seconds( 6 );

	if( !CanHit( ent, other ) ) {
		return;
	}

	edict_t * owner = ent->r.owner;
	bool enemy = IsLivingEnemy( owner, other );
	if( other->takedamage ) {
		Vec3 dir = SafeNormalize( ent->velocity );
		G_Damage( other, ent, owner, dir, dir, ent->s.origin, ent->projectileInfo.maxDamage, ent->projectileInfo.maxKnockback, 0, Weapon_Voodoo );
	}
	if( !enemy || G_IsDead( other ) ) {
		SpawnFX( ent, normal, "loadout/voodoo/fade", "loadout/_sounds/bullet_impact" );
		G_FreeEdict( ent );
		return;
	}

	StopMoving( ent );
	ent->enemy = other;
	ent->s.radius = ENTNUM( other );
	ent->timeStamp = level.time;
	ent->timeout = level.time + curse_time;
	ent->think = ThinkStuck;
	ent->nextThink = NextTick();
	SpawnFX( ent, NONE, "loadout/voodoo/hurt", "loadout/voodoo/curse" );
	RemoveOldest( ET_VOODOO, owner, 1 );
}

static void Fire( const Shot & shot ) {
	edict_t * doll = FireProjectile( shot, WeaponProjectileStats( shot ) );
	if( !doll->r.inuse ) {
		return;
	}
	doll->s.type = ET_VOODOO;
	doll->classname = "voodoo";
	doll->movetype = MOVETYPE_BOUNCE;
	doll->s.model = "loadout/voodoo/projectile";
	doll->s.radius = 0;
	doll->touch = Touch;
	doll->stop = G_FreeEdict;
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	constexpr Vec4 curse = Vec4( 0.7f, 0.1f, 1.0f, 0.5f );
	float t = ToSeconds( cl->now );
	Vec4 color = cl->TeamColor( ent->current.team );

	if( ent->current.radius == 0 ) {
		cl->DrawModelAt( "loadout/voodoo/projectile", Mat4Translation( ent->interpolated.origin ) * Mat4Rotation( EulerDegrees3( t * 900.0f, 0.0f, 0.0f ) ) * Mat4Scale( 0.7f ), color );
		DrawProjectile( ent, cl, { .trail = "loadout/voodoo/trail", .trail_width = 9.0f, .color = curse, .light = 6000.0f, .model = false } );
		return;
	}

	if( cl->IsViewer( ent->current.radius ) ) { // don't put it in their face
		return;
	}
	Vec3 origin = cl->EntityPosition( ent->current.radius ) + Vec3( 0.0f, 0.0f, doll_height + 3.0f * sinf( t * 4.0f ) );
	cl->DrawModelAt( "loadout/voodoo/projectile", Mat4Translation( origin ) * Mat4Rotation( EulerDegrees3( 0.0f, t * 150.0f, 12.0f * sinf( t * 13.0f ) ) ) * Mat4Scale( 1.3f ), color );
	cl->DoVisualEffect( "loadout/voodoo/aura", origin, Vec3( 0.0f, 0.0f, 1.0f ) );
	cl->DrawLight( origin, curse.xyz(), 9000.0f );
}

REGISTER_WEAPON( Weapon_Voodoo, Fire );
REGISTER_ENTITY( .type = ET_VOODOO, .draw = Draw );
