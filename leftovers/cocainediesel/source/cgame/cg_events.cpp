/*
Copyright (C) 1997-2001 Id Software, Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

*/

#include "qcommon/array.h"
#include "qcommon/time.h"
#include "cgame/cg_local.h"
#include "client/audio/api.h"
#include "gameshared/collision.h"
#include "gameshared/vsays.h"

static void BulletImpact( const trace_t * trace, Vec4 color, int num_particles, float decal_lifetime_scale = 1.0f ) {
	// decal_lifetime_scale is a shitty hack to help reduce decal spam with shotgun
	DoVisualEffect( "loadout/_effects/bullet_impact", trace->endpos, trace->normal, num_particles, color, decal_lifetime_scale );
}

static void WallbangImpact( const trace_t * trace, Vec4 color, int num_particles, float decal_lifetime_scale = 1.0f ) {
	if( ( trace->solidity & Solid_Wallbangable ) == 0 )
		return;

	DoVisualEffect( "loadout/_effects/wallbang_impact", trace->endpos, trace->normal, num_particles, color, decal_lifetime_scale );
}

static Mat3x4 GetMuzzleTransform( int ent ) {
	if( ent < 1 || ent > client_gs.maxclients ) {
		centity_t * cent = &cg_entities[ ent ];
		return Mat4Translation( cent->current.origin );
	}

	if( ISVIEWERENTITY( ent ) && !cg.view.thirdperson ) {
		return cg.weapon.muzzle_transform;
	}

	return cg_entPModels[ ent ].muzzle_transform;
}

Vec3 CG_MuzzlePosition( int ent ) {
	return GetMuzzleTransform( ent ).col3;
}

static void FirePrism( Vec3 origin, Vec3 dir, int owner ) {
	PrismSegment segments[ PRISM_MAX_SEGMENTS ];
	int n = GS_TracePrism( &client_gs, origin, dir, GetWeaponDefFire( Weapon_Prism, false )->range, owner, 0, segments );

	// red to violet as it gets stronger
	static constexpr Vec3 colors[] = {
		Vec3( 1.0f, 0.12f, 0.1f ),
		Vec3( 1.0f, 0.55f, 0.05f ),
		Vec3( 0.25f, 1.0f, 0.15f ),
		Vec3( 0.1f, 0.6f, 1.0f ),
		Vec3( 0.7f, 0.15f, 1.0f ),
	};
	static_assert( ARRAY_COUNT( colors ) == PRISM_MAX_SEGMENTS );

	for( int i = 0; i < n; i++ ) {
		const PrismSegment & segment = segments[ i ];
		Vec3 start = i == 0 ? CG_MuzzlePosition( owner ) : segment.start;
		Time duration = Milliseconds( 260 + i * 60 );
		Vec4 color = Vec4( colors[ i ], 1.0f );
		AddPersistentBeam( start, segment.trace.endpos, 9.0f + i * 4.0f, color, "prism_beam", duration, duration );
		if( segment.trace.HitSomething() ) {
			DoVisualEffect( "loadout/prism/bounce", segment.trace.endpos, segment.trace.normal, 1.0f, color );
			PlaySFX( "loadout/prism/bounce", PlaySFXConfigPosition( segment.trace.endpos ) );
			AddPersistentLight( segment.trace.endpos, colors[ i ], 30000.0f, duration );
		}
	}
}

static void FireLance( Vec3 origin, Vec3 dir, int owner, float charge ) {
	Vec3 end = origin + dir * GetWeaponDefFire( Weapon_Lance, false )->range;

	// it goes through people so find where the wall is
	trace_t trace = CG_Trace( origin, MinMax3( 0.0f ), end, owner, Solid_World );
	if( trace.HitSomething() ) {
		DoVisualEffect( "loadout/lance/hit", trace.endpos, trace.normal, 0.3f + charge * 0.7f );
	}

	Vec3 muzzle = GetMuzzleTransform( owner ).col3;
	Vec4 color = Vec4( 0.12f, 0.75f, 1.0f, 1.0f );
	Time duration = Milliseconds( 200 + s64( charge * 450.0f ) );
	AddPersistentBeam( muzzle, trace.endpos, Lerp( 12.0f, charge, 34.0f ), color, "lance_beam", duration, duration );

	float length = Length( trace.endpos - muzzle );
	DoVisualEffect( "loadout/lance/trail", muzzle, trace.endpos, Min2( 160.0f, length / 12.0f ) * ( 0.25f + charge * 0.75f ) );

	// a few lights along the beam so it lights up corridors
	int lights = 1 + int( Min2( 5.0f, length / 300.0f ) * charge );
	for( int i = 0; i < lights; i++ ) {
		Vec3 position = Lerp( muzzle, ( i + 0.5f ) / float( lights ), trace.endpos );
		AddPersistentLight( position, color.xyz(), 60000.0f * ( 0.2f + charge ), duration );
	}
}

