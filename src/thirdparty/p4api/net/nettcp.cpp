/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * nettcp.cc - TCP RPC connection handler
 */

# define NEED_ERRNO
# define NEED_SIGNAL
# define NEED_SOCKET_IO

# include <stdhdrs.h>
# include <ctype.h>

# ifdef OS_NT
# include <winsock.h>
# endif

# include <error.h>
# include <strbuf.h>
# include <debug.h>
# include <keepalive.h>
# include <msgrpc.h>

# include "netconnect.h"
# include "nettcp.h"
# include "netdebug.h"

static int one = 1;

/*
 * IsIpAddr() - is the host name a dotted address?
 */

static int
IsIpAddr( const char *h )
{
	for( const char *p = h; *p; p++ )
	    if( *p != '.' && !isdigit( *p ) )
		return 0;

	return 1;
}

/*
 * NetTcpFmtAddr() - format an address as name/number[:port]
 */

void
NetTcpFmtAddr( struct sockaddr_in *sin, int raf_flags, StrBuf *buf )
{
	struct hostent *hp = 0;

	if( raf_flags & RAF_NAME )
	    hp = gethostbyaddr( (char *)&sin->sin_addr, sizeof( sin->sin_addr ), AF_INET );

	buf->Clear();

	if( hp && hp->h_name )
	{
	    buf->Append( hp->h_name );
	}
	else
	{
	    *buf << sin->sin_addr.S_un.S_un_b.s_b1 << "."
		 << sin->sin_addr.S_un.S_un_b.s_b2 << "."
		 << sin->sin_addr.S_un.S_un_b.s_b3 << "."
		 << sin->sin_addr.S_un.S_un_b.s_b4;
	}

	if( raf_flags & RAF_PORT )
	{
	    *buf << ":" << ntohs( sin->sin_port );
	}
}

/*
 * NetTcpAddr() - translate host:port into sockaddr_in
 */

void
NetTcpAddr( char *addr, AddrType type, struct sockaddr_in *sin, Error *e )
{
	StrBuf host, service;
	char *p;

	// Split host:port; check alone is host, otherwise port.

	if( p = strchr( addr, ':' ) )
	{
	    host.Set( addr, p - addr );
	    service.Set( p + 1 );
	}
	else if( type == AT_CHECK )
	{
	    host.Set( addr );
	    service.Set( "0" );
	}
	else
	{
	    host.Set( "" );
	    service.Set( addr );
	}

	char *h = host.Text();
	char *s = service.Text();

	memset( sin, 0, sizeof( *sin ) );
	sin->sin_family = AF_INET;

	// Port: number or service name

	if( !*s )
	{
	    // no port given
	}
	else if( isdigit( *s ) )
	{
	    u_short port = atoi( s );
	    sin->sin_port = htons( port );
	}
	else
	{
	    struct servent *sp = getservbyname( s, "tcp" );

	    if( sp )
		sin->sin_port = sp->s_port;
	    else
	    {
		e->Set( MsgRpc::TcpService ) << s;
		return;
	    }
	}

	// Host: none, dotted address, or name

	if( !*h )
	{
	    sin->sin_addr.s_addr = htonl( type == AT_CONNECT ? INADDR_LOOPBACK : INADDR_ANY );
	}
	else if( !IsIpAddr( h ) )
	{
	    struct hostent *hp = gethostbyname( h );

	    if( !hp )
	    {
		e->Set( MsgRpc::TcpHost ) << h;
		return;
	    }

	    memcpy( &sin->sin_addr, hp->h_addr, hp->h_length );
	}
	else
	{
	    sin->sin_addr.s_addr = inet_addr( h );
	}
}

/*
 * NetTcpEndPoint
 */

NetTcpEndPoint::NetTcpEndPoint( Error *e )
{
	s = -1;

	WSADATA wsaData;

	if( WSAStartup( MAKEWORD( 1, 1 ), &wsaData ) )
	    e->Net( "WSAStartup failure", "" );
}

NetTcpEndPoint::~NetTcpEndPoint()
{
	Unlisten();
	WSACleanup();
}

StrPtr *
NetTcpEndPoint::GetListenAddress( int raf_flags )
{
	struct sockaddr_in sin;
	int len = sizeof( sin );

	if( getsockname( s, (struct sockaddr *)&sin, &len ) < 0 ||
	    len != sizeof( sin ) )
	{
	    listenAddress.Set( "unknown" );
	    return &listenAddress;
	}

	NetTcpFmtAddr( &sin, raf_flags, &listenAddress );

	return &listenAddress;
}

