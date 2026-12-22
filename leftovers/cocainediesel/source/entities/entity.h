#pragma once

#include "qcommon/types.h"
#include "qcommon/hash.h"
#include "qcommon/time.h"
#include "gameshared/gs_synctypes.h"
#include "gameshared/q_math.h"

/*
 * how to add an entity:
 *
 * 1. make source/entities/whatever.cpp
 * 2. if it needs its own client code, add ET_WHATEVER to EntityType in gs_synctypes.h.
 *    lots of things don't and can just stay ET_GENERIC, which draws the model
 * 3. put a REGISTER_ENTITY in there. all of it is optional, e.g. things that aren't
 *    placed in maps don't need a classname/spawn
 * 4. if it's shot by a weapon or gadget, put a REGISTER_WEAPON/REGISTER_GADGET in there too
 *
 * and that's it, nothing else in the game knows what entities exist. speaker.cpp
 * is about as small as they get and cyclone.cpp does a bit of everything
 *
 * these files get linked into the dedicated server too, which doesn't have a
 * renderer etc, so client code can only talk to the client through EntityClient
 */

struct centity_t;
struct edict_t;
struct spawn_temp_t;

constexpr size_t ENTITY_DATA_SIZE = 64;

struct InterpolatedEntity {
	mat3_t axis;
	Vec3 origin, origin2;

	RGBA8 color;

	Vec3 scale;

	bool animating;
	float animation_time;
};

// what client callbacks get to see of an entity
struct ClientEntity {
	const SyncEntityState & current; // from the latest snapshot
	const SyncEntityState & prev;    // from the one before it
	InterpolatedEntity & interpolated; // where to draw it this frame, lerp callbacks fill this in

	Vec3 velocity;
	Vec3 trail_origin; // interpolated.origin from last frame

	void * data; // see EntityData
	centity_t * cent; // for entities that live in cgame, don't touch in source/entities
};

struct EntityClient {
	Time now; // doesn't care about pausing, use it for things that wobble
	float dt; // seconds since the last frame
	s64 server_time;
	s64 snapshot_time;
	s64 prev_snapshot_time;
	float lerp_frac;
	Span< const char > map_name; // in capitals
	RNG * rng;

	Vec4 ( *TeamColor )( Team team );

	void ( *Lerp )( const ClientEntity * ent ); // what you get without a lerp callback

	void ( *DrawModel )( const ClientEntity * ent ); // draws current.model at interpolated
	void ( *DrawModelAt )( StringHash model, const Mat3x4 & transform, Vec4 color );
	void ( *DrawTrail )( const ClientEntity * ent, StringHash vfx, Optional< Vec4 > color, float width );
	void ( *DrawLight )( Vec3 origin, Vec3 color, float intensity );
	void ( *DrawDecal )( Vec3 origin, Quaternion orientation, float radius, StringHash material, Vec4 color );
	void ( *DrawBeam )( Vec3 start, Vec3 end, float width, Vec4 color, StringHash material );
	Vec3 ( *MuzzlePosition )( int ent ); // where that player's gun ends
	Vec3 ( *EntityPosition )( int ent ); // where that entity is getting drawn
	bool ( *IsViewer )( int ent ); // are we looking out of this one's eyes
	void ( *DrawText3D )( Span< const char > str, float size, Vec3 origin, EulerDegrees3 angles, Vec4 color );
	void ( *DoVisualEffect )( StringHash vfx, Vec3 origin, Vec3 normal );

	void ( *PlayEntitySound )( const ClientEntity * ent, StringHash sound );
	void ( *LoopSound )( const ClientEntity * ent ); // loops current.sound
	void ( *LoopSoundAlongLine )( const ClientEntity * ent, Vec3 start, Vec3 end );
	void ( *AnnounceFrom )( const ClientEntity * ent ); // the announcer talks out of this entity
};

using EntityClientCallback = void ( * )( ClientEntity * ent, const EntityClient * cl );

struct EntityDef {
	EntityType type = EntityType_Count;

	// server
	StringHash classname = EMPTY_HASH; // what it's called in maps
	StringHash other_classname = EMPTY_HASH;
	void ( *spawn )( edict_t * ent, const spawn_temp_t * st ) = NULL;
	void ( *new_level )() = NULL; // reset any globals here

	// client
	bool extrapolate = false;
	EntityClientCallback snapshot = NULL; // once when a snapshot arrives
	EntityClientCallback lerp = NULL; // every frame, before drawing anything
	EntityClientCallback draw = NULL; // every frame
};

inline void EntityDoesntMove( ClientEntity * ent, const EntityClient * cl ) { }

inline void DrawEntityModelOnly( ClientEntity * ent, const EntityClient * cl ) {
	cl->DrawModel( ent );
}

struct Shot {
	edict_t * self;
	Vec3 start;
	EulerDegrees3 angles;
	int time_delta;

	WeaponType weapon;
	bool alt;
	u64 parm; // depends on the weapon

	u64 charge_time; // gadgets only
	bool dead; // dropped a gadget because they died
};

using FireCallback = void ( * )( const Shot & shot );

struct EntityRegistration {
	EntityDef def;
	const EntityRegistration * next;

	EntityRegistration( const EntityDef & def );
};

struct WeaponRegistration {
	WeaponRegistration( WeaponType weapon, FireCallback fire );
	WeaponRegistration( GadgetType gadget, FireCallback use );
};

#define REGISTER_ENTITY( ... ) static const EntityRegistration LINE_NAME( register_entity )( EntityDef { __VA_ARGS__ } )
#define REGISTER_WEAPON( weapon, fire ) static const WeaponRegistration LINE_NAME( register_weapon )( weapon, fire )
#define REGISTER_GADGET( gadget, use ) static const WeaponRegistration LINE_NAME( register_gadget )( gadget, use )

const EntityDef * FindEntityDef( EntityType type );
const EntityDef * FindEntityDef( StringHash classname );
FireCallback FindWeaponFireCallback( WeaponType weapon );
FireCallback FindGadgetUseCallback( GadgetType gadget );
void ResetEntitiesForNewLevel();

// room for whatever an entity needs to remember that nothing else cares about, so it
// doesn't need to go in edict_t/centity_t. zeroed when the entity spawns. the client
// and server get separate copies
template< typename T >
T * EntityData( ClientEntity * ent ) {
	static_assert( sizeof( T ) <= ENTITY_DATA_SIZE && alignof( T ) <= 16 );
	return ( T * ) ent->data;
}
