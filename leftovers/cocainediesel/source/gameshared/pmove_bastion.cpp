#include "gameshared/movement.h"
#include "gameshared/gs_weapons.h"

static constexpr float jump_speed = 250.0f;
static constexpr float slam_speed = 1300.0f;
static constexpr float slam_min_height = 20.0f;

static constexpr float shield_speed_scale = 0.55f;

static constexpr float stamina_use_slam = 0.35f;
static constexpr float stamina_use_shield = 0.2f;
static constexpr float stamina_min_shield = 0.15f;
static constexpr float stamina_recover = 0.25f;

// stamina_stored is 1 while slamming

bool BastionShieldUp( const SyncPlayerState * ps ) {
	return ps->perk == Perk_Bastion && ps->pmove.pm_type == PM_NORMAL && ps->pmove.stamina_state == Stamina_UsingAbility && ps->pmove.stamina > 0.0f;
}

static void PM_BastionJump( pmove_t * pm, pml_t * pml, const gs_state_t * pmove_gs, SyncPlayerState * ps, bool pressed ) {
	bool grounded = pm->groundentity != -1 || pml->ladder;

	if( ps->pmove.stamina_stored > 0.0f ) {
		if( grounded ) {
			ps->pmove.stamina_stored = 0.0f;
			pmove_gs->api.PredictedEvent( ps->POVnum, EV_SLAM, 0 );
		}
		else {
			pml->velocity = Vec3( 0.0f, 0.0f, -slam_speed );
			pml->forwardPush = 0.0f;
			pml->sidePush = 0.0f;
		}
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
	else if( just_pressed && ps->pmove.stamina_stored == 0.0f && StaminaAvailableImmediate( ps, stamina_use_slam ) ) {
		trace_t floor = pmove_gs->api.Trace( pml->origin, pm->bounds, pml->origin - Vec3( 0.0f, 0.0f, slam_min_height ), ps->POVnum, pm->solid_mask, 0 );
		if( floor.HitNothing() ) {
			StaminaUseImmediate( ps, stamina_use_slam );
			ps->pmove.stamina_stored = 1.0f;
		}
	}
}

static void PM_BastionShield( pmove_t * pm, pml_t * pml, const gs_state_t * pmove_gs, SyncPlayerState * ps, bool pressed ) {
	bool was_up = ps->pmove.stamina_state == Stamina_UsingAbility;

	if( !pressed ) {
		ps->pmove.pm_flags &= ~PMF_ABILITY2_HELD;
	}

	bool can_raise = !( ps->pmove.pm_flags & PMF_ABILITY2_HELD ) && ps->pmove.stamina >= stamina_min_shield;
	bool up = pressed && ps->pmove.stamina > 0.0f && ( was_up || can_raise );

	if( pressed ) {
		ps->pmove.pm_flags |= PMF_ABILITY2_HELD;
	}

	if( up ) {
		ps->pmove.stamina_state = Stamina_UsingAbility;
		StaminaUse( ps, pml, stamina_use_shield );
		ps->pmove.no_shooting_time = Max2( ps->pmove.no_shooting_time, s16( 100 ) );
		pml->maxSpeed *= shield_speed_scale;
		pml->forwardPush *= shield_speed_scale;
		pml->sidePush *= shield_speed_scale;
	}
	else {
		ps->pmove.stamina_state = Stamina_Normal;
		StaminaRecover( ps, pml, stamina_recover );
	}
}

void PM_BastionInit( pmove_t * pm, pml_t * pml ) {
	PM_InitPerk( pm, pml, Perk_Bastion, PM_BastionJump, PM_BastionShield );
}