void
NetTcpEndPoint::Listen( Error *e )
{
	struct sockaddr_in sin;

	NetTcpAddr( service.Text(), AT_LISTEN, &sin, e );

	if( e->Test() )
	    goto fail;

	if( ( s = socket( AF_INET, SOCK_STREAM, 0 ) ) < 0 )
	{
	    e->Net( "socket", service.Text() );
	    goto fail;
	}

	setsockopt( s, SOL_SOCKET, SO_REUSEADDR, (char *)&one, sizeof( one ) );

	if( bind( s, (struct sockaddr *)&sin, sizeof( sin ) ) < 0 )
	{
	    e->Net( "bind", service.Text() );
	    goto fail;
	}

	listen( s, 10 );

	if( DEBUG_CONNECT )
	    printf( "NetTcpEndPoint %s listening\n",
		GetListenAddress( RAF_PORT )->Text() );

	return;

    fail:
	e->Set( MsgRpc::TcpListen ) << service;
}

int
NetTcpEndPoint::CheaterCheck( const char *port )
{
	struct sockaddr_in sin;
	Error e;

	NetTcpAddr( service.Text(), AT_CHECK, &sin, &e );

	// Licensed port is host:port or port

	const char *p = strchr( port, ':' );
	u_short portNum = p ? atoi( p + 1 ) : atoi( port );

	// Zero means any port is OK

	if( !sin.sin_port || sin.sin_port == htons( portNum ) )
	    return 0;

	return 1;
}

void
NetTcpEndPoint::ListenCheck( Error *e )
{
	struct sockaddr_in sin;

	NetTcpAddr( service.Text(), AT_CHECK, &sin, e );

	if( e->Test() )
	    return;

	if( ( s = socket( AF_INET, SOCK_STREAM, 0 ) ) < 0 )
	{
	    e->Net( "socket", service.Text() );
	    return;
	}

	// any port will do

	sin.sin_port = 0;

	if( bind( s, (struct sockaddr *)&sin, sizeof( sin ) ) < 0 )
	    e->Net( "bind", service.Text() );
}

void
NetTcpEndPoint::Unlisten()
{
	if( s >= 0 )
	{
	    closesocket( s );
	    s = -1;
	}
}

NetTransport *
NetTcpEndPoint::Accept( Error *e )
{
	struct sockaddr_in sin;
	int lpeer;
	int t;

	if( DEBUG_TRANS )
	    printf( "NetTcpEndpoint accept on %d\n", s );

	lpeer = sizeof( sin );

	while( ( t = accept( s, (struct sockaddr *)&sin, &lpeer ) ) < 0 )
	{
	    if( errno != EINTR )
	    {
		e->Net( "accept", "socket" );
		e->Set( MsgRpc::TcpAccept );
		return 0;
	    }
	}

	setsockopt( t, SOL_SOCKET, SO_KEEPALIVE, (char *)&one, sizeof( one ) );

	return new NetTcpTransport( t );
}

NetTransport *
NetTcpEndPoint::Connect( Error *e )
{
	struct sockaddr_in sin;
	int t;

	NetTcpAddr( service.Text(), AT_CONNECT, &sin, e );

	if( e->Test() )
	    goto fail;

	if( ( t = socket( AF_INET, SOCK_STREAM, 0 ) ) < 0 )
	{
	    e->Net( "socket", service.Text() );
	    goto fail;
	}

	if( DEBUG_TRANS )
	    printf( "NetTcpEndpoint connect on %d\n", t );

	if( connect( t, (struct sockaddr *)&sin, sizeof( sin ) ) < 0 )
	{
	    e->Net( "connect", service.Text() );
	    closesocket( t );
	    goto fail;
	}

	setsockopt( t, SOL_SOCKET, SO_KEEPALIVE, (char *)&one, sizeof( one ) );

	return new NetTcpTransport( t );

    fail:
	e->Set( MsgRpc::TcpConnect ) << service;
	return 0;
}

/*
 * NetTcpTransport
 */

NetTcpTransport::NetTcpTransport( int t )
{
	this->t = t;
	breakCallback = 0;
	lastRead = 0;

	if( DEBUG_CONNECT )
	    printf( "NetTcpTransport %s connected to %s\n",
		GetAddress( RAF_PORT )->Text(),
		GetPeerAddress( RAF_PORT )->Text() );
}

