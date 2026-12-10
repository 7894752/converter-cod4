/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * Rpc.cc - remote procedure service
 *
 * The general flow of the client/server protocol:
 *
 * 	The client sends a message containing the user's request to the 
 *	server and then dispatches, i.e. reads and executes requests from
 *	the server until the server sends the "release" message.
 *
 *	The server initially dispatches, i.e. reads and executes a
 *	request from the user.  The final act of the request should
 *	either be to release the client (send the "release" message), 
 *	or send a message to the client instructing it to invoke
 *	(eventually) another server request.  In the end, the final
 *	message sent to the client should be "release".
 */

# include <stdhdrs.h>

# include <debug.h>
# include <strbuf.h>
# include <strdict.h>
# include <strarray.h>
# include <strtable.h>
# include <error.h>
# include <errorlog.h>
# include <tracker.h>

# include <keepalive.h>
# include <netconnect.h>
# include <netbuffer.h>
# include <msgrpc.h>
# include <p4tags.h>

# include "rpc.h"
# include "rpcbuffer.h"
# include "rpctrans.h"
# include "rpcdispatch.h"
# include "rpcdebug.h"
# include "rpcservice.h"

RpcService::RpcService()
{
	// Initialize our members.

	dispatcher = new RpcDispatcher;
	protoSendBuffer = new RpcSendBuffer;
	endPoint = 0;
	openFlag = RPC_CONNECT;

	// Load up core dispatch routines
	Dispatcher( rpcServices );
}

RpcService::~RpcService()
{
	delete dispatcher;
	delete endPoint;
	delete protoSendBuffer;
}

void
RpcService::SetEndpoint( const char *addr, Error *e )
{
	delete endPoint;
	endPoint = NetEndPoint::Create( addr, e );
}

/*
 * RpcService::Dispatcher() - add another list of function to call on received RPC
 */

void		
RpcService::Dispatcher( const RpcDispatch *dispatch )
{
	dispatcher->Add( dispatch );
}

void
RpcService::Listen( Error *e )
{
	// initialize listen

	openFlag = RPC_LISTEN;
	endPoint->Listen( e );

	if( e->Test() )
	{
	    // Failed open -- clear open flag so connect bails, too.

	    e->Set( MsgRpc::Listen ) << endPoint->GetAddress();
	    openFlag = RPC_NOOPEN;
	    return;
	}
}

void
RpcService::ListenCheck( Error *e )
{
	endPoint->ListenCheck( e );
}

int
RpcService::CheaterCheck( const char *port )
{
	return endPoint->CheaterCheck( port );
}

void
RpcService::Unlisten()
{
	if( endPoint )
	    endPoint->Unlisten();
}

void
RpcService::SetProtocol( const char *var, const StrRef &value )
{
	protoSendBuffer->SetVar( StrRef( (char*)var ), value );
}

void
RpcService::SetProtocolV( const char *arg )
{
	StrBuf s;
	const char *p;

	if( p = strchr( arg, '=' ) )
	{
	    s.Set( arg, p - arg );
	    protoSendBuffer->SetVar( s, StrRef( (char *)p + 1 ) );
	}
	else
	{
	    protoSendBuffer->SetVar( StrRef( (char *)arg ), StrRef::Null() );
	}
}
int
RpcService::IsSingle()
{
	return endPoint ? endPoint->IsSingle() : 0;
}

/*
 * Rpc
 */

Rpc::Rpc( RpcService *s )
{
	service = s;

	sendBuffer = new RpcSendBuffer;
	recvBuffer = new RpcRecvBuffer;

	transport = 0;

	rpc_lo_mark = 700;
	rpc_hi_mark = 2000;
}

Rpc::~Rpc( void )
{
	Disconnect();

	delete sendBuffer;
	delete recvBuffer;
}

