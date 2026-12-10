/*
 * Copyright 1995, 2002 Perforce Software.  All rights reserved.
 */

/*
 * Error.cc - accumulate and report layered errors
 *
 * This module containts the manipulation of Error, mostly wrappers
 * of methods to the private ErrorPrivate, which are are managed in 
 * erroritms.cc.
 */

# include <stdhdrs.h>
# include <strbuf.h>
# include <strdict.h>
# include <strtable.h>
# include <strops.h>
# include <error.h>
# include <errorpvt.h>

const char *
Error::severityText[] = { "empty", "info", "warning", "error", "error" };

/*
 * Error::Error() - cheaply initialize error struct 
 *
 * Note that setting severity = E_EMPTY is all that is needed
 * to indicate no error.  Things get initialized when severity
 * gets upgraded.
 */

Error::~Error()
{
	delete ep;
}

/*
 * Error::Get() - get an individual Error item
 */

ErrorId *
Error::GetId( int i ) const
{
	return !ep || i < 0 || i >= ep->errorCount ? 0 : &ep->ids[i];
}

/*
 * ErrorPrivate::VSetVar() - set a variable: store name and value in varbuf
 */

void
ErrorPrivate::AddVar( const StrPtr &var, const StrPtr &val )
{
	if( varCount == ErrorVarMax )
	    --varCount;

	Var &v = vars[ varCount++ ];

	v.name = var;
	v.valueOffset = varbuf.Length();
	v.valueLength = val.Length();
	varbuf.Extend( val.Text(), val.Length() );
}

/*
 * Error::Fmt() - format an error message
 *
 * Error messages are already formatted by Set() and <<.
 */

void
Error::Fmt( StrBuf &buf, int opts ) const
{
	if( !severity )
	    return;

	if( !IsInfo() ) 
	    buf.Clear();

	StrRef lfmt;
	StrPtr *l = 0;

	if( !( opts & EF_NOXLATE ) )
	{
	    lfmt.Set( "lfmt", 4 );
	    l = &lfmt;
	}

	for( int i = ep->errorCount; i-- > 0; )
	{
	    if( opts & EF_INDENT ) buf.Append( "\t", 1 );

	    StrPtr *s;
	    StrRef fmt;

	    if( !l || !( s = ep->whichDict->GetVar( *l, i ) ) )
	    {
		fmt.Set( (char *)ep->ids[i].fmt );
		s = &fmt;
	    }

	    StrOps::Expand2( buf, *s, *ep->whichDict ); 

	    // Always insert; sometimes append

	    if( i || opts & EF_NEWLINE )
		buf.Append( "\n", 1 );
	}
}

/*
 * Errorpvt.cc - private data for Error object
 */

ErrorPrivate::ErrorPrivate()
{
}

ErrorPrivate::~ErrorPrivate()
{
}

void
ErrorPrivate::operator =( const ErrorPrivate &s )
{
	// Simple parts

	varCount = s.varCount;
	errorCount = s.errorCount;

	// Variables: copy their storage and index.

	marshall = s.marshall;
	whichDict = this;
	varbuf = s.varbuf;
	walk = 0;

	for( int i = 0; i < varCount; i++ )
	    vars[i] = s.vars[i];

	// Copy ids over.

	for( int i = 0; i < errorCount; i++ )
	    ids[i] = s.ids[i];
}

/*
 * ErrorPrivate::SetArg() - provide formatting parameters
 */

void
ErrorPrivate::SetArg( const StrPtr &arg )
{
	/* If we've already finished walking the fmt string */
	/* we can't really format any more parameters. */

	if( !walk )
	    return;

	/* Loop past %%'s looing for %param% */

	while( ( walk = strchr( walk, '%' ) ) && *++walk == '%' )
	    ++walk;

	// No more %?s

	if( !walk )
	    return;

	/* The %parameter% name is in the fmt string. */
	/* Just bail if there is no ending %. */

	const char *p;
	if( !( p = strchr( walk, '%' ) ) )
	    return;

	AddVar( StrRef( walk, p - walk ), arg );

	walk = p + 1;
}

void
ErrorPrivate::Dump()
{
	int i;
	StrRef r, l;

	printf( "\tCount %d\n", errorCount );

	for( i = 0; i < errorCount; i++ )
	{
	    printf( "\t\t%d: %d (sub %d sys %d gen %d args %d sev %d code %d)\n",
		i,
		ids[i].code,
		ids[i].SubCode(),
		ids[i].Subsystem(),
		ids[i].Generic(),
		ids[i].ArgCount(),
		ids[i].Severity(),
		ids[i].UniqueCode() );
	    printf( "\t\t%d: %s\n", i, ids[i].fmt );
	}

	for( i = 0; GetVar( i, r, l ); i++ )
	{
	    // For null termination
	    StrBuf r1, l1;
	    r1 = r; l1 = l;
	    printf( "\t\t%s = %s\n", r1.Text(), l1.Text() );
	}
}

/*
 * Error::=() - copy an Error struct, piece by piece
 */

void
Error::operator =( const Error &s )
{
	// Only severity needed if empty

	severity = s.severity;

	if( severity == E_EMPTY )
	    return;

	// Copy underbelly.

	if( !ep )
	    ep = new ErrorPrivate;

	generic = s.generic;
	*ep = *s.ep;
}

/*
 * Error::Set() - add an error message into an Error struct
 */

Error &		
Error::Set( const ErrorId &id )
{ 
	/* First access?  Set private. */

	if( !ep )
	    ep = new ErrorPrivate;

	/* First error?  Clear things out */

	if( severity == E_EMPTY )
	    ep->Clear();

	/* If error more severe that previous, save severity & generic */

	ErrorSeverity s = (ErrorSeverity)id.Severity();

	if( s >= severity )
	{
	    severity = s;
	    generic = id.Generic();
	}

	/* Now prepare the error message for formatting. */

	ep->Set( id );

	return *this;
}

Error &
Error::operator <<( const StrPtr &arg )
{
	ep->SetArg( arg );
	return *this;
}

Error &
Error::operator <<( const char *arg )
{
	StrRef s;
	s.Set( (char *)arg );
	ep->SetArg( s );
	return *this;
}

Error &
Error::operator <<( const StrPtr *arg )
{
	ep->SetArg( *arg );
	return *this;
}

Error &
Error::operator <<( int arg )
{
	ep->SetArg( StrNum( arg ) );
	return *this;
}

/*
 * ErrorPrivate::VGetVar() - look up a variable by name
 */

StrPtr *
ErrorPrivate::VGetVar( const StrPtr &var )
{
	for( int i = 0; i < varCount; i++ )
	{
	    Var &v = vars[i];

	    if( var.Length() == v.name.Length() &&
	        !memcmp( v.name.Text(), var.Text(), var.Length() ) )
	    {
		value.Set( varbuf.Text() + v.valueOffset, v.valueLength );
		return &value;
	    }
	}

	return 0;
}

int
ErrorPrivate::VGetVarX( int x, StrRef &var, StrRef &val )
{
	if( x < 0 || x >= varCount )
	    return 0;

	Var &v = vars[x];

	var = v.name;
	val.Set( varbuf.Text() + v.valueOffset, v.valueLength );
	return 1;
}

/*
 * Error::Dump()
 */

void
Error::Dump( const char *trace )
{
	printf( "Error %s %p\n", trace, this );
	printf( "\tSeverity %d (%s)\n", severity, FmtSeverity() );

	if( severity == E_EMPTY )
	    return;

	printf( "\tGeneric %d\n", generic );

	ep->Dump();
}
