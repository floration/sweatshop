/*
Copyright (C) 2002-2003 Victor Luchits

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

#include "cgame/cg_local.h"
#include "qcommon/srgb.h"
#include "qcommon/time.h"
#include "client/audio/api.h"
#include "client/renderer/api.h"
#include "client/renderer/gltf.h"
#include "client/renderer/model.h"
#include "client/renderer/text.h"

static void CG_UpdateEntities();

static bool CG_UpdateLinearProjectilePosition( centity_t * cent ) {
	SyncEntityState * state = &cent->current;
	if( !state->linearMovement ) {
		return false;
	}

	int64_t serverTime;
	if( client_gs.gameState.paused ) {
		serverTime = cg.frame.serverTime;
	} else {
		serverTime = cl.serverTime + cgs.extrapolationTime;
	}

	// TODO: see if commenting this out fixes non-lerped rockets while spectating
	// const cmodel_t * cmodel = CM_TryFindCModel( CM_Client, state->model );
	// if( cmodel == NULL ) {
	// 	// add a time offset to counter antilag visualization
	// 	if( !cgs.demoPlaying && cg_projectileAntilagOffset->number > 0.0f &&
	// 		!ISVIEWERENTITY( state->ownerNum ) && ( cgs.playerNum + 1 != cg.predictedPlayerState.POVnum ) ) {
	// 		serverTime += state->linearMovementTimeDelta * cg_projectileAntilagOffset->number;
	// 	}
	// }

	state->origin = GS_LinearMovement( state, serverTime );

	return true;
}

static void CG_NewPacketEntityState( SyncEntityState *state ) {
	centity_t * cent = &cg_entities[state->number];

	if( state->id != cent->current.id ) {
		memset( cent->entity_data, 0, sizeof( cent->entity_data ) );
	}

	cent->prevVelocity = Vec3( 0.0f );
	cent->canExtrapolatePrev = false;

	if( ISEVENTENTITY( state ) ) {
		cent->prev = cent->current;
		cent->current = *state;
		cent->serverFrame = cg.frame.serverFrame;

		cent->velocity = Vec3( 0.0f );
		cent->canExtrapolate = false;
	} else if( state->linearMovement ) {
		if( cent->serverFrame != cg.oldFrame.serverFrame || state->teleported ||
			state->linearMovement != cent->current.linearMovement || state->linearMovementTimeStamp != cent->current.linearMovementTimeStamp ) {
			cent->prev = *state;
		} else {
			cent->prev = cent->current;
		}

		cent->current = *state;
		cent->serverFrame = cg.frame.serverFrame;

		cent->canExtrapolate = false;

		cent->linearProjectileCanDraw = CG_UpdateLinearProjectilePosition( cent );

		cent->velocity = cent->current.linearMovementVelocity;
		cent->trailOrigin = cent->current.origin;
	} else {
		// if it moved too much force the teleported bit
		if( Abs( cent->current.origin.x - state->origin.x ) > 512
			 || Abs( cent->current.origin.y - state->origin.y ) > 512
			 || Abs( cent->current.origin.z - state->origin.z ) > 512 ) {
			cent->serverFrame = -99;
		}

		// some data changes will force no lerping
		if( state->model != cent->current.model || state->teleported || state->linearMovement != cent->current.linearMovement ) {
			cent->serverFrame = -99;
		}

		if( cent->serverFrame != cg.oldFrame.serverFrame ) {
			// wasn't in last update, so initialize some things
			// duplicate the current state so lerping doesn't hurt anything
			cent->prev = *state;

			memset( cent->localEffects, 0, sizeof( cent->localEffects ) );

			// Init the animation when new into PVS
			if( cg.frame.valid && ( state->type == ET_PLAYER || state->type == ET_CORPSE ) ) {
				memset( cent->lastVelocities, 0, sizeof( cent->lastVelocities ) );
				memset( cent->lastVelocitiesFrames, 0, sizeof( cent->lastVelocitiesFrames ) );
				CG_PModel_ClearEventAnimations( state->number );
				memset( &cg_entPModels[state->number].animState, 0, sizeof( cg_entPModels[state->number].animState ) );
			}
		} else {   // shuffle the last state to previous
			cent->prev = cent->current;
		}

		if( cent->serverFrame != cg.oldFrame.serverFrame ) {
			cent->microSmooth = 0;
		}

		cent->current = *state;
		cent->trailOrigin = state->origin;
		cent->prevVelocity = cent->velocity;

		cent->canExtrapolatePrev = cent->canExtrapolate;
		cent->canExtrapolate = false;
		cent->serverFrame = cg.frame.serverFrame;

		// set up velocities for this entity
		if( cgs.extrapolationTime &&
			( cent->current.type == ET_PLAYER || cent->current.type == ET_CORPSE ) ) {
			cent->velocity = cent->current.origin2;
			cent->prevVelocity = cent->prev.origin2;
			cent->canExtrapolate = cent->canExtrapolatePrev = true;
		} else if( cent->prev.origin != cent->current.origin ) {
			float snapTime = ( cg.frame.serverTime - cg.oldFrame.serverTime );

			if( !snapTime ) {
				snapTime = cgs.snapFrameTime;
			}

			cent->velocity = ( cent->current.origin - cent->prev.origin ) * 1000.0f / snapTime;
		} else {
			cent->velocity = Vec3( 0.0f );
		}

		const EntityDef * def = FindEntityDef( cent->current.type );
		if( def != NULL && def->extrapolate ) {
			cent->canExtrapolate = true;
		}
	}
}

int CG_LostMultiviewPOV() {
	int best = client_gs.maxclients;
	int index = -1;
	int fallback = -1;

	for( int i = 0; i < cg.frame.numplayers; i++ ) {
		int value = Abs( (int)cg.frame.playerStates[i].playerNum - (int)cg.multiviewPlayerNum );
		if( value == best && i > index ) {
			continue;
		}

		if( value < best ) {
			if( cg.frame.playerStates[i].pmove.pm_type == PM_SPECTATOR ) {
				fallback = i;
				continue;
			}

			best = value;
			index = i;
		}
	}

	return index > -1 ? index : fallback;
}

static void CG_SetFramePlayerState( snapshot_t *frame, int index ) {
	frame->playerState = frame->playerStates[index];
	if( cgs.demoPlaying || cg.frame.multipov ) {
		frame->playerState.pmove.pm_flags |= PMF_NO_PREDICTION;
		if( frame->playerState.pmove.pm_type != PM_SPECTATOR ) {
			frame->playerState.pmove.pm_type = PM_CHASECAM;
		}
	}
}

static void CG_UpdatePlayerState() {
	int index = 0;

	if( cg.frame.multipov ) {
		// find the playerState containing our current POV, then cycle playerStates
		index = -1;
		for( int i = 0; i < cg.frame.numplayers; i++ ) {
			if( cg.frame.playerStates[i].playerNum < (unsigned)client_gs.maxclients
				&& cg.frame.playerStates[i].playerNum == cg.multiviewPlayerNum ) {
				index = i;
				break;
			}
		}

		// the POV was lost, find the closer one (may go up or down, but who cares)
		if( index < 0 || cg.frame.playerStates[index].pmove.pm_type == PM_SPECTATOR ) {
			index = CG_LostMultiviewPOV();
		}
		if( index < 0 ) {
			index = 0;
		}
	}

	cg.multiviewPlayerNum = cg.frame.playerStates[index].playerNum;

	// set up the playerstates

	// current
	CG_SetFramePlayerState( &cg.frame, index );

	// old
	index = -1;
	for( int i = 0; i < cg.oldFrame.numplayers; i++ ) {
		if( cg.oldFrame.playerStates[i].playerNum == cg.multiviewPlayerNum ) {
			index = i;
			break;
		}
	}

	// use the current one for old frame too, if correct POV wasn't found
	if( index == -1 ) {
		cg.oldFrame.playerState = cg.frame.playerState;
	} else {
		CG_SetFramePlayerState( &cg.oldFrame, index );
	}

	cg.predictedPlayerState = cg.frame.playerState;
}

/*
* CG_NewFrameSnap
* a new frame snap has been received from the server
*/
bool CG_NewFrameSnap( snapshot_t *frame, snapshot_t *lerpframe ) {
	TracyZoneScoped;

	Assert( frame );

	if( lerpframe ) {
		cg.oldFrame = *lerpframe;
	} else {
		cg.oldFrame = *frame;
	}

	cg.frame = *frame;
	client_gs.gameState = frame->gameState;

	cl.map = FindMap( client_gs.gameState.map );
	Assert( cl.map != NULL ); // CL_AdjustServerTime checks this

	if( cg_projectileAntilagOffset->number > 1.0f || cg_projectileAntilagOffset->number < 0.0f ) {
		Cvar_ForceSet( "cg_projectileAntilagOffset", cg_projectileAntilagOffset->default_value );
	}

	CG_UpdatePlayerState();

	for( int i = 0; i < frame->numEntities; i++ ) {
		CG_NewPacketEntityState( &frame->parsedEntities[ i % ARRAY_COUNT( frame->parsedEntities ) ] );
	}

	if( !cg.frame.valid ) {
		return false;
	}

	// a new server frame begins now
	CG_BuildSolidList( frame );
	ResetAnnouncerSpeakers();
	CG_UpdateEntities();
	CG_CheckPredictionError();

	cg.predictFrom = 0; // force the prediction to be restarted from the new snapshot
	cg.fireEvents = true;

	for( int i = 0; i < cg.frame.numgamecommands; i++ ) {
		int target = cg.frame.playerState.POVnum - 1;
		if( cg.frame.gamecommands[i].all || cg.frame.gamecommands[i].targets[target >> 3] & ( 1 << ( target & 7 ) ) ) {
			CG_GameCommand( cg.frame.gamecommandsData + cg.frame.gamecommands[i].commandOffset );
		}
	}

	CG_FireEvents( true );

	return true;
}

