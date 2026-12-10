/*
 * Copyright 1995, 2001 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

# ifdef USE_EBCDIC
# define NEED_EBCDIC
# endif

# include <stdhdrs.h>

# include <strbuf.h>
# include <strdict.h>
# include <strops.h>
# include <strarray.h>
# include <strtable.h>
# include <error.h>
# include <mapapi.h>
# include <runcmd.h>
# include <handler.h>
# include <rpc.h>
# include <md5.h>
# include <mangle.h>
# include <i18napi.h>
# include <charcvt.h>
# include <transdict.h>
# include <debug.h>
# include <tunable.h>
# include <ignore.h>
# include <timer.h>
# include <progress.h>

# include <p4tags.h>

# include <filesys.h>
# include <pathsys.h>
# include <enviro.h>
# include <ticket.h>

# include "clientmerge.h"
# include "clientresolvea.h"
# include "clientuser.h"
# include <msgclient.h>
# include <msgsupp.h>
# include "clientservice.h"
# include "client.h"
# include "clientprog.h"

# define SSOMAXLENGTH 131072    // max sso message 128k

/*
 * ProgressHandle - progress indicator handle
 */


FileSysType 
LookupType( const StrPtr *type )
{
	if( !type ) return FST_TEXT;

	/*
	 * For types see DmtFileType::ClientPart() in dmtypes.h.
	 *
	 * For backward and forward compatibility the following bits 
	 * have be reserved (*type - '0'):
	 *
	 * 	0x01: generally text(0)/binary(1)
	 *	0x02: executable
	 *
	 * NB prior to 99.1 the 'unknowns' didn't acknowledge the
	 * exec bit, and were just plain files.
	 *
	 * NB 2000.2 appletext is no different from applefile: its
	 * sole purpose is to support 'diff -t' on applefile.
	 */

	// FileSysType - Can't do |'s on enums, so it's an int for now.

	int t;

	// fileType [ lineType [ uncompress ] ]

	int tf = 0;
	int tl = 0;
	int tu = 0;

	switch( type->Length() )
	{
	default:
	case 3: tu = StrOps::XtoO( (*type)[2] );
	case 2: tl = StrOps::XtoO( (*type)[1] );
	case 1: tf = StrOps::XtoO( (*type)[0] );
	case 0: /* nothing??? */;
	}

	// Map '[ uncompress ] fileType' into FileSysType.

	switch( ( tu << 4 ) | tf )
	{

	    // Normal.

	case 0x00: t = FST_TEXT;			break; 
	case 0x01: t = FST_BINARY;			break; 
	case 0x02: t = FST_TEXT 	| FST_M_EXEC; 	break; 
	case 0x03: t = FST_BINARY 	| FST_M_EXEC;	break; 
	case 0x04: t = FST_SYMLINK;			break;
	case 0x05: t = FST_RESOURCE;			break; 
	case 0x06: t = FST_SYMLINK 	| FST_M_EXEC;	break;	// disallowed
	case 0x07: t = FST_RESOURCE 	| FST_M_EXEC;	break;  // disallowed
	case 0x08: t = FST_UNICODE;			break;	// 2001.1
	case 0x09: t = FST_RTEXT;			break;	// 99.1
	case 0x0A: t = FST_UNICODE 	| FST_M_EXEC;	break;	// 2001.1
	case 0x0B: t = FST_RTEXT 	| FST_M_EXEC;	break;	// 99.1
	case 0x0C: t = FST_APPLETEXT;			break;	// 2000.2
	case 0x0D: t = FST_APPLEFILE;			break;	// 99.2 
	case 0x0E: t = FST_APPLETEXT 	| FST_M_EXEC;	break;	// 2000.2
	case 0x0F: t = FST_APPLEFILE 	| FST_M_EXEC;	break;	// 99.2 

	    // Uncompressing.

	case 0x11: t = FST_GUNZIP;			break;	// 2004.1
	case 0x13: t = FST_GUNZIP	| FST_M_EXEC;	break;	// 2004.1

	    // Stop-gap.

	default:   t = FST_BINARY;			break;

	}

	// And the lineType
	// 0x0 -> FST_L_LOCAL == 0, so don't bother.

	// If linetype already set,  don't | in the linetype bits.
	// 
	// The only way that linetype will be set after setting base
	// type is if FST_RTEXT has been selected (this is a binary file
	// being treated as text, usually for the purpose of diff/resolve).
	//
	// Note:  we can't overwrite the linetype because there is
	// a danger that we will write a file to the client workspace
	// with line-end translations,  but when submit happens it
	// will be treated as binary (adding extra characters to the
	// file stored by the server).

	if( !(t & FST_L_MASK) )
	{
	    switch( tl )
	    {
	    case 0x1: t |= FST_L_LF; break;
	    case 0x2: t |= FST_L_CR; break;
	    case 0x3: t |= FST_L_CRLF; break;
	    case 0x4: t |= FST_L_LFCRLF; break;
	    }
	}

	return FileSysType( t );
}

static FileSys *
File( Client *client, Error *e )
{
	StrPtr *clientPath = client->transfname->GetVar( "path", e );
	StrPtr *clientType = client->GetVar( "type" );

	if( e->Test() )
	    return 0;

	FileSys *f = client->GetUi()->File( LookupType( clientType ) );

	f->Set( *clientPath );

	return f;
}


/*
 * Client Service -- top half 
 */

void
Client::OutputError( Error *e )
{
	if( e->Test() )
	{
	    // Note error so we can adjust exit()
	    // Format and output

	    SetError();
	    GetUi()->HandleError( e );
	    e->Clear();
	}
}

// Client Service -- bottom half
// File support

// clientBailoutFile - called if handle is never deleted

