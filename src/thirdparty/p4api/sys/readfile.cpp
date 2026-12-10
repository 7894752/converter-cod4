/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of the Library RCS.  See rcstest.c.
 */

/*
 * readfile.cc - RCS file input routines:
 *
 * History:
 *	2-18-97 (seiwald) - translated to C++.
 */

# define NEED_FILE
# define NEED_FCNTL
# define NEED_TYPES

# include <stdhdrs.h>
# include <strbuf.h>
# include <error.h>
# include <filesys.h>

# include "readfile.h"

/*
 * ReadFile standard implementation (using read/write)
 */

ReadFile::ReadFile()
{
	fp = 0;
}

void
ReadFile::Open( FileSys *f, Error *e )
{
	/* We open.  ReadFile::Close() will close. */

	this->fp = f;
	offset = 0;
	mptr = maddr;
	mend = maddr;

	f->Open( FOM_READ, e );

	if( !e->Test() )
	    size = f->GetSize();
}

void
ReadFile::Close()
{
	if( fp )
	{
	    fp->Close( e );
	    fp = 0;
	}
}

int
ReadFile::Read()
{
	int n = fp->Read( (char*)maddr, sizeof( maddr ), e );

	if( e->Test() )
	    n = 0;

	mptr = maddr;
	mend = mptr + n;
	offset += n;

	/* return if more */

	return n;
}

void
ReadFile::Seek( long o )
{
	long l = offset - o;

	// Either in buffer or actually seek underlying file.

	if( l >= 0 && l <= mend - maddr )
	{
	    mptr = mend - l;
	}
	else
	{
	    fp->Seek( o );
	    mend = mptr = maddr;
	    offset = o;
	}
}

int
ReadFile::Memcpy( char *buf, int length )
{
	char *p = buf;

	while( length-- > 0 && !Eof() )
	    *p++ = *mptr++;

	return p - buf;
}

int
ReadFile::Memccpy( char *buf, int c, int length )
{
	char *p = buf;

	while( length-- > 0 && !Eof() )
	{
	    if( ( *p++ = Char() ) == c )
	    {
		Next();
		break;
	    }
	    Next();
	}

	return p - buf;
}

int
ReadFile::Memchr( int c, int length )
{
	// Memchr( c, -1 ) means to Eof()

	int l = length;

	if( l >= 0 )
	{
	    while( l && !Eof() && Char() != c )
	    {
		l--;
		Next();
	    }

	    return length - l;
	}

	int i;

	for( i = 0; !Eof() && Char() != c; Next() )
	    i++;

	return i;
}

int
ReadFile::Memcmp( ReadFile *other, int length )
{
	while( length-- )
	{
	    if( Eof() || other->Eof() )
		return other->Eof() - Eof();

	    if( int x = Char() - other->Char() )
		return x;

	    Next();
	    other->Next();
	}

	return 0;
}

/*
 * ReadFile::Textcpy() - Memcpy w/ line ending translation
 *
 * Textcpy() is written entirely in calls to Memcpy() and Memccpy().
 */

int
ReadFile::Textcpy( char *dst, int dstlen, int srclen, LineType type )
{
	switch( type )
	{
	default:
	case LineTypeRaw:
	    {
		// Just Memcpy the minimum.

		return Memcpy( dst, dstlen < srclen ? dstlen : srclen );
	    }

	case LineTypeCr:
	    {
		// Memcpy the minimum, translating \r to \n

		char *odst = dst;

		if( dstlen > srclen ) dstlen = srclen;

		while( dstlen )
		{
		    int l = Memccpy( dst, '\r', dstlen );
		    if( !l ) break;
		    dst += l, dstlen -= l;
		    if( dst[-1] == '\r' ) dst[-1] = '\n';
		}

		return dst - odst;
	    }

	case LineTypeCrLf:
	case LineTypeLfcrlf:
	    {
		// Memcpy, stopping at each \r and, if it is followed
		// by a \n, translating the \r to \n and dropping the
		// \n from the source.  This can cause dstlen and srclen
		// to move out of step.  If we hit a \r at the exact end
		// of srclen, and a \n follows, srclen reaches -1.
		// LFCRLF reads CRLF.

		char *odst = dst;

		while( dstlen && srclen > 0 )
		{
		    int l;
		    l = Memccpy( dst, '\r', dstlen < srclen ? dstlen : srclen);
		    if( !l ) break;
		    dst += l, dstlen -= l, srclen -= l;

		    if( dst[-1] == '\r' && !Eof() && Char() == '\n' )
			Next(), dst[-1] = '\n', --srclen;
		}

		return dst - odst;
	    }
	}
}