static void CG_ExtrapolateLinearProjectile( centity_t * cent ) {
	cent->linearProjectileCanDraw = CG_UpdateLinearProjectilePosition( cent );

	cent->interpolated.origin = cent->current.origin;
	cent->interpolated.origin2 = cent->current.origin;
	cent->interpolated.scale = cent->current.scale;

	cent->interpolated.color = RGBA8( CG_TeamColor( cent->prev.team ) );

	AnglesToAxis( cent->current.angles, cent->interpolated.axis );
}

static void CG_LerpGenericEnt( centity_t *cent ) {
	EulerDegrees3 ent_angles = EulerDegrees3( 0.0f, 0.0f, 0.0f );

	if( ISVIEWERENTITY( cent->current.number ) || cg.view.POVent == cent->current.number ) {
		ent_angles = cg.predictedPlayerState.viewangles;
	} else {
		// interpolate angles
		ent_angles = LerpAngles( cent->prev.angles, cg.lerpfrac, cent->current.angles );
	}

	AnglesToAxis( ent_angles, cent->interpolated.axis );

	if( ISVIEWERENTITY( cent->current.number ) || cg.view.POVent == cent->current.number ) {
		cent->interpolated.origin = cg.predictedPlayerState.pmove.origin;
		cent->interpolated.origin2 = cent->interpolated.origin;
	} else if( cgs.extrapolationTime && cent->canExtrapolate ) { // extrapolation
		Vec3 origin, xorigin1, xorigin2;

		float lerpfrac = Clamp01( cg.lerpfrac );

		// extrapolation with half-snapshot smoothing
		xorigin1 = cent->current.origin + cent->velocity * cg.xerpTime;
		if( cg.xerpTime < 0 && cent->canExtrapolatePrev ) {
			Vec3 oldPosition = cent->prev.origin + cent->prevVelocity * cg.oldXerpTime;
			xorigin1 = Lerp( oldPosition, cg.xerpSmoothFrac, xorigin1 );
		}

		// extrapolation with full-snapshot smoothing
		xorigin2 = cent->current.origin + cent->velocity * cg.xerpTime;
		if( cent->canExtrapolatePrev ) {
			Vec3 oldPosition = cent->prev.origin + cent->prevVelocity * cg.oldXerpTime;
			xorigin2 = Lerp( oldPosition, lerpfrac, xorigin2 );
		}

		origin = Lerp( xorigin1, 0.5f, xorigin2 );

		if( cent->microSmooth == 2 ) {
			Vec3 oldsmoothorigin = Lerp( cent->microSmoothOrigin2, 0.65f, cent->microSmoothOrigin );
			cent->interpolated.origin = Lerp( origin, 0.5f, oldsmoothorigin );
		} else if( cent->microSmooth == 1 ) {
			cent->interpolated.origin = Lerp( origin, 0.5f, cent->microSmoothOrigin );
		} else {
			cent->interpolated.origin = origin;
		}

		if( cent->microSmooth ) {
			cent->microSmoothOrigin2 = Vec3( cent->microSmoothOrigin );
		}

		cent->microSmoothOrigin = origin;
		cent->microSmooth = Min2( 2, cent->microSmooth + 1 );

		cent->interpolated.origin2 = cent->interpolated.origin;
	} else {   // plain interpolation
		cent->interpolated.origin = Lerp( cent->prev.origin, cg.lerpfrac, cent->current.origin );
		cent->interpolated.origin2 = cent->interpolated.origin;
	}

	cent->interpolated.scale = Lerp( cent->prev.scale, cg.lerpfrac, cent->current.scale );

	cent->interpolated.animating = cent->prev.animating;
	cent->interpolated.animation_time = Lerp( cent->prev.animation_time, cg.lerpfrac, cent->current.animation_time );

	cent->interpolated.color = RGBA8( CG_TeamColor( cent->prev.team ) );
}

