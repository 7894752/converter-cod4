/*
 * Copyright 2002 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * diffflags.cc - parse diff's -d<flags>
 */

#include <stdhdrs.h>
#include <strbuf.h>
#include <error.h>

#include "diff.h"

void
DiffFlags::Init( const StrPtr *flags )
{
	Init( flags ? flags->Text() : 0 );
}

void 
DiffFlags::Init( const char *flags )
{
	type = Normal;
	sequence = Line;
	contextCount = 0;

	if( !flags )
	    return;

	for( ; *flags; ++flags )
	    switch( *flags )
	{
	// mods -b, -w, -l

	case 'l':		sequence = DashL; break;
	case 'b':		sequence = DashB; break;
	case 'w':		sequence = DashW; break;

	// types

	case 'c': case 'C':	type = Context; break;
	case 'h': case 'H':	type = HTML; sequence = Word; break;
	case 'n':		type = Rcs; break;
	case 's':		type = Summary; break;
	case 'u': case 'U':	type = Unified; break;

	// Simple atoi()

	case '0': case '1': case '2': case '3': case '4':
	case '5': case '6': case '7': case '8': case '9':
		contextCount = contextCount * 10 + *flags - '0';
		break;
	}
}
