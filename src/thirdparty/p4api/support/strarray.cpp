/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 */

# include <stdhdrs.h>
# include <strbuf.h>
# include <vararray.h>
# include <strarray.h>

/*
 * strarray.cc - a 0 based array of StrBufs
 */

StrArray::StrArray()
{
	array = new VarArray;
}

StrArray::~StrArray()
{
	for( int i = 0; i < array->Count(); i++ )
	    delete (StrBuf *)array->Get(i);

	delete array;
}

const StrBuf *
StrArray::Get( int i )
{
	return (StrBuf *)array->Get(i);
}

StrBuf *
StrArray::Put()
{
	return (StrBuf *)array->Put( new StrBuf );
}

int
StrArray::Count() const
{
	return array->Count();
}

static int
cmpCaseExact( const void *a, const void *b )
{
	return strcmp( (*(StrBuf **)a)->Text(), (*(StrBuf **)b)->Text() );
}

static int
cmpCaseFold( const void *a, const void *b )
{
	return (*(StrBuf **)a)->CCompare( **(StrBuf **)b );
}

void
StrArray::Sort( int caseFolding )
{
	qsort( array->ElemTab(), array->Count(), sizeof( void * ),
	    caseFolding ? cmpCaseFold : cmpCaseExact );
}

/*
 * StrPtrArray -- an array of StrPtrs
 */

StrPtrArray::StrPtrArray()
{
	tabVal = 0;
	tabSize = 0;
	tabLength = 0;
}

StrPtrArray::~StrPtrArray()
{
	delete []tabVal;
}

void
StrPtrArray::Put( const StrPtr &val )
{
	// Realloc with spare room

	if( tabLength == tabSize )
	{
	    int newSize = tabSize + 10;
	    StrRef *newtabVal = new StrRef[ newSize ];

	    // unfortunately, invokes destructors
	    // fortunately, there are none

	    if( tabVal )
	    {
		for( int i = 0; i < tabSize; i++ )
		    newtabVal[i] = tabVal[i];

		delete []tabVal;
	    }

	    tabVal = newtabVal;
	    tabSize = newSize;
	}

	tabVal[ tabLength++ ] = val;
}
