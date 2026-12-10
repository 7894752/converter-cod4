/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * PathNT.h - filenames on NT
 *
 * Public classes:
 *
 *	PathNT - a StrPtr for a NT path
 *
 * Public methods:
 */

class PathNT : public PathSys {

    public:
	void	SetCanon( const StrPtr &root, const StrPtr &canon );
	void	SetLocal( const StrPtr &root, const StrPtr &local );
	int	GetCanon( const StrPtr &root, StrBuf &target );
	int	ToParent( StrBuf *file = 0 );

    private:
	int	EndsWithSlash() const;
} ;
