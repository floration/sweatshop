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
#include "qcommon/version.h"
#include "qcommon/csprng.h"
#include "qcommon/time.h"
#include "qcommon/probes.h"

Cvar *sv_port;
Cvar *sv_interface;

Cvar *sv_downloadurl;

Cvar *sv_timeout;            // seconds without any message

Cvar *sv_maxclients;

Cvar *sv_showChallenge;
Cvar *sv_showInfoQueries;

Cvar *sv_hostname;
Cvar *sv_public;         // should heartbeats be sent
Cvar *sv_defaultmap;

Cvar *sv_iplimit;

// wsw : debug netcode
Cvar *sv_debug_serverCmd;

Cvar *sv_demodir;

//============================================================================

RNG NewServerRNG() {
	u64 entropy[ 2 ];
	if( probes.rng_seed.exists ) {
		entropy[ 0 ] = probes.rng_seed.value;
		entropy[ 1 ] = u64( svs.gametime ) + 1;
	}
	else {
		CSPRNG( entropy, sizeof( entropy ) );
	}
	return NewRNG( entropy[ 0 ], entropy[ 1 ] );
}

static void SV_CalcPings() {
	unsigned int i, j;
	client_t *cl;
	unsigned int total, count, lat, best;

	for( i = 0; i < (unsigned int)sv_maxclients->integer; i++ ) {
		cl = &svs.clients[i];
		if( cl->state != CS_SPAWNED ) {
			continue;
		}
		if( cl->edict && ( cl->edict->s.svflags & SVF_FAKECLIENT ) ) {
			continue;
		}

		total = 0;
		count = 0;
		best = 9999;
		for( j = 0; j < LATENCY_COUNTS; j++ ) {
			if( cl->frame_latency[j] > 0 ) {
				lat = (unsigned)cl->frame_latency[j];
				if( lat < best ) {
					best = lat;
				}

				total += lat;
				count++;
			}
		}

		if( !count ) {
			cl->ping = 0;
		}
		else {
			cl->ping = ( best + ( total / count ) ) * 0.5f;
		}
	}
}

static bool SV_ProcessPacket( netchan_t *netchan, msg_t *msg ) {
	if( !Netchan_Process( netchan, msg ) ) {
		return false; // wasn't accepted for some reason
	}

	// now if compressed, expand it
	MSG_BeginReading( msg );
	MSG_ReadInt32( msg ); // sequence
	MSG_ReadInt32( msg ); // sequence_ack
	MSG_ReadUint64( msg ); // session_id

	if( msg->compressed ) {
		return Netchan_DecompressMessage( msg );
	}

	return true;
}

static bool SV_ReadPacket() {
	uint8_t data[ MAX_MSGLEN ];
	NetAddress source;
	size_t bytes_received = UDPReceive( svs.socket, &source, data, sizeof( data ) );
	if( bytes_received == 0 ) {
		return false;
	}

	msg_t msg = NewMSGReader( data, bytes_received, sizeof( data ) );

	// check for connectionless packet (0xffffffff) first
	if( MSG_ReadInt32( &msg ) == -1 ) {
		SV_ConnectionlessPacket( source, &msg );
		return true;
	}

	MSG_BeginReading( &msg );
	MSG_ReadInt32( &msg ); // sequence number
	MSG_ReadInt32( &msg ); // sequence number
	u64 session_id = MSG_ReadUint64( &msg );

	for( int i = 0; i < sv_maxclients->integer; i++ ) {
		client_t * cl = &svs.clients[ i ];

		if( cl->state == CS_FREE || cl->state == CS_ZOMBIE ) {
			continue;
		}
		if( cl->edict && ( cl->edict->s.svflags & SVF_FAKECLIENT ) ) {
			continue;
		}

		if( cl->netchan.session_id != session_id ) {
			continue;
		}

		cl->netchan.remoteAddress = source;

		if( SV_ProcessPacket( &cl->netchan, &msg ) ) { // this is a valid, sequenced packet, so process it
			cl->lastPacketReceivedTime = svs.monotonic_time;
			SV_ParseClientMessage( cl, &msg );
		}

		break;
	}

	return true;
}

