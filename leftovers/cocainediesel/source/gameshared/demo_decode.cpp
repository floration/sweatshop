#include "qcommon/base.h"
#include "qcommon/qcommon.h"
#include "cgame/cg_public.h"
#include "gameshared/demo.h"

struct DemoDecoder {
	snapshot_t snapshots[ CMD_BACKUP ];
	SyncEntityState baselines[ MAX_EDICTS ];
	const snapshot_t * last_snapshot;
	bool got_serverdata;
};

static bool DecodeMessage( DemoDecoder * decoder, msg_t * msg, DemoSnapshotCallback callback, void * data ) {
	while( msg->readcount < msg->cursize ) {
		int cmd = MSG_ReadUint8( msg );
		switch( cmd ) {
			default:
				return false;

			case svc_servercmd:
				MSG_ReadInt32( msg );
				MSG_ReadString( msg );
				break;

			case svc_unreliable:
				MSG_ReadString( msg );
				break;

			case svc_serverdata:
				MSG_ReadUint32( msg ); // protocol
				MSG_ReadInt32( msg ); // spawncount
				MSG_ReadInt16( msg ); // snapshot interval
				MSG_ReadUint8( msg ); // max clients
				MSG_ReadInt16( msg ); // playernum
				MSG_ReadString( msg ); // server name
				MSG_ReadString( msg ); // download url
				decoder->got_serverdata = true;
				break;

			case svc_spawnbaseline:
				SNAP_ParseBaseline( msg, decoder->baselines );
				break;

			case svc_clcack:
				MSG_ReadUintBase128( msg );
				MSG_ReadUintBase128( msg );
				break;

			case svc_frame: {
				const snapshot_t * snapshot = SNAP_ParseFrame( msg, decoder->last_snapshot, decoder->snapshots, decoder->baselines, 0 );
				if( !snapshot->valid || !decoder->got_serverdata )
					return false;
				decoder->last_snapshot = snapshot;
				if( !callback( *snapshot, data ) )
					return false;
			} break;
		}
	}

	return msg->readcount == msg->cursize;
}

bool DecodeDemo( Span< const u8 > demo, DemoMetadata * metadata, DemoSnapshotCallback callback, void * data ) {
	if( !ReadDemoMetadata( sys_allocator, metadata, demo ) )
		return false;

	Span< u8 > decompressed;
	if( !DecompressDemo( sys_allocator, *metadata, &decompressed, demo ) )
		return false;
	defer { Free( sys_allocator, decompressed.ptr ); };

	DemoDecoder * decoder = Alloc< DemoDecoder >( sys_allocator );
	defer { Free( sys_allocator, decoder ); };
	memset( decoder, 0, sizeof( *decoder ) );

	msg_t reader = NewMSGReader( decompressed.ptr, decompressed.n, decompressed.n );
	while( reader.readcount < reader.cursize ) {
		msg_t msg = MSG_ReadMsg( &reader );
		if( msg.data == NULL || !DecodeMessage( decoder, &msg, callback, data ) )
			return false;
	}

	return true;
}