void
clientOpenFile( Client *client, Error *e )
{
	ClientFile *f;

	client->NewHandler();
	StrPtr *clientPath = client->transfname->GetVar( "path", e );
	StrPtr *clientHandle = client->GetVar( "handle", e );
	StrPtr *modTime = client->GetVar( "time" );
	StrPtr *noclobber = client->GetVar( "noclobber" );
	StrPtr *perms = client->GetVar( "perms" );
	StrPtr *func = client->GetVar( "func", e );
	StrPtr *diffFlags = client->GetVar( "diffFlags" );

	if( e->Test() )
	{
	    if( !e->IsFatal() )
	    {
		f = new ClientFile( NULL );
		client->handles.Install( clientHandle, f, e );
		goto bail;
	    }
	    return;
	}

	// Create file object for writing.
	// Set binary/text/etc file type

	f = new ClientFile( File( client, e ) );

	// Create handle.
	// Toss file if we can't save handle.

	client->handles.Install( clientHandle, f, e );

	if( e->Test() )
	{
	    delete f;
	    return;
	}

	// Prepare write/diff, as appropriate.
	// Before 97.2, the default was to clobber files and there wasn't
	// a noclobber var, so now the lack of noclobber means clobber.
	// Clobbering means writing an already writeable file.

	if( *func == "client-OpenDiff" )
	{
	    // Set up to be a diff
	    // We save the real name as the altFile and
	    // replace the real name with a temp file.

	    f->isDiff = 1;
	    f->file->SetDeleteOnClose();
	    f->diffName.Set( *clientPath );

	    // Save diffFlags for diff operation.

	    if( diffFlags )
		f->diffFlags.Set( diffFlags );

	    // Make temp dir 

	    f->file->MakeGlobalTemp();
	}
	else
	{
	    // Handle noclobber.

	    int statFlags = f->file->Stat();

	    if( noclobber && ( statFlags & FSF_WRITEABLE ) )
	    {
		e->Set( MsgClient::ClobberFile ) << f->file->Name();
		goto bail;
	    }

	    // If the target file exists, we write a temp file and
	    // arrange for Close() to rename it into place.

	    if( ( statFlags & FSF_EXISTS ) && f->file->DoIndirectWrites() )
	    {
		f->indirectFile = f->file;

		f->file = client->GetUi()->File( f->file->GetType() );
		f->file->MakeLocalTemp( f->indirectFile->Name() );
		f->file->SetDeleteOnClose();
	    }
	    else if( statFlags & FSF_EXISTS )
	    {
		f->file->Chmod( FPM_RW, e );
		// Ignore chmod: we'll get error at open
		e->Clear();
	    }
	    else
	    {
		// create directory path when writing a (new file)
		// We do this after checking to see if the file
		// exists, because the fstat() of Stat() will
		// trigger the automounter, while the access() of
		// MkDir() will not (we think).

		f->file->MkDir( e );

		if( e->Test() )
		{
		    e->Set( MsgClient::MkDir ) << f->file->Name();
		    goto bail;
		}

		// If we are writing a file that doesn't exist,
		// we'll want to delete it if we fail to write it
		// fully.

		f->file->SetDeleteOnClose();
	    }

	    // Set closing permissions and mod time.
	    // Done after indirectFile shuffle.

	    if( perms && *perms == "rw" )
		f->file->Perms( FPM_RW );

	    if( modTime )
		f->file->ModTime( modTime );
	}

	// Actually open file

	f->file->Open( FOM_WRITE, e );

	// Character set translations
	f->file->Translator( client->fromTrans );

	// If anything went wrong, we mark the handle so that
	// the rest of the write protocol is honored (but ignored).

    bail:
	// Mark handle with any error
	// Report non-fatal error and clear it.

	f->SetError( e );
	client->OutputError( e );
}

void
clientWriteFile( Client *client, Error *e )
{
	StrPtr *clientHandle = client->GetVar( "handle", e );
	StrPtr *data = client->GetVar( "data", e );

	if( e->Test() )
	    return;

	// Get handle.

	ClientFile *f = (ClientFile *)client->handles.Get( clientHandle, e );

	if( e->Test() || f->IsError() )
	    return;

	// Write data.
	// On failure, mark handle with error.

# ifdef USE_EBCDIC
	// Translate back!
	if( !f->file->IsTextual() )
	    __etoa_l( data->Text(), data->Length() );
# endif

	f->file->Write( data, e );

	// Mark handle with any error
	// Report non-fatal error and clear it.

	f->SetError( e );
	client->OutputError( e );
}

void
clientCloseFile( Client *client, Error *e )
{
	StrPtr *clientHandle = client->GetVar( "handle", e );
	StrPtr *commit = client->GetVar( "commit" );

	if( e->Test() )
	    return;

	// Get handle.

	ClientFile *f = (ClientFile *)client->handles.Get( clientHandle, e );

	if( e->Test() )
	    return;

	// Close file, and then diff/rename as appropriate.

	if( f->file )
	    f->file->Close( e );

	if( e->Test() || f->IsError() )
	{
	    // nothing
	}
	else if( f->isDiff )
	{
	    FileSys *f2 = client->GetUi()->File( f->file->GetType() );
	    f2->Set( f->diffName );
	    client->GetUi()->Diff( f->file, f2, 0, f->diffFlags.Text(), e );
	    delete f2;
	}
	else if( !commit )
	{
	    // nothing
	}
	else if( f->indirectFile )
	{
	    // rename to actual target

	    f->file->Rename( f->indirectFile, e );

	    // If rename worked, no longer need to delete temp.

	    if( !e->Test() )
		f->file->ClearDeleteOnClose();
	}
	else
	{
	    // just close actual target
	    f->file->ClearDeleteOnClose();
	}

	// Handle remembers if any error occurred 
	// Report non-fatal error and clear it.

	f->SetError( e );
	client->OutputError( e );

	delete f;
}

