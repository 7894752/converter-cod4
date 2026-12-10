/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

# define NEED_ACCESS
# define NEED_ERRNO
# define NEED_STAT

# include <stdhdrs.h>
# include <charman.h>

# include <i18napi.h>
# include <charcvt.h>

# ifdef OS_VMS
# include <unistd.h>
# include <dirent.h>
# endif

# include <error.h>
# include <strbuf.h>
# include <strarray.h>

# include "pathsys.h"
# include "filesys.h"
# include "macfile.h"
# include "fileio.h"
# include "signaler.h"

# ifdef OS_NT
# include "windows.h"
# endif

/*
 * filemkdir.cc -- mkdir and rmdir operations
 */

/*
 * FileSys::MkDir() - make directory, recursively if necessary
 */

void
FileSys::MkDir( const StrPtr &path, Error *e )
{
	PathSys *p = PathSys::Create();

	p->Set( path );

	// Bail if there is no parent, or the parent is "" (current dir)

	if( !p->ToParent() || !p->Length() )
	{
	    delete p;
	    return;
	}

	// BEOS and VMS:
	// Blinkin' thing's access() returns -1 for all directories,
        // so we use stat() instead.
	// Now we always use stat(), just 'cause it works.

# ifdef OS_NT
	wchar_t *wp;

	if( GetCharSet() == CharSetApi::UTF_8 &&
	    ( wp = FileIO::UnicodeName( p->Text(), p->Length() ) ) )
	{
	    struct _stat sb;

	    if( _wstat( wp, &sb ) >= 0 )
	    {
		delete p;
		return;
	    }

	    MkDir( *p, e );

	    if( e->Test() )
	    {
		delete p;
		return;
	    }

	    if( _wmkdir( wp ) < 0 && _wstat( wp, &sb ) < 0 )
		if( errno != EEXIST )
		    e->Sys( "mkdir", p->Text() );

	    delete [] wp;
	    return;
	}	
# endif

	// Ensure it is a dir.  On cygwin (at least) we can create
	// a directory with the same apparent name as a file (on
	// cygwin only if that file is a .exe).

	struct stat sb;

	if( stat( p->Text(), &sb ) >= 0 )
	{
	    delete p;
	    return;
	}

	// Recursively make the directory, but not on VMS, where
	// you can just mkdir() the whole path.

# ifndef OS_VMS
	MkDir( *p, e );

	if( e->Test() )
	{
	    delete p;
	    return;
	}
# endif

	// It seems that some versions of the MSVC runtime have a mangled
	// mkdir that succeeds but returns failure on our "foo,d" directories.

# if defined(OS_OS2) || defined(OS_NT)
	if( mkdir( p->Text() ) < 0 && stat( p->Text(), &sb ) < 0 )
	    if( errno != EEXIST )
		e->Sys( "mkdir", p->Text() );
# elif defined ( OS_MACOSX )
	if( mkdir( p->Text(), PERM_0777) < 0 )
		e->Sys( "mkdir", p->Text() );
# else
	if( mkdir( p->Text(), PERM_0777 ) < 0 )
	    if( errno != EEXIST )
		e->Sys( "mkdir", p->Text() );
# endif

	delete p;
}

void
FileSys::RmDir( const StrPtr &path, Error *e )
{
	PathSys *p = PathSys::Create();

	p->Set( path );

	// Bail if there is no parent, or the parent is "" (current dir)

	if( !p->ToParent() || !p->Length() )
	{
	    delete p;
	    return;
	}

	// Remove the directory.
	// Bail on failure.

# ifdef OS_NT
	wchar_t *wp;

	if( GetCharSet() == CharSetApi::UTF_8 &&
	    ( wp = FileIO::UnicodeName( p->Text(), p->Length() ) ) )
	{
	    if( _wrmdir( wp ) < 0 )
	    {
		delete [] wp;
		delete p;
		return;
	    }
	    delete [] wp;
	}
	else
# endif
	if( rmdir( p->Text() ) < 0 )
	{
	    delete p;
	    return;
	}

	// Hey -- it worked.  Try to get the parent.

	RmDir( *p, e );

	delete p;
}