static void CG_FireWeaponEvent( int entNum, WeaponType weapon, bool altfire ) {
	const WeaponDef::Fire * def = GetWeaponDefFire( weapon, altfire );

	const WeaponModelMetadata * weaponInfo = GetWeaponModelMetadata( weapon );
	StringHash sfx = altfire ? weaponInfo->alt_fire_sound : weaponInfo->fire_sound;

	if( ISVIEWERENTITY( entNum ) ) {
		PlaySFX( sfx );
	}
	else {
		PlaySFX( sfx, PlaySFXConfigEntity( entNum ) );
	}

	if( ISVIEWERENTITY( entNum ) ) {
		CG_ScreenCrosshairShootUpdate( def->refire_time );
	}

	// add animation to the player model
	switch( weapon ) {
		case Weapon_Leech:
		case Weapon_Yoyo:
			CG_PModel_AddAnimation( entNum, 0, TORSO_SHOOT_BLADE, 0, EVENT_CHANNEL );
			break;

		case Weapon_Swapper:
		case Weapon_Voodoo:
		case Weapon_Balloon:
		case Weapon_Frog:
		case Weapon_Mousetrap:
		case Weapon_Boomerang:
			CG_PModel_AddAnimation( entNum, 0, TORSO_SHOOT_PISTOL, 0, EVENT_CHANNEL );
			break;

		case Weapon_Anvil:
		case Weapon_Cyclone:
		case Weapon_Hammer:
		case Weapon_Meteor:
		case Weapon_Serpent:
		case Weapon_Tesla:
		case Weapon_Bees:
		case Weapon_Glue:
			CG_PModel_AddAnimation( entNum, 0, TORSO_SHOOT_HEAVYWEAPON, 0, EVENT_CHANNEL );
			break;

		case Weapon_Lance:
		case Weapon_Longshot:
		case Weapon_Prism:
		case Weapon_Leash:
			CG_PModel_AddAnimation( entNum, 0, TORSO_SHOOT_AIMWEAPON, 0, EVENT_CHANNEL );
			break;

		default:
			CG_PModel_AddAnimation( entNum, 0, TORSO_SHOOT_LIGHTWEAPON, 0, EVENT_CHANNEL );
			break;
	}

	// recoil
	if( ISVIEWERENTITY( entNum ) && cg.view.playerPrediction ) {
		CG_AddRecoil( weapon, altfire );
	}
}

static void TraceBullet( Vec3 origin, Vec3 dir, Vec2 spread, float range, int owner, Vec4 team_color ) {
	Vec3 right, up;
	ViewVectors( dir, &right, &up );

	trace_t trace, wallbang;
	GS_TraceBullet( &client_gs, &trace, &wallbang, NULL, origin, dir, right, up, spread, range, owner, 0 );

	if( trace.HitSomething() ) {
		if( trace.ent > 0 && cg_entities[ trace.ent ].current.type == ET_PLAYER ) {
			// flesh impact sound
		}
		else {
			BulletImpact( &trace, team_color, 24 );
			PlaySFX( "loadout/_sounds/bullet_impact", PlaySFXConfigPosition( trace.endpos ) );

			if( !ISVIEWERENTITY( owner ) ) {
				PlaySFX( "loadout/_sounds/bullet_whiz", PlaySFXConfigLineSegment( origin, trace.endpos ) );
			}
		}
	}
	if( wallbang.HitSomething() ) {
		WallbangImpact( &wallbang, team_color, 12 );
	}

	// fatter the more it's going to hurt
	float distance = Length( trace.endpos - origin );
	float power = LongshotDamage( distance ) / 100.0f;
	Vec3 muzzle = GetMuzzleTransform( owner ).col3;
	AddPersistentBeam( muzzle, trace.endpos, Lerp( 4.0f, power, 16.0f ), Vec4( 1.0f, 0.75f, 0.3f, 1.0f ), "longshot_beam", Milliseconds( 450 ), Milliseconds( 450 ) );
	if( trace.HitSomething() ) {
		DoVisualEffect( "loadout/longshot/hit", trace.endpos, trace.normal, power );
	}
}

static void CG_Event_FireBullet( Vec3 origin, Vec3 dir, u16 entropy, s16 zoom_time, WeaponType weapon, int owner, Vec4 team_color, bool altfire ) {
	const WeaponDef::Fire * fire = GetWeaponDefFire( weapon, altfire );
	Vec2 spread = RandomSpreadPattern( entropy, fire->spread + ZoomSpreadness( zoom_time, weapon, altfire ) );
	TraceBullet( origin, dir, spread, fire->range, owner, team_color );
}

//=========================================================
#define CG_MAX_ANNOUNCER_EVENTS 32
#define CG_ANNOUNCER_EVENTS_FRAMETIME 1500 // the announcer will speak each 1.5 seconds
struct cg_announcerevent_t {
	StringHash sound;
};
cg_announcerevent_t cg_announcerEvents[ CG_MAX_ANNOUNCER_EVENTS ];
static int cg_announcerEventsCurrent = 0;
static int cg_announcerEventsHead = 0;
static int cg_announcerEventsDelay = 0;

static BoundedDynamicArray< Vec3, 1024 > speaker_origins;

