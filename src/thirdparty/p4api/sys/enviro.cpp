/*
 * Copyright 1995, 1997 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * enviro.cc - get/set environment variables/registry entries
 *
 * This code does a bit of extra work on NT to deal with the
 * the registry: it lets the environment take precedence, but
 * still looks for variables in two places in the registry:
 * in the machine area and in the user area.  If the user sets
 * a registry variable that is masked by an environment var,
 * a warning is sputtered out.
 *
 * This code attempts to cache registry values to avoid having
 * to ask too many times and because the RegQueryValueEx call requires
 * the caller's storage.  Whenever a variable is set, the cache
 * is updated.
 *
 * Unfortunately, this code lists the variables it deals with.
 */

# include <stdhdrs.h>
# include <strbuf.h>
# include <error.h>
# include <errornum.h>
# include <msgsupp.h>
# include <vararray.h>
# include <pathsys.h>
# include <filesys.h>
# include <i18napi.h>
# include <charcvt.h>
# include "enviro.h"

// The global definition

Enviro enviro;

// Cheesy -- known env vars
// Keep alpha sort.
// Keep in sync with HelpEnvironment in msgs/msghelp.cc

const static char *const envVars[] = {
	"P4CHARSET",
	"P4CLIENT",
	"P4CONFIG",
	"P4DEBUG",
	"P4DIFF",
	"P4EDITOR",
	"P4FTPCHANGE",
	"P4FTPDEBUG",
	"P4FTPLOG",
	"P4FTPOPTIONS",
	"P4FTPPORT",
	"P4FTPPREFIX",
	"P4FTPSYSLOG",
	"P4FTPTEMPLATE",
	"P4HOST",
	"P4JOURNAL",
	"P4LANGUAGE",
	"P4LOG",
	"P4MERGE",
	"P4PAGER",
	"P4PASSWD",
	"P4PCACHE",
	"P4PORT",
	"P4ROOT",
	"P4TARGET",
	"P4USER",
	"P4WEBPORT",
	"P4WEBVIEWER",
	0
};

struct EnviroItem {
	StrBuf	var;
	StrBuf	value;
	Enviro::ItemType type;
} ;

/*
 * EnviroTable -- cached variable settings
 */

class EnviroTable : public VarArray {

    public:
			~EnviroTable();

	EnviroItem	*GetItem( const StrRef &var );
	EnviroItem	*PutItem( const StrRef &var );
} ;

/*
 * Enviro on NT
 */

# ifdef OS_NT

# define WIN32_LEAN_AND_MEAN
# include <windows.h>

struct KeyPair {
	HKEY	hkey;
	char	*key;
} ;

KeyPair userKey = { HKEY_CURRENT_USER, "software\\perforce\\environment" };
KeyPair serverKey = { HKEY_LOCAL_MACHINE, "software\\perforce\\environment" };
KeyPair osKey = { HKEY_LOCAL_MACHINE, "software\\Microsoft\\Windows NT\\CurrentVersion" };

void	GetRegKey( void *h, const KeyPair *keyPair, Error *e );
int 	GetRegValue( const char *key, StrBuf *valBuf, const KeyPair *keyPair );
int 	GetRegValueW( const char *key, StrBuf *valBuf, const KeyPair *keyPair );

Enviro::Enviro()
{
	symbolTab = 0;
	setKey = &userKey;
	serviceKey = 0;
	charset = 0;
}


Enviro::~Enviro()
{
	delete symbolTab;
	delete serviceKey;
}

void
Enviro::BeServer( const StrPtr *name )
{
	if( name )
	{
	    // Variables under service 'name'

	    serviceKeyName.Clear();
	    serviceKeyName << "SYSTEM\\CurrentControlSet\\Services\\"
			   << *name
			   << "\\Parameters";

	    delete serviceKey;
	    serviceKey = new KeyPair;
	    serviceKey->hkey = HKEY_LOCAL_MACHINE;
	    serviceKey->key = serviceKeyName.Value();

	    setKey = serviceKey;
	}
	else
	{
	    // Server variables

	    setKey = &serverKey;
	}
}

void
Enviro::OsServer()
{
	serviceKey = &osKey;
}

