/*
 * Copyright 1995, 2000 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * netconnect.cc - RPC connection handler
 */

# include <stdhdrs.h>

# include <strbuf.h>
# include <error.h>
# include <keepalive.h>

# include "netconnect.h"
# include "nettcp.h"
# include "netstd.h"

/*
 * NetEndPoint::Create() - make an endpoint for the given address
 *
 *	rsh:command - run command, talk over its stdin/stdout
 *	tcp:host:port - TCP connection
 *	host:port - TCP connection
 */

NetEndPoint *
NetEndPoint::Create( const char *addr, Error *e )
{
	NetEndPoint *ep;

	const char *p = strchr( addr, ':' );
	const char *a = p ? p + 1 : addr;

	if( ( !p || p == addr + 3 ) && !strncmp( addr, "rsh", 3 ) )
	{
	    ep = new NetStdioEndPoint( e );
	    ep->service.Set( a );
	    return ep;
	}

	if( ( !p || p == addr + 3 ) && !strncmp( addr, "tcp", 3 ) )
	{
	    ep = new NetTcpEndPoint( e );
	    ep->service.Set( a );
	    return ep;
	}

	ep = new NetTcpEndPoint( e );
	ep->service.Set( addr );
	return ep;
}

NetTransport::~NetTransport()
{
}

NetEndPoint::~NetEndPoint()
{
}