static void SV_ReadPackets() {
	TracyZoneScoped;

	// this used to read one packet per frame, so a listen server at 60fps could only
	// keep up with one or two clients. the limit is so a flood can't stop the game
	constexpr int max_packets_per_frame = 512;
	for( int i = 0; i < max_packets_per_frame; i++ ) {
		if( !SV_ReadPacket() )
			break;
	}
}

static void SV_CheckTimeouts() {
	TracyZoneScoped;

	for( int i = 0; i < sv_maxclients->integer; i++ ) {
		client_t * cl = &svs.clients[ i ];

		// fake clients do not timeout
		if( cl->edict && ( cl->edict->s.svflags & SVF_FAKECLIENT ) ) {
			cl->lastPacketReceivedTime = svs.monotonic_time;
		}

		// message times may be wrong across a changelevel
		else if( cl->lastPacketReceivedTime > svs.monotonic_time ) {
			cl->lastPacketReceivedTime = svs.monotonic_time;
		}

		if( cl->state == CS_ZOMBIE && svs.monotonic_time > cl->lastPacketReceivedTime + Seconds( 2 ) ) {
			cl->state = CS_FREE; // can now be reused
			continue;
		}

		if( cl->state != CS_FREE && cl->state != CS_ZOMBIE &&
			svs.monotonic_time > cl->lastPacketReceivedTime + Seconds( sv_timeout->number ) ) {
			SV_DropClient( cl, "%s", "Error: Connection timed out" );
			cl->state = CS_FREE; // don't bother with zombie state
		}
	}
}

static void SV_SendSnapshot() {
	SV_CalcPings();

	sv.framenum++;

	G_SnapFrame();

	SV_SendClientMessages();
	SV_Demo_WriteSnap();
	PROBE( snapshot_sent );

	SV_MasterHeartbeat();

	// clear teleport flags, etc for next frame
	G_ClearSnap();
}

/*
 * the only place where game time moves. every tick is exactly SIM_TICK_MS long and
 * snapshots go out exactly every SNAPSHOT_TICKS ticks, no matter what the
 * framerate or the network are doing
 */
void SV_RunTick() {
	TracyZoneScoped;

	svs.gametime += SIM_TICK_MS;
	sv.tick++;

	G_RunFrame();

	if( sv.tick >= FIRST_SNAPSHOT_TICK && sv.tick % SNAPSHOT_TICKS == 0 ) {
		SV_SendSnapshot();
	}
}

static void SV_RunTicks( int msec ) {
	// catch up when the framerate is below the tick rate, but don't try to simulate
	// a whole breakpoint/alt tab/disk hitch in one go
	constexpr int max_ticks_per_frame = 8;

	svs.unsimulated_ms += msec;

	for( int i = 0; i < max_ticks_per_frame && svs.unsimulated_ms >= SIM_TICK_MS; i++ ) {
		svs.unsimulated_ms -= SIM_TICK_MS;
		SV_RunTick();

		if( svs.next_map.exists ) // don't bother with the rest
			return;
	}

	svs.unsimulated_ms %= SIM_TICK_MS;
}

// lots of things that change maps run in the middle of a tick, like votes
// and matches ending, so wait until nothing is using the old one
void SV_ChangeMap( Span< const char > map, bool devmap ) {
	NextMap next = { .devmap = devmap };
	ggformat( next.name, sizeof( next.name ), "{}", map );
	svs.next_map = next;
}

void SV_StartDefaultMap() {
	if( !svs.next_map.exists ) { // +map whatever
		SV_ChangeMap( MakeSpan( sv_defaultmap->value ), false );
	}
}

static void SV_LoadNextMap() {
	NextMap next = svs.next_map.value;
	svs.next_map = NONE;

	if( SV_Map( MakeSpan( next.name ), next.devmap ) ) {
		svs.started_once = true;
	}
	else if( is_dedicated_server && !svs.started_once ) {
		Fatal( "Can't start server" );
	}
}