void ResetAnnouncerSpeakers() {
	speaker_origins.clear();
}

void AddAnnouncerSpeaker( const centity_t * cent ) {
	[[maybe_unused]] bool ok = speaker_origins.add( cent->current.origin );
}

static void PlayAnnouncerSound( StringHash sound ) {
	if( speaker_origins.size() == 0 ) {
		PlaySFX( sound );
	}
	else {
		for( Vec3 pos : speaker_origins ) {
			PlaySFX( sound, PlaySFXConfigPosition( pos ) );
		}
	}
}

void CG_ClearAnnouncerEvents() {
	cg_announcerEventsCurrent = cg_announcerEventsHead = 0;
}

void CG_AddAnnouncerEvent( StringHash sound, bool queued ) {
	if( !queued ) {
		PlayAnnouncerSound( sound );
		cg_announcerEventsDelay = CG_ANNOUNCER_EVENTS_FRAMETIME; // wait
		return;
	}

	if( cg_announcerEventsCurrent + CG_MAX_ANNOUNCER_EVENTS >= cg_announcerEventsHead ) {
		// full buffer (we do nothing, just let it overwrite the oldest
	}

	// add it
	cg_announcerEvents[ cg_announcerEventsHead % ARRAY_COUNT( cg_announcerEvents ) ].sound = sound;
	cg_announcerEventsHead++;
}

void CG_ReleaseAnnouncerEvents() {
	// see if enough time has passed
	cg_announcerEventsDelay -= cls.realFrameTime;
	if( cg_announcerEventsDelay > 0 ) {
		return;
	}

	if( cg_announcerEventsCurrent < cg_announcerEventsHead ) {
		StringHash sound = cg_announcerEvents[ cg_announcerEventsCurrent % ARRAY_COUNT( cg_announcerEvents ) ].sound;
		PlayAnnouncerSound( sound );
		cg_announcerEventsDelay = CG_ANNOUNCER_EVENTS_FRAMETIME; // wait
		cg_announcerEventsCurrent++;
	}
	else {
		cg_announcerEventsDelay = 0; // no wait
	}
}

static void CG_StartVsay( int entNum, u64 parm ) {
	u32 vsay = parm & 0xffff;
	u32 entropy = parm >> 16;

	if( vsay >= ARRAY_COUNT( vsays ) ) {
		return;
	}

	centity_t * cent = &cg_entities[ entNum ];

	// ignore repeated/flooded events
	// TODO: this should really look at how long the vsay is...
	if( cent->localEffects[ LOCALEFFECT_VSAY_TIMEOUT ] > cl.serverTime ) {
		return;
	}

	cent->localEffects[ LOCALEFFECT_VSAY_TIMEOUT ] = cl.serverTime + 2500;

	StringHash sound = vsays[ vsay ].sfx;

	PlaySFXConfig config = PlaySFXConfigGlobal();
	config.entropy = entropy;
	if( client_gs.gameState.match_state >= MatchState_PostMatch ) {
		PlaySFX( sound, config );
	}
	else {
		config.spatialisation = SpatialisationMethod_Entity;
		config.ent_num = entNum;
		config.pitch = CG_PlayerPitch( entNum );
		cent->playing_vsay = PlaySFX( sound, config );
	}
}

//==================================================================

static void CG_Event_Fall( const SyncEntityState * state, u64 parm, bool viewer ) {
	if( viewer ) {
		CG_StartFallKickEffect( ( parm + 5 ) * 10 );
	}

	MinMax3 bounds = EntityBounds( ClientCollisionModelStorage(), state );

	Vec3 ground_position = state->origin;
	ground_position.z += bounds.mins.z;

	if( parm < 40 )
		return;

	float volume = ( parm - 40 ) / 300.0f;
	float pitch = 1.0f - volume * 0.125f;

	PlaySFXConfig config = PlaySFXConfigGlobal( volume );
	config.pitch = pitch;

	if( !viewer ) {
		config.spatialisation = SpatialisationMethod_Entity;
		config.ent_num = state->number;
	}

	PlaySFX( "players/fall", config );
}

static void CG_Event_Pain( SyncEntityState * state, u64 parm ) {
	static constexpr PlayerSound sounds[] = { PlayerSound_Pain25, PlayerSound_Pain50, PlayerSound_Pain75, PlayerSound_Pain100 };
	if( parm >= ARRAY_COUNT( sounds ) )
		return;

	CG_PlayerSound( state->number, sounds[ parm ], false );
	constexpr int animations[] = { TORSO_PAIN1, TORSO_PAIN2, TORSO_PAIN3 };
	CG_PModel_AddAnimation( state->number, 0, RandomElement( &cls.rng, animations ), 0, EVENT_CHANNEL );
}

