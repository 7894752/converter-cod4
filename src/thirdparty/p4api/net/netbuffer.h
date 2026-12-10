/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * netbuffer.h - buffer I/O to transport
 *
 * Classes Defined:
 *
 *	NetBuffer - send/receive buffers for transport
 *
 * Description:
 *
 *	NetBuffer provides a Send/Receive interface, and holds input
 *	and output buffers.  It attempts to avoid buffering if it can
 *	directly pass the caller's data to the transport.
 *
 *	NetBuffer also provides for compressing the link, one half at
 *	a time.
 *
 *	NB: once compression is turned on, it is on for the rest of the
 *	life of the NetBuffer.  Thus the caller should recreate the 
 *	NetBuffer for each connection.
 *
 * Public Methods:
 *
 *	NetBuffer::NetBuffer( NetTransport *t ) - take ownership of t
 *	NetBuffer::SendCompression() - zlib the send pipe
 *	NetBuffer::RecvCompression() - zlib the recv pipe
 *	NetBuffer::Send() - send block data
 *	NetBuffer::Receive() - receive block data
 *	NetBuffer::Flush() - flush buffered send data
 *	NetBuffer::Close() - close tranport; does not imply Flush()!
 *	NetBuffer::IsAlive() - check for disconnection, clear receive buffer
 *	NetBuffer::GetBuffering() - amount of transport send buffering
 *	NetBuffer::~NetBuffer() - destroy transport; implies Close()
 */

struct z_stream_s;

class NetBuffer : public NetTransport {

    public:
			NetBuffer( NetTransport *t );
			~NetBuffer();

	// NetTransport s

	StrPtr *	GetAddress( int raf_flags )
			{ return transport->GetAddress( raf_flags ); }
	StrPtr *	GetPeerAddress( int raf_flags )
			{ return transport->GetPeerAddress( raf_flags ); }

	void		Send( char *buffer, int length, Error *e );
	int		Receive( char *buffer, int length, Error *e );

	void		Close() 
			{ transport->Close(); }

	int		IsAlive();

	void		SetBreak( KeepAlive *breakCallback )
			{ transport->SetBreak( breakCallback ); }

	int		GetBuffering()
			{ return transport->GetBuffering(); }

	// NetBuffer specials

	void		Flush( Error *e );

	void		SendCompression( Error *e );
	void		RecvCompression( Error *e );

    private:

	NetTransport	*transport;

	int		sendLength;		// bytes waiting in sendBuf
	char		*recvPtr;		// next unread byte in recvBuf
	char		*recvEnd;		// end of data in recvBuf

	char		sendBuf[ 4096 ];
	char		recvBuf[ 4096 ];

	z_stream_s	*zin;			// receive decompression
	z_stream_s	*zout;			// send compression
} ;
