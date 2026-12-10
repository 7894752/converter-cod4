/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

# include <stdhdrs.h>

# include <debug.h>

# include "vararray.h"

# define DEBUG_RECORDS	( p4debug.GetLevel( DT_RECORDS ) >= 1 )
# define DEBUG_EXTEND	( p4debug.GetLevel( DT_RECORDS ) >= 2 )

VarArray::VarArray()
{
	this->maxElems = 0;
	this->numElems = 0;
	this->elems = 0;
}

VarArray::VarArray( int max )
{
	this->maxElems = max;
	this->numElems = 0;
	this->elems = new void *[max];
}

VarArray::~VarArray()
{
	if( DEBUG_RECORDS )
	    printf("~VarArray %d/%d\n", numElems, maxElems );

	if( elems )
	    delete []elems;
}

void **
VarArray::New()
{
	// realloc

	if( numElems >= maxElems )
	{
	    // grow geometrically, please
	    int newMax = ( maxElems + 50 ) * 3 / 2;

	    void **newElems = new void *[newMax];

	    if( elems )
	    {
		memcpy( (void *)newElems, (void *)elems, 
			maxElems * sizeof( void * ) );
		delete []elems;
	    }

	    elems = newElems;
	    maxElems = newMax;

	    if( DEBUG_EXTEND )
		printf("VarArray extend %d\n", maxElems );
	}

	return &elems[ numElems++ ];
}

int
VarArray::WillGrow( int interval )
{
	if( interval > maxElems )
	    return( (interval + 50) * 3 / 2 );

	if( ( numElems + interval ) > maxElems )
	    return( (maxElems + 50) * 3 / 2 );

	return( 0 );
}