static void CG_Event_Die( int corpse_ent, u64 parm ) {
	constexpr struct {
		int dead, dying;
	} animations[] = {
		{ BOTH_DEAD1, BOTH_DEATH1 },
		{ BOTH_DEAD2, BOTH_DEATH2 },
		{ BOTH_DEAD3, BOTH_DEATH3 },
	};

	int player_ent = cg_entities[ corpse_ent ].prev.ownerNum;

	int void_death = ( parm & 0b11 );
	u64 animation = ( parm >> 2 ) % ARRAY_COUNT( animations );

	CG_PlayerSound( corpse_ent, (void_death & 0b1) ? PlayerSound_Void : (void_death & 0b10) ? PlayerSound_Smackdown : PlayerSound_Death, false );
	CG_PModel_AddAnimation( corpse_ent, animations[ animation ].dead, animations[ animation ].dead, ANIM_NONE, BASE_CHANNEL );
	CG_PModel_AddAnimation( corpse_ent, animations[ animation ].dying, animations[ animation ].dying, ANIM_NONE, EVENT_CHANNEL );

	StopSFX( cg_entities[ player_ent ].playing_vsay );
	StopSFX( cg_entities[ player_ent ].playing_reload );
}

static void CG_Event_Dash( SyncEntityState * state, u64 parm ) {
	constexpr int animations[] = { LEGS_DASH, LEGS_DASH_LEFT, LEGS_DASH_RIGHT, LEGS_DASH_BACK };
	if( parm >= ARRAY_COUNT( animations ) )
		return;

	CG_PModel_AddAnimation( state->number, animations[ parm ], 0, 0, EVENT_CHANNEL );
	CG_PlayerSound( state->number, PlayerSound_Dash, true );

	// since most dash animations jump with right leg, reset the jump to start with left leg after a dash
	cg_entities[ state->number ].jumpedLeft = true;
}

static void CG_Event_WallJump( SyncEntityState * state, u64 parm, int ev ) {
	Vec3 normal = U64ToDir( parm );

	Vec3 forward, right;
	AngleVectors( EulerDegrees3( state->angles.pitch, state->angles.yaw, 0.0f ), &forward, &right, NULL );

	if( Dot( normal, right ) > 0.3f ) {
		CG_PModel_AddAnimation( state->number, LEGS_WALLJUMP_RIGHT, 0, 0, EVENT_CHANNEL );
	}
	else if( -Dot( normal, right ) > 0.3f ) {
		CG_PModel_AddAnimation( state->number, LEGS_WALLJUMP_LEFT, 0, 0, EVENT_CHANNEL );
	}
	else if( -Dot( normal, forward ) > 0.3f ) {
		CG_PModel_AddAnimation( state->number, LEGS_WALLJUMP_BACK, 0, 0, EVENT_CHANNEL );
	}
	else {
		CG_PModel_AddAnimation( state->number, LEGS_WALLJUMP, 0, 0, EVENT_CHANNEL );
	}

	CG_PlayerSound( state->number, PlayerSound_WallJump, true );
}

static void CG_Event_Jetpack( const SyncEntityState * ent, u64 parm ) {
	centity_t * cent = &cg_entities[ ent->number ];

	cent->jetpack_boost = (parm == 1);
	cent->localEffects[ LOCALEFFECT_JETPACK ] = cl.serverTime + 50;
}

static PlayingSFXHandle PlayEntityOrFirstPersonSFX( StringHash sfx, int ent_num, float volume = 1.0f ) {
	return PlaySFX( sfx, ISVIEWERENTITY( ent_num ) ?
						PlaySFXConfigGlobal( volume ) :
						PlaySFXConfigEntity( ent_num, volume ) );
}

void CG_JetpackEffect( centity_t * cent ) {
	if( cent->localEffects[ LOCALEFFECT_JETPACK ] == 0 ) {
		return;
	}

	float volume = cent->jetpack_boost ? 1.5f : 1.0f;

	if( cent->localEffects[ LOCALEFFECT_JETPACK ] <= cl.serverTime ) {
		if( cent->localEffects[ LOCALEFFECT_JETPACK ] ) {
			PlayEntityOrFirstPersonSFX( "perks/jetpack/stop", cent->current.number, volume );
		}
		cent->localEffects[ LOCALEFFECT_JETPACK ] = 0;
		return;
	}

	Vec4 team_color = CG_TeamColorVec4( cent->current.team );
	Vec3 pos = cent->current.origin;
	pos.z -= 10;
	DoVisualEffect( "vfx/movement/jetpack", pos, cent->current.origin2, 1.0f, team_color );
	cent->jetpack_sound = PlayImmediateSFX( "perks/jetpack/hum", cent->jetpack_sound, PlaySFXConfigEntity( cent->current.number, volume ) );
	if( cent->jetpack_boost ) {
		DoVisualEffect( "vfx/movement/jetpack_boost", pos, cent->current.origin2, 1.0f, team_color );
	}
}

static void CG_PlayJumpSound( const SyncEntityState * state, JumpType j ) {
	switch( j ) {
		case JumpType_Normal:
			return CG_PlayerSound( state->number, PlayerSound_Jump, true );
		case JumpType_WheelDash:
			return CG_PlayerSound( state->number, PlayerSound_WallJump, true );
	}
}

