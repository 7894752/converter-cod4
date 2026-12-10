/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * runcmd.cc - run a command as a subprocess
 */

# define NEED_FILE
# define NEED_FCNTL
# include <stdhdrs.h>

# include <strbuf.h>
# include <error.h>
# include <filesys.h>
# include <runcmd.h>

# include <windows.h>

enum RunProcessMode {
	RPM_NORMAL,
	RPM_HIDE,
	RPM_WINDOW,
	RPM_CHILD
} ;

void
RunCommand::AddArg( const char *arg )
{
	if( Length() )
	    *this << " ";

	if( !strchr( arg, ' ' ) )
	    *this << arg;
	else
	    *this << "'" << arg << "'";
}

DWORD
RunProcess( const StrPtr &cmd, RunProcessMode mode, HANDLE hIn, HANDLE hOut, Error *e )
{
	STARTUPINFO si = { sizeof( si ) };
	PROCESS_INFORMATION pi = { 0 };

	si.cb = sizeof( si );
	si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
	si.wShowWindow = SW_SHOW;
	si.hStdInput = hIn;
	si.hStdOutput = hOut;
	si.hStdError = GetStdHandle( STD_ERROR_HANDLE );

	DWORD flags = NORMAL_PRIORITY_CLASS;
	BOOL inherit = TRUE;

	switch( mode )
	{
	case RPM_HIDE:
	    si.wShowWindow = SW_HIDE;
	    break;

	case RPM_WINDOW:
	    inherit = FALSE;
	    flags |= CREATE_NEW_CONSOLE;
	    break;

	case RPM_CHILD:
	    flags |= DETACHED_PROCESS;
	    break;
	}

	if( !CreateProcess( NULL, cmd.Text(), NULL, NULL, inherit, flags,
			    NULL, NULL, &si, &pi ) )
	{
	    e->Sys( "CreateProcess", cmd.Text() );
	    return -1;
	}

	if( mode == RPM_WINDOW || mode == RPM_CHILD )
	{
	    CloseHandle( pi.hProcess );
	    CloseHandle( pi.hThread );
	    return 0;
	}

	if( WaitForMultipleObjects( 1, &pi.hProcess, TRUE, INFINITE ) )
	{
	    e->Sys( "WaitForMultipleObjects", cmd.Text() );
	    CloseHandle( pi.hProcess );
	    CloseHandle( pi.hThread );
	    return -1;
	}

	DWORD exitCode;
	GetExitCodeProcess( pi.hProcess, &exitCode );

	CloseHandle( pi.hProcess );
	CloseHandle( pi.hThread );

	return exitCode;
}

int
RunCommand::Run( const StrPtr &cmd, Error *e )
{
	return RunProcess( cmd, RPM_NORMAL,
		GetStdHandle( STD_INPUT_HANDLE ),
		GetStdHandle( STD_OUTPUT_HANDLE ), e );
}

int
RunCommand::RunInWindow( const StrPtr &cmd, Error *e )
{
	return RunProcess( cmd, RPM_WINDOW,
		GetStdHandle( STD_INPUT_HANDLE ),
		GetStdHandle( STD_OUTPUT_HANDLE ), e );
}

int
RunCommand::RunChild( const StrPtr &cmd, int rfd, int wfd, Error *e )
{
	return RunProcess( cmd, RPM_CHILD,
		(HANDLE)_get_osfhandle( rfd ),
		(HANDLE)_get_osfhandle( wfd ), e );
}

void
RunCommand::SetArgs( int argc, const char **argv )
{
	Clear();

	while( argc-- )
	    AddArg( *argv++ );
}

int
RunCommand::RunOut( const StrPtr &cmd, StrBuf &result, Error *e )
{
	FileSys *f = FileSys::CreateGlobalTemp( FST_TEXT );

	SECURITY_ATTRIBUTES sa;
	sa.nLength = sizeof( sa );
	sa.lpSecurityDescriptor = NULL;
	sa.bInheritHandle = TRUE;

	HANDLE hOut = CreateFile( f->Name(), GENERIC_WRITE, 0, &sa,
			CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL );

	if( hOut == INVALID_HANDLE_VALUE )
	{
	    e->Sys( "CreateFile", f->Name() );
	    delete f;
	    return -1;
	}

	int status = RunProcess( cmd, RPM_HIDE,
		GetStdHandle( STD_INPUT_HANDLE ), hOut, e );

	CloseHandle( hOut );

	if( e->Test() )
	{
	    delete f;
	    return -1;
	}

	if( !status )
	{
	    delete f;
	    return 0;
	}

	f->ReadFile( &result, e );
	delete f;

	if( !e->Test() && !result.Length() )
	    result << "no error message";

	if( result.Length() && result.End()[-1] == '\n' )
	{
	    result.SetEnd( result.End() - 1 );
	    result.Terminate();
	}

	return status;
}
