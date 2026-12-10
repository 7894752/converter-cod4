/*
 * Copyright 1995, 2001 Perforce Software.  All rights reserved.
 *
 * This file is part of the Library RCS.  See rcstest.c.
 */

/*
 * readfile.h - RCS file input routines:
 *
 * Classes defined:
 *
 *	ReadFile - a file opened for reading
 *
 * Public methods:
 *
 *	ReadFile::Open() - open a file
 *	ReadFile::Close() - close the file
 *
 *	ReadFile::Eof() - true if no more input
 * 	ReadFile::Char() - return current input character
 * 	ReadFile::Next() - advance input character
 * 	ReadFile::Get() - combo Eof/Char/Next
 * 	ReadFile::Tell() - what is offset of current characater
 *	ReadFile::Memcpy() - copy into buffer
 *	ReadFile::Memccpy() - copy up to marker char into buffer
 *	ReadFile::Memchr() - scan to marker char
 *	ReadFile::Memcmp() - compare two files (length must be valid!)
 *	ReadFile::Textcpy() - Memcpy w/ line ending translation
 *	ReadFile::Seek() - set file pointer
 *	ReadFile::Size() - get size of file
 *
 * Private methods:
 *
 * 	ReadFile::Read() - read a block
 *
 * Notes:
 *
 *	Open() takes a FileSys, which must remain valid until Close().
 *	Open()/Close() call FileSys::Open()/Close().
 *
 *	Char() is not valid for a character until Eof() has been called
 *	first to make sure you're not at EOF.
 *
 *	Textcpy() consumes the minimum of srclen and dstlen, returning
 *	the actual dstlen.  The actual srclen can be discerned by bracketing
 *	with Offset() calls.
 *
 * History:
 *	2-18-97 (seiwald) - translated to C++.
 */

/*
 * ReadFile - a file opened for reading
 */

class FileSys;

class ReadFile
{
    public:
			ReadFile();
			~ReadFile() { Close(); }

	void		Open( FileSys *f, Error *e );
	void		Close();

	int		Char() { return *mptr; }
	int		Get() { return Eof(), *mptr++; }

	void		Next() { ++mptr; }
	unsigned int	Size() { return size; }
	unsigned int	Tell() { return offset - ( mend - mptr ); }
	int		Eof() { return mptr >= mend && !Read(); }

	void		Seek( long p );

	int		Memcmp( ReadFile *other, int length );
	int		Memcpy( char *buf, int length );
	int		Memccpy( char *buf, int c, int length );
	int		Memchr( int c, int length );

	int 		Textcpy( char *dst, int dstlen,
				int srclen, LineType type );

    private:

	int		Read();

	FileSys		*fp;		// underlying file for Read()

	unsigned char	*mptr;		// current char in memory window
	unsigned char	*mend;		// end of memory window

	long		size;		// length of file

	Error		e[1];		// for Read() and Close()

	long		offset;		// file offset of *mend

	unsigned char	maddr[ 4096 ];	// memory window

} ;