void
Rpc::Connect( Error *e )
{
	// Don't allow double connects.

	if( transport )
	{
	    e->Set( MsgRpc::Reconn );
	    return;
	}

	// If an operation fails, cruft can be left in the sendBuffer.
	// Since we may use this buffer over for the next connection, we
	// need to clear it now.

	sendBuffer->Clear();

	re.Clear();
	duplexFsend = 0;
	duplexFrecv = 0;
	duplexRsend = 0;
	duplexRrecv = 0;
	dispatchDepth = 0;
	endDispatch = 0;
	se.Clear();

	// Create the transport layer,
	// Cleanup code is in Disconnect().

	NetTransport *t;

	switch( service->openFlag )
	{
	case RPC_LISTEN:
	    t = service->endPoint->Accept( e );
	    break;

	case RPC_CONNECT:
	    t = service->endPoint->Connect( e );
	    break;

	default:
	    t = 0;
	    e->Set( MsgRpc::Unconn );
	}

	if( e->Test() )
	{
	    // connect errors leave send & receive errors
	    // so as to intercept Invoke() and Dispatch()

	    re = *e;
	    se = *e;
	    return;
	}

	// Pass transport onto the buffering routines.

	transport = new RpcTransport( t );

	if( e->Test() )
	    return;

	// Raise the hi mark to half the transport's buffering.

	int sz = transport->GetBuffering();

	if( DEBUG_FLOW )
	    printf( "trans buffer size %d\n", sz );

	int himark = sz / 2000 * 1000;

	if( himark > 16000 )
	    himark = 16000;

	if( rpc_hi_mark < himark )
	{
	    rpc_hi_mark = himark;

	    if( DEBUG_FLOW )
		printf( "hi_mark set to %d\n", himark );
	}

	// Send the protocol, if any.

	if( service->protoSendBuffer->GetBufferSize() )
	{
	    sendBuffer->CopyBuffer( service->protoSendBuffer );
	    Invoke( P4Tag::p_protocol );
	    transport->Flush( &se );
	}
}

void
Rpc::Disconnect()
{
	// Flush and close the transport.

	if( transport )
	{
	    if( !se.Test() )
		transport->Flush( &se );
	    transport->Close();
	    delete transport;
	    transport = 0;
	}
}

StrPtr *
Rpc::GetAddress( int raf_flags )
{
	return transport ? transport->GetAddress( raf_flags ) : 0;
}

StrPtr *
Rpc::GetPeerAddress( int raf_flags )
{
	return transport ? transport->GetPeerAddress( raf_flags ) : 0;
}

StrBuf *
Rpc::MakeVar( const char *var )
{
	return sendBuffer->MakeVar( StrRef( (char *)var ) );
}

void
Rpc::VSetVar( const StrPtr &var, const StrPtr &value )
{
	sendBuffer->SetVar( var, value );
}

void
Rpc::Release()
{
	Invoke( P4Tag::p_release );
}

void
Rpc::ReleaseFinal()
{
	Invoke( P4Tag::p_release2 );
}

StrPtr *
Rpc::VGetVar( const StrPtr &var )
{
	return recvBuffer->GetVar( var );
}

int
Rpc::VGetVarX( int x, StrRef &var, StrRef &val )
{
	return recvBuffer->GetVar( x, var, val );
}

StrPtr *
Rpc::GetArgi( int i )
{
	return i < recvBuffer->GetArgc() ? &recvBuffer->GetArgv()[i] : 0;
}

StrPtr *
Rpc::GetArgi( int i, Error *e )
{
	StrPtr *s = i < recvBuffer->GetArgc() ? &recvBuffer->GetArgv()[i] : 0;

	if( !s )
	    e->Set( MsgRpc::NoPoss );

	return s;
}

int
Rpc::GetArgc()
{
	return recvBuffer->GetArgc();
}

StrPtr *
Rpc::GetArgv()
{
	return recvBuffer->GetArgv();
}

void
Rpc::CopyVars()
{
	sendBuffer->CopyVars( recvBuffer );
}

KeepAlive *
Rpc::GetKeepAlive()
{
	return transport;
}

void
Rpc::SetBreak( KeepAlive *breakCallback )
{
	if( transport )
	    transport->SetBreak( breakCallback );
}

