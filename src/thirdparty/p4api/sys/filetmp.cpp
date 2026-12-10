/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

# define NEED_GETPID

# include <stdhdrs.h>

# if defined(OS_OS2) || defined(OS_NT)
const char *lclTemp = "t%dt%d.tmp";
const char *gblTemp = ".";
# define HAVE_TEMP
# endif

# ifdef OS_VMS
# ifdef VI_WORKS_WITH_DIR
const char *lclTemp = "t%d%d.tmp";
const char *gblTemp = "sys$scratch:";
# else
const char *lclTemp = "t%d%d.tmp";
const char *gblTemp = "";
# define HAVE_TEMP
# endif
# endif

# ifndef HAVE_TEMP
const char *lclTemp = "tmp.%d.%d";
const char *gblTemp = "/tmp";
# endif

# include <error.h>
# include <strbuf.h>
# include <debug.h>
# include <tunable.h>

# include "enviro.h"
# include "pathsys.h"
# include "filesys.h"

/*
 * FileSys::TempName() - create a temp name in target buffer
 */

void
FileSys::TempName( char *buf )
{
	// Format temp file name

	static int count = 0;

	sprintf( buf, lclTemp, GetCurrentThreadId(), count++ );
}

/*
 * FileSys::MakeLocalTemp() - turn file path into a temp file in same dir
 */

void
FileSys::MakeLocalTemp( char *file )
{
	// Make tempname

	char buf[50];
	TempName( buf );

	// Append it to path

	PathSys *p = PathSys::Create();
	p->Set( file );
	p->ToParent();
	p->SetLocal( *p, StrRef( buf ) );

	Set( *p );

	delete p;
}

/*
 * FileSys::MakeGlobalTemp() - create a temp file path in temp dir
 */

void
FileSys::MakeGlobalTemp()
{
	const char *tdir;

	// Use $TEMP or $TMP if given.

	if( 
	    !( tdir = getenv( "TEMP" ) ) && 
	    !( tdir = getenv( "TMP" ) ) )
		tdir = gblTemp;

	// Make tempname

	char buf[50];
	TempName( buf );

	// Append to global temp dir

	PathSys *p = PathSys::Create();
	p->Set( tdir );
	p->SetLocal( *p, StrRef( buf ) );

	Set( *p );

	delete p;
}