static void DrawEntityModel( const centity_t * cent ) {
	TracyZoneScoped;

	Vec3 scale = cent->interpolated.scale;
	if( scale.x == 0.0f || scale.y == 0.0f || scale.z == 0.0f ) {
		return;
	}

	Optional< ModelRenderData > maybe_model = FindModelRenderData( cent->prev.model );
	if( !maybe_model.exists ) {
		return;
	}

	ModelRenderData model = maybe_model.value;

	TempAllocator temp = cls.frame_arena.temp();

	Mat3x4 transform = FromAxisAndOrigin( cent->interpolated.axis, cent->interpolated.origin ) * Mat4Scale( scale );

	Vec4 color = sRGBToLinear( cent->interpolated.color );

	MatrixPalettes palettes = { };
	if( cent->interpolated.animating && model.type == ModelType_GLTF && model.gltf->animations.n > 0 ) { // TODO: this is fragile and we should do something better
		Span< Transform > pose = SampleAnimation( &temp, model.gltf, cent->interpolated.animation_time );
		palettes = ComputeMatrixPalettes( &temp, model.gltf, pose );
	}
	else if( cent->current.type == ET_MAPMODEL && model.type == ModelType_GLTF && model.gltf->animations.n > 0 ) {
		float t = ToSeconds( cls.monotonicTime % Seconds( model.gltf->animations[ 0 ].duration ) );
		Span< Transform > pose = SampleAnimation( &temp, model.gltf, t );
		palettes = ComputeMatrixPalettes( &temp, model.gltf, pose );
	}

	DrawModelConfig config = {
		.draw = true,
		.cast_shadows = true,
	};

	if( cent->current.silhouetteColor.a > 0 ) {
		if( ( cent->current.effects & EF_TEAM_SILHOUETTE ) == 0 || ISREALSPECTATOR() || cent->current.team == cg.predictedPlayerState.team ) {
			config.silhouette_color = sRGBToLinear( cent->current.silhouetteColor );
		}
	}

	DrawModel( config, model, transform, color, palettes );
}