/*
 * Rpc::Invoke() - send a message, dispatching if pipe is too full
 * Rpc::InvokeDuplex() - send a message expected to generate data back
 * Rpc::InvokeDuplexRev() - same, data flowing back the other way
 * Rpc::InvokeOver() - send a message, flush all duplexed data
 * Rpc::FlushDuplex() - wait for all duplexed data to come back
 */

void
Rpc::Invoke( const char *opName )
{
	// If we're duplexing, keep metering

	if( duplexRrecv )
	    InvokeDuplex( opName );
	else
	    InvokeOne( opName );
}

void
Rpc::InvokeDuplex( const char *opName )
{
	int l = InvokeOne( opName );
	duplexFrecv += l;
	duplexFsend += l;
	Dispatch( DfDuplex, service->dispatcher );
}

void
Rpc::InvokeDuplexRev( const char *opName )
{
	// Meter it, but also turn on duplexRrecv so that all Invokes are
	// metered from now on.

	++duplexRrecv;
	++duplexRsend;
	InvokeDuplex( opName );
}

void
Rpc::FlushDuplex()
{
	// Flush1 forces flush2, so the counts go up one each

	duplexFrecv += 1;
	duplexFsend += 1;
	Dispatch( DfFlush, service->dispatcher );
}

void
Rpc::InvokeOver( const char *opName )
{
	int l = InvokeOne( opName );
	duplexFrecv += l;
	duplexFsend += l;
	Dispatch( DfOver, service->dispatcher );
}

int
Rpc::InvokeOne( const char *opName )
{
	// Don't pile errors

	if( se.Test() || re.Test() )
	{
	    sendBuffer->Clear();
	    return 0;
	}

	// Set func=opName variable.

	SetVar( "func", opName );

	// Tracking

	if( DEBUG_FUNCTION )
	    printf( "Rpc invoking %s\n", opName );

	// Send the buffer to peer

	transport->Send( sendBuffer->GetBuffer(), &se );

	if( se.Test() )
	    return 0;

	// Clear for next call.
	// Get size of buffer so we know how full the pipe is.

	int length = sendBuffer->GetBufferSize();

	sendBuffer->Clear();

	return length;
}

void
Rpc::GotFlushed()
{
	// A flush2 tells us what has arrived at the other end.

	StrPtr *fseq = GetVar( P4Tag::v_fseq );
	StrPtr *rseq = GetVar( P4Tag::v_rseq );

	if( fseq ) duplexFrecv -= fseq->Atoi();
	if( rseq ) duplexRrecv -= rseq->Atoi();
}