void
clientDeleteFile( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *clientPath = client->transfname->GetVar( "path", e );
	StrPtr *clientType = client->GetVar( "type" );
	StrPtr *noclobber = client->GetVar( "noclobber" );
	StrPtr *clientHandle = client->GetVar( "handle" );
	StrPtr *rmdir = client->GetVar( "rmdir" );

	if( e->Test() && !e->IsFatal() )
	{
	    client->OutputError( e );
	    return;
	}

	FileSys *f = File( client, e );

	if( e->Test() )
	    return;

	// stat the file

	int stat = f->Stat();

	// Don't clobber poor file
	// noclobber, handle new to 99.1
	// be safe about clientHandle being set

	if( noclobber && clientHandle && ( stat & FSF_WRITEABLE ) )
	{
	    LastChance l;
	    client->handles.Install( clientHandle, &l, e );
	    l.SetError();

	    e->Set( MsgClient::ClobberFile ) << f->Name();
	    client->OutputError( e );
	    delete f;
	    return;
	}

	f->Unlink( e );

	// If unlink returned an error and the file existed before
	// the unlink attempt, then it failed.  Except it could be
	// an applefile, in that case one of the forks could have
	// been previously removed, if its applefile, stat it again.

	if( e->Test() && clientHandle && ( f->GetType() & FST_APPLEFILE ) )
	    stat = f->Stat();

	if( e->Test() && clientHandle && ( stat & FSF_EXISTS ) )
	{
	    LastChance l;
	    client->handles.Install( clientHandle, &l, e );
	    l.SetError();

	    client->OutputError( e );

	    // Some platforms change the file mode to writeable so that
	    // unlink can work, make sure thats changed back.

	    if( !( stat & FSF_WRITEABLE ) )
	        f->Chmod( FPM_RO, e );

	    delete f;
	    return;
	}

	// Clear unlink error of non-existent file.

	e->Clear();

	// ok, now zonk the directory, ignoring errors

	if( rmdir )
	    f->RmDir();

	delete f;
}

void
clientChmodFile( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *clientPath = client->transfname->GetVar( "path", e );
	StrPtr *perms = client->GetVar( "perms", e );
	StrPtr *clientType = client->GetVar( "type" );
	StrPtr *modTime = client->GetVar( "time" );

	if( e->Test() && !e->IsFatal() )
	{
	    client->OutputError( e );
	    return;
	}

	FileSys *f = File( client, e );

	if( e->Test() )
	    return;

	// Set mode and time.  Mode is sensitive to exec bit.
	// Don't try and set the time if the file is not writable.
	// If its not writeable then its time was not changed anyhow,
	// this also avoids an access error.
	//

	if( modTime && ( f->Stat() & FSF_WRITEABLE ) )
	{
	    f->ModTime( modTime );
	    f->ChmodTime( e );
	}

	if( !e->Test() )
	    f->Chmod( perms->Text(), e );

	delete f;

	// Report non-fatal error and clear it.

	client->OutputError( e );
}

/*
 * clientCheckFile() -- "inquire" about file, returning info to server
 *
 * This routine, for compatibility purposes, has several modes.
 *
 * 1.	If clientType is set, we know the type and we're checking to see
 *	if the file exists and (if digest is set) if the file has the same
 *	fingerprint.  We return this in "status" with a value of "missing",
 *	"exists", or "same".  This starts around version 1742.
 *
 * 2.	If clientType is unset, we're looking for the type of the file,
 *	and we'll return it in "type".  This is sort of overloaded, 'cause
 *	it can also get set with pseudo-types like "missing".  In this
 *	case, we use the "xfiles" protocol check to make sure we don't
 *	return something the server doesn't expect.
 *
 *	- files unset: return text, binary.
 * 	- files >= 0: also return xtext, xbinary.
 *	- files >= 1: also return symlink.
 *	- files >= 2; also return resource (mac resource file).  
 *	- files >= 3; also return ubinary
 *	- files >= 4; also return apple
 *
 *	If forceType is set, we'll use that in preference over what
 *	we've discovered.  We still check the file (to make sure they're
 *	not adding a directory, and so they get to right warning if
 *	they add an empty file), but we'll just override that back to
 *	the (typemap's) forceType.
 *
 * We map empty/missing/unreadable into forceType/"text".
 */

enum ctAction {
	OK, 	// use forceType/the discovered type
	ASS, 	// missing/unreadable/empty: assume it is forceType/text
	SUBST,	// server can't handle it: substitute altType
	CANT 	// just can't be added
};

/*
 * Handle the varieties of the protocol.
 */

const struct ctTable {

	FileSysType 	checkType;
	int		xlevel;
	ctAction	action[2];
	const char	*type;
	const char	*altType;

} checkTable[] = {

	FST_TEXT,	0, OK, OK,	"text", "text",
	FST_XTEXT,	0, SUBST, OK,	"xtext", "text",
	FST_BINARY,	0, OK, OK,	"binary", "binary",
	FST_XBINARY,	0, SUBST, OK,	"xbinary", "binary",
	FST_APPLEFILE,	4, SUBST, OK,	"apple", "binary",
	FST_XAPPLEFILE,	4, SUBST, OK,	"apple+x", "binary",
	FST_CBINARY,	3, SUBST, OK,	"ubinary", "binary",
	FST_SYMLINK,	1, CANT, OK,	"symlink", 0,
	FST_RESOURCE,	2, CANT, OK,	"resource", 0,
	FST_SPECIAL,	-1, CANT, CANT,	"special", 0,
	FST_DIRECTORY,	-1, CANT, CANT,	"directory", 0,
	FST_MISSING,	-1, ASS, ASS,	"missing", "text",
	FST_CANTTELL,	-1, ASS, ASS,	"unreadable", "text",
	FST_EMPTY,	-1, ASS, ASS,	"empty", "text",
	FST_UNICODE,	5, SUBST, OK,	"unicode", "text",
	FST_XUNICODE,	5, SUBST, OK,	"xunicode", "text",
	FST_TEXT,	0, OK, OK,	0, 0
} ;