StrPtr *
NetTcpTransport::GetAddress( int raf_flags )
{
	struct sockaddr_in sin;
	int len = sizeof( sin );

	if( getsockname( t, (struct sockaddr *)&sin, &len ) < 0 ||
	    len != sizeof( sin ) )
	{
	    myAddr.Set( "unknown" );
	    return &myAddr;
	}

	NetTcpFmtAddr( &sin, raf_flags, &myAddr );

	return &myAddr;
}

StrPtr *
NetTcpTransport::GetPeerAddress( int raf_flags )
{
	struct sockaddr_in sin;
	int len = sizeof( sin );

	if( getpeername( t, (struct sockaddr *)&sin, &len ) < 0 ||
	    len != sizeof( sin ) )
	{
	    peerAddr.Set( "unknown" );
	    return &peerAddr;
	}

	NetTcpFmtAddr( &sin, raf_flags, &peerAddr );

	return &peerAddr;
}

void
NetTcpTransport::Send( char *buffer, int length, Error *e )
{
	lastRead = 0;

	if( DEBUG_TRANS )
	    printf( "NetTcpTransport send %d bytes\n", length );

	if( send( t, buffer, length, 0 ) != length )
	{
	    e->Net( "write", "socket" );
	    e->Set( MsgRpc::TcpSend );
	}
}

int
NetTcpTransport::Receive( char *buffer, int length, Error *e )
{
	lastRead = 1;

	// With a break callback, wait in half second slices so that
	// the callback can stop us.

	if( breakCallback )
	{
	    for( ;; )
	    {
		fd_set rfd;
		struct timeval tv;

		tv.tv_sec = 0;
		tv.tv_usec = 500 * 1000;
		FD_ZERO( &rfd );
		FD_SET( t, &rfd );

		int sr = select( t + 1, &rfd, 0, 0, &tv );

		if( sr == -1 )
		{
		    e->Net( "select", "socket" );
		    e->Set( MsgRpc::TcpRecv );
		    lastRead = 0;
		    return -1;
		}

		if( !breakCallback->IsAlive() )
		{
		    e->Set( MsgRpc::Break );
		    lastRead = 0;
		    return -1;
		}

		if( sr && FD_ISSET( t, &rfd ) || !breakCallback )
		    break;
	    }
	}

	int l = recv( t, buffer, length, 0 );

	if( l < 0 )
	{
	    e->Net( "read", "socket" );
	    e->Set( MsgRpc::TcpRecv );
	}

	if( DEBUG_TRANS )
	    printf( "NetTcpTransport recv %d bytes\n", l );

	return l;
}

void
NetTcpTransport::SetBreak( KeepAlive *breakCallback )
{
	this->breakCallback = breakCallback;
}

int
NetTcpTransport::GetBuffering()
{
	return GetSockBuffering( t );
}

int
NetTcpTransport::GetSockBuffering( int t )
{
	int sz;
	int rsz = sizeof( sz );

	if( !getsockopt( t, SOL_SOCKET, SO_SNDBUF, (char *)&sz, &rsz ) )
	    return sz;

	return 4096;
}

void
NetTcpTransport::Close()
{
	if( t >= 0 )
	{
	    if( DEBUG_CONNECT )
		printf( "NetTcpTransport %s closing %s\n",
		    GetAddress( RAF_PORT )->Text(),
		    GetPeerAddress( RAF_PORT )->Text() );

	    // Read the EOF so that the server does not end up in TIME_WAIT

	    if( DEBUG_TRANS )
		printf( "NetTcpTransport lastRead=%d\n", lastRead );

	    if( lastRead )
	    {
		char buf[1];
		recv( t, buf, 1, 0 );
	    }

	    closesocket( t );
	}

	t = -1;
}

int
NetTcpTransport::IsAlive()
{
	fd_set rfd;
	struct timeval tv;

	FD_ZERO( &rfd );
	FD_SET( t, &rfd );
	tv.tv_sec = 0;
	tv.tv_usec = 0;

	int sr = select( t + 1, &rfd, 0, 0, &tv );

	if( sr == -1 )
	    return 0;

	// Readable with nothing to read means EOF

	char buf[2];

	if( sr && FD_ISSET( t, &rfd ) && recv( t, buf, 1, MSG_PEEK ) <= 0 )
	    return 0;

	return 1;
}