void
Rpc::Dispatch( DispatchFlag flag, RpcDispatcher *dispatcher )
{
	// Don't nest more than once: we only allow a
	// Dispatch()/InvokeDuplex()/FlushDuplex() combo.

	if( dispatchDepth > 1 )
	    return;

	++dispatchDepth;

	if( DEBUG_FLOW )
	    printf( ">>> Dispatch(%d) %d/%d %d/%d %d\n",
		dispatchDepth, duplexFsend, duplexFrecv,
		duplexRsend, duplexRrecv, flag );

	// Flushing means eveything goes.
	// Complete: lo = N/A, hi = N/A
	// Duplex: lo = LO, hi = HI
	// Flush: lo = 0, hi = 0
	// Over: lo = 0, hi = HI

	int loMark = flag == DfDuplex ? rpc_lo_mark : 0;
	int hiMark = flag != DfFlush ? rpc_hi_mark : 0;

	// Push the recvBuffer, in case we are nesting Dispatch().

	RpcRecvBuffer *savRecvBuffer = recvBuffer;
	recvBuffer = 0;

	// Receive (dispatching) until told to stop.

	while( !re.Test() && !endDispatch )
	{
	    // If more than loMark in pipe, send a marker.
	    // We flush always if Dispatch() called from FlushDuplex()
	    // or if Invoking from such a Dispatch().

	    if( duplexFsend > loMark && !se.Test() )
	    {
		// Send a flush1 through for metering flow control.

		if( DEBUG_FLOW )
		    printf( "Rpc flush %d bytes\n", duplexFsend );

		SetVar( P4Tag::v_himark, loMark ? hiMark : 0 );

		if( duplexFsend ) SetVar( P4Tag::v_fseq, duplexFsend );
		if( duplexRsend ) SetVar( P4Tag::v_rseq, duplexRsend );

		duplexFsend = 0;
		duplexRsend = 0;

		InvokeOne( P4Tag::p_flush1 );
	    }

	    // If top level Dispatch(), go forever.
	    // If 2nd level Dispatch(), get below hiMark.
	    // If flushing, go until all flush2's received.
	    // If error sending, go until receive error.

	    else if( flag == DfComplete ||
		     flag == DfDuplex && duplexFrecv > hiMark ||
		     flag == DfFlush && duplexFrecv ||
		     se.Test() )
	    {
		if( !recvBuffer )
		    recvBuffer = new RpcRecvBuffer;

		DispatchOne( dispatcher );
	    }
	    else break;
	}

	// Pop recvBuffer.

	delete recvBuffer;
	recvBuffer = savRecvBuffer;

	if( DEBUG_FLOW )
	    printf( "<<< Dispatch(%d) %d/%d %d/%d %d\n",
		dispatchDepth, duplexFsend, duplexFrecv,
		duplexRsend, duplexRrecv, flag );

	if( !--dispatchDepth )
	    endDispatch = 0;
}

void
Rpc::DispatchOne( RpcDispatcher *dispatcher )
{
	StrPtr *func;

	// Flush any data due the other end: we can't expect
	// anything if the other end is awaiting us!

	if( !se.Test() )
	    transport->Flush( &se );

	// Receive sender's buffer and then parse the variables out.

	int sz = transport->Receive( recvBuffer->GetBuffer(), &re );

	if( sz <= 0 )
	{
	    // EOF doesn't set re, so we will.

	    if( !re.Test() )
		re.Set( MsgRpc::Closed );

	    return;
	}

	recvBuffer->Parse();

	// Find the function to dispatch.  The protocol mandates that
	// this must be set: how else do we know what to do with the
	// buffer?

	func = GetVar( P4Tag::v_func, &re );

	if( re.Test() )
	    return;

	if( DEBUG_FUNCTION )
	    printf( "Rpc dispatch %s\n", func->Text() );

	// Find the registered function as given with 'func'.
	// If no such function is found, call 'funcHandler'.
	// If any error occurs, call 'errorHandler'.
	// If no 'errorHandler' just report the error and return.

	ue.Clear();

	const RpcDispatch *disp = dispatcher->Find( func->Text() );

	if( !disp && !( disp = dispatcher->Find( "funcHandler" ) ) )
	{
	    ue.Set( MsgRpc::UnReg ) << *func;
	    goto error;
	}

	// Invoke requested function.

	(*disp->function)( this, &ue );

	// If an error occurred, we'll call the caller's errorHandle
	// function.  If the error was fatal, we'll tack on some tracing
	// information.

	if( !ue.Test() )
	    return;

	if( ue.IsFatal() )
	    ue.Set( MsgRpc::Operat ) << disp->opName;

    error:
	// If a user error occurred, invoke errorHandler to deal with it.
	// In this case, the Error is acutally passed in to the dispatched
	// function, rather than being just an output parameter.

	if( disp = dispatcher->Find( "errorHandler" ) )
	{
	    (*disp->function)( this, &ue );
	    return;
	}

	ErrorLog::Report( &ue );
}

void
Rpc::StartCompression( Error *e )
{
	Invoke( P4Tag::p_compress1 );
	transport->SendCompression( e );
}

void
Rpc::GotSendCompressed( Error *e )
{
	transport->SendCompression( e );
}

void
Rpc::GotRecvCompressed( Error *e )
{
	transport->RecvCompression( e );
}

void
Rpc::FlushTransport()
{
	if( !se.Test() )
	    transport->Flush( &se );
}