static void CG_AddPlayerEnt( centity_t *cent ) {
	// if set to invisible, skip
	if( cent->current.team == Team_None ) { // TODO remove?
		return;
	}

	CG_DrawPlayer( cent );
}

void CG_SoundEntityNewState( centity_t *cent ) {
	int owner = cent->current.ownerNum;
	bool fixed = cent->current.positioned_sound;

	if( cent->current.svflags & SVF_BROADCAST ) {
		PlaySFX( cent->current.sound );
		return;
	}

	if( owner ) {
		if( owner < 0 || owner >= MAX_EDICTS ) {
			Com_Printf( "CG_SoundEntityNewState: bad owner number" );
			return;
		}
		if( cg_entities[owner].serverFrame != cg.frame.serverFrame ) {
			owner = 0;
		}
	}

	if( !owner ) {
		fixed = true;
	}

	if( fixed ) {
		PlaySFX( cent->current.sound, PlaySFXConfigPosition( cent->current.origin ) );
	}
	else if( ISVIEWERENTITY( owner ) ) {
		PlaySFX( cent->current.sound );
	}
	else {
		PlaySFX( cent->current.sound, PlaySFXConfigEntity( owner ) );
	}
}

static void CG_EntityLoopSound( centity_t * cent ) {
	cent->sound = PlayImmediateSFX( cent->current.sound, cent->sound, PlaySFXConfigEntity( cent->current.number ) );
}

