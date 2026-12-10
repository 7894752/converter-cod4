/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

# define NEED_FCNTL
# define NEED_FILE
# define NEED_STAT
# define NEED_UTIME
# define NEED_ERRNO
# define NEED_SLEEP
# define NEED_CHDIR

# include <stdhdrs.h>

# include <error.h>
# include <errornum.h>
# include <strbuf.h>
# include <debug.h>
# include <tunable.h>
# include <datetime.h>
# include <i18napi.h>
# include <charcvt.h>
# include <lockfile.h>
# define statbL stat

# include "filesys.h"
# include "pathsys.h"
# include "fileio.h"

extern int global_umask;

# define utimbufL utimbuf

# define DOUNICODE	( FileSys::GetCharSet() == CharSetApi::UTF_8 )

static int
nt_open( const char *fname, int flags, int mode )
{
	if ( DOUNICODE )
	{
	    CharSetCvtUTF816 cvt;

	    const char *wname = cvt.FastCvt( fname, strlen( fname ) );

	    if ( cvt.LastErr() == CharSetCvt::NONE )
	    {
		return _wopen( (const wchar_t *)wname, flags, mode );
	    }
	}

	return ::open(fname, flags, mode);
}

static int
nt_stat( const char *fname, struct statbL *sb )
{
	int ret;

	if ( DOUNICODE )
	{
	    CharSetCvtUTF816 cvt;
	    const char *wname = cvt.FastCvt( fname, strlen( fname ) );
	    if ( cvt.LastErr() == CharSetCvt::NONE )
	    {
		ret = _wstat( (const wchar_t *)wname, (struct _stat *)sb );
		if ( ret >= 0 || errno != ENOENT )
		    return ret;
	    }
	}

	return ::stat( fname, sb );
}

static int
nt_unlink( const char *fname )
{
	int ret;

	if ( DOUNICODE )
	{
	    CharSetCvtUTF816 cvt;
	    const char *wname = cvt.FastCvt( fname, strlen( fname ) );
	    if ( cvt.LastErr() == CharSetCvt::NONE )
	    {
		ret = _wunlink( (const wchar_t *)wname );
		if ( ret >= 0 || errno != ENOENT )
		    return ret;
	    }
	}
	return _unlink( fname );
}

static HANDLE nt_openHandleW( const wchar_t *wname)
{
	return CreateFileW( wname,
	        FILE_WRITE_ATTRIBUTES,
	        ( FILE_SHARE_READ | FILE_SHARE_WRITE ),
	        NULL,
	        OPEN_EXISTING,
	        FILE_ATTRIBUTE_NORMAL,
	        NULL);
}
static HANDLE nt_openDirOrFileHandle( const char *fname, DWORD flags )
{
	return CreateFile( fname,
	        FILE_WRITE_ATTRIBUTES,
	        ( FILE_SHARE_READ | FILE_SHARE_WRITE ),
	        NULL,
	        OPEN_EXISTING,
	        flags,
	        NULL);
}
static HANDLE nt_openHandle( const char *fname )
{
	return nt_openDirOrFileHandle( fname, FILE_ATTRIBUTE_NORMAL );
}
static HANDLE nt_openDirHandle( const char *fname )
{
	return nt_openDirOrFileHandle( fname,
		( FILE_FLAG_BACKUP_SEMANTICS | FILE_ATTRIBUTE_NORMAL ) );
}

static int nt_convertToFileTime( time_t t32, FILETIME *ft)
{
	SYSTEMTIME st;
	struct tm *u_tm;

	u_tm = ::gmtime( &t32 );

	if( !u_tm )
	    return -1;

	st.wMilliseconds = 0;
	st.wDayOfWeek = 0;
	st.wSecond = u_tm->tm_sec;
	st.wMinute = u_tm->tm_min;
	st.wHour   = u_tm->tm_hour;
	st.wDay    = u_tm->tm_mday;
	st.wMonth  = u_tm->tm_mon + 1;
	st.wYear   = u_tm->tm_year + 1900;

	SystemTimeToFileTime( &st, ft );

	return 0;
}

static int
nt_setFileTimes( HANDLE hFile, time_t t32 )
{
	FILETIME ft;
	int result;

	if( hFile == INVALID_HANDLE_VALUE || t32 == -1 ||
		nt_convertToFileTime( t32, &ft ) )
	    return -1;
	result = SetFileTime( hFile, (LPFILETIME)0, (LPFILETIME)0, &ft ) != 0
		? 0 : -1 ;
	CloseHandle( hFile );
	return result;
}

static int
nt_utime( const char *fname, struct utimbufL *ut )
{
	int ret;

	if ( DOUNICODE )
	{
	    CharSetCvtUTF816 cvt;
	    const char *wname = cvt.FastCvt( fname, strlen( fname ) );
	    if ( cvt.LastErr() == CharSetCvt::NONE )
	    {
		ret = _wutime( (const wchar_t *)wname, (struct _utimbuf *)ut );
		if ( ret >= 0 || errno != ENOENT )
		    return ret;
	    }
	}
	return _utime( fname, (struct _utimbuf *)ut );
}

int
nt_chmod( const char *fname, int m )
{
	int ret;

	if ( DOUNICODE )
	{
	    CharSetCvtUTF816 cvt;
	    const char *wname = cvt.FastCvt( fname, strlen( fname ) );
	    if ( cvt.LastErr() == CharSetCvt::NONE )
	    {
		ret = _wchmod( (const wchar_t *)wname, m );
		if ( ret >= 0 || errno != ENOENT )
		    return ret;
	    }
	}
	return _chmod( fname, m );
}

