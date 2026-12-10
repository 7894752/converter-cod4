/*
 * Copyright 2000 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

#include <ctype.h>

# define NEED_TYPES

#include <stdhdrs.h>
#include <error.h>
#include <strbuf.h>
#include "readfile.h"

#include "diffsp.h"
#include "diffsr.h"

# if USE_CR
# define NEWLINE '\r'
# else
# define NEWLINE '\n'
# endif

# define CHARHASH(h, c)	( 293 * (h) + (c) )

void 
LineReader::Load()
{
	register HashVal h = 0;

	if( !Eof() ) 
	    for(;;)
	{
	    char c = Char();
	    Next();

	    h = CHARHASH(h, c);

	    if( Eof() )
	    {
		A->StoreLine( h, Tell() );
		break;
	    }
	    else if( c == NEWLINE )
	    {
		A->StoreLine( h, Tell() );
		h = 0;
	    }
	}
}

int 
LineReader::Equal(LineNo lineA, Sequence *B, LineNo lineB)
{
	if( A->Length( lineA ) != B->Length( lineB ) )
	    return 0;

	A->SeekLine( lineA );
	B->SeekLine( lineB );

	return !Memcmp( B->sequencer, A->Length( lineA ) );
}

void 
WordReader::Load()
{
	register HashVal h = 0;

	if( !Eof() ) 
	    for(;;)
	{
	    char c = Char();
	    Next();

	    h = CHARHASH(h, c);

	    if( Eof() )
	    {
		A->StoreLine( h, Tell() );
		break;
	    }
	    else if( isspace( c ) )
	    {
		A->StoreLine( h, Tell() );
		h = 0;
	    }
	}
}

void 
DifflReader::Load()
{
	register HashVal h = 0;

	while( !Eof() )
	{
	    char c = Char();
	    Next();

	    if( NewLine( c ) )
	    {
	        if( !Eof() && c == '\r' && Char() == '\n' )
	            Next();
 
	        c = '\n';
	    }
 
	    h = CHARHASH(h, c);

	    if( Eof() || c == '\n' )
	    {
	        A->StoreLine( h, Tell() );
	        h = 0;
	    }
	}
}

int
DifflReader::Equal(LineNo lineA, Sequence *B, LineNo lineB)
{
	Sequencer *Bs = B->sequencer;

	LineLen la = A->Length( lineA );
	LineLen lb = B->Length( lineB );

	if( (int)( la - lb ) > 1 || (int)( la - lb ) < -1 )
	    return 0;

	A->SeekLine( lineA );
	B->SeekLine( lineB );

	char ca, cb;

	while( la && lb )
	{
	    ca = Get();
	    cb = Bs->Get();

	    if( ca != cb )
		break;

	    --la, --lb;
	}

	return ( !la && !lb ) || NewLine( ca ) || NewLine( cb );
}

void 
DiffbReader::Load()
{
	register HashVal h = 0;

	while( !Eof() ) 
	{
	    char c = Char();
	    Next();

	    if( Whitespace( c ) )
	    {
	        c = ' ';

	        while( !Eof() && Whitespace( Char() ) )
	            Next();

	        if( Eof() )
	        {
	            A->StoreLine( h, Tell() );
	            break;
	        }

	        if( !NewLine( Char() ) )
		    h = CHARHASH(h, c);

	        c = Char();
	        Next();
	    }

	    if( !Eof() && c == '\r' && Char() == '\n' )
	        Next();

	    if( !NewLine( c ) )
		h = CHARHASH(h, c);

	    if( Eof() || NewLine( c ) )
	    {
	        A->StoreLine( h, Tell() );
	        h = 0;
	    }
	}
}

int
DiffbReader::Equal(LineNo lineA, Sequence *B, LineNo lineB)
{
	Sequencer *Bs = B->sequencer;

	A->SeekLine( lineA );
	B->SeekLine( lineB );

	LineLen la = A->Length( lineA );
	LineLen lb = B->Length( lineB );

	char ca, cb;

	while( la && lb )
	{
	    ca = Get();
	    cb = Bs->Get();

	    if( ( Whitespace( ca ) || NewLine( ca ) )
	     && ( Whitespace( cb ) || NewLine( cb ) ) )
	    {
		while( Whitespace( ca ) && --la )
		    ca = Get();
		while( Whitespace( cb ) && --lb )
		    cb = Bs->Get();
		if( !la || !lb )
		    break;
	    }

	    if( ca != cb )
		break;

	    --la, --lb;
	}

	while( la && NewLine( ca ) && --la )
	    ca = Get();

	while( lb && NewLine( cb ) && --lb )
	    cb = Bs->Get();

	return !la && !lb;
}

void 
DiffwReader::Load()
{
	register HashVal h = 0;

	while( !Eof() ) 
	{
	    char c = Char();
	    Next();

	    while( Whitespace( c ) && !Eof() )
	    {
	        c = Char();
	        Next();
	    }

	    if( !Eof() && c == '\r' && Char() == '\n' )
	        Next();

	    if( !NewLine( c ) )
		h = CHARHASH(h, c);

	    if( Eof() || NewLine( c ) )
	    {
	        A->StoreLine( h, Tell() );
	        h = 0;
	    }
	}
}

int
DiffwReader::Equal(LineNo lineA, Sequence *B, LineNo lineB)
{
	Sequencer *Bs = B->sequencer;

	A->SeekLine( lineA );
	B->SeekLine( lineB );

	LineLen la = A->Length( lineA );
	LineLen lb = B->Length( lineB );

	char ca, cb;

	while( la && lb )
	{
	    ca = Get();
	    cb = Bs->Get();

	    while( Whitespace( ca ) && --la )
		ca = Get();
	    while( Whitespace( cb ) && --lb )
		cb = Bs->Get();

	    if( !la || !lb )
		break;

	    if( ca != cb )
		break;

	    --la, --lb;
	}

	while( la && NewLine( ca ) && --la )
	    ca = Get();

	while( lb && NewLine( cb ) && --lb )
	    cb = Bs->Get();

	return !la && !lb;
}