static void CG_Event_Jump( SyncEntityState * state, u64 parm ) {
	CG_PlayJumpSound( state, JumpType( parm ) );

	centity_t * cent = &cg_entities[ state->number ];
	float xyspeedcheck = Length( Vec3( cent->animVelocity.x, cent->animVelocity.y, 0 ) );
	if( xyspeedcheck < 100 ) { // the player is jumping on the same place, not running
		CG_PModel_AddAnimation( state->number, LEGS_JUMP_NEUTRAL, 0, 0, EVENT_CHANNEL );
	}
	else {
		Vec3 movedir = Normalize( Vec3( cent->animVelocity.xy(), 0.0f ) );

		Vec3 forward;
		AngleVectors( cent->current.angles.yaw_only(), &forward, NULL, NULL );

		// see what's his relative movement direction
		constexpr float MOVEDIREPSILON = 0.25f;
		if( Dot( movedir, forward ) > MOVEDIREPSILON ) {
			cent->jumpedLeft = !cent->jumpedLeft;
			if( !cent->jumpedLeft ) {
				CG_PModel_AddAnimation( state->number, LEGS_JUMP_LEG2, 0, 0, EVENT_CHANNEL );
			}
			else {
				CG_PModel_AddAnimation( state->number, LEGS_JUMP_LEG1, 0, 0, EVENT_CHANNEL );
			}
		}
		else {
			CG_PModel_AddAnimation( state->number, LEGS_JUMP_NEUTRAL, 0, 0, EVENT_CHANNEL );
		}
	}
}

static void DoEntFX( const SyncEntityState * ent, u64 parm, Vec4 color, StringHash vfx, StringHash sfx ) {
	Vec3 normal = U64ToDir( parm );
	DoVisualEffect( vfx, ent->origin, normal, 1.0f, color );
	PlaySFX( sfx, PlaySFXConfigPosition( ent->origin ) );
}