void
clientCheckFile( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *clientPath = client->transfname->GetVar( "path", e );
	StrPtr *clientType = client->GetVar( "type" );
	StrPtr *forceType = client->GetVar( "forceType" );
	StrPtr *digest = client->GetVar( "digest" );
	StrPtr *confirm = client->GetVar( "confirm", e );

	if( e->Test() && !e->IsFatal() )
	{
	    client->OutputError( e );
	    return;
	}

	const char *status = "exists";
	const char *ntype = clientType ? clientType->Text() : "text";

	/*
	 * Behavior is split depending on whether clientType is set.
	 */

	if( clientType )
	{
	    /*
	     * If we do know the type, we want to know if it's missing.
	     * If it isn't missing and a digest is given, we want to know if
	     * it is the same.
	     */

	    FileSys *f = File( client, e );

	    if( e->Test() )
		return;

	    if( !( f->Stat() & FSF_EXISTS ) )
	    {
		status = "missing";
	    }
	    else if( digest )
	    {
		StrBuf localDigest;

		f->Translator( client->toTrans );

		f->Digest( &localDigest, e );

		if( !e->Test() && !localDigest.XCompare( *digest ) )
		    status = "same";

		// If we can't read the file (for some reason -- wrong type?)
		// we consider the files different.

		e->Clear();
	    }

	    delete f;
	}
	else
	{
	    /*
	     * If we don't know the type, that's what we're trying to find out.
	     *
	     * This mode (!clientType) is compatible with pre-1742 servers.
	     *
	     * Set type to binary, as OS2 won't even read binary chars
	     * from a file opened as text.
	     */

	    StrBuf msg;
	    const ctTable *c;

	    FileSys *f = client->GetUi()->File( FST_BINARY );
	    f->Set( *clientPath );
	    FileSysType t = f->CheckType();

	    for( c = checkTable; c->type; c++ )
		if( t == c->checkType )
		    break;

	    if( !c->type )
		c = checkTable;

	    switch( c->action[ client->protocolXfiles >= c->xlevel ] )
	    {
	    case OK:
		// Use the primary type
		ntype = forceType ? forceType->Text() : c->type;
		break;

	    case ASS:
		// Use the altType, saying we're assuming it
		ntype = forceType ? forceType->Text() : c->altType;
		msg << f->Name() << " - " << c->type << ", assuming " << ntype << ".";
		client->GetUi()->OutputInfo( 0, msg.Text() );
		break;

	    case SUBST:
		// Substitute altType for type
		ntype = c->altType;
		msg << f->Name() << " - using " << c->altType << " instead of " << c->type;
		client->GetUi()->OutputInfo( 0, msg.Text() );
		break;

	    case CANT:
		// Just can't do it
		msg << f->Name() << " - " << c->type << " file can't be added.";
		client->GetUi()->OutputInfo( 0, msg.Text() );
		client->SetError();
		delete f;
		return;
	    }

	    delete f;
	}

	// tell the server

	client->SetVar( "type", ntype );
	client->SetVar( "status", status );
	client->Confirm( confirm );

	// Report non-fatal error and clear it.

	client->OutputError( e );
}

// Integ support

void
clientOpenMerge( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *clientPath = client->transfname->GetVar( "path", e );
	StrPtr *clientHandle = client->GetVar( "handle", e );
	StrPtr *func = client->GetVar( "func", e );
	StrPtr *clientType = client->GetVar( "type" );
	StrPtr *showAll = client->GetVar( "showAll" );
	StrPtr *diffFlags = client->GetVar( "diffFlags" );
	StrPtr *noBase = client->GetVar( "noBase" );
	StrPtr *digest = client->GetVar( "digest" );

	if( e->Test() )
	{
	    if ( !e->IsFatal() )
		client->OutputError( e );
	    return;
	}

	// Create integrator
	// Note that noBase comes from pre-12354 servers.

	MergeType mt;

	if( !strcmp( func->Text(), "client-OpenMerge2" ) )
	    mt = CMT_BINARY;
	else if( noBase )
	    mt = CMT_2WAY;
	else
	    mt = CMT_3WAY;

	// Set binary/text/etc file type - mostly for exec bit

	FileSysType type = LookupType( clientType );
	ClientMerge *merge = ClientMerge::Create( client->GetUi(), type, mt );

	// Pass on showAll/diff flag.

	if( showAll )
	    merge->SetShowAll();

	if( diffFlags )
	    merge->SetDiffFlags( diffFlags );

	// Save digest for binary resolve, 2003.1 sends base digest.

	if( client->protocolServer >= 16 && digest )
	    merge->CopyDigest( digest, e );

	// Create handle
	// If that fails, we have to toss the integrator

	client->handles.Install( clientHandle, merge, e );

	if( e->Test() )
	{
	    delete merge;
	    return;
	}

	// Start integration.
	// If that fails, we mark the handle so the rest of the
	// protocol is honored (but ignored).

	// You would think these names should be translated
	// but not really... These names are used as markers
	// in the generation of merge files so we actually
	// want these in UTF-8 because the merge code will
	// translated them if the type is unicode.
	// If the file type is text then we do want these
	// translated...  This is really confusing...  Sorry...
	StrDict *usedict = client;
	if( ( type & FST_MASK ) != FST_UNICODE )
	    usedict = client->transfname;
	merge->SetNames( 
		usedict->GetVar( "baseName" ),
		usedict->GetVar( "theirName" ),
		usedict->GetVar( "yourName" ) );

	merge->Open( clientPath, e, client->fromTrans );

	// Mark handle with any error
	// Report non-fatal error and clear it.

	merge->SetError( e );
	client->OutputError( e );
}

void
clientWriteMerge( Client *client, Error *e )
{
	StrPtr *clientHandle = client->GetVar( "handle", e );
	StrPtr *data = client->GetVar( "data", e );
	StrPtr *bits = client->GetVar( "bits" );
	ClientMerge *merge;

	if( e->Test() )
	    return;

	// Get handle.

	merge = (ClientMerge *)client->handles.Get( clientHandle, e );

	if( e->Test() || merge->IsError() )
	    return;

	// Write data.

	merge->Write( data, bits, e );

	// Mark handle with any error
	// Report non-fatal error and clear it.

	merge->SetError( e );
	client->OutputError( e );
}

