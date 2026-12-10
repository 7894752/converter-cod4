/*
 * Copyright 1995, 2001 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * CharMan - Character manipulation support for i18n environments
 */

# include <ctype.h>

# define isAhighchar(x)	( (0x80 & *(x)) != 0 )

# define isAcntrl(x)	( ! isAhighchar(x) && iscntrl(*(x)) )

# define isAdigit(x)	( ! isAhighchar(x) && isdigit(*(x)) )

# define isAprint(x)	( isAhighchar(x) || isprint(*(x)) )

# define isAspace(x)	( ! isAhighchar(x) && isspace(*(x)) )

# define isAalnum(x)	( isAhighchar(x) || isalnum(*(x)) )

# define tolowerq(x) ((x)>='A'&&(x)<='Z'?(x)-'A'+'a':(x))
# define toupperq(x) ((x)>='a'&&(x)<='z'?(x)-'a'+'A':(x))

# define toAupper(x)	( isAhighchar(x) ? *(x) : toupperq(*(x)) )

# define toAlower(x)	( isAhighchar(x) ? *(x) : tolowerq(*(x)) )

class CharStep {
public:
	CharStep( char * p ) : ptr(p) {}

	virtual char *Next();

	char *Ptr() const { return ptr; }

	int CountChars( char *e );

	static CharStep * Create ( char * p, int charset = 0 );
protected:
	char * ptr;
};

class CharStepUTF8 : public CharStep {
public:
	CharStepUTF8( char * p ) : CharStep( p ) {}
	char *Next();
};

class CharStepShiftJis : public CharStep {
public:
	CharStepShiftJis( char * p ) : CharStep( p ) {}
	char *Next();
};

class CharStepEUCJP : public CharStep {
public:
	CharStepEUCJP( char * p ) : CharStep( p ) {}
	char *Next();
};