void CG_EntityEvent( SyncEntityState * ent, int ev, u64 parm, bool predicted ) {
	bool viewer = ISVIEWERENTITY( ent->number );

	if( viewer && ev < PREDICTABLE_EVENTS_MAX && predicted != cg.view.playerPrediction ) {
		return;
	}

	Vec4 team_color = CG_TeamColorVec4( ent->team );

	switch( ev ) {
		default:
			break;

			//  PREDICTABLE EVENTS

		case EV_WEAPONACTIVATE: {
			StopSFX( cg_entities[ ent->number ].playing_reload );

			CG_PModel_AddAnimation( ent->number, 0, TORSO_WEAPON_SWITCHIN, 0, EVENT_CHANNEL );
			CG_ViewWeapon_AddAnimation( ent->number, "activate" );

			StringHash sfx = EMPTY_HASH;
			bool is_gadget = ( parm & 1 ) != 0;
			if( !is_gadget ) {
				sfx = GetWeaponModelMetadata( WeaponType( parm >> 1 ) )->switch_in_sound;
			}
			else {
				sfx = GetGadgetModelMetadata( GadgetType( parm >> 1 ) )->switch_in_sound;
			}

			PlayEntityOrFirstPersonSFX( sfx, ent->number );
		} break;

		case EV_SMOOTHREFIREWEAPON: // nothing uses smooth fire at the moment
			break;

		case EV_FIREWEAPON: {
			WeaponType weapon = WeaponType( parm & 0xFF );
			bool altfire = ( parm >> 8 ) & 0xFF;

			if( weapon <= Weapon_None || weapon >= Weapon_Count )
				return;

			// check the owner for predicted case
			if( ISVIEWERENTITY( ent->ownerNum ) && ev < PREDICTABLE_EVENTS_MAX && predicted != cg.view.playerPrediction ) {
				return;
			}

			int owner;
			Vec3 origin;
			EulerDegrees3 angles;
			if( predicted ) {
				owner = ent->number;
				origin = cg.predictedPlayerState.pmove.origin;
				origin.z += cg.predictedPlayerState.viewheight;
				angles = cg.predictedPlayerState.viewangles;
			}
			else {
				owner = ent->ownerNum;
				origin = ent->origin;
				angles = EulerDegrees3( ent->origin2 );
			}

			CG_FireWeaponEvent( owner, weapon, altfire );
			CG_ViewWeapon_AddAnimation( owner, "fire" );

			Vec3 dir;
			AngleVectors( angles, &dir, NULL, NULL );

			if( weapon == Weapon_Prism ) {
				FirePrism( origin, dir, owner );
			}
			else if( weapon == Weapon_Lance ) {
				FireLance( origin, dir, owner, LanceCharge( parm ) );
			}
			else if( weapon == Weapon_Hammer ) {
				DoVisualEffect( "loadout/hammer/blast", origin + dir * 45.0f - Vec3( 0.0f, 0.0f, 8.0f ), dir );
				if( ISVIEWERENTITY( owner ) ) {
					CG_StartFallKickEffect( 120 );
				}
			}
			else if( weapon == Weapon_Longshot ) {
				u16 entropy = parm >> 16;
				s16 zoom_time = parm >> 32;
				CG_Event_FireBullet( origin, dir, entropy, zoom_time, weapon, owner, team_color, altfire );
			}
		} break;

		case EV_USEGADGET: {
			StopSFX( cg_entities[ ent->number ].playing_reload );

			GadgetType gadget = GadgetType( parm & 0xFF );
			StringHash sfx = GetGadgetModelMetadata( gadget )->use_sound;

			int owner = predicted ? ent->number : ent->ownerNum;
			PlayEntityOrFirstPersonSFX( sfx, owner );
		} break;

		case EV_NOAMMOCLICK:
			if( (parm - cg_entities[ ent->number ].last_noammo_sound) <= 150 )
				return;

			PlayEntityOrFirstPersonSFX( "loadout/_sounds/weapon_noammo", ent->number );

			cg_entities[ ent->number ].last_noammo_sound = parm;
			break;

		case EV_RELOAD: {
			if( parm <= Weapon_None || parm >= Weapon_Count )
				return;

			if( viewer ) {
				CG_ViewWeapon_AddAnimation( ent->number, "reload" );
			}

			StringHash sfx = GetWeaponModelMetadata( WeaponType( parm ) )->reload_sound;
			cg_entities[ ent->number ].playing_reload = PlayEntityOrFirstPersonSFX( sfx, ent->number );
			cg_entities[ ent->number ].last_noammo_sound = 0;
		} break;

		case EV_ZOOM_IN:
		case EV_ZOOM_OUT: {
			if( parm <= Weapon_None || parm >= Weapon_Count )
				return;

			const WeaponModelMetadata * weapon = GetWeaponModelMetadata( WeaponType( parm ) );
			StringHash sfx = ev == EV_ZOOM_IN ? weapon->zoom_in_sound : weapon->zoom_out_sound;

			if( viewer ) {
				PlaySFX( sfx );
			}
			else {
				PlaySFX( sfx, PlaySFXConfigPosition( ent->origin ) );
			}
		} break;

		case EV_DASH:
			CG_Event_Dash( ent, parm );
			break;

		case EV_WALLJUMP:
			CG_Event_WallJump( ent, parm, ev );
			break;
		case EV_CHARGEJUMP:
			CG_PModel_AddAnimation( ent->number, LEGS_STAND_IDLE, 0, 0, EVENT_CHANNEL );
			break;

		case EV_JETPACK:
			CG_Event_Jetpack( ent, parm );
			break;

		case EV_JUMP:
			CG_Event_Jump( ent, parm );
			break;

		case EV_BLINK: {
			float yaw = ( float( parm & 0xffff ) / 65535.0f - 0.5f ) * 2.0f * PI;
			float distance = float( parm >> 16 );
			Vec3 end = viewer && predicted ? cg.predictedPlayerState.pmove.origin : ent->origin;
			Vec3 start = end - Vec3( cosf( yaw ), sinf( yaw ), 0.0f ) * distance;
			DoVisualEffect( "perks/courier/blink", start, end, distance / 5.0f, team_color );
			if( viewer ) { // the trail is behind you, so throw some streaks past the camera too
				Vec3 dir = SafeNormalize( end - start );
				DoVisualEffect( "perks/courier/blink_self", end + dir * 260.0f, -dir, 1.0f, team_color );
			}
			PlayEntityOrFirstPersonSFX( "perks/courier/blink", ent->number );
			CG_PModel_AddAnimation( ent->number, LEGS_DASH, 0, 0, EVENT_CHANNEL );
		} break;

		case EV_AIRJUMP: {
			Vec3 feet = viewer && predicted ? cg.predictedPlayerState.pmove.origin : ent->origin;
			feet.z += EntityBounds( ClientCollisionModelStorage(), ent ).mins.z;
			DoVisualEffect( "perks/courier/airjump", feet, Vec3( 0.0f, 0.0f, -1.0f ), 1.0f, team_color );
			PlayEntityOrFirstPersonSFX( "perks/courier/airjump", ent->number );
			CG_PModel_AddAnimation( ent->number, LEGS_JUMP_NEUTRAL, 0, 0, EVENT_CHANNEL );
		} break;

		case EV_SLAM: {
			Vec3 feet = viewer && predicted ? cg.predictedPlayerState.pmove.origin : ent->origin;
			feet.z += EntityBounds( ClientCollisionModelStorage(), ent ).mins.z + 2.0f;
			DoVisualEffect( "perks/bastion/slam", feet, Vec3( 0.0f, 0.0f, 1.0f ), 1.0f, team_color );
			PlayEntityOrFirstPersonSFX( "perks/bastion/slam", ent->number );
			if( viewer ) {
				CG_StartFallKickEffect( 300 );
			}
		} break;

		case EV_JUMP_PAD:
			CG_PlayJumpSound( ent, JumpType_Normal );
			CG_PModel_AddAnimation( ent->number, LEGS_JUMP_NEUTRAL, 0, 0, EVENT_CHANNEL );
			break;

		case EV_FALL:
			CG_Event_Fall( ent, parm, viewer );
			break;

			//  NON PREDICTABLE EVENTS

		case EV_WEAPONDROP: // deactivate is not predictable
			CG_PModel_AddAnimation( ent->number, 0, TORSO_WEAPON_SWITCHOUT, 0, EVENT_CHANNEL );
			CG_ViewWeapon_AddAnimation( ent->number, "drop" );
			break;

		case EV_PAIN:
			CG_Event_Pain( ent, parm );
			break;

		case EV_DIE:
			CG_Event_Die( ent->ownerNum, parm );
			break;

		case EV_RESPAWN:
			if( ( unsigned ) ent->ownerNum == cgs.playerNum + 1 ) {
				MaybeResetShadertoyTime( true );
				cl.viewangles = EulerDegrees2( ent->angles.pitch, ent->angles.yaw );
				cg.recoiling = false;
				cg.damage_effect = 0.0f;
			}
			break;

		case EV_BOMB_EXPLOSION:
			DoEntFX( ent, parm, white.linear, "loadout/bomb/explosion", "loadout/bomb/explode" );
			break;

		case EV_GIB:
			SpawnGibs( ent->origin, ent->origin2, parm, team_color );
			break;

		case EV_BEAM: {
			Vec3 start = ent->ownerNum != 0 ? GetMuzzleTransform( ent->ownerNum ).col3 : ent->origin;
			Time duration = Milliseconds( parm );
			// the beam shader gets its color from here, not from the material
			static constexpr struct {
				StringHash material;
				Vec4 color;
			} beam_colors[] = {
				{ "leech_beam", Vec4( 1.0f, 0.03f, 0.06f, 1.0f ) },
				{ "magnet_beam", Vec4( 0.2f, 0.4f, 1.0f, 1.0f ) },
				{ "swapper_beam", Vec4( 0.5f, 0.25f, 1.0f, 1.0f ) },
				{ "tesla_beam", Vec4( 0.25f, 0.6f, 1.0f, 1.0f ) },
				{ "voodoo_beam", Vec4( 0.6f, 0.05f, 1.0f, 1.0f ) },
			};
			Vec4 color = white.linear;
			for( const auto & beam : beam_colors ) {
				if( beam.material == ent->material ) {
					color = beam.color;
				}
			}

			if( ent->material != StringHash( "tesla_beam" ) ) {
				AddPersistentBeam( start, ent->origin2, ent->radius, color, ent->material, duration, duration );
				break;
			}

			// lightning doesn't go in a straight line
			Vec3 delta = ent->origin2 - start;
			float length = Length( delta );
			int kinks = Clamp( 2, int( length / 55.0f ), 9 );
			Vec3 from = start;
			for( int i = 1; i <= kinks; i++ ) {
				Vec3 to = start + delta * ( float( i ) / kinks );
				if( i != kinks ) {
					to += UniformSampleOnSphere( &cls.rng ) * Min2( 16.0f, length * 0.05f );
				}
				AddPersistentBeam( from, to, ent->radius, color, ent->material, duration, duration );
				from = to;
			}
			AddPersistentLight( Lerp( start, 0.5f, ent->origin2 ), Vec3( 0.4f, 0.75f, 1.0f ), 20000.0f, duration );
		} break;

		case EV_BLOOD: {
			Vec3 dir = ent->origin2;
			Vec3 tangent, bitangent;
			OrthonormalBasis( dir, &tangent, &bitangent );

			int damage = parm;
			float p = damage / 20.0f;

			if( !ISVIEWERENTITY( ent->ownerNum ) ) {
				DoVisualEffect( "vfx/blood_spray", ent->origin, dir, damage, team_color );
			}

			while( true ) {
				if( !Probability( &cls.rng, p ) )
					break;

				Vec3 random_dir = Normalize( dir + tangent * RandomFloat11( &cls.rng ) * 0.1f + bitangent * RandomFloat11( &cls.rng ) * 0.1f );
				Vec3 end = ent->origin + random_dir * 256.0f;

				trace_t trace = CG_Trace( ent->origin, MinMax3( 4.0f ), end, -1, Solid_World );

				if( trace.HitSomething() && trace.normal != Vec3( 0.0f ) ) {
					constexpr StringHash decals[] = {
						"textures/blood_decals/blood1",
						"textures/blood_decals/blood2",
						"textures/blood_decals/blood3",
						"textures/blood_decals/blood4",
						"textures/blood_decals/blood5",
						"textures/blood_decals/blood6",
						"textures/blood_decals/blood7",
						"textures/blood_decals/blood8",
						"textures/blood_decals/blood9",
						"textures/blood_decals/blood10",
						"textures/blood_decals/blood11",
					};

					float angle = RandomUniformFloat( &cls.rng, 0.0f, Radians( 360.0f ) );
					float min_size = Lerp( 20.0f, Unlerp01( 5, damage, 50 ), 64.0f );
					float size = min_size * RandomUniformFloat( &cls.rng, 0.75f, 1.5f );

					AddPersistentDecal( trace.endpos, QuaternionFromNormalAndRadians( trace.normal, angle ), size, RandomElement( &cls.rng, decals ), team_color, Seconds( 30 ), 10.0f );
				}

				p -= 1.0f;
			}
		} break;

		case EV_FX:
			DoEntFX( ent, parm, team_color, ent->model, ent->model2 );
			break;

		case EV_SOUND_ORIGIN:
			PlaySFX( StringHash( parm ), PlaySFXConfigPosition( ent->origin ) );
			break;

		case EV_SOUND_ENT:
			PlaySFX( StringHash( parm ), PlaySFXConfigEntity( ent->number ) );
			break;

		// func movers
		case EV_PLAT_HIT_TOP:
		case EV_PLAT_HIT_BOTTOM:
		case EV_PLAT_START_MOVING:
		case EV_DOOR_HIT_TOP:
		case EV_DOOR_HIT_BOTTOM:
		case EV_DOOR_START_MOVING:
		case EV_BUTTON_FIRE:
		case EV_TRAIN_STOP:
		case EV_TRAIN_START: {
			MinMax3 bounds = EntityBounds( ClientCollisionModelStorage(), ent );
			Vec3 origin = ent->origin + Center( bounds );
			PlaySFX( StringHash( parm ), PlaySFXConfigPosition( origin ) );
		} break;

		case EV_VSAY:
			CG_StartVsay( ent->ownerNum, parm );
			break;

		case EV_SPRAY:
			AddSpray( ent->origin, ent->origin2, ent->angles, ent->scale.z, parm );
			break;

		case EV_DAMAGE:
			CG_AddDamageNumber( ent, parm );
			break;

		case EV_VFX:
			DoVisualEffect( StringHash( parm ), ent->origin, Vec3::Z( 1.0f ), 1, white.linear );
			break;

		case EV_FLASH_WINDOW:
			if( !ISREALSPECTATOR() ) {
				FlashWindow();
			}
			break;

		case EV_MARTYR_EXPLODE:
			DoEntFX( ent, parm, team_color, "loadout/_effects/explosion", "loadout/rocket/explode" );
			break;
	}
}