void
Enviro::Set( const char *var, const char *value, Error *e )
{
	// Make sure symbol tab is there

	if( !symbolTab )
	    symbolTab = new EnviroTable;

	// Get from registry

	HKEY	hKeyEnv;

	GetRegKey( &hKeyEnv, setKey, e );

	if( e->Test() )
	    return;

	if( value && *value )
	{
	    if( charset == 1 )
	    {
		CharSetCvtUTF816 cvtvar, cvtval;

		WCHAR *val = (WCHAR *)cvtval.FastCvt( value, strlen( value ) );

		if( !val || RegSetValueExW(
		    hKeyEnv,
		    (WCHAR *)cvtvar.FastCvt( var, strlen( var ) ),
		    0,
		    REG_SZ,
		    (LPBYTE)val,
		    sizeof(WCHAR)*( wcslen( val ) + 1 ) ) != ERROR_SUCCESS )
		{
		    e->Sys( "registry", "set key" );
		}
	    }
	    else
	    {
		if( RegSetValueExA(
		    hKeyEnv,
		    var,
		    0,
		    REG_SZ,
		    (LPBYTE)value,
		    strlen( value ) + 1 ) != ERROR_SUCCESS )
		{
		    e->Sys( "registry", "set key" );
		}
	    }
	}
	else
	{
	    if( RegDeleteValue( hKeyEnv, var ) < ERROR_SUCCESS )
	    {
		e->Sys( "registry", "delete key" );
	    }
	}

	RegCloseKey( hKeyEnv );

	// warn the user if the env variable is also set.

	if( value && getenv( var ) )
	    e->Set( MsgSupp::HidesVar ) << var;

	// Make symbol undefined, so next Get resets it

	EnviroItem *a = symbolTab->GetItem( StrRef( (char *)var ) );

	if( a )
	    a->type = NEW;
}

/*
 * GetRegKey -- Get the NT-specific handle for the registry key.
 */

void
GetRegKey( void *hKeyEnv, const KeyPair *keyPair, Error *e )
{
	DWORD	disp;

	if( RegCreateKeyEx(
		keyPair->hkey,
		keyPair->key,
		0,
		NULL,
		REG_OPTION_NON_VOLATILE,
		KEY_READ|KEY_WRITE,
		NULL,
		(HKEY *)hKeyEnv,
		&disp ) != ERROR_SUCCESS )
	{
	    e->Sys( "registry", "create key" );
	}
}

/*
 * GetRegValue() - get a value from the registry. using MultiByte API
 */

int
GetRegValue( const char *var, StrBuf *valBuf, const KeyPair *keyPair )
{
	HKEY	hKeyEnv;
	Error e;
	long stat;
	DWORD type;
	DWORD length = 0;

	GetRegKey( &hKeyEnv, keyPair, &e );

	if( e.Test() )
	    return 0;

	// once to get the length

	stat = RegQueryValueExA(
		hKeyEnv,
		var,
		0,
		&type,
		0,
		&length );

#line 292
	if( stat && stat != ERROR_MORE_DATA )
	{
		RegCloseKey( hKeyEnv );
		return 0;
	}

	// once to get the data

	valBuf->Clear();

	stat = RegQueryValueExA(
		hKeyEnv,
		var,
		0,
		&type,
		(LPBYTE)(valBuf->Alloc( length )),
		&length );

	RegCloseKey( hKeyEnv );

	return 1;
}

/*
 * GetRegValueW() - get a value from the registry, using Unicode API
 */

int
GetRegValueW( const char *var, StrBuf *valBuf, const KeyPair *keyPair )
{
	HKEY	hKeyEnv;
	Error e;
	long stat;
	DWORD type;
	DWORD length = 0;

	GetRegKey( &hKeyEnv, keyPair, &e );

	if( e.Test() )
	    return 0;

	CharSetCvtUTF816 cvtvar;

	WCHAR *wvar = (WCHAR *)cvtvar.FastCvt( var, strlen( var ) );

	// once to get the length, in bytes

	stat = RegQueryValueExW(
		hKeyEnv,
		wvar,
		0,
		&type,
		0,
		&length );

#line 348
	if( stat && stat != ERROR_MORE_DATA )
	{
		RegCloseKey( hKeyEnv );
		return 0;
	}

	// allocate enough space for the value; note that length may
	// not represent an integral number of WCHARs

	WCHAR *val = new WCHAR[(length + 1)/sizeof(WCHAR)];

	// once to get the data

	stat = RegQueryValueExW(
		hKeyEnv,
		wvar,
		0,
		&type,
		(LPBYTE)val,
		&length );

	// adjust length, since RegQueryValueExW sometimes gifts us with
	// an extra byte of garbage following the terminating null.

	length = sizeof(WCHAR)*(wcslen(val) + 1);

	CharSetCvtUTF168 cvtval;
	int retlen;
	const char *retval = cvtval.FastCvt( (const char *)val, length, &retlen );

	delete [] val;

	RegCloseKey( hKeyEnv );

	if( !retval )
	    return 0;

	valBuf->Set( retval, retlen );

	return 1;
}

void
Enviro::Reload()
{
	delete symbolTab;
	symbolTab = 0;
}