static void PerkIdleSounds( centity_t * cent ) {
	const SyncEntityState * state = &cent->current;

	if( state->perk == Perk_Jetpack ) {
		cent->playing_idle_sound = PlayImmediateSFX( "perks/jetpack/idle", cent->playing_idle_sound, PlaySFXConfigEntity( cent->current.number ) );
	} else if( state->perk == Perk_Wheel ) {
		PlaySFXConfig cfg = PlaySFXConfigEntity( cent->current.number );
		float speed = Length( cent->velocity.xy() );
		cfg.pitch = 0.65f + speed * 0.0015f;
		cfg.volume = 0.25f + speed * 0.001f;
		cent->playing_idle_sound = PlayImmediateSFX( "perks/wheel/idle", cent->playing_idle_sound, cfg );
	}
}

static void DrawEntityTrail( const centity_t * cent, StringHash name, Optional< Vec4 > color_override = NONE, float width = 16.0f ) {
	// didn't move
	Vec3 vec = cent->interpolated.origin - cent->trailOrigin;
	float len = Length( vec );
	if( len == 0 )
		return;

	Vec4 color = Default( color_override, Vec4( CG_TeamColorVec4( cent->current.team ).xyz(), 0.5f ) );
	DoVisualEffect( name, cent->interpolated.origin, cent->trailOrigin, 1.0f, color );
	if( width > 0.0f ) {
		DrawTrail( cent->current.id, cent->interpolated.origin, width, color, "simpletrail", Milliseconds( 500 ) );
	}
}

static void DrawBastionShield( centity_t * cent ) {
	if( cent->current.perk != Perk_Bastion ) {
		return;
	}

	bool viewer = ISVIEWERENTITY( cent->current.number );
	const SyncPlayerState * ps = &cg.predictedPlayerState;
	bool up = viewer ? BastionShieldUp( ps ) : HasAnyBit( cent->current.effects, u32( EF_SHIELD ) );

	int64_t * raised_at = &cent->localEffects[ LOCALEFFECT_SHIELD_RAISED ];
	if( !up ) {
		*raised_at = 0;
		return;
	}
	if( *raised_at == 0 || *raised_at > cl.serverTime ) {
		*raised_at = cl.serverTime;
		PlaySFX( "perks/bastion/up", PlaySFXConfigEntity( cent->current.number ) );
	}
	cent->playing_idle_sound = PlayImmediateSFX( "perks/bastion/hum", cent->playing_idle_sound, PlaySFXConfigEntity( cent->current.number ) );

	float yaw = viewer ? ps->viewangles.yaw : cent->current.angles.yaw;
	Vec3 forward;
	AngleVectors( EulerDegrees3( 0.0f, yaw, 0.0f ), &forward, NULL, NULL );

	float open = Min2( 1.0f, float( cl.serverTime - *raised_at ) / 140.0f );
	open = 1.0f - Square( 1.0f - open );

	// push it out in first person so it doesn't fill the whole screen
	bool first_person = viewer && !cg.view.thirdperson;
	Vec3 origin = cent->interpolated.origin + forward * ( first_person ? 34.0f : 6.0f );

	Vec4 color = CG_TeamColorVec4( cent->current.team );
	color.w = viewer ? Clamp01( ps->pmove.stamina * 2.0f ) : 1.0f;
	if( first_person ) {
		color = Vec4( color.xyz() * 0.55f, color.w );
	}

	DrawModelConfig config = { .draw = true };
	mat3_t axis;
	AnglesToAxis( EulerDegrees3( 0.0f, yaw, 0.0f ), axis );
	Mat3x4 transform = FromAxisAndOrigin( axis, origin ) * Mat4Scale( Vec3( 1.0f, open, 0.3f + 0.7f * open ) );
	DrawGLTFModel( config, FindGLTFRenderData( "perks/bastion/shield" ), transform, color );
	DrawLight( origin + forward * 45.0f, CG_TeamColorVec4( cent->current.team ).xyz(), 6000.0f );
}

