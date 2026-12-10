/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 */

/*
 * strarray.h - a 0 based array of StrBufs
 *
 * Class Defined:
 *
 *	StrArray - list of StrBufs *'s
 *
 * Public methods:
 *
 * Private methods:
 */

class VarArray;

class StrArray {
	
    public:

			StrArray();
			~StrArray();

	StrBuf *	Put();
	const StrBuf *	Get(int i);
	int		Count() const ;
	void		Sort( int caseFolding );

    private:

	VarArray	*array;
} ;

class StrPtrArray {

    public:
			StrPtrArray();
			~StrPtrArray();

	void		Put( const StrPtr &val );
	const StrPtr *	Get( int i ) const { return &tabVal[i]; }
	void		Clear() { tabLength = 0; }
	int		Count() const { return tabLength; }
	StrPtr *	Table() const { return tabVal; }

    private:

	StrRef		*tabVal;
	int		tabSize;
	int		tabLength;

} ;
