#include "qcommon/base.h"
#include "qcommon/time.h"
#include "game/g_local.h"
#include "game/power_rules.h"

namespace {
power::Round pool;
Time nextRound, nextHUD;
void StartPowerRound() {
	auto & g = server_gs.gameState;
	g.round_state = RoundState_Countdown;
	g.round_num++;
	G_ResetLevel();
	GhostEveryone();
	int n[2] = {};
	for( int i = 0; i < server_gs.maxclients; ++i ) {
		if( PF_GetClientState( i ) != CS_SPAWNED ) continue;
		edict_t * ent = PLAYERENT( i );
		if( ent->s.team != Team_One && ent->s.team != Team_Two ) continue;
		n[ent->s.team == Team_One ? 0 : 1]++;
		G_ClientRespawn( ent, false );
	}
	pool.start( n[0], n[1], int( Clamp( 100.0f, Cvar_Float( "g_power_hp" ), 2000.0f ) ) );
	Com_GGPrint( "Powermatch round {}: {} vs {}, {} HP each", int(g.round_num), n[0], n[1], int(pool.hp[0]) );
	g.round_state = RoundState_Round;
	nextHUD = { };
}
void PowerThink() {
	auto & g = server_gs.gameState;
	if( g.match_state == MatchState_Playing && g.round_state == RoundState_Finished ) {
		if( level.time >= nextRound ) {
			if( power::won( g.teams[Team_One].score ) || power::won( g.teams[Team_Two].score ) )
				G_Match_LaunchState( MatchState_PostMatch );
			else StartPowerRound();
		}
		return;
	}
	for( int i = 0; i < server_gs.maxclients; ++i ) {
		if( PF_GetClientState( i ) != CS_SPAWNED ) continue;
		edict_t * ent = PLAYERENT( i );
		if( ent->s.team == Team_None || G_ISGHOSTING( ent ) || ent->health <= 0 ) continue;
		if( ent->s.origin.z < -256 )
			G_Damage( ent, world, world, Vec3(0.0f), Vec3(0.0f), ent->s.origin, 10000, 0, 0, WorldDamage_Void );
	}
	if( g.match_state != MatchState_Playing || g.round_state != RoundState_Round ) return;
	if( pool.winner >= 0 ) {
		Team team = pool.winner == 0 ? Team_One : Team_Two;
		g.teams[team].score++;
		g.round_state = RoundState_Finished;
		level.gametype.autoRespawn = false;
		nextRound = level.time + Milliseconds( 2800 );
		GhostEveryone();
		G_CenterPrintMsg( NULL, "%s wins round %d   |   %d - %d", pool.winner == 0 ? "Alpha" : "Beta", int(g.round_num), int(g.teams[Team_One].score), int(g.teams[Team_Two].score) );
		return;
	}
	level.gametype.autoRespawn = true;
	if( level.time >= nextHUD ) {
		nextHUD = level.time + Milliseconds( 500 );
		G_CenterPrintMsg( NULL, "POWERMATCH  R%d   |   Alpha %.0f HP    Beta %.0f HP", int(g.round_num), double(pool.hp[0]), double(pool.hp[1]) );
	}
}
}
GametypeDef GetPowerMatchGametype() {
	GametypeDef gt = GetBombGametype();
	gt.Init = []() {
		if( !GetBombGametype().Init() ) return false;
		Com_GGPrint( "Powermatch loaded: first to three, void costs 50" );
		server_gs.gameState.scorelimit = 3;
		pool = {};
		return true;
	};
	gt.HealthLost = []( Team t, float hp, float damage, bool falling ) {
		auto & g = server_gs.gameState;
		if( g.match_state == MatchState_Playing && g.round_state == RoundState_Round && ( t == Team_One || t == Team_Two ) )
			pool.hurt( t == Team_One ? 0 : 1, hp, damage, falling );
	};
	gt.Think = PowerThink;
	gt.MatchStateStarted = []() {
		auto & g = server_gs.gameState;
		level.gametype.autoRespawn = true;
		if( g.match_state == MatchState_Playing ) {
			g.round_num = 0;
			g.teams[Team_One].score = g.teams[Team_Two].score = 0;
			StartPowerRound();
		} else if( g.match_state == MatchState_PostMatch ) {
			GhostEveryone();
		}
	};
	gt.PlayerKilled = []( edict_t *, edict_t *, edict_t * ) {};
	gt.PlayerRespawning = nullptr;
	gt.PlayerRespawned = []( edict_t * ent, Team, Team team ) {
		if( team == Team_None || G_ISGHOSTING( ent ) ) return;
		GiveInventory( ent );
		ent->r.client->ps.can_change_loadout = true;
	};
	gt.SelectDeadcam = nullptr;
	gt.SelectSpawnPoint = []( const edict_t * ent ) -> const edict_t * {
		if( ent->s.team == Team_One ) return G_PickRandomEnt( &edict_t::classname, "spawn_bomb_attacking" );
		return G_PickRandomEnt( &edict_t::classname, "spawn_bomb_defending" );
	};
	return gt;
}