static int
nt_rename( const char *fname, const char *nname )
{
	int ret;

	if ( DOUNICODE )
	{
	    CharSetCvtUTF816 cvt;
	    const char *wname = cvt.FastCvt( fname, strlen( fname ) );
	    if ( cvt.LastErr() == CharSetCvt::NONE )
	    {
		wchar_t *wnname = FileIO::UnicodeName( nname, strlen( nname ) );
		if ( wnname )
		{
		    ret = _wrename( (const wchar_t *)wname, wnname );
		    delete [] (char *)wnname;
		    if ( ret >= 0 || errno != ENOENT )
			return ret;
		}
	    }
	}
	return ::rename( fname, nname );
}

void
FileIO::Rename( FileSys *target, Error *e )
{
	// On VMS and Novelle, the source must be writable (deletable, 
	// actually) for the rename() to unlink it.

	Chmod( FPM_RW, e );

	if( e->Test() )
	    return;

	// One customer (in Iceland) wanted this for IRIX as well.
	// You need if you are you running NFS aginst NT as well
	// if you are running on NT.  Gag me!

	target->Unlink( 0 ); // yeech - must not exist to rename

	if( nt_rename( Name(), target->Name() ) < 0 )
	{
	    // nasty hack coming up.
	    // one customer is suffering from a rename() problem
	    // that requires more diagnostics,  so we will retry 
	    // the rename() 10 times with 1 second interval.

	    int ret;

	    for( int i = 0; i < 10; ++i )
	    {
	        Sleep( 1000 );

	        target->Unlink( 0 );

	        ret = nt_rename( Name(), target->Name() );

	        if( ret >= 0 )
	            break;
	    }

	    if( ret < 0 )
	    {
	        e->Sys( "rename", target->Name() );
	        e->Set( E_FATAL, "File rename() failed after 10 attempts." );
	        target->Perms( perms );
	        target->Chmod( e );
	        return;
	    }
	}

	// reset the target to our perms

	target->Perms( perms );
	target->Chmod( e );

	// source file has been deleted,  clear the flag
	ClearDeleteOnClose();
}

/*
 * FileIO::Unlink() - remove single file (error optional)
 */

void
FileIO::Unlink( Error *e )
{
	// yeech - must be writable to remove

	nt_chmod( Name(), PERM_0666  & ~global_umask );

	if( *Name() && nt_unlink( Name() ) < 0 && e )
	    e->Sys( "unlink", Name() );
}

wchar_t *
FileIO::UnicodeName( const char* fname, int flen )
{
	wchar_t *ret;

	CharSetCvtUTF816 cvt;

	ret = (wchar_t *) cvt.CvtBuffer( fname, flen );

	if ( cvt.LastErr() != CharSetCvt::NONE )
	{
	    delete [] (char *)ret;
	    ret = NULL;
	}

	return ret;
}

void
FileIO::ChmodTime( int modTime, Error *e )
{
	struct utimbufL t;

	t.actime = t.modtime = DateTime::Localize( modTime );

	if( nt_utime( Name(), &t ) < 0 )
	    e->Sys( "utime", Name() );
}

void
FileIO::Truncate( Error *e )
{
	// Try truncate first; if that fails (as it will on secure NCR's),
	// then open O_TRUNC.
	
	int fd;

	if( ( fd = nt_open( Name(), O_WRONLY|O_TRUNC, PERM_0666 ) ) >= 0 )
	{
	    close( fd );
	    return;
	}

	e->Sys( "truncate", Name() );
}

/*
 * FileIO::Stat() - return flags if file exists
 */

int
FileIO::Stat()
{
	// Stat & check for missing, special

	int flags = 0;
	struct statbL sb;

	if( nt_stat( Name(), &sb ) < 0 )
	    return flags;

	flags |= FSF_EXISTS;

	if( sb.st_mode & S_IWUSR ) flags |= FSF_WRITEABLE;
	if( sb.st_mode & S_IXUSR ) flags |= FSF_EXECUTABLE;
	if( S_ISDIR( sb.st_mode ) ) flags |= FSF_DIRECTORY;
	if( !S_ISREG( sb.st_mode ) ) flags |= FSF_SPECIAL;
	if( !sb.st_size ) flags |= FSF_EMPTY;

	return flags;
}

int
FileIO::StatModTime()
{
	struct statbL sb;

	if( nt_stat( Name(), &sb ) < 0 )
	    return 0;

	return (int)DateTime::Centralize( sb.st_mtime );
}

void
FileIOBinary::Open( FileOpenMode mode, Error *e )
{
	// Save mode for write, close

	this->mode = mode;

	// Get bits for (binary) open

	int bits = openModes[ mode ].bflags;

	// Handle exclusive open (must not already exist)

	if( GetType() & FST_M_EXCL )
	    bits |= O_EXCL;

	// open stdin/stdout or real file

	if( Name()[0] == '-' && !Name()[1] )
	{
	    // we do raw output: flush stdout
	    // for nice mixing of messages.

	    if( mode == FOM_WRITE )
		fflush( stdout );

	    fd = openModes[ mode ].standard;
	}
	else if( ( fd = nt_open( Name(), bits, PERM_0666 ) ) < 0 )
	{
	    e->Sys( openModes[ mode ].modeName, Name() );

	    // if we failed to create the file, don't delete it on close

	    ClearDeleteOnClose();
	}
}

void
FileIOAppend::Open( FileOpenMode mode, Error *e )
{
	// Save mode for write, close

	this->mode = mode;

	// open stdin/stdout or real file

	if( Name()[0] == '-' && !Name()[1] )
	{
	    fd = openModes[ mode ].standard;
	}
	else if( ( fd = nt_open( Name(), openModes[ mode ].aflags,
				 PERM_0666 ) ) < 0 )
	{
	    e->Sys( openModes[ mode ].modeName, Name() );
	}
}
