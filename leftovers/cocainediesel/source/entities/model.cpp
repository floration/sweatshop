#include "qcommon/base.h"
#include "game/g_local.h"

static void SpawnWorld( edict_t * ent, const spawn_temp_t * st ) {
	ent->s.type = ET_MAPMODEL;
	ent->s.svflags &= ~SVF_NOCLIENT;
	ent->movetype = MOVETYPE_PUSH;
}

static void SpawnModel( edict_t * ent, const spawn_temp_t * st ) {
	ent->s.svflags &= ~SVF_NOCLIENT;
	ent->s.type = ET_MAPMODEL;
	GClip_LinkEntity( ent );
}

REGISTER_ENTITY( .classname = "worldspawn", .spawn = SpawnWorld );
REGISTER_ENTITY(
	.type = ET_MAPMODEL,
	.classname = "model",
	.other_classname = "misc_model", // netradiant-custom hardcodes model entities to misc_model
	.spawn = SpawnModel,
	.draw = DrawEntityModelOnly
);
