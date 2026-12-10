/*
 * Copyright 1995, 2003 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * debug.cc - debugging levels for the Perforce subsystems
 */

# include <stdhdrs.h>

# include "debug.h"

P4Debug p4debug;

static const char *const DebugNames[] = {
	"db",
	"diff",
	"dm",
	"ftp",
	"handle",
	"lbr",
	"map",
	"net",
	"options",
	"proc",
	"rcs",
	"records",
	"rpc",
	"server",
	"spec",
} ;

P4Debug::P4Debug()
{
	for( int i = 0; i < DT_LAST; i++ )
	    level[i] = 0;
}

void
P4Debug::Unbuffer()
{
	// Make debug output and other output come out in order

	setbuf( stdout, 0 );
}

void
P4Debug::SetLevel( int l )
{
	for( int i = 0; i < DT_LAST; i++ )
	    level[i] = l;

	Unbuffer();
}

void
P4Debug::SetLevel( char *set )
{
	// Format is "level" (all subsystems) or "name=level"

	char *eq = strchr( set, '=' );
	int l = atoi( eq ? eq + 1 : set );

	for( int i = 0; i < DT_LAST; i++ )
	    if( !eq || !strncmp( DebugNames[i], set, eq - set ) )
		level[i] = l;

	Unbuffer();
}
