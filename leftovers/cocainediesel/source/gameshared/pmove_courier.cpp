#include "gameshared/movement.h"

static constexpr float jump_speed = 260.0f;
static constexpr float air_jump_speed = 300.0f;

static constexpr float blink_distance = 320.0f;
static constexpr float blink_exit_speed = 440.0f;

static constexpr float stamina_use_blink = 0.5f; // two blinks
static constexpr float stamina_recover = 0.22f;

// stamina_stored is 1 while the air jump is available

static void PM_CourierJump( pmove_t * pm, pml_t * pml, const gs_state_t * pmove_gs, SyncPlayerState * ps, bool pressed ) {
	bool grounded = pm->groundentity != -1 || pml->ladder;
	if( grounded ) {
		ps->pmove.stamina_stored = 1.0f;
	}

	if( !pressed ) {
		ps->pmove.pm_flags &= ~PMF_ABILITY1_HELD;
		return;
	}

	bool just_pressed = !( ps->pmove.pm_flags & PMF_ABILITY1_HELD );
	ps->pmove.pm_flags |= PMF_ABILITY1_HELD;

	if( grounded ) {
		Jump( pm, pml, pmove_gs, ps, jump_speed, true );
	}
	else if( just_pressed && ps->pmove.stamina_stored > 0.0f ) {
		ps->pmove.stamina_stored = 0.0f;

		// let people change direction with the second jump
		Vec3 wish = pml->forward * pml->forwardPush + pml->right * pml->sidePush;
		wish.z = 0.0f;
		if( Length( wish ) > 0.01f ) {
			float speed = Max2( Length( pml->velocity.xy() ), pml->maxSpeed * 0.8f );
			pml->velocity = Normalize( wish ) * speed;
		}
		pml->velocity.z = air_jump_speed;

		pmove_gs->api.PredictedEvent( ps->POVnum, EV_AIRJUMP, 0 );
	}
}

static void PM_CourierBlink( pmove_t * pm, pml_t * pml, const gs_state_t * pmove_gs, SyncPlayerState * ps, bool pressed ) {
	ps->pmove.stamina_state = Stamina_Normal;
	StaminaRecover( ps, pml, stamina_recover );

	if( !pressed ) {
		ps->pmove.pm_flags &= ~PMF_ABILITY2_HELD;
		return;
	}

	bool just_pressed = !( ps->pmove.pm_flags & PMF_ABILITY2_HELD );
	ps->pmove.pm_flags |= PMF_ABILITY2_HELD;
	if( !just_pressed || !StaminaAvailableImmediate( ps, stamina_use_blink ) )
		return;

	Vec3 dir = pml->forward * pml->forwardPush + pml->right * pml->sidePush;
	dir.z = 0.0f;
	dir = Length( dir ) < 0.01f ? pml->forward : Normalize( dir );

	// step up first so kerbs and stairs don't eat the blink, then settle back down
	Vec3 start = pml->origin;
	trace_t up = pmove_gs->api.Trace( start, pm->bounds, start + Vec3( 0.0f, 0.0f, STEPSIZE ), ps->POVnum, pm->solid_mask, 0 );
	trace_t across = pmove_gs->api.Trace( up.endpos, pm->bounds, up.endpos + dir * blink_distance, ps->POVnum, pm->solid_mask, 0 );
	trace_t down = pmove_gs->api.Trace( across.endpos, pm->bounds, across.endpos - Vec3( 0.0f, 0.0f, up.endpos.z - start.z ), ps->POVnum, pm->solid_mask, 0 );

	float distance = Length( down.endpos - start );
	if( distance < 16.0f ) // nose against a wall, don't waste it
		return;

	StaminaUseImmediate( ps, stamina_use_blink );
	pml->origin = down.endpos;
	pml->velocity = dir * Max2( blink_exit_speed, Length( pml->velocity.xy() ) );
	pm->groundentity = -1;

	// yaw and distance, the client draws the streak backwards from where we ended up
	u64 yaw = u64( ( atan2f( dir.y, dir.x ) / PI * 0.5f + 0.5f ) * 65535.0f );
	pmove_gs->api.PredictedEvent( ps->POVnum, EV_BLINK, yaw | ( u64( distance ) << 16 ) );
}

void PM_CourierInit( pmove_t * pm, pml_t * pml ) {
	PM_InitPerk( pm, pml, Perk_Courier, PM_CourierJump, PM_CourierBlink );
}
