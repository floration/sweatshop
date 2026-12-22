#include "qcommon/base.h"
#include "entities/projectile.h"

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( CanHit( ent, other ) ) {
		HitOrStickToWall( ent, other, Gadget_Axe, "loadout/axe/hit", "loadout/axe/impact" );
	}
}

static void Throw( const Shot & shot ) {
	const GadgetDef * def = GetGadgetDef( Gadget_Axe );

	ProjectileStats stats = GadgetProjectileStats( Gadget_Axe );
	float cook_frac = Unlerp01( u64( 0 ), shot.charge_time, u64( def->cook_time ) );
	stats.max_damage = Lerp( def->min_damage, cook_frac, def->damage );
	stats.speed = Lerp( def->min_speed, cook_frac, def->speed );

	edict_t * axe = FireProjectile( shot, stats );
	axe->s.type = ET_AXE;
	axe->classname = "axe";
	axe->s.model = "loadout/axe/projectile";
	axe->s.sound = "loadout/axe/trail";
	axe->movetype = MOVETYPE_BOUNCE;
	axe->avelocity = EulerDegrees3( 360.0f * 4.0f, 0.0f, 0.0f );
	axe->touch = Touch;
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	DrawProjectile( ent, cl, { .trail = "loadout/axe/trail" } );
}

REGISTER_GADGET( Gadget_Axe, Throw );
REGISTER_ENTITY( .type = ET_AXE, .draw = Draw );
