/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * NetTcp.h - RPC connection handler using TCP
 *
 * Classes Defined:
 *
 *	NetTcpEndPoint - a TCP subclass of NetEndPoint
 *	NetTcpTransport - a TCP subclass of NetTransport
 *
 * Description:
 *
 *	These classes provide TCP connections between client and server.
 *	See netconnect.h for the interface.
 */

class KeepAlive;

enum AddrType {
	AT_LISTEN,		// listen on address:port
	AT_CHECK,		// check address
	AT_CONNECT		// connect to address:port
} ;

class NetTcpEndPoint : public NetEndPoint {

    public:
			NetTcpEndPoint( Error *e );
			~NetTcpEndPoint();

	StrPtr		*GetListenAddress( int raf_flags );

	void		Listen( Error *e );
	void		ListenCheck( Error *e );
	int		CheaterCheck( const char *port );
	void		Unlisten();

	NetTransport *	Connect( Error *e );
	NetTransport *	Accept( Error *e );

	int		IsSingle() { return 0; }

    protected:

	int		s;
	StrBuf		listenAddress;

} ;

class NetTcpTransport : public NetTransport {

    public:
			NetTcpTransport( int t );
			~NetTcpTransport() { Close(); }

	StrPtr *	GetAddress( int raf_flags );
	StrPtr *	GetPeerAddress( int raf_flags );

	void		Send( char *buffer, int length, Error *e );
	int		Receive( char *buffer, int length, Error *e );
	void		Close();
	void		SetBreak( KeepAlive *breakCallback );
	int		GetBuffering();

	int		IsAlive();

	int		GetFd() { return t; }

    protected:

	static int	GetSockBuffering( int t );

	int		t;
	KeepAlive	*breakCallback;

    private:

	StrBuf		myAddr;
	StrBuf		peerAddr;

    protected:

	int		lastRead;	// to avoid server TIME_WAIT

} ;
