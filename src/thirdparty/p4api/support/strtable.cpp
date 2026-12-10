/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * strtable.cc - support for StrBuf, StrPtr
 */

# include <stdhdrs.h>
# include <vararray.h>

# include "strbuf.h"
# include "strdict.h"
# include "strtable.h"


struct StrPtrEntry {
	StrPtr	var;
	StrPtr	val;
} ;

struct StrBufEntry {
	StrBuf	var;
	StrBuf	val;

# ifdef OS_UNIXWARE

    // unixwhore squalks about ambiguous default assignment op
    // so we declare one explicitly.

	void		operator =( const StrBufEntry &s )
			{ var = s.var; val = s.val; }
# endif

} ;

StrPtrDict::StrPtrDict()
{
	elems = new VarArray;
	tabSize = 0;
	tabLength = 0;
}

StrPtrDict::~StrPtrDict()
{
	for( int i = 0; i < tabSize; i++ )
	{
	    StrPtrEntry *s = (StrPtrEntry *)elems->Get(i);
	    delete s;
	}

	delete elems;
}

StrPtr *
StrPtrDict::VGetVar( const StrPtr &var )
{
	for( int i = 0; i < tabLength; i++ )
	{
	    StrPtrEntry *s = (StrPtrEntry *)elems->Get(i);

	    if( s->var == var ) 
		return &s->val;
	}

	return 0;
}

int
StrPtrDict::VGetVarX( int x, StrRef &var, StrRef &val )
{
	if( x >= tabLength )
	    return 0;

	StrPtrEntry *s = (StrPtrEntry *)elems->Get(x);

	var = s->var;
	val = s->val;

	return 1;
}

void
StrPtrDict::VSetVar( const StrPtr &var, const StrPtr &val )
{
	// Realloc with spare room

	if( tabLength == tabSize )
	{
	    elems->Put( new StrPtrEntry );
	    ++tabSize;
	}

	StrPtrEntry *s = (StrPtrEntry *)elems->Get( tabLength++ );

	s->var = var;
	s->val = val;
}

void
StrPtrDict::VRemoveVar( const StrPtr &var )
{
	for( int i = 0; i < tabLength; i++ )
	{
	    StrPtrEntry *s = (StrPtrEntry *)elems->Get(i);

	    if( s->var == var ) 
	    {
		elems->Exchange(i, --tabLength);

		return;
	    }
	}
}

/* StrBufDict */

StrBufDict::StrBufDict()
{
	elems = new VarArray;
	tabSize = 0;
	tabLength = 0;
}

StrBufDict::StrBufDict( StrDict &dict )
{
	elems = new VarArray;
	tabSize = 0;
	tabLength = 0;
	Set( dict );
}

StrBufDict &
StrBufDict::operator =( StrDict & dict )
{
	Set( dict );
	return *this;
}

StrBufDict::~StrBufDict()
{
	for( int i = 0; i < tabSize; i++ )
	{
	    StrBufEntry *s = (StrBufEntry *)elems->Get(i);
	    delete s;
	}

	delete elems;
}

void
StrBufDict::Set( StrDict & dict )
{
	StrRef var, val;

	Clear();

	for( int i = 0; dict.GetVar( i, var, val ); i++ )
	    SetVar( var, val );
}

StrPtr *
StrBufDict::VGetVar( const StrPtr &var )
{
	for( int i = 0; i < tabLength; i++ )
	{
	    StrBufEntry *s = (StrBufEntry *)elems->Get(i);

	    if( s->var == var ) 
		return &s->val;
	}

	return 0;
}

/*
 StrBufDict::KeepOne() -- use a StrBufDict as a string table.
    Store one copy of var and return a pointer to it.
*/

int
StrBufDict::VGetVarX( int x, StrRef &var, StrRef &val )
{
	if( x >= tabLength )
	    return 0;

	StrBufEntry *s = (StrBufEntry *)elems->Get(x);

	var = s->var;
	val = s->val;

	return 1;
}

void
StrBufDict::VSetVar( const StrPtr &var, const StrPtr &val )
{
	// Realloc with spare room

	if( tabLength == tabSize )
	{
	    elems->Put( new StrBufEntry );
	    ++tabSize;
	}

	StrBufEntry *s = (StrBufEntry *)elems->Get( tabLength++ );

	s->var = var;
	s->val = val;
}

void
StrBufDict::VRemoveVar( const StrPtr &var )
{
	for( int i = 0; i < tabLength; i++ )
	{
	    StrBufEntry *s = (StrBufEntry *)elems->Get(i);

	    if( s->var == var ) 
	    {
		elems->Exchange(i, --tabLength);

		return;
	    }
	}
}