void
clientCloseMerge( Client *client, Error *e )
{
	StrPtr *clientHandle = client->GetVar( "handle", e );
	StrPtr *mergeConfirm = client->GetVar( "mergeConfirm" );
	StrPtr *mergeDecline = client->GetVar( "mergeDecline" );
	StrPtr *mergePerms = client->GetVar( "mergePerms" );
	StrPtr *mergeAuto = client->GetVar( "mergeAuto" );
	const StrPtr *resultDigest;
	ClientMerge *merge;
	int manualMerge = 0;

	if( e->Test() )
	    return;

	// Get handle.

	merge = (ClientMerge *)client->handles.Get( clientHandle, e );

	if( e->Test() )
	    return;

	// Close & resolve.

	merge->Close( e );

	// Mark handle with any error

	merge->SetError( e );

	// Accept or decline integration depending on what Resolve() said.

	// If mergeConfirm is null, it means sender detected error and
	// doesn't want us to proceed.

	if( merge->IsError() )
	{
	    mergeConfirm = mergeDecline;
	}
	else while( mergeConfirm )
	{
	    MergeStatus stat;

	    // Make user's file writeable for the duration of the resolve.
	    // We only do this if mergePerms is set for two reasons: 1) then
	    // we can be sure to revert the file to the proper perms below,
	    // 2) only servers which set mergePerms are smart enough to leave
	    // files opened for integ r/o to begin with.

	    if( mergePerms )
		merge->Chmod( "rw", e );

	    // Do automatic merge if requested.
	    // 'auto' means skip conflicts.
	    // 'force' means accept conflicts.

	    if( mergeAuto && *mergeAuto == "safe" )
	    {
		stat = merge->AutoResolve( CMF_SAFE );
	    }
	    else if( mergeAuto && *mergeAuto == "force" )
	    {
		stat = merge->AutoResolve( CMF_FORCE );
	    }
	    else if( mergeAuto && *mergeAuto == "auto" )
	    {
		stat = merge->AutoResolve( CMF_AUTO );
	    }
	    else // manual merge
	    {
		stat = (MergeStatus)client->GetUi()->Resolve( merge, e );
	        manualMerge = 1;
	    }

	    // server2 < 11 can't take CMS_EDIT.

	    if( stat == CMS_EDIT && client->protocolServer < 11 )
		stat = CMS_MERGED;

	    // Formulate response to server according to user's action.
	    // If the target file was updated

	    switch( stat )
	    {
	    case CMS_QUIT:	// user wants to quit
		mergeConfirm = mergeDecline;
		break;

	    case CMS_SKIP:	// skip the integration record
		mergeConfirm = mergeDecline;
		break;

	    case CMS_MERGED: // accepted merged theirs and yours
		client->SetVar( "mergeHow", "merged" );
		break;

	    case CMS_EDIT: // accepted edited merge
		client->SetVar( "mergeHow", "edit" );
		break;

	    case CMS_THEIRS: // accepted theirs
		client->SetVar( "mergeHow", "theirs" );
		break;
	    case CMS_YOURS:	// accepted yours
		client->SetVar( "mergeHow", "yours" );
		break;
	    }

	    // Move selected file into position

	    if( !e->Test() )
		merge->Select( stat, e );

	    // Rename could fail because yours file is busy, retry

	    if( e->Test() && manualMerge && mergeConfirm != mergeDecline )
	    {
	        client->RemoveVar( "mergeHow" );
	        client->OutputError( e );
	        e->Clear();
	        continue;
	    }

	    // Revert permissions

	    if( !e->Test() && mergePerms )
		merge->Chmod( mergePerms->Text(), e );

	    // bail if errors in select or chmod

	    if( e->Test() )
		mergeConfirm = mergeDecline;

	    break;
	}

	// Confirm resolve.

	if( mergeConfirm )
	    client->Confirm( mergeConfirm );

	// Handle remembers if any error occurred 
	// Report non-fatal error and clear it.

	merge->SetError( e );
	client->OutputError( e );

	delete merge;
}

void
clientSendFile( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *clientPath = client->transfname->GetVar( "path", e );
	StrPtr *clientType = client->GetVar( "type" );
	StrPtr *perms = client->GetVar( "perms" );
	StrPtr *handle = client->GetVar( "handle", e );
	StrPtr *open = client->GetVar( "open", e );
	StrPtr *write = client->GetVar( "write", e );
	StrPtr *confirm = client->GetVar( "confirm", e );
	StrPtr *decline = client->GetVar( "decline", e );

	if( e->Test() && !e->IsFatal() )
	{
	    client->OutputError( e );
	    return;
	}

	FileSys *f = File( client, e );

	if( e->Test() )
	    return;

	// 2000.1 started sending modTime
	// 2003.2 wants a digest

	int modTime = f->StatModTime();
	int sendDigest = ( client->protocolServer >= 17 );

	StrBuf digest;
	MD5 md5;

	// pre-2003.2 server, send modTime on open

	if( modTime && !sendDigest )
	    client->SetVar( "time", modTime );

	// Send open (with modTime)

	client->Confirm( open );

	// open source file
	// This must happen after Confirm(), lest 'submit' has a fit.

	f->Open( FOM_READ, e );

	if( e->Test() )
	    goto bail;

	f->Translator( client->toTrans );

	// send data, as long as no rpc error

	while( !client->Dropped() )
	{
		StrBuf *bu = client->MakeVar( "data" );
		char *b = bu->Alloc( FileBufferSize );
		int l = f->Read( b, FileBufferSize, e );

		if( e->Test() )
		{
		    bu->SetEnd( b );
		    break;
		}

		bu->SetEnd( b + l );

		if( !l )
		    break;

		if( sendDigest )
		    md5.Update( StrRef( b, l) );

		client->SetVar( "handle", handle );
		client->Invoke( write->Text() );
	}

	f->Close( e );

	// Chmod according to perms.
	// 2000.1 server does this to avoid a separate
	// client-ChmodFile call.

	if( !e->Test() && perms )
	    f->Chmod( perms->Text(), e );

    bail:
	// close it down
	// On any failure we'll send the decline so that the server
	// knows something went wrong.

	delete f;

	if( sendDigest )
	{
	    // 2003.2 server, send digest and modTime together

	    md5.Final( digest );
	    client->SetVar( "digest", &digest );

	    if( modTime )
	        client->SetVar( "time", modTime );
	}

	client->Confirm( e->Test() ? decline : confirm );

	// Report non-fatal error and clear it.

	client->OutputError( e );
}