#define ISEARLYEVENT( ev ) ( ev == EV_WEAPONDROP )

static void CG_FireEntityEvents( bool early ) {
	for( int pnum = 0; pnum < cg.frame.numEntities; pnum++ ) {
		SyncEntityState * state = &cg.frame.parsedEntities[ pnum % ARRAY_COUNT( cg.frame.parsedEntities ) ];

		if( cgs.demoPlaying ) {
			if( ( state->svflags & SVF_ONLYTEAM ) && cg.predictedPlayerState.team != state->team )
				continue;
			if( ( ( state->svflags & SVF_ONLYOWNER ) || ( state->svflags & SVF_OWNERANDCHASERS ) ) && cg.predictedPlayerState.POVnum != state->ownerNum )
				continue;
		}

		if( state->type == ET_SOUNDEVENT ) {
			if( early ) {
				CG_SoundEntityNewState( &cg_entities[ state->number ] );
			}
			continue;
		}

		for( int j = 0; j < 2; j++ ) {
			if( early == ISEARLYEVENT( state->events[ j ].type ) ) {
				CG_EntityEvent( state, state->events[ j ].type, state->events[ j ].parm, false );
			}
		}
	}
}

/*
 * CG_FirePlayerStateEvents
 * This events are only received by this client, and only affect it.
 */
