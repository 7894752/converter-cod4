/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * netbuffer.cc - buffer I/O to transport
 */

# include <stdhdrs.h>

# include <debug.h>
# include <strbuf.h>
# include <strops.h>
# include <error.h>

# include <zlib.h>
# include <msgsupp.h>

# include <keepalive.h>
# include "netconnect.h"
# include "netbuffer.h"
# include "netdebug.h"

NetBuffer::NetBuffer( NetTransport *t )
{
	sendLength = 0;
	recvPtr = recvBuf;
	recvEnd = recvBuf;

	zin = 0;
	zout = 0;

	transport = t;
}

NetBuffer::~NetBuffer()
{
	if( zin )
	    inflateEnd( zin );

	if( zout )
	    deflateEnd( zout );

	delete zin;
	delete zout;
	delete transport;
}

void
NetBuffer::SendCompression( Error *e )
{
	if( zout )
	    return;

	if( DEBUG_TRANS )
	    printf( "NetBuffer send compressing\n" );

	// Flush anything not compressed

	Flush( e );

	zout = new z_stream;
	zout->zalloc = 0;
	zout->zfree = 0;
	zout->opaque = 0;

	if( deflateInit2( zout, Z_DEFAULT_COMPRESSION, Z_DEFLATED,
		-MAX_WBITS, 8, Z_DEFAULT_STRATEGY ) != Z_OK )
	{
	    e->Set( MsgSupp::DeflateInit );
	    return;
	}

	zout->next_out = (Bytef *)sendBuf;
	zout->avail_out = sizeof( sendBuf );
}

void
NetBuffer::RecvCompression( Error *e )
{
	if( zin )
	    return;

	if( DEBUG_TRANS )
	    printf( "NetBuffer recv compressing\n" );

	zin = new z_stream;
	zin->zalloc = 0;
	zin->zfree = 0;
	zin->opaque = 0;

	if( inflateInit2( zin, -MAX_WBITS ) != Z_OK )
	{
	    e->Set( MsgSupp::InflateInit );
	    return;
	}

	// Anything already buffered gets decompressed

	zin->next_in = (Bytef *)recvPtr;
	zin->avail_in = recvEnd - recvPtr;
}

int
NetBuffer::Receive( char *buffer, int length, Error *e )
{
	// Compressing?

	if( zin )
	{
	    zin->next_out = (Bytef *)buffer;
	    zin->avail_out = length;

	    while( zin->avail_out )
	    {
		if( !zin->avail_in )
		{
		    zin->next_in = (Bytef *)recvBuf;
		    zin->avail_in = transport->Receive( recvBuf, sizeof( recvBuf ), e );

		    if( e->Test() || !zin->avail_in )
			return 0;
		}

		int err = inflate( zin, Z_NO_FLUSH );

		if( err == Z_STREAM_END )
		    break;

		if( err != Z_OK )
		{
		    e->Set( MsgSupp::Inflate );
		    return 0;
		}
	    }
	}
	else
	{
	    char *p = buffer;
	    int left = length;

	    while( left )
	    {
		int l = recvEnd - recvPtr;

		if( !l )
		{
		    // Big receive and nothing buffered?  Receive direct.

		    if( left >= sizeof( recvBuf ) )
		    {
			l = transport->Receive( p, sizeof( recvBuf ), e );

			if( l <= 0 )
			    return l;

			left -= l;
			p += l;
			continue;
		    }

		    l = transport->Receive( recvBuf, sizeof( recvBuf ), e );

		    if( l <= 0 )
			return l;

		    recvEnd = recvBuf + l;
		    recvPtr = recvBuf;
		}

		if( l > left )
		    l = left;

		memcpy( p, recvPtr, l );
		recvPtr += l;
		left -= l;
		p += l;
	    }
	}

	if( DEBUG_BUFFER )
	{
	    printf( "NetBuffer rcv %d: ", length );
	    StrOps::Dump( StrRef( buffer, length ) );
	}

	return length;
}

void
NetBuffer::Send( char *buffer, int length, Error *e )
{
	if( DEBUG_BUFFER )
	{
	    printf( "NetBuffer snd %d: ", length );
	    StrOps::Dump( StrRef( buffer, length ) );
	}

	// Compressing?

	if( zout )
	{
	    zout->next_in = (Bytef *)buffer;
	    zout->avail_in = length;

	    while( zout->avail_in && !e->Test() )
	    {
		if( !zout->avail_out )
		{
		    transport->Send( sendBuf, sizeof( sendBuf ), e );
		    zout->next_out = (Bytef *)sendBuf;
		    zout->avail_out = sizeof( sendBuf );
		}

		if( deflate( zout, Z_NO_FLUSH ) != Z_OK )
		    e->Set( MsgSupp::Deflate );
	    }

	    // Flush() has work to do

	    ++sendLength;
	    return;
	}

	while( length )
	{
	    // Buffer full?  Send it.

	    if( sendLength == sizeof( sendBuf ) )
	    {
		transport->Send( sendBuf, sizeof( sendBuf ), e );

		if( e->Test() )
		    return;

		sendLength = 0;
	    }

	    // Big send and nothing buffered?  Send direct.

	    if( !sendLength && length >= sizeof( sendBuf ) )
	    {
		transport->Send( buffer, sizeof( sendBuf ), e );

		if( e->Test() )
		    return;

		buffer += sizeof( sendBuf );
		length -= sizeof( sendBuf );
		continue;
	    }

	    // Copy into buffer.

	    int l = sizeof( sendBuf ) - sendLength;

	    if( l > length )
		l = length;

	    memcpy( sendBuf + sendLength, buffer, l );
	    sendLength += l;
	    buffer += l;
	    length -= l;
	}
}

void
NetBuffer::Flush( Error *e )
{
	if( !sendLength )
	    return;

	if( DEBUG_TRANS )
	    printf( "NetBuffer flush\n" );

	if( zout )
	{
	    int done = 0;

	    zout->next_in = 0;
	    zout->avail_in = 0;

	    while( !e->Test() )
	    {
		if( !zout->avail_out || done )
		{
		    transport->Send( sendBuf, sizeof( sendBuf ) - zout->avail_out, e );
		    zout->next_out = (Bytef *)sendBuf;
		    zout->avail_out = sizeof( sendBuf );

		    if( done )
			break;
		}

		if( deflate( zout, Z_FULL_FLUSH ) != Z_OK )
		    e->Set( MsgSupp::Deflate );

		if( zout->avail_out )
		    ++done;
	    }
	}
	else
	{
	    transport->Send( sendBuf, sendLength, e );
	}

	sendLength = 0;
}

int
NetBuffer::IsAlive()
{
	int isAlive = transport->IsAlive();

	// If the connection is dead, discard what's buffered.

	if( !isAlive )
	    recvPtr = recvEnd;

	return isAlive;
}
