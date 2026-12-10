/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * errorlog.cc - report layered errors
 */

# define NEED_FLOCK
# include <stdhdrs.h>

# include <strbuf.h>
# include <error.h>
# include <errorlog.h>
# include <lockfile.h>

Error AssertError;

const char *ErrorLog::errorTag = "Error";
int ErrorLog::useSyslog = 0;
void *ErrorLog::errorLog = 0;

void
ErrorLog::Abort( const Error *e )
{
	if( !e->Test() )
	    return;

	Report( e );
	exit( -1 );
}

void
ErrorLog::Report( const Error *e )
{
	if( !e->Test() && !e->IsInfo() )
	    return;

	StrBuf buf;
	e->Fmt( buf, EF_INDENT|EF_NEWLINE );

	FILE *f = stderr;
	int fd;

	if( errorLog )
	{
	    if( !( f = fopen( ((StrBuf *)errorLog)->Text(), "a" ) ) )
		return;

	    fd = fileno( f );
	    lockFile( fd, LOCKF_EX );
	}

	fprintf( f, "%s %s:\n%s", errorTag, e->FmtSeverity(), buf.Text() );
	fflush( f );

	if( errorLog )
	{
	    lockFile( fd, LOCKF_UN );
	    fclose( f );
	}
}

void
ErrorLog::SetLog( const char *file )
{
	if( !strcmp( file, "syslog" ) )
	{
	    useSyslog = 1;
	}
	else
	{
	    FILE *f = fopen( file, "a" );

	    if( !f )
	    {
		AssertError.Sys( "open", file );
		Abort( &AssertError );
	    }

	    fclose( f );

	    StrBuf *s = new StrBuf;
	    s->Set( file );

	    if( errorLog )
		delete (StrBuf *)errorLog;

	    errorLog = s;
	}
}