// Spec support

void
clientEditData( Client *client, Error *e )
{
	StrPtr *spec = client->GetVar( "data", e );
	StrPtr *confirm = client->GetVar( "confirm" );
	StrPtr *decline = client->GetVar( "decline" );
	StrPtr *compare = client->GetVar( "compare" );
	StrBuf newSpec;

	if( e->Test() )
	    return;

	FileSys *f = FileSys::CreateGlobalTemp( FST_UNICODE );

	if( confirm )
	    f->Perms( FPM_RW );

	/* Set different translators between write/read */
	f->Translator( client->fromTransDialog );

	if( !e->Test() )	f->WriteFile( spec, e );
	if( !e->Test() )	client->GetUi()->Edit( f, e );

	f->Translator( client->toTransDialog );

	if( !e->Test() )	f->ReadFile( &newSpec, e );

	delete f;

	if( e->Test() )
	    confirm = decline;

	// send the confirmation

	if( confirm )
	{
	    // If asked to compare old vs new, do so.

	    if( compare )
		client->SetVar( "compare", newSpec == *spec ? "same" : "diff" );

	    client->SetVar( "data", &newSpec );

	    client->Confirm( confirm );
	}

	// Report non-fatal error and clear it.

	client->OutputError( e );
}

void
clientInputData( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *confirm = client->GetVar( "confirm", e );
	StrBuf newSpec;

	client->GetUi()->InputData( &newSpec, e );

	// send the confirmation

	client->translated->SetVar( "data", &newSpec );

	client->Confirm( confirm );
}


//
// clientPrompt
// clientErrorPause
// clientHandleError
// clientOutputError
// clientOutputText
// clientOutputInfo
// clientOutputData
// 

void
clientScanDir( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *dir = client->transfname->GetVar( P4Tag::v_dir, e );
	StrPtr *confirm = client->GetVar( P4Tag::v_confirm, e );

	if( e->Test() )
	{
	    if( !e->IsFatal() )
		client->OutputError( e );
	    return;
	}

	// Scan the directory

	FileSys *f = FileSys::Create( FST_BINARY );
	f->Set( *dir );

	StrArray *files = f->ScanDir( e );

	if( e->Test() )
	{
	    delete f;
	    client->OutputError( e );
	    client->Confirm( confirm );
	    return;
	}

	// Tell the server about each directory and file

	files->Sort( 0 );

	PathSys *p = PathSys::Create();

	for( int i = 0; i < files->Count(); i++ )
	{
	    p->SetLocal( *dir, *files->Get( i ) );
	    f->Set( *p );

	    int stat = f->Stat();

	    if( stat & FSF_DIRECTORY )
		client->SetVar( P4Tag::v_dir, files->Get( i ) );
	    else if( stat & FSF_EXISTS )
		client->SetVar( P4Tag::v_file, files->Get( i ) );
	}

	delete p;
	delete files;
	delete f;

	client->Confirm( confirm );
}

void
clientPrompt( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *data = client->translated->GetVar( "data", e );
	StrPtr *confirm = client->GetVar( "confirm", e );
	StrPtr *truncate = client->GetVar( "truncate" );
	StrPtr *noecho = client->GetVar( "noecho" );
	StrPtr *digest = client->GetVar( "digest" );
	StrPtr *mangle = client->GetVar( "mangle" );
	StrPtr *user = client->GetVar( "user" );
	StrBuf resp;

	if( e->Test() )
	{
	    if ( !e->IsFatal() )
		client->OutputError( e );
	    return;
	}

	client->GetUi()->Prompt( *data, resp, noecho != 0, e );

	if( e->Test() )
	    return;

	// if digest set, we'll send the md5 of the response
	// otherwise, we'll send the raw thing.
	// The server accepts an md5 of the password in leiu
	// of the actual thing.

	// New to 2003.2:
	//
	// Depending on the server security level the server can
	// set the mangle variable to indicate that the return value
	// should be encrypted and not hashed.
	//
	// For added security when asked for the old password the
	// digest string will now contain a token which the password
	// md5 should be md5'd with.
	// 
	// Currently unicode clients will not be able to have their
	// password complexity checked.  Because of limitations on the
	// mangle algorithm input to digest or mangle will be truncated
	// to 16 characters.
	// 
	// note: scrambling the ticket does not provide robust security.
	// Sites with strong security requirement should use SSL support
	// added in 2012.1

	if( ( mangle || digest ) && resp.Length() )
	{
	    MD5 md5;
# ifdef USE_EBCDIC
	    __etoa_l( data->Text(), data->Length() );
	    __etoa_l( resp.Text(), resp.Length() );
# endif
	    if( client != client->translated )
	    {
		int newl = 0;
		const char *t = ((TransDict *)client->translated)->ToCvt()->
		    FastCvt( resp.Text(), resp.Length(), &newl );
		if (t)
		    resp.Set(t, newl);
	    }

	    // truncate to 16 characters

	    if( truncate && resp.Length() > 16 )
	        resp.SetLength( 16 );

	    if( digest )
	    {
	        md5.Update( resp );
	        md5.Final( resp );
#ifdef USE_EBCDIC
		// Back to ascii for redigestion.
		__etoa_l( resp.Text(), resp.Length() );
#endif

	        // 2003.2 server will send a hashed token to avoid
	        // putting on the wire a string that can be used by
	        // an old client to authenticate.

	        if( digest->Length() )
	        {
	            MD5 md5;

#ifdef USE_EBCDIC
		    // To ASCII for digesting
		    __etoa_l( digest->Text(), digest->Length() );
#endif
	            md5.Update( resp );
	            md5.Update( *digest );
	            md5.Final( resp );
#ifdef USE_EBCDIC
		    // XXX: The digest is in ASCII, but when it gets sent back 
		    // to the server, we need it in EBCDIC so that the RPC 
		    // layer can convert it back to ASCII.
		    __atoe_l( digest->Text(), digest->Length() );
#endif
	        }

	        client->SetVar( "data", resp );
	    }
	    else
	    {
	        // Create a key which the server can duplicate to unmangle
	        // the password:

	        Mangle m;
	        StrBuf key;                
	        StrPtr *data = &resp;

#ifdef USE_EBCDIC
		__etoa_l( mangle->Text(), mangle->Length() );
		__etoa_l( user->Text(), user->Length() );
#endif
	        md5.Update( *mangle );               
		md5.Update( *user );     

#ifdef USE_EBCDIC
		__atoe_l( mangle->Text(), mangle->Length() );
		__atoe_l( user->Text(), user->Length() );
#endif
		md5.Final( key );                    
#ifdef USE_EBCDIC
		__etoa_l( key.Text(), key.Length() );
#endif
	        mangle = &key;

	        m.In( *data, *mangle, key, e );     

	        if( e->Test() )
	            return;

	        client->SetVar( "data", key );
	    }
	}
	else
	{
	    client->translated->SetVar( "data", resp );
	}

	client->Confirm( confirm );
}

