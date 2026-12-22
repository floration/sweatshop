#include "qcommon/base.h"
#include "entities/projectile.h"

static void Use( const Shot & shot ) {
	edict_t * rocket = FireProjectile( shot, GadgetProjectileStats( Gadget_Rocket ) );
	rocket->s.type = ET_ROCKET;
	rocket->classname = "rocket";
	rocket->s.model = "loadout/rocket/projectile";
	rocket->s.sound = "loadout/rocket/trail";
	rocket->movetype = MOVETYPE_BOUNCE;
	rocket->projectileInfo.explosion_vfx = "loadout/rocket/explode";
	rocket->projectileInfo.explosion_sfx = "loadout/rocket/explode";
	rocket->touch = ExplodeOnTouch;
}

static void Draw( ClientEntity * ent, const EntityClient * cl ) {
	DrawProjectile( ent, cl, { .trail = "loadout/rocket/trail", .light = 25600.0f } );
}

REGISTER_GADGET( Gadget_Rocket, Use );
REGISTER_ENTITY( .type = ET_ROCKET, .draw = Draw );