EnviroItem *
Enviro::GetItem( const char *var )
{
	// Make sure symbol tab is there

	if( !symbolTab )
	    symbolTab = new EnviroTable;

	// attempt to return cached value
	// null string means unset

	EnviroItem *a = symbolTab->PutItem( StrRef( (char *)var ) );

	if( a->type != NEW )
	    return a;

	// from service-specific area of the registry

	if( serviceKey &&
	    ( charset == 1 && GetRegValueW( var, &a->value, serviceKey ) ||
	      GetRegValue( var, &a->value, serviceKey ) ) )
	{
	    a->type = SVC;
	    return a;
	}

	// from the environment

	char *val;

	if( val = getenv( var ) )
	{
	    a->value.Set( val );
	    a->type = ENV;
	    return a;
	}

	// from user area of the registry

	if( charset == 1 && GetRegValueW( var, &a->value, &userKey ) ||
	    GetRegValue( var, &a->value, &userKey ) )
	{
	    a->type = USER;
	    return a;
	}

	// from machine area of the registry

	if( charset == 1 && GetRegValueW( var, &a->value, &serverKey ) ||
	    GetRegValue( var, &a->value, &serverKey ) )
	{
	    a->type = SYS;
	    return a;
	}

	a->type = UNSET;

	return a;
}

void
Enviro::SetCharSet( int i )
{
	charset = i;
}

# endif /* OS_NT */

/*
 * EnviroTable
 */

/*
 * EnviroTable
 */

EnviroTable::~EnviroTable()
{
	for( int i = 0; i < Count(); i++ )
	    delete (EnviroItem *)Get(i);
}

EnviroItem *
EnviroTable::GetItem( const StrRef &var )
{
	for( int i = 0; i < Count(); i++ )
	{
	    EnviroItem *a = (EnviroItem *)Get(i);

	    if( !a->var.SCompare( var ) )
		return a;
	}

	return 0;
}

EnviroItem *
EnviroTable::PutItem( const StrRef &var )
{
	EnviroItem *a = GetItem( var );

	if( !a )
	{
	    a = new EnviroItem;
	    a->type = Enviro::NEW;
	    a->var.Set( var );
	    Put( a );
	}

	return a;
}

#line 511
/*
 * Enviro - common code
 */

char *
Enviro::Get( const char *var )
{
	EnviroItem *a = GetItem( var );

	return a->value.Length() ? a->value.Text() : 0;
}

Enviro::ItemType
Enviro::GetType( const char *var )
{
	EnviroItem *a = GetItem( var );

	return a->type;
}

int
Enviro::FromRegistry( const char *var )
{
	EnviroItem *a = GetItem( var );

	return( a->type == SVC || a->type == USER || a->type == SYS );
}

void Enviro::Update( const char *var, const char *value )
{
	EnviroItem *a = GetItem( var );

	a->type = UPDATE;
	a->value.Set( value );
}

void
Enviro::List()
{
	const char *const *i;

	for( i = envVars; *i; i++ )
	    Print( *i );
}

void
Enviro::Print( const char *var )
{
	EnviroItem *a = GetItem( var );

	switch( a->type )
	{
	case ENV:
		printf( "%s=%s\n", a->var.Text(), a->value.Text() );
		break;
	case CONFIG:
		printf( "%s=%s (config)\n", a->var.Text(), a->value.Text() );
		break;
	case SVC:
		printf( "%s=%s (set -S)\n", a->var.Text(), a->value.Text() );
		break;
	case USER:
		printf( "%s=%s (set)\n", a->var.Text(), a->value.Text() );
		break;
	case SYS:
		printf( "%s=%s (set -s)\n", a->var.Text(), a->value.Text() );
		break;
	}
}

void
Enviro::Config( const StrPtr &cwd )
{
	// We don't care about errors

	Error e;

	// Only load P4CONFIG file if it is set.

	char *setFile = Get( "P4CONFIG" );

	if( !setFile )
	    return;

	// Make sure symbol tab is there

	if( !symbolTab )
	    symbolTab = new EnviroTable;

	// client up the directory tree, looking for setFile

	PathSys *p = PathSys::Create();
	PathSys *q = PathSys::Create();
	FileSys *f = FileSys::Create( FST_TEXT );

	StrBuf line, var;

	// Start with current dir

	p->Set( cwd );

	do {
	    // Can we find the file?

	    e.Clear();
	    q->SetLocal( *p, StrRef( setFile ) );
	    f->Set( *q );
	    f->Open( FOM_READ, &e );

	    if( e.Test() )
		continue;

	    // Slurp contents into client name

	    while( f->ReadLine( &line, &e ) )
	    {
		char *equals = strchr( line.Text(), '=' );
		if( !equals ) continue;

		// Just variable name

		var.Set( line.Text(), equals - line.Text() );

		// Set as config'ed

		EnviroItem *a = symbolTab->PutItem( StrRef( var ) );
		a->value.Set( equals + 1 );
		a->type = CONFIG;
	    }

	    f->Close( &e );
	    break;
	}
	while( p->ToParent() );

	// free & clear

	delete f;
	delete q;
	delete p;
}

void
Enviro::Save( const char *const *vars, Error *e )
{
	for( ; *vars; vars++ ) {
		Set( *vars, Get( *vars ), e );
		if( e->Test() )
			break;
	}
}