static EntityClient NewEntityClient( TempAllocator * temp ) {
	return EntityClient {
		.now = cls.shadertoy_time,
		.dt = cls.frametime * 0.001f,
		.server_time = cl.serverTime,
		.snapshot_time = cg.frame.serverTime,
		.prev_snapshot_time = cg.oldFrame.serverTime,
		.lerp_frac = cg.lerpfrac,
		.map_name = ToUpperASCII( temp, cl.map->name ),
		.rng = &cls.rng,

		.TeamColor = CG_TeamColorVec4,
		.Lerp = []( const ClientEntity * ent ) {
			CG_LerpGenericEnt( ent->cent );
		},

		.DrawModel = []( const ClientEntity * ent ) {
			DrawEntityModel( ent->cent );
		},
		.DrawModelAt = []( StringHash model, const Mat3x4 & transform, Vec4 color ) {
			DrawModelConfig config = { .draw = true };
			DrawGLTFModel( config, FindGLTFRenderData( model ), transform, color );
		},
		.DrawTrail = []( const ClientEntity * ent, StringHash vfx, Optional< Vec4 > color, float width ) {
			DrawEntityTrail( ent->cent, vfx, color, width );
		},
		.DrawLight = DrawLight,
		.DrawDecal = []( Vec3 origin, Quaternion orientation, float radius, StringHash material, Vec4 color ) {
			DrawDecal( origin, orientation, radius, material, color );
		},
		.DrawBeam = DrawBeam,
		.MuzzlePosition = CG_MuzzlePosition,
		.EntityPosition = []( int ent ) {
			if( ent <= 0 || ent >= MAX_EDICTS )
				return Vec3( 0.0f );
			const centity_t * cent = &cg_entities[ ent ];
			return ISVIEWERENTITY( ent ) ? cg.predictedPlayerState.pmove.origin : cent->interpolated.origin;
		},
		.IsViewer = []( int ent ) {
			return ISVIEWERENTITY( ent ) && !cg.view.thirdperson;
		},
		.DrawText3D = []( Span< const char > str, float size, Vec3 origin, EulerDegrees3 angles, Vec4 color ) {
			Draw3DText( cls.fontBoldItalic, size, str, origin, angles, color );
		},
		.DoVisualEffect = []( StringHash vfx, Vec3 origin, Vec3 normal ) {
			DoVisualEffect( vfx, origin, normal );
		},

		.PlayEntitySound = []( const ClientEntity * ent, StringHash sound ) {
			PlaySFX( sound, PlaySFXConfigEntity( ent->current.number ) );
		},
		.LoopSound = []( const ClientEntity * ent ) {
			CG_EntityLoopSound( ent->cent );
		},
		.LoopSoundAlongLine = []( const ClientEntity * ent, Vec3 start, Vec3 end ) {
			ent->cent->sound = PlayImmediateSFX( ent->current.sound, ent->cent->sound, PlaySFXConfigLineSegment( start, end ) );
		},
		.AnnounceFrom = []( const ClientEntity * ent ) {
			AddAnnouncerSpeaker( ent->cent );
		},
	};
}

static ClientEntity NewClientEntity( centity_t * cent ) {
	return ClientEntity {
		.current = cent->current,
		.prev = cent->prev,
		.interpolated = cent->interpolated,
		.velocity = cent->velocity,
		.trail_origin = cent->trailOrigin,
		.data = cent->entity_data,
		.cent = cent,
	};
}

static centity_t * FrameEntity( int i ) {
	return &cg_entities[ cg.frame.parsedEntities[ i % ARRAY_COUNT( cg.frame.parsedEntities ) ].number ];
}

void DrawEntities() {
	TracyZoneScoped;

	TempAllocator temp = cls.frame_arena.temp();
	EntityClient client = NewEntityClient( &temp );

	for( int i = 0; i < cg.frame.numEntities; i++ ) {
		centity_t * cent = FrameEntity( i );
		if( cent->current.linearMovement && !cent->linearProjectileCanDraw ) {
			continue;
		}

		const EntityDef * def = FindEntityDef( cent->current.type );
		if( def != NULL && def->draw != NULL ) {
			ClientEntity ent = NewClientEntity( cent );
			def->draw( &ent, &client );
		}

		cent->trailOrigin = cent->interpolated.origin;
	}
}

