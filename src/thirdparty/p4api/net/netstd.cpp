/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * netstd.cc - stdio driver for NetConnect, for use with inetd
 *
 * Classes Defined:
 *
 *	NetStdioEndPoint - a stdio subclass of NetEndPoint
 *	NetStdioTransport - a stdio subclass of NetTransport
 *
 * The server half of this is simple: read/write stdin/stdout.
 * On UNIX, we use stdin for both reading/writing, oddly enough, 
 * to free up stdout for debugging messages.  This works because
 * stdin is a socket passed from inetd or from our own client half.
 * On NT, we split stdin/stdout (and you can't turn on debug msgs).
 *
 * The client half is more complicated. On UNIX, fork a child whose 
 * fds 0/1 are at one end of a bidirectional socket, and we read
 * and write from the other.  On NT, we use a pair of pipes, but
 * without fork() we have to adjust stdin/stdout before the spawn
 * and then reset it after.
 */

# define NEED_ERRNO
# define NEED_FILE
# define NEED_FCNTL
# define NEED_FLOCK
# define NEED_SIGNAL

# include <stdhdrs.h>

# include <error.h>
# include <strbuf.h>
# include <debug.h>
# include <runcmd.h>
# include <keepalive.h>
# include <msgrpc.h>

# include "netconnect.h"
# include "nettcp.h"
# include "netstd.h"
# include "netdebug.h"

NetStdioEndPoint::~NetStdioEndPoint()
{
}

void
NetStdioEndPoint::Listen( Error *e )
{
	// Ignore interrupts: we're probably talking via inetd.

	signal( SIGINT, SIG_IGN );
}

int
NetStdioEndPoint::CheaterCheck( const char *port )
{
	return 0;
}

void
NetStdioEndPoint::ListenCheck( Error *e )
{
}

void
NetStdioEndPoint::Unlisten()
{
}

NetTransport *
NetStdioEndPoint::Accept( Error *e )
{
	// stdin/stdout are the connection

	setmode( 0, O_BINARY );
	setmode( 1, O_BINARY );

	return new NetStdioTransport( 0, 1 );
}

NetTransport *
NetStdioEndPoint::Connect( Error *e )
{
	int p1[2];
	int p2[2];

	_pipe( p1, 8192, O_BINARY );
	_pipe( p2, 8192, O_BINARY );

	SetHandleInformation( (HANDLE)_get_osfhandle( p1[1] ), HANDLE_FLAG_INHERIT, 0 );
	SetHandleInformation( (HANDLE)_get_osfhandle( p2[0] ), HANDLE_FLAG_INHERIT, 0 );

	RunCommand::RunChild( service, p1[0], p2[1], e );

	close( p1[0] );
	close( p2[1] );

	if( e->Test() )
	{
	    close( p2[0] );
	    close( p1[1] );
	    return 0;
	}

	return new NetStdioTransport( p2[0], p1[1] );
}

void
NetStdioTransport::Close()
{
	if( r >= 0 )
	    close( r );

	if( t != r && t >= 0 )
	    close( t );

	r = t = -1;
}

int
NetStdioTransport::GetBuffering()
{
	return GetSockBuffering( t );
}

void
NetStdioTransport::Send( char *buffer, int length, Error *e )
{
	if( DEBUG_TRANS )
	    printf( "NetStdioTransport send %d bytes\n", length );

	if( write( t, buffer, length ) != length )
	{
	    e->Net( "write", "socket" );
	    e->Set( MsgRpc::TcpSend );
	}
}

int
NetStdioTransport::Receive( char *buffer, int length, Error *e )
{
	int l = read( r, buffer, length );

	if( l < 0 )
	{
	    e->Net( "read", "socket" );
	    e->Set( MsgRpc::TcpRecv );
	}

	if( DEBUG_TRANS )
	    printf( "NetStdioTransport recv %d bytes\n", l );

	return l;
}
