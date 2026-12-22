#include "qcommon/base.h"
#include "entities/projectile.h"

static void Touch( edict_t * ent, edict_t * other, Vec3 normal, SolidBits solid_mask ) {
	if( CanHit( ent, other ) ) {
		HitOrStickToWall( ent, other, Gadget_Shuriken, "loadout/shuriken/hit", "loadout/axe/impact" );
	}
}

static void Throw( const Shot & shot ) {
	edict_t * shuriken = FireLinearProjectile( shot, GadgetProjectileStats( Gadget_Shuriken ) );
	shuriken->s.type = ET_SHURIKEN;
	shuriken->classname = "shuriken";
	shuriken->s.model = "loadout/shuriken/projectile";
	shuriken->s.sound = "loadout/shuriken/trail";
	shuriken->avelocity = EulerDegrees3( 0.0f, 360.0f, 0.0f );
	shuriken->touch = Touch;
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	DrawProjectile( ent, cl, { } );
}

REGISTER_GADGET( Gadget_Shuriken, Throw );
REGISTER_ENTITY( .type = ET_SHURIKEN, .draw = Draw );