/*
* CG_LerpEntities
* Interpolate the entity states positions into the entity_t structs
*/
void CG_LerpEntities() {
	TracyZoneScoped;

	TempAllocator temp = cls.frame_arena.temp();
	EntityClient client = NewEntityClient( &temp );

	for( int i = 0; i < cg.frame.numEntities; i++ ) {
		centity_t * cent = FrameEntity( i );
		cent->interpolated = { };

		const EntityDef * def = FindEntityDef( cent->current.type );
		if( def != NULL && def->lerp != NULL ) {
			ClientEntity ent = NewClientEntity( cent );
			def->lerp( &ent, &client );
		}
		else if( cent->current.linearMovement ) {
			CG_ExtrapolateLinearProjectile( cent );
		}
		else {
			CG_LerpGenericEnt( cent );
		}
	}
}

/*
* CG_UpdateEntities
* Called at receiving a new serverframe. Sets up the model, type, etc to be drawn later on
*/
static void CG_UpdateEntities() {
	TracyZoneScoped;

	TempAllocator temp = cls.frame_arena.temp();
	EntityClient client = NewEntityClient( &temp );

	for( int i = 0; i < cg.frame.numEntities; i++ ) {
		centity_t * cent = FrameEntity( i );
		const SyncEntityState * state = &cent->current;

		if( cgs.demoPlaying ) {
			if( ( state->svflags & SVF_ONLYTEAM ) && cg.predictedPlayerState.team != state->team )
				continue;
			if( ( ( state->svflags & SVF_ONLYOWNER ) || ( state->svflags & SVF_OWNERANDCHASERS ) ) && checked_cast< int >( cg.predictedPlayerState.POVnum ) != state->ownerNum )
				continue;
		}

		const EntityDef * def = FindEntityDef( state->type );
		if( def != NULL && def->snapshot != NULL ) {
			ClientEntity ent = NewClientEntity( cent );
			def->snapshot( &ent, &client );
		}
	}
}

// entities that are too tangled up with the rest of cgame to go in source/entities

static void UpdatePlayer( ClientEntity * ent, const EntityClient * client ) {
	CG_UpdatePlayerModelEnt( ent->cent );
}

static void DrawPlayer( ClientEntity * ent, const EntityClient * client ) {
	CG_AddPlayerEnt( ent->cent );
	CG_EntityLoopSound( ent->cent );
	CG_JetpackEffect( ent->cent );
	PerkIdleSounds( ent->cent );
	DrawBastionShield( ent->cent );
}

static void DrawCorpse( ClientEntity * ent, const EntityClient * client ) {
	CG_AddPlayerEnt( ent->cent );
	CG_EntityLoopSound( ent->cent );
}

static void DrawGeneric( ClientEntity * ent, const EntityClient * client ) {
	DrawEntityModel( ent->cent );
	CG_EntityLoopSound( ent->cent );
}

static void DrawBomb( ClientEntity * ent, const EntityClient * client ) {
	CG_AddBombIndicator( ent->cent );
}

static void DrawBombSite( ClientEntity * ent, const EntityClient * client ) {
	CG_AddBombSiteIndicator( ent->cent );
}

REGISTER_ENTITY( .type = ET_GENERIC, .extrapolate = true, .draw = DrawGeneric );
REGISTER_ENTITY( .type = ET_PLAYER, .extrapolate = true, .snapshot = UpdatePlayer, .draw = DrawPlayer );
REGISTER_ENTITY( .type = ET_CORPSE, .extrapolate = true, .snapshot = UpdatePlayer, .draw = DrawCorpse );
REGISTER_ENTITY( .type = ET_BOMB, .draw = DrawBomb );
REGISTER_ENTITY( .type = ET_BOMB_SITE, .lerp = EntityDoesntMove, .draw = DrawBombSite );
REGISTER_ENTITY( .type = ET_EVENT, .lerp = EntityDoesntMove );
REGISTER_ENTITY( .type = ET_SOUNDEVENT, .lerp = EntityDoesntMove );