void
clientErrorPause( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *data = client->translated->GetVar( "data", e );

	if( e->Test() )
	    return;

	client->GetUi()->ErrorPause( data->Text(), e );
}

void
clientHandleError( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *data = client->translated->GetVar( "data", e );

	if( e->Test() )
	{
	    if ( !e->IsFatal() )
		client->OutputError( e );
	    return;
	}

	// Unmarshall error object

	Error rcvErr;

	rcvErr.UnMarshall0( *data );

	if( rcvErr.IsError() )
	    client->SetError();

	client->GetUi()->HandleError( &rcvErr );
}

void
clientMessage( Client *client, Error *e )
{
	client->NewHandler();

	/* Unpack the error and hand it to the user. */

	Error rcvErr;
	StrDict *errorDict = client;
	if( client != client->translated )
	{
	    errorDict = ((TransDict *)client->translated)
		->CreateErrorOutputDict();
	}
	rcvErr.UnMarshall1( *errorDict );

	if( rcvErr.IsError() )
	    client->SetError();

	client->GetUi()->Message( &rcvErr );

	if( errorDict != client )
	    delete errorDict;
}

void
clientOutputError( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *data = client->translated->GetVar( "data", e );
	StrPtr *warn = client->GetVar( "warning" );

	// Note error so we can adjust exit()

	if( !warn )
	    client->SetError();

	if( e->Test() )
	{
	    if ( !e->IsFatal() )
		client->OutputError( e );
	    return;
	}

	client->GetUi()->OutputError( data->Text() );
}

void
clientOutputInfo( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *data = client->translated->GetVar( "data", e );
	StrPtr *level = client->GetVar( "level" );
	int lev = level ? *level->Text() : '0';

	if( e->Test() )
	{
	    if ( !e->IsFatal() )
		client->OutputError( e );
	    return;
	}

	client->GetUi()->OutputInfo( lev, data->Text() );
}

void
clientOutputText( Client *client, Error *e )
{
	client->NewHandler();
	StrPtr *trans = client->GetVar( "trans" );
	StrPtr *data;

	if ( trans && *trans == "no" )
	    data = client->GetVar( "data", e );
        else
	    data = client->translated->GetVar( "data", e );

	if( e->Test() )
	{
	    if ( !e->IsFatal() )
		client->OutputError( e );
	    return;
	}

	client->GetUi()->OutputText( data->Text(), data->Length() );
}

void
clientOutputBinary( Client *client, Error *e )
{
	StrPtr *data = client->GetVar( "data", e );

	if( e->Test() )
	    return;

	client->GetUi()->OutputBinary( data->Text(), data->Length() );
}


//
// clientFstatInfo
//

void
clientFstatInfo( Client *client, Error *e )
{
	// Rpc has a StrDict interface

	client->NewHandler();
	// XXX hmmm... since we potentially have different translations
	// which one should we choose
	client->GetUi()->OutputStat( client->translated );
}

//
// clientAck
//

void
clientAck( Client *client, Error *e )
{
	StrPtr *confirm = client->GetVar( "confirm", e );
	StrPtr *decline = client->GetVar( "decline" );
	StrPtr *handle = client->GetVar( "handle" ); 

	if( e->Test() )
	    return;

	// Ack decline if handle indicates failure.
	// Ack confirm if no handle or handle shows success.

	if( handle && client->handles.AnyErrors( handle ) )
	    confirm = decline;

	if( confirm )
	    client->Confirm( confirm );
}

#line 1605
//
// clientCrypto - encrypt the string with the user's password
//

void
clientCrypto( Client *client, Error *e )
{
	StrPtr *confirm = client->GetVar( "confirm", e );
	StrPtr *token = client->GetVar( "token", e );
	StrPtr *truncate = client->GetVar( "truncate" );

	if( e->Test() )
	    return;

	// If no password, just send back an empty string
	// If a password, send the digest of the token and digested password.
	// Yes, the password itself must be digested first.

	StrBuf result;
	const StrPtr &password = client->GetPassword();

	if( password.Length() )
	{
	    // Digest of password
	    // If password already digested, use it straight.

	    result = password;

	    if( password.Length() != 32 )
	    {
		MD5 md5;

		if( client != client->translated )
		{
		    int newl = 0;
		    const char *t = ((TransDict *)client->translated)->
			ToCvt()->FastCvt( result.Text(),
					  result.Length(), &newl );
		    if (t)
			result.Set(t, newl);
		}
		else
		{
		    // New to 2003.2, truncate password to 16 characters,
		    // if password was strength checked.

		    if( truncate && result.Length() > 16 )
		        result.SetLength( 16 );
		}

		md5.Update( result );
		md5.Final( result );
	    }

	    // Digest of token and digested password.

	    {
		MD5 md5;

		md5.Update( *token );
		md5.Update( result );
		md5.Final( result );
	    }
	}

	client->SetVar( "token", &result );
	client->Invoke( confirm->Text() );
}