void SV_Frame( unsigned realmsec, unsigned gamemsec ) {
	TracyZoneScoped;

	TracyCPlot( "Server frame arena max utilisation", svs.frame_arena.max_utilisation() );
	svs.frame_arena.clear();

	svs.rng = NewServerRNG();

	if( svs.next_map.exists ) {
		SV_LoadNextMap();
	}

	if( svs.state == ServerState_Stopped ) {
		return;
	}

	svs.monotonic_time += Milliseconds( realmsec );

	SV_CheckTimeouts();
	SV_ReadPackets();
	SV_SendClientsFragments();

	SV_RunTicks( gamemsec );

	if( is_dedicated_server && !probes.dont_sleep ) {
		TracyZoneScopedNC( "WaitForSockets", TracyColorWait );
		TempAllocator temp = svs.frame_arena.temp();
		WaitForSockets( &temp, &svs.socket, 1, SIM_TICK_MS - svs.unsimulated_ms, WaitForSocketWriteable_No, NULL );
	}
}

//============================================================================

void SV_Init() {
	TracyZoneScoped;

	memset( &sv, 0, sizeof( sv ) );
	memset( &svs, 0, sizeof( svs ) );
	memset( &svc, 0, sizeof( svc ) );

	constexpr size_t frame_arena_size = 1024 * 1024 * 32; // 32MB
	void * frame_arena_memory = sys_allocator->allocate( frame_arena_size, 16 );
	svs.frame_arena = ArenaAllocator( frame_arena_memory, frame_arena_size );

	svs.rng = NewServerRNG();

	TempAllocator temp = svs.frame_arena.temp();

	SV_InitOperatorCommands();

	NewCvar( "protocol", temp.sv( "{}", s32( APP_PROTOCOL_VERSION ) ), CvarFlag_ServerInfo | CvarFlag_ReadOnly );
	NewCvar( "serverid", temp.sv( "{}", Random64( &svs.rng ) ), CvarFlag_ServerInfo | CvarFlag_ReadOnly );

	sv_port = NewCvar( "sv_port", temp.sv( "{}", PORT_SERVER ), CvarFlag_Archive | CvarFlag_ServerReadOnly );
	sv_interface = NewCvar( "sv_interface", "", CvarFlag_ServerReadOnly | CvarFlag_LinuxOnly );

	sv_downloadurl = NewCvar( "sv_downloadurl", "", CvarFlag_Archive | CvarFlag_ServerReadOnly );

	sv_hostname = NewCvar( "sv_hostname", APPLICATION " server", CvarFlag_ServerInfo | CvarFlag_Archive );
	sv_timeout = NewCvar( "sv_timeout", "15" );
	sv_showChallenge = NewCvar( "sv_showChallenge", "0" );
	sv_showInfoQueries = NewCvar( "sv_showInfoQueries", "0" );

	sv_public = NewCvar( "sv_public", is_public_build && is_dedicated_server ? "1" : "0", CvarFlag_ServerReadOnly );

	sv_iplimit = NewCvar( "sv_iplimit", "3", CvarFlag_Archive );

	sv_defaultmap = NewCvar( "sv_defaultmap", "carfentanil", CvarFlag_Archive );
	NewCvar( "mapname", "", CvarFlag_ServerInfo | CvarFlag_ReadOnly );
	sv_maxclients = NewCvar( "sv_maxclients", "16", CvarFlag_Archive | CvarFlag_ServerInfo | CvarFlag_ServerReadOnly );

	sv_demodir = NewCvar( "sv_demodir", "server", CvarFlag_ServerReadOnly );

	g_autorecord = NewCvar( "g_autorecord", is_dedicated_server ? "1" : "0", CvarFlag_Archive );
	g_autorecord_maxdemos = NewCvar( "g_autorecord_maxdemos", "200", CvarFlag_Archive );

	sv_debug_serverCmd = NewCvar( "sv_debug_serverCmd", "0" );

	// this is a message holder for shared use
	tmpMessage = NewMSGWriter( tmpMessageData, sizeof( tmpMessageData ) );

	//init the master servers list
	SV_InitMaster();
}

void SV_Shutdown( const char *finalmsg ) {
	TracyZoneScoped;

	SV_StopServer( finalmsg, false );

	SV_ShutdownOperatorCommands();

	Free( sys_allocator, svs.frame_arena.get_memory() );
}
