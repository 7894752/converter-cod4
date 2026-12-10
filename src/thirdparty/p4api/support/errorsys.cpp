/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 */

/*
 * Errorsys.cc - Error::Sys and Error::Net, the ifdef mess
 */


# ifdef OS_NT
# define WIN32_LEAN_AND_MEAN
# include <windows.h>
# include <winsock.h>
# endif  /* OS_NT */

# define NEED_ERRNO

# include <stdhdrs.h>

# include <error.h>
# include <errornum.h>
# include <strbuf.h>
# include <msgos.h>

# if defined(OS_SUNOS) \
	|| defined(OS_AIX41) \
	|| defined(OS_ATT4) \
	|| defined(OS_PTX)

# define NOSTRERROR

extern const char *const sys_errlist[];
extern int sys_nerr;
extern int errno;

# endif

# ifdef OS_NT
extern const char *nt_sock_errlist[];  // for WSABASEERR + 1 to 115
extern const char *nt_sock_errlist2[];  // for WSABASEERR + 1000 to 1005
# endif /* OS_NT */

/*
 * Error::Sys() - add a system error message into an Error struct
 * Error::Net() - add a network error message into an Error struct
 */

# ifdef OS_NT

void
Error::Sys(
	const char *op,
	const char *arg )
{
	char buffer[256];

	int l = FormatMessage(
		FORMAT_MESSAGE_FROM_SYSTEM |
		FORMAT_MESSAGE_IGNORE_INSERTS,
		0,
		GetLastError(),
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language
		buffer,
		sizeof( buffer ),
		NULL
		);

	buffer[l] = 0;

	Set( MsgOs::Sys ) << op << arg << buffer;
}

void
Error::Net(
	const char *op,
	const char *arg )
{
	DWORD e = WSAGetLastError() - WSABASEERR;

	if( e >= 1001 && e <= 1005 )
	    Set( MsgOs::Net ) << op << arg << nt_sock_errlist2[ e - 1000 ];
	else if( e >= 1 && e <= 115 )
	    Set( MsgOs::Net ) << op << arg << nt_sock_errlist[ e ];
	else
	    Set( MsgOs::NetUn ) << op << arg << (int)e;
}

# else /* OS_NT */

void
Error::Sys(
	const char *op,
	const char *arg )
{
# ifdef NOSTRERROR
	if( errno > 0 && errno <= sys_nerr )
	    Set( MsgOs::Sys ) << op << arg << sys_errlist[ errno ];
	else
	    Set( MsgOs::SysUn ) << op << arg << errno;

# else
	Set( MsgOs::Sys ) << op << arg << strerror( errno );
# endif
}

void
Error::Net(
	const char *op,
	const char *arg )
{
	Sys( op, arg );
}

# endif
