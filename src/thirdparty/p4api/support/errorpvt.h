/*
 * Copyright 2002 Perforce Software.  All rights reserved.
 */

/*
 * ErrorPrivate - list of errors stored in an Error
 *
 * Classes defined:
 *
 *	ErrorPrivate - private part of Error that holds a list of
 *		errors, as well as the pre- and post-formatted
 *		messages and a StrDict of parameters to reformat
 *		the messages.
 *
 * Public methods:
 *
 *	ErrorPrivate::Clear() - prepare for Set()
 *	ErrorPrivate::operator = - copy ErrorPrivate
 *	ErrorPrivate::Set() - add another error message
 *	ErrorPrivate::SetArg() - provide an argument for last error message
 *	ErrorPrivate::Dump() - dump structure for debugging
 */

const int ErrorMax = 8;
const int ErrorVarMax = 10;

class ErrorPrivate : public StrDict {

    public:

			ErrorPrivate();
	virtual		~ErrorPrivate();

	void		operator =( const ErrorPrivate &source );

	void		Clear()
			{
			    varbuf.Clear();
			    whichDict = this;
			    errorCount = 0;
			    varCount = 0;
			    walk = 0;
			}

	/* Setting errors */

	void		Set( const ErrorId &id )
			{
			    if( errorCount == ErrorMax )
				--errorCount;

			    /* Save everything */

			    ids[ errorCount++ ] = id;
			    walk = id.fmt;
			}

	void		SetArg( const StrPtr &arg );
	void		AddVar( const StrPtr &var, const StrPtr &val );

	void		Dump();

    private:

	/* Our StrDict implementation: variables live in varbuf */

	StrPtr		*VGetVar( const StrPtr &var );
	int		VGetVarX( int x, StrRef &var, StrRef &val );

    public:

	StrDict		*whichDict;	// = this unless UnMarshalled

	// Errors and their values

	int		errorCount;
	ErrorId		ids[ ErrorMax ];

	StrBuf		varbuf;		// names and values of the variables
	StrBuf		marshall;	// local storage for UnMarshall

	const char	*walk;		// for SetArg's walk

	// Embedded variables: offsets and lengths into varbuf

	StrRef		value;
	int		varCount;

	struct Var {
	    StrRef	name;
	    int		valueOffset;
	    int		valueLength;
	} vars[ ErrorVarMax ];

} ;
