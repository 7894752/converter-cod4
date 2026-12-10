/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * netstd.h - stdio driver for NetTransport, for use with inetd
 *
 * Classes Defined:
 *
 *	NetStdioEndPoint - a stdio subclass of NetEndPoint
 *	NetStdioTransport - a stdio subclass of NetTcpTransport
 *
 * Built upon NetTcpTransport so GetAddress/GetPeerAddress works
 * when invoked via inetd.
 */

class NetStdioEndPoint : public NetTcpEndPoint {

    public:
			NetStdioEndPoint( Error *e ) : NetTcpEndPoint( e ) {}
			~NetStdioEndPoint();

	void		Listen( Error *e );
	void		ListenCheck( Error *e );
	int		CheaterCheck( const char *port );
	void		Unlisten();

	NetTransport *	Connect( Error *e );
	NetTransport *	Accept( Error *e );

	int		IsSingle() { return 1; }

    private:

	StrBuf		addr;

} ;

class NetStdioTransport : public NetTcpTransport {

    public:
			NetStdioTransport( int r, int t ) : NetTcpTransport( r )
			{ this->r = r; this->t = t; }
			~NetStdioTransport() { Close(); }

	void		Send( char *buffer, int length, Error *e );
	int		Receive( char *buffer, int length, Error *e );
	void		Close();
	int		GetBuffering();

	int		IsAlive() { return 1; }

    private:

	int		r;	// receive pipe
	int		t;	// send pipe

} ;
