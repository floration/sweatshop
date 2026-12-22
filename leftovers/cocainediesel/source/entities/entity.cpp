#include "qcommon/base.h"
#include "entities/entity.h"

#include <initializer_list>

static const EntityRegistration * registrations;
static const EntityDef * defs_by_type[ EntityType_Count ];
static FireCallback weapon_callbacks[ Weapon_Count ];
static FireCallback gadget_callbacks[ Gadget_Count ];

// these run before main so all we can do about mistakes is remember them for the test below
static int num_duplicates;

EntityRegistration::EntityRegistration( const EntityDef & def_ ) {
	def = def_;
	next = registrations;
	registrations = this;

	if( def.type != EntityType_Count ) {
		if( defs_by_type[ def.type ] != NULL ) {
			num_duplicates++;
		}
		defs_by_type[ def.type ] = &def;
	}
}

WeaponRegistration::WeaponRegistration( WeaponType weapon, FireCallback fire ) {
	if( weapon_callbacks[ weapon ] != NULL ) {
		num_duplicates++;
	}
	weapon_callbacks[ weapon ] = fire;
}

WeaponRegistration::WeaponRegistration( GadgetType gadget, FireCallback use ) {
	if( gadget_callbacks[ gadget ] != NULL ) {
		num_duplicates++;
	}
	gadget_callbacks[ gadget ] = use;
}

const EntityDef * FindEntityDef( EntityType type ) {
	return type < EntityType_Count ? defs_by_type[ type ] : NULL;
}

const EntityDef * FindEntityDef( StringHash classname ) {
	if( classname == EMPTY_HASH )
		return NULL;

	for( const EntityRegistration * r = registrations; r != NULL; r = r->next ) {
		if( r->def.classname == classname || r->def.other_classname == classname ) {
			return &r->def;
		}
	}

	return NULL;
}

FireCallback FindWeaponFireCallback( WeaponType weapon ) {
	return weapon < Weapon_Count ? weapon_callbacks[ weapon ] : NULL;
}

FireCallback FindGadgetUseCallback( GadgetType gadget ) {
	return gadget < Gadget_Count ? gadget_callbacks[ gadget ] : NULL;
}

void ResetEntitiesForNewLevel() {
	for( const EntityRegistration * r = registrations; r != NULL; r = r->next ) {
		if( r->def.new_level != NULL ) {
			r->def.new_level();
		}
	}
}

TEST( "Entity registrations" ) {
	if( num_duplicates != 0 )
		return false;

	for( const EntityRegistration * a = registrations; a != NULL; a = a->next ) {
		if( ( a->def.classname != EMPTY_HASH ) != ( a->def.spawn != NULL ) )
			return false;

		for( const EntityRegistration * b = a->next; b != NULL; b = b->next ) {
			for( StringHash name : { a->def.classname, a->def.other_classname } ) {
				if( name != EMPTY_HASH && ( name == b->def.classname || name == b->def.other_classname ) )
					return false;
			}
		}
	}

	return true;
}

TEST( "Every weapon and gadget does something" ) {
	for( WeaponType weapon = WeaponType( Weapon_None + 1 ); weapon < Weapon_Count; weapon++ ) {
		if( weapon_callbacks[ weapon ] == NULL )
			return false;
	}
	for( GadgetType gadget = GadgetType( Gadget_None + 1 ); gadget < Gadget_Count; gadget++ ) {
		if( gadget_callbacks[ gadget ] == NULL && gadget != Gadget_Martyr ) // goes off by itself when you die
			return false;
	}
	return true;
}
