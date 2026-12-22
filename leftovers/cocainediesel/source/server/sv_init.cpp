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

#include "server/server.h"
#include "qcommon/csprng.h"
#include "game/g_maps.h"

server_constant_t svc;              // constant server info (trully persistant since sv_init)
server_static_t svs;                // persistant server info
server_t sv;                 // local server

/*
* SV_CreateBaseline
*
* Entity baselines are used to compress the update messages
* to the clients -- only the fields that differ from the
* baseline will be transmitted
*/
static void SV_CreateBaseline() {
	for( int entnum = 1; entnum < sv.gi.num_edicts; entnum++ ) {
		edict_t * svent = EDICT_NUM( entnum );
		if( !svent->r.inuse ) {
			continue;
		}

		sv.baselines[entnum] = svent->s;
	}
}

/*
* SV_FinalMessage
*
* Used by SV_StopServer to send a final message to all
* connected clients before the server goes down.  The messages are sent immediately,
* not just stuck on the outgoing message list, because the server is going
* to totally exit after returning from this function.
*/
static void SV_FinalMessage( const char *message, bool reconnect ) {
	for( int i = 0; i < sv_maxclients->integer; i++ ) {
		client_t * cl = &svs.clients[ i ];
		if( cl->edict && ( cl->edict->s.svflags & SVF_FAKECLIENT ) ) {
			continue;
		}
		if( cl->state >= CS_CONNECTING ) {
			if( reconnect ) {
				SV_SendServerCommand( cl, "forcereconnect \"%s\"", message );
			} else {
				SV_SendServerCommand( cl, "disconnect \"%s\"", message );
			}

			SV_InitClientMessage( cl, &tmpMessage, NULL, 0 );
			SV_AddReliableCommandsToMessage( cl, &tmpMessage );

			// send it twice
			for( int j = 0; j < 2; j++ ) {
				SV_SendMessageToClient( cl, &tmpMessage );
			}
		}
	}
}

static void FixMaxClients() {
	if( sv_maxclients->integer < 1 || sv_maxclients->integer > MAX_CLIENTS ) {
		Cvar_ForceSet( "sv_maxclients", sv_maxclients->default_value );
	}
}

/*
 * SV_StartServer and SV_StopServer are the only things that change svs.state. there's
 * no such thing as changing maps while the server is running, we stop it, tell
 * everyone to come back in a sec, and start it again
 */
static bool SV_StartServer( Span< const char > mapname, bool devmap ) {
	TracyZoneScoped;

	Assert( svs.state == ServerState_Stopped );
	svs.state = ServerState_Loading;

	memset( &sv, 0, sizeof( sv ) );
	ggformat( sv.mapname, sizeof( sv.mapname ), "{}", mapname );
	Cvar_ForceSet( "mapname", MakeSpan( sv.mapname ) );

	svs.gametime = 0;
	svs.unsimulated_ms = 0;
	svs.rng = NewServerRNG();
	svs.spawncount = RandomUniform( &svs.rng, 0, S16_MAX );

	FixMaxClients();
	svs.clients = AllocMany< client_t >( sys_allocator, sv_maxclients->integer );
	memset( svs.clients, 0, sizeof( svs.clients[ 0 ] ) * sv_maxclients->integer );

	svs.client_entities = { };
	svs.client_entities.num_entities = sv_maxclients->integer * UPDATE_BACKUP * MAX_SNAP_ENTITIES;
	svs.client_entities.entities = AllocMany< SyncEntityState >( sys_allocator, svs.client_entities.num_entities );
	memset( svs.client_entities.entities, 0, sizeof( svs.client_entities.entities[ 0 ] ) * svs.client_entities.num_entities );

	svs.socket = NewUDPServer( sv_interface->value, sv_port->integer, NonBlocking_Yes );

	InitWebServer();
	InitServerCollisionModels();

	G_Init();
	for( int i = 0; i < sv_maxclients->integer; i++ ) {
		edict_t * ent = EDICT_NUM( i + 1 );
		ent->s.number = i + 1;
		svs.clients[ i ].edict = ent;
	}
	SV_ResetClientFrameCounters();

	if( devmap ) {
		Cvar_ForceSet( "sv_cheats", "1" );
	}
	ResetCheatCvars();

	if( !G_InitLevel( MakeSpan( sv.mapname ), { } ) ) {
		SV_StopServer( "Couldn't load the map", false );
		return false;
	}
	G_CallVotes_Init();

	// run a few ticks to allow everything to settle
	for( int i = 0; i < 6; i++ ) {
		SV_RunTick();
	}

	SV_CreateBaseline(); // create a baseline for more efficient communications

	svs.state = ServerState_Running;

	return true;
}

// the same thing backwards
void SV_StopServer( const char * message, bool reconnect ) {
	if( svs.state == ServerState_Stopped ) {
		return;
	}

	SV_Demo_Stop( true );
	SV_FinalMessage( message, reconnect );

	G_Shutdown();

	ShutdownServerCollisionModels();
	ShutdownWebServer();

	CloseSocket( svs.socket );

	Free( sys_allocator, svs.client_entities.entities );
	svs.client_entities = { };
	Free( sys_allocator, svs.clients );
	svs.clients = NULL;

	svs.state = ServerState_Stopped;
}

bool SV_Running() {
	return svs.state != ServerState_Stopped;
}

bool SV_Map( Span< const char > map, bool devmap ) {
	TracyZoneScoped;

	// this has to go before CL_Disconnect, disconnecting from your own server
	// stops it for good and everyone else would get kicked
	svs.next_map = NONE;
	SV_StopServer( "Changing map", true );
	CL_Disconnect( NULL );

	return SV_StartServer( map, devmap );
}
