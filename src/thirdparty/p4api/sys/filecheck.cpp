/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

/*
 * FileSys::CheckType() - look at the file and see if it is binary, etc
 */

# include <stdhdrs.h>
# include <charman.h>
# include <i18napi.h>
# include <charcvt.h>

# include <error.h>
# include <strbuf.h>

# include "filesys.h"

FileSysType
FileSys::CheckType()
{
	// Stat & check for missing, special

	int fsf = Stat();

	if(  ( fsf & FSF_SYMLINK ) ) return FST_SYMLINK;
	if( !( fsf & FSF_EXISTS ) ) return FST_MISSING;
	if(  ( fsf & FSF_DIRECTORY ) ) return FST_DIRECTORY;
	if(  ( fsf & FSF_SPECIAL ) ) return FST_SPECIAL;

	// Remember if it is executable.

	int execbits = fsf & FSF_EXECUTABLE;

	if( fsf & FSF_EMPTY )
	    return FST_EMPTY;

	// Open file to read some

	Error e;

	Open( FOM_READ, &e );

	if( e.Test() )
	    return FST_CANTTELL;

	// Read some

	char buf[ FileBinaryScan ];
	int len = Read( buf, sizeof( buf ), &e );
	char *p = buf;
	int l = len;

	Close( &e );

	if( e.Test() || !len )
	    return FST_EMPTY;

	// Look for binary chars.

	int highbit = 0;

	for( ; l--; p++ )
	{
	    highbit |= 0x80 & *p;

	    if( isAcntrl( p ) && !isAspace( p ) )
		break;
	}

	// But text with just %PDF- is still binary (yuk)

	static unsigned char pdfMagic[] = { '%', 'P', 'D', 'F', '-' };

	if( l < 0 && ( len < 5 || memcmp( buf, pdfMagic, sizeof( pdfMagic ) ) ) )
	{
	    int rettype = FST_TEXT;

	    if( highbit && charSet )
	    {
		CharSetCvt *cvt = CharSetCvt::FindCvt(
			(CharSetCvt::CharSet)charSet, CharSetCvt::UTF_8 );
		if( cvt )
		{
		    char tbuf[ sizeof( buf ) * 3 ];
		    cvt->ResetErr();
		    const char *s = buf;
		    p = tbuf;
		    if( !cvt->Cvt( &s, buf + len, &p, tbuf + sizeof( tbuf ) ) &&
			cvt->LastErr() != CharSetCvt::NOMAPPING )
			rettype = FST_UNICODE;
		    delete cvt;
		}
	    }

	    if( execbits )
		rettype |= FST_M_EXEC;

	    return (FileSysType)rettype;
	}

	// Well, it's binary.  See if it's already compressed.

	static unsigned char gifMagic[] = { 'G', 'I', 'F' };
	static unsigned char jpgMagic[] = { 0xff, 0xd8, 0xff, 0xee };
	static unsigned char jpegMagic[] = { 0xff, 0xd8, 0xff, 0xe0 };
	static unsigned char gzipMagic[] = { 0x1f, 0x8b };
	static unsigned char compaMagic[] = { 0xff, 0x1f };
	static unsigned char comprMagic[] = { 0x1f, 0x9d };

	if( !execbits && len >= 5 && (
	    !memcmp( buf, gifMagic, sizeof( gifMagic ) ) ||
	    !memcmp( buf, jpgMagic, sizeof( jpgMagic ) ) ||
	    !memcmp( buf, jpegMagic, sizeof( jpegMagic ) ) ||
	    !memcmp( buf, gzipMagic, sizeof( gzipMagic ) ) ||
	    !memcmp( buf, compaMagic, sizeof( compaMagic ) ) ||
	    !memcmp( buf, comprMagic, sizeof( comprMagic ) ) ) )
	    return FST_CBINARY;

	return execbits ? FST_XBINARY : FST_BINARY;
}