//
// clientSetPassword - set the password on the client
//

void
clientSetPassword( Client *client, Error *e )
{
	StrPtr *data = client->GetVar( "data", e );

	if( e->Test() )
	    return;

	// Set the password

	client->SetPassword( data->Text() );

	// In 2003.2 the new command 'p4 login' also calls
	// SetPassword,  check to see if v_data2 has been set
	// to show that this is a callback from 'login' and
	// not password.

	StrPtr *data2 = client->GetVar( "data2" );

	// In 2004.1 'p4 login' will also send the username along
	// this is required when a user is impersonating another
	// through the P4USER or -u options.  Since this has come
	// from the server and is used as a key to replace/delete
	// a ticket in the ticketfile, we must translate it.

	StrPtr *user = client->translated->GetVar( "user" );

	// Its possible they have a 3.2 server and 4.1 client, instead
	// of spitting out the instructions on how to set configuration
	// environment we use "******" to represent any user.

	StrRef userWild( "******" );

	if( !user )
	    user = &userWild;

	Ticket *t = new Ticket;

	if( data2 && !strcmp( data2->Text(), "login" ) )
	{
	    t->ReplaceTicket( client->GetPort(), *user, *data, e );
	}
	else if( data2 && !strcmp( data2->Text(), "logout" ) )
	{
	    t->DeleteTicket( client->GetPort(), *user, e );
	}
	else
	{
	    // Pre 2004.1 server,  still support windows registry
	    // stuff - (this does nothing on UNIX).

	    client->DefinePassword( data->Text(), e );

	    // Zap any registry errors
	    e->Clear();
	}

	delete t;
}

//
// clientProtocol - handle server's 'protocol' message
//

void
clientProtocol( Client *client, Error *e )
{
	StrPtr *s;

	if( s = client->GetVar( P4Tag::v_xfiles ) )
	    client->protocolXfiles = s->Atoi();

	if( ( s = client->GetVar( P4Tag::v_server2 ) ) || 
	    ( s = client->GetVar( P4Tag::v_server ) ) )
	    client->protocolServer = s->Atoi();

	if( s = client->GetVar( P4Tag::v_security ) ) 
	    client->protocolSecurity = s->Atoi();

	client->protocolNocase = client->GetVar( P4Tag::v_nocase ) != 0;

}

//
// clientFatalError - handle protocol errors
// called when above functions return prematurely.
//

void
clientFatalError( Client *client, Error *e )
{
	// add our "fatal error" message
	// Note error so we can adjust exit()
	// Output it via the UI
	// release ourselves from Dispatch()
	// XXX Woe be to tagged calls: not thought through!

	e->Set( MsgClient::Fatal );
	client->SetError();
	client->GetUi()->HandleError( e );
	client->GotReleased();
}


/*
 * clientDispatch - dispatch table
 */

const RpcDispatch clientDispatch[] = {
	P4Tag::c_OpenFile,	RpcCallback(clientOpenFile),
	P4Tag::c_OpenDiff,	RpcCallback(clientOpenFile),
	P4Tag::c_WriteFile,	RpcCallback(clientWriteFile),
	P4Tag::c_WriteDiff,	RpcCallback(clientWriteFile),
	P4Tag::c_CloseFile,	RpcCallback(clientCloseFile),
	P4Tag::c_CloseDiff,	RpcCallback(clientCloseFile),

	P4Tag::c_DeleteFile,	RpcCallback(clientDeleteFile),
	P4Tag::c_ChmodFile,	RpcCallback(clientChmodFile),
	P4Tag::c_CheckFile,	RpcCallback(clientCheckFile),

	P4Tag::c_OpenMerge2,	RpcCallback(clientOpenMerge),
	P4Tag::c_OpenMerge3,	RpcCallback(clientOpenMerge),
	P4Tag::c_WriteMerge,	RpcCallback(clientWriteMerge),
	P4Tag::c_CloseMerge,	RpcCallback(clientCloseMerge),

	P4Tag::c_SendFile,	RpcCallback(clientSendFile),
	P4Tag::c_EditData,	RpcCallback(clientEditData),
	P4Tag::c_InputData,	RpcCallback(clientInputData),
	P4Tag::c_ScanDir,	RpcCallback(clientScanDir),

	P4Tag::c_Prompt,	RpcCallback(clientPrompt),
	P4Tag::c_ErrorPause,	RpcCallback(clientErrorPause),
	P4Tag::c_HandleError,	RpcCallback(clientHandleError),
	P4Tag::c_Message,	RpcCallback(clientMessage),
	P4Tag::c_OutputError,	RpcCallback(clientOutputError),
	P4Tag::c_OutputInfo,	RpcCallback(clientOutputInfo),
	P4Tag::c_OutputData,	RpcCallback(clientOutputInfo),
	P4Tag::c_OutputText,	RpcCallback(clientOutputText),
	P4Tag::c_OutputBinary,	RpcCallback(clientOutputBinary),
	P4Tag::c_FstatInfo,	RpcCallback(clientFstatInfo),

	P4Tag::c_Ack,		RpcCallback(clientAck),

	P4Tag::c_Crypto,	RpcCallback(clientCrypto),
	P4Tag::c_SetPassword,	RpcCallback(clientSetPassword),

	P4Tag::p_protocol,	RpcCallback(clientProtocol),
	"errorHandler",	RpcCallback(clientFatalError),

	0, 0
} ;