static void CG_FirePlayerStateEvents() {
	constexpr StringHash hitsounds[] = {
		"sounds/misc/hit_0",
		"sounds/misc/hit_1",
		"sounds/misc/hit_2",
		"sounds/misc/hit_3",
	};

	if( cg.view.POVent != ( int ) cg.frame.playerState.POVnum ) {
		return;
	}

	for( int count = 0; count < 2; count++ ) {
		u64 parm = cg.frame.playerState.events[ count ].parm;

		switch( cg.frame.playerState.events[ count ].type ) {
			case PSEV_HIT:
				if( parm < 4 ) { // hit of some caliber
					PlaySFX( hitsounds[ parm ] );
					CG_ScreenCrosshairDamageUpdate();
				}
				else { // killed an enemy
					PlaySFX( "sounds/misc/kill" );
					CG_ScreenCrosshairDamageUpdate();
				}
				break;

			case PSEV_DAMAGE_10:
				AddDamageEffect( 0.1f );
				break;

			case PSEV_DAMAGE_20:
				AddDamageEffect( 0.2f );
				break;

			case PSEV_DAMAGE_30:
				AddDamageEffect( 0.3f );
				break;

			case PSEV_DAMAGE_40:
				AddDamageEffect( 0.4f );
				break;

			case PSEV_ANNOUNCER:
				CG_AddAnnouncerEvent( StringHash( parm ), false );
				break;

			case PSEV_ANNOUNCER_QUEUED:
				CG_AddAnnouncerEvent( StringHash( parm ), true );
				break;

			default:
				break;
		}
	}
}

void CG_FireEvents( bool early ) {
	if( !cg.fireEvents ) {
		return;
	}

	CG_FireEntityEvents( early );

	if( early ) {
		return;
	}

	CG_FirePlayerStateEvents();
	cg.fireEvents = false;
}
