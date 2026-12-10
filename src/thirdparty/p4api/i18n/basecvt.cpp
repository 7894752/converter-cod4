/*
 * Copyright 2001 Perforce Software.  All rights reserved.
 */

#include <stdhdrs.h>

#ifdef OS_NT
#include <windows.h>
#endif

#include "strbuf.h"
#include "i18napi.h"
#include "charcvt.h"
#include "charman.h"
#include "cvtutf.h"

CharSetCvt::~CharSetCvt()
{
    delete [] fastbuf;
}

int
CharSetCvt::LastErr()
{
    return lasterr;
}

void
CharSetCvt::ResetErr()
{
    lasterr = NONE;
}

CharSetCvt *
CharSetCvt::Clone()
{
    return new CharSetCvt;
}

CharSetCvt *
CharSetCvt::ReverseCvt()
{
    return Clone();
}

int
CharSetCvt::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    int slen = sourceend - *sourcestart;
    int tlen = targetend - *targetstart;

    if (tlen < slen)
	slen = tlen;

    memcpy((void *)*targetstart, (void *)*sourcestart, slen);
    *sourcestart += slen;
    *targetstart += slen;

    return 0;
}

char *
CharSetCvt::CvtBuffer(const char *s, int slen, int *retlen)
{
    const char *ss, *se, *lastsserr = NULL;
    char *retbuf;
    char *ts, *te;
    int rlen;

    rlen = slen;
    if( rlen & 1 )
	++rlen;
    se = s + slen;
    for (;;)
    {
	ResetErr();
	ts = retbuf = new char[rlen+2];
	te = ts + rlen;
	ss = s;

	Cvt(&ss, se, &ts, te);

	if (ss == se)
	    break;

	delete [] retbuf;

	if (LastErr() == NOMAPPING)
	    return NULL;

	if (LastErr() == PARTIALCHAR)
	{
	    if (lastsserr == ss)
		return NULL;
	    lastsserr = ss;
	}
	rlen <<= 1;
    }
    if (retlen)
	*retlen = ts-retbuf;
    *ts++ = '\0';
    *ts = '\0';

    return retbuf;
}

const char *
CharSetCvt::FastCvt(const char *s, int slen, int *retlen)
{
    const char *ss, *se, *lastsserr = NULL;
    char *ts, *te;
    int rlen;

    if (slen + 2 > fastsize) {
	fastsize = 2 * slen + 2;
	delete [] fastbuf;
	fastbuf = new char[fastsize];
    }
    rlen = fastsize - 2;
    se = s + slen;
    for (;;)
    {
	ResetErr();
	ts = fastbuf;
	te = ts + rlen;
	ss = s;

	Cvt(&ss, se, &ts, te);

	if (ss == se)
	    break;

	if (LastErr() == NOMAPPING)
	    return NULL;

	if (LastErr() == PARTIALCHAR)
	{
	    if (ts + 10 < te || lastsserr == ss)
		return NULL;
	    lastsserr = ss;
	}
	delete [] fastbuf;
	fastsize <<= 1;
	fastbuf = new char[fastsize];
	rlen = fastsize - 2;
    }
    if (retlen)
	*retlen = ts-fastbuf;
    *ts++ = '\0';
    *ts = '\0';

    return fastbuf;
}

const char *
CharSetCvt::FastCvtQues(const char *s, int slen, int *retlen)
{
    const char *ss, *se, *lastsserr = NULL;
    char *ts, *te;
    int rlen;

    if ( slen + 2 > fastsize ) {
	fastsize = 2 * slen + 2;
	delete [] fastbuf;
	fastbuf = new char[ fastsize ];
    }
    rlen = fastsize - 2;
    se = s + slen;
    for (;;)
    {
	ResetErr();
	ts = fastbuf;
	te = ts + rlen;
	ss = s;

    restart:
	Cvt( &ss, se, &ts, te );

	if ( ss >= se )
	    break;

	if ( ts != te && LastErr() == NOMAPPING )
	{
	    *ts++ = '?';
	    CharStep *stepper = FromCharStep( (char *)ss );
	    ss = stepper->Next();
	    delete stepper;
	    if ( ss >= se )
		break;
	    goto restart;
	}

	if ( LastErr() == PARTIALCHAR )
	{
	    if ( ts + 10 < te || lastsserr == ss )
		return NULL;
	    lastsserr = ss;
	}
	delete [] fastbuf;
	fastsize <<= 1;
	fastbuf = new char[fastsize];
	rlen = fastsize - 2;
    }
    if ( retlen )
	*retlen = ts-fastbuf;
    *ts++ = '\0';
    *ts = '\0';

    return fastbuf;
}

void
CharSetCvt::printmap(unsigned short f, unsigned short t, unsigned short b)
{
    if (b == 0xfffe)
	printf("%04x -> %04x -> unknown\n", f, t);
    else
	printf("%04x -> %04x -> %04x\n", f, t, b);
}

void
CharSetCvt::printmap(unsigned short f, unsigned short t)
{
    printf("%04x -> %04x\n", f, t);
}

CharStep *
CharSetCvt::FromCharStep(char *p)
{
    return new CharStep(p);
}

CharSetCvt *
CharSetCvtUTF816::Clone()
{
    return new CharSetCvtUTF816;
}

CharSetCvt *
CharSetCvtUTF168::Clone()
{
    return new CharSetCvtUTF168;
}

CharSetCvt *
CharSetCvtUTF816::ReverseCvt()
{
    return new CharSetCvtUTF168;
}

CharSetCvt *
CharSetCvtUTF168::ReverseCvt()
{
    return new CharSetCvtUTF816;
}

int
CharSetCvtUTF816::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    if (ConvertUTF8toUTF16((UTF8 **)sourcestart, (UTF8 *)sourceend,
			   (UTF16 **)targetstart, (UTF16 *)targetend) != ok
	&& *sourcestart != sourceend)
	lasterr = PARTIALCHAR;
    return 0;
}

int
CharSetCvtUTF168::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    if (ConvertUTF16toUTF8((UTF16 **)sourcestart, (UTF16 *)sourceend,
			   (UTF8 **)targetstart, (UTF8 *)targetend) != ok
	&& *sourcestart != sourceend)
	lasterr = PARTIALCHAR;
    return 0;
}

CharSetCvt *
CharSetCvtUTF8to8859_1::Clone()
{
    return new CharSetCvtUTF8to8859_1;
}

CharSetCvt *
CharSetCvtUTF8to8859_1::ReverseCvt()
{
    return new CharSetCvt8859_1toUTF8;
}

CharStep *
CharSetCvtUTF8to8859_1::FromCharStep(char *p)
{
    return new CharStepUTF8(p);
}

int
CharSetCvtUTF8to8859_1::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    unsigned int v;

    while (*sourcestart < sourceend && *targetstart < targetend)
    {
	v = **sourcestart & 0xff;
	if (v & 0x80)
	{
	    if (bytesFromUTF8[v] + *sourcestart >= sourceend)
	    {
		lasterr = PARTIALCHAR;
		break;
	    }
	    if (v == 0xc2)
	    {
		**targetstart = *++*sourcestart;
	    }
	    else if (v == 0xc3)
	    {
		**targetstart = *++*sourcestart + 0x40;
	    }
	    else
	    {
		lasterr = NOMAPPING;
		break;
	    }
	}
	else
	{
	    **targetstart = v;
	}
	++*sourcestart;
	++*targetstart;
    }
    return 0;
}

CharSetCvt *
CharSetCvt8859_1toUTF8::Clone()
{
    return new CharSetCvt8859_1toUTF8;
}

CharSetCvt *
CharSetCvt8859_1toUTF8::ReverseCvt()
{
    return new CharSetCvtUTF8to8859_1;
}

int
CharSetCvt8859_1toUTF8::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    unsigned int v;

    while (*sourcestart < sourceend && *targetstart < targetend)
    {
	v = **sourcestart & 0xff;
	if (v & 0x80)
	{
	    if (*targetstart + 1 == targetend)
	    {
		lasterr = PARTIALCHAR;
		break;
	    }
	    if (v >= 0xc0)
	    {
		**targetstart = (char)0xc3;
		v -= 0x40;
	    }
	    else
	    {
		**targetstart = (char)0xc2;
	    }
	    *++*targetstart = v;
	}
	else
	{
	    **targetstart = v;
	}
	++*targetstart;
	++*sourcestart;
    }
    return 0;
}

CharSetCvt::MapEnt CharSetCvtUTF8toWINANSI::othermap[] = {
    { 0x0152, 0x8c },
    { 0x0153, 0x9c },
    { 0x0160, 0x8a },
    { 0x0161, 0x9a },
    { 0x0178, 0x9f },
    { 0x017d, 0x8e },
    { 0x017e, 0x9e },
    { 0x0192, 0x83 },
    { 0x02c6, 0x88 },
    { 0x02dc, 0x98 },
    { 0x2013, 0x96 },
    { 0x2014, 0x97 },
    { 0x2018, 0x91 },
    { 0x2019, 0x92 },
    { 0x201a, 0x82 },
    { 0x201c, 0x93 },
    { 0x201d, 0x94 },
    { 0x201e, 0x84 },
    { 0x2020, 0x86 },
    { 0x2021, 0x87 },
    { 0x2022, 0x95 },
    { 0x2026, 0x85 },
    { 0x2030, 0x89 },
    { 0x2039, 0x8b },
    { 0x203a, 0x9b },
    { 0x20ac, 0x80 },
    { 0x2122, 0x99 }
};

unsigned short CharSetCvtWINANSItoUTF8::oddmap[] = {
    0x20AC,
    0xfffc,
    0x201A,
    0x0192,
    0x201E,
    0x2026,
    0x2020,
    0x2021,
    0x02C6,
    0x2030,
    0x0160,
    0x2039,
    0x0152,
    0xfffc,
    0x017D,
    0xfffc,
    0xfffc,
    0x2018,
    0x2019,
    0x201C,
    0x201D,
    0x2022,
    0x2013,
    0x2014,
    0x02DC,
    0x2122,
    0x0161,
    0x203A,
    0x0153,
    0xfffc,
    0x017E,
    0x0178
};

CharSetCvt *
CharSetCvtUTF8toWINANSI::Clone()
{
    return new CharSetCvtUTF8toWINANSI;
}

CharSetCvt *
CharSetCvtUTF8toWINANSI::ReverseCvt()
{
    return new CharSetCvtWINANSItoUTF8;
}

CharStep *
CharSetCvtUTF8toWINANSI::FromCharStep(char *p)
{
    return new CharStepUTF8(p);
}

CharSetCvt *
CharSetCvtWINANSItoUTF8::Clone()
{
    return new CharSetCvtWINANSItoUTF8;
}

CharSetCvt *
CharSetCvtWINANSItoUTF8::ReverseCvt()
{
    return new CharSetCvtUTF8toWINANSI;
}

unsigned short
CharSetCvt::MapThru(unsigned short v, MapEnt *map, int sz, unsigned short def)
{
    MapEnt *lo = map;
    MapEnt *hi = map + sz;
    while (lo < hi)
    {
	MapEnt *mid = lo + (hi - lo) / 2;
	if (mid->cfrom == v)
	    return mid->cto;
	if (mid->cfrom < v)
	    lo = mid + 1;
	else
	    hi = mid;
    }
    return def;
}

int
CharSetCvtUTF8toWINANSI::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    unsigned int v;

    while (*sourcestart < sourceend && *targetstart < targetend)
    {
	v = **sourcestart & 0xff;
	int l;
	if (v & 0x80)
	{
	    l = bytesFromUTF8[v];
	    if (l + *sourcestart >= sourceend)
	    {
		lasterr = PARTIALCHAR;
		return 0;
	    }
	    switch (l)
	    {
	    case 2:
		v <<= 6;
		v += 0xff & *++*sourcestart;
	    case 1:
		v <<= 6;
		v += 0xff & *++*sourcestart;
		v -= offsetsFromUTF8[l];
		if (v >= 0x100)
		    v = MapThru(v, othermap, sizeof(othermap)/sizeof(othermap[0]), 0xfffc);
		if (v < 0x100)
		{
		    **targetstart = v;
		    break;
		}
	    default:
		lasterr = NOMAPPING;
		return 0;
	    }
	}
	else
	{
	    **targetstart = v;
	}
	++*sourcestart;
	++*targetstart;
    }
    return 0;
}

int
CharSetCvtWINANSItoUTF8::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    unsigned int v;

    while (*sourcestart < sourceend && *targetstart < targetend)
    {
	v = **sourcestart & 0xff;
	if (v & 0x80)
	{
	    if (!(v & 0x60))
	    {
		v = oddmap[v & 0x1f];
		if (v == 0xfffc)
		{
		    lasterr = NOMAPPING;
		    break;
		}
		if (v >= 0x800)
		{
		    if (*targetstart + 2 >= targetend)
		    {
			lasterr = PARTIALCHAR;
			break;
		    }
		    **targetstart = 0xe0 | (v >> 12);
		    *++*targetstart = 0x80 | ((v >> 6) & 0x3f);
		    *++*targetstart = 0x80 | (v & 0x3f);
		}
		else
		{
		    if (*targetstart + 1 >= targetend)
		    {
			lasterr = PARTIALCHAR;
			break;
		    }
		    **targetstart = 0xc0 | (v >> 6);
		    *++*targetstart = 0x80 | (v & 0x3f);
		}
	    }
	    else
	    {
		if (*targetstart + 1 == targetend)
		{
		    lasterr = PARTIALCHAR;
		    break;
		}
		if (v >= 0xc0)
		{
		    **targetstart = (char)0xc3;
		    v -= 0x40;
		}
		else
		    **targetstart = (char)0xc2;
		++*targetstart;
		**targetstart = v;
	    }
	}
	else
	{
	    **targetstart = v;
	}
	++*targetstart;
	++*sourcestart;
    }
    return 0;
}

unsigned short CharSetCvtWINCPtoUTF8::oddmap[] = {

    0x00c7,	// 0x80
    0x00fc,	// 0x81
    0x00e9,	// 0x82
    0x00e2,	// 0x83
    0x00e4,	// 0x84
    0x00e0,	// 0x85
    0x00e5,	// 0x86
    0x00e7,	// 0x87
    0x00ea,	// 0x88
    0x00eb,	// 0x89
    0x00e8,	// 0x8a
    0x00ef,	// 0x8b
    0x00ee,	// 0x8c
    0x00ec,	// 0x8d
    0x00c4,	// 0x8e
    0x00c5,	// 0x8f
    0x00c9,	// 0x90
    0x00e6,	// 0x91
    0x00c6,	// 0x92
    0x00f4,	// 0x93
    0x00f6,	// 0x94
    0x00f2,	// 0x95
    0x00fb,	// 0x96
    0x00f9,	// 0x97
    0x00ff,	// 0x98
    0x00d6,	// 0x99
    0x00dc,	// 0x9a
    0x00a2,	// 0x9b
    0x00a3,	// 0x9c
    0x00a5,	// 0x9d
    0x20a7,	// 0x9e
    0x0192,	// 0x9f
    0x00e1,	// 0xa0
    0x00ed,	// 0xa1
    0x00f3,	// 0xa2
    0x00fa,	// 0xa3
    0x00f1,	// 0xa4
    0x00d1,	// 0xa5
    0x00aa,	// 0xa6
    0x00ba,	// 0xa7
    0x00bf,	// 0xa8
    0x2310,	// 0xa9
    0x00ac,	// 0xaa
    0x00bd,	// 0xab
    0x00bc,	// 0xac
    0x00a1,	// 0xad
    0x00ab,	// 0xae
    0x00bb,	// 0xaf
    0x2591,	// 0xb0
    0x2592,	// 0xb1
    0x2593,	// 0xb2
    0x2502,	// 0xb3
    0x2524,	// 0xb4
    0x2561,	// 0xb5
    0x2562,	// 0xb6
    0x2556,	// 0xb7
    0x2555,	// 0xb8
    0x2563,	// 0xb9
    0x2551,	// 0xba
    0x2557,	// 0xbb
    0x255d,	// 0xbc
    0x255c,	// 0xbd
    0x255b,	// 0xbe
    0x2510,	// 0xbf
    0x2514,	// 0xc0
    0x2534,	// 0xc1
    0x252c,	// 0xc2
    0x251c,	// 0xc3
    0x2500,	// 0xc4
    0x253c,	// 0xc5
    0x255e,	// 0xc6
    0x255f,	// 0xc7
    0x255a,	// 0xc8
    0x2554,	// 0xc9
    0x2569,	// 0xca
    0x2566,	// 0xcb
    0x2560,	// 0xcc
    0x2550,	// 0xcd
    0x256c,	// 0xce
    0x2567,	// 0xcf
    0x2568,	// 0xd0
    0x2564,	// 0xd1
    0x2565,	// 0xd2
    0x2559,	// 0xd3
    0x2558,	// 0xd4
    0x2552,	// 0xd5
    0x2553,	// 0xd6
    0x256b,	// 0xd7
    0x256a,	// 0xd8
    0x2518,	// 0xd9
    0x250c,	// 0xda
    0x2588,	// 0xdb
    0x2584,	// 0xdc
    0x258c,	// 0xdd
    0x2590,	// 0xde
    0x2580,	// 0xdf
    0x03b1,	// 0xe0
    0x00df,	// 0xe1
    0x0393,	// 0xe2
    0x03c0,	// 0xe3
    0x03a3,	// 0xe4
    0x03c3,	// 0xe5
    0x00b5,	// 0xe6
    0x03c4,	// 0xe7
    0x03a6,	// 0xe8
    0x0398,	// 0xe9
    0x03a9,	// 0xea
    0x03b4,	// 0xeb
    0x221e,	// 0xec
    0x03c6,	// 0xed
    0x03b5,	// 0xee
    0x2229,	// 0xef
    0x2261,	// 0xf0
    0x00b1,	// 0xf1
    0x2265,	// 0xf2
    0x2264,	// 0xf3
    0x2320,	// 0xf4
    0x2321,	// 0xf5
    0x00f7,	// 0xf6
    0x2248,	// 0xf7
    0x00b0,	// 0xf8
    0x2219,	// 0xf9
    0x00b7,	// 0xfa
    0x221a,	// 0xfb
    0x207f,	// 0xfc
    0x00b2,	// 0xfd
    0x25a0,	// 0xfe
    0x00a0	// 0xff

};

CharSetCvt::MapEnt CharSetCvtUTF8toWINCP::othermap[] = {

0x00a0,	0xff,
0x00a1,	0xad,
0x00a2,	0x9b,
0x00a3,	0x9c,
0x00a5,	0x9d,
0x00aa,	0xa6,
0x00ab,	0xae,
0x00ac,	0xaa,
0x00b0,	0xf8,
0x00b1,	0xf1,
0x00b2,	0xfd,
0x00b5,	0xe6,
0x00b7,	0xfa,
0x00ba,	0xa7,
0x00bb,	0xaf,
0x00bc,	0xac,
0x00bd,	0xab,
0x00bf,	0xa8,
0x00c4,	0x8e,
0x00c5,	0x8f,
0x00c6,	0x92,
0x00c7,	0x80,
0x00c9,	0x90,
0x00d1,	0xa5,
0x00d6,	0x99,
0x00dc,	0x9a,
0x00df,	0xe1,
0x00e0,	0x85,
0x00e1,	0xa0,
0x00e2,	0x83,
0x00e4,	0x84,
0x00e5,	0x86,
0x00e6,	0x91,
0x00e7,	0x87,
0x00e8,	0x8a,
0x00e9,	0x82,
0x00ea,	0x88,
0x00eb,	0x89,
0x00ec,	0x8d,
0x00ed,	0xa1,
0x00ee,	0x8c,
0x00ef,	0x8b,
0x00f1,	0xa4,
0x00f2,	0x95,
0x00f3,	0xa2,
0x00f4,	0x93,
0x00f6,	0x94,
0x00f7,	0xf6,
0x00f9,	0x97,
0x00fa,	0xa3,
0x00fb,	0x96,
0x00fc,	0x81,
0x00ff,	0x98,
0x0192,	0x9f,
0x0393,	0xe2,
0x0398,	0xe9,
0x03a3,	0xe4,
0x03a6,	0xe8,
0x03a9,	0xea,
0x03b1,	0xe0,
0x03b4,	0xeb,
0x03b5,	0xee,
0x03c0,	0xe3,
0x03c3,	0xe5,
0x03c4,	0xe7,
0x03c6,	0xed,
0x207f,	0xfc,
0x20a7,	0x9e,
0x2219,	0xf9,
0x221a,	0xfb,
0x221e,	0xec,
0x2229,	0xef,
0x2248,	0xf7,
0x2261,	0xf0,
0x2264,	0xf3,
0x2265,	0xf2,
0x2310,	0xa9,
0x2320,	0xf4,
0x2321,	0xf5,
0x2500,	0xc4,
0x2502,	0xb3,
0x250c,	0xda,
0x2510,	0xbf,
0x2514,	0xc0,
0x2518,	0xd9,
0x251c,	0xc3,
0x2524,	0xb4,
0x252c,	0xc2,
0x2534,	0xc1,
0x253c,	0xc5,
0x2550,	0xcd,
0x2551,	0xba,
0x2552,	0xd5,
0x2553,	0xd6,
0x2554,	0xc9,
0x2555,	0xb8,
0x2556,	0xb7,
0x2557,	0xbb,
0x2558,	0xd4,
0x2559,	0xd3,
0x255a,	0xc8,
0x255b,	0xbe,
0x255c,	0xbd,
0x255d,	0xbc,
0x255e,	0xc6,
0x255f,	0xc7,
0x2560,	0xcc,
0x2561,	0xb5,
0x2562,	0xb6,
0x2563,	0xb9,
0x2564,	0xd1,
0x2565,	0xd2,
0x2566,	0xcb,
0x2567,	0xcf,
0x2568,	0xd0,
0x2569,	0xca,
0x256a,	0xd8,
0x256b,	0xd7,
0x256c,	0xce,
0x2580,	0xdf,
0x2584,	0xdc,
0x2588,	0xdb,
0x258c,	0xdd,
0x2590,	0xde,
0x2591,	0xb0,
0x2592,	0xb1,
0x2593,	0xb2,
0x25a0,	0xfe

};

CharSetCvtWINCPtoUTF8::CharSetCvtWINCPtoUTF8(int c) : cp(c)
{
#ifdef OS_NT
    if (!cp)
	cp = GetACP();
#endif
}

CharSetCvt *
CharSetCvtWINCPtoUTF8::Clone()
{
    return new CharSetCvtWINCPtoUTF8(cp);
}

CharSetCvt *
CharSetCvtWINCPtoUTF8::ReverseCvt()
{
    return new CharSetCvtUTF8toWINCP(cp);
}

CharStep *
CharSetCvtUTF8toWINCP::FromCharStep(char *p)
{
    return new CharStepUTF8(p);
}

int
CharSetCvtUTF8toWINCP::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    return CvtUTF8toSimple(sourcestart, sourceend, targetstart, targetend,
			   othermap, sizeof(othermap)/sizeof(othermap[0]));
}

int
CharSetCvt::CvtUTF8toSimple(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend,
		MapEnt *map, int mapsize)
{
    unsigned int v;

    while (*sourcestart < sourceend && *targetstart < targetend)
    {
	v = **sourcestart & 0xff;
	int l;
	if (v & 0x80)
	{
	    l = bytesFromUTF8[v];
	    if (l + *sourcestart >= sourceend)
	    {
		lasterr = PARTIALCHAR;
		return 0;
	    }
	    switch (l)
	    {
	    case 2:
		v <<= 6;
		v += 0xff & *++*sourcestart;
	    case 1:
		v <<= 6;
		v += 0xff & *++*sourcestart;
		v -= offsetsFromUTF8[l];
		if (v >= 0x80)
		    v = MapThru(v, map, mapsize, 0xfffc);
		if (v < 0x100)
		{
		    **targetstart = v;
		    break;
		}
		// fall through
	    default:
		lasterr = NOMAPPING;
		return 0;
	    }
	}
	else
	{
	    **targetstart = v;
	}
	++*sourcestart;
	++*targetstart;
    }
    return 0;
}

CharSetCvtUTF8toWINCP::CharSetCvtUTF8toWINCP(int c) : cp(c)
{
#ifdef OS_NT
    if (!cp)
	cp = GetACP();
#endif
}

CharSetCvt *
CharSetCvtUTF8toWINCP::Clone()
{
    return new CharSetCvtUTF8toWINCP(cp);
}

CharSetCvt *
CharSetCvtUTF8toWINCP::ReverseCvt()
{
    return new CharSetCvtWINCPtoUTF8(cp);
}

int
CharSetCvtWINCPtoUTF8::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    return CvtSimpletoUTF8(sourcestart, sourceend, targetstart, targetend,
			   oddmap, 0x80);
}

int
CharSetCvt::CvtSimpletoUTF8(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend,
		unsigned short *map, int off)
{
    unsigned int v;

    while (*sourcestart < sourceend && *targetstart < targetend)
    {
	v = **sourcestart & 0xff;
	if (v & 0x80)
	{
	    if (v < (unsigned int)off)
	    {
		lasterr = NOMAPPING;
		break;
	    }
	    v = map[v - off];
	    if (v >= 0x800)
	    {
		if (2 + *targetstart >= targetend)
		{
		    lasterr = PARTIALCHAR;
		    break;
		}
		**targetstart = 0xe0 | (v >> 12);
		*++*targetstart = 0x80 | ((v >> 6) & 0x3f);
		*++*targetstart = 0x80 | (v & 0x3f);
	    }
	    else
	    {
		if (1 + *targetstart >= targetend)
		{
		    lasterr = PARTIALCHAR;
		    break;
		}
		**targetstart = 0xc0 | (v >> 6);
		*++*targetstart = 0x80 | (v & 0x3f);
	    }
	}
	else
	{
	    **targetstart = v;
	}
	++*targetstart;
	++*sourcestart;
    }
    return 0;
}

unsigned short CharSetCvtMACROMANtoUTF8::oddmap[] = {

    0x00C4,	// 0x80 LATIN CAPITAL LETTER A WITH DIAERESI
    0x00C5,	// 0x81 LATIN CAPITAL LETTER A WITH RING ABOV
    0x00C7,	// 0x82 LATIN CAPITAL LETTER C WITH CEDILL
    0x00C9,	// 0x83 LATIN CAPITAL LETTER E WITH ACUT
    0x00D1,	// 0x84 LATIN CAPITAL LETTER N WITH TILD
    0x00D6,	// 0x85 LATIN CAPITAL LETTER O WITH DIAERESI
    0x00DC,	// 0x86 LATIN CAPITAL LETTER U WITH DIAERESI
    0x00E1,	// 0x87 LATIN SMALL LETTER A WITH ACUT
    0x00E0,	// 0x88 LATIN SMALL LETTER A WITH GRAV
    0x00E2,	// 0x89 LATIN SMALL LETTER A WITH CIRCUMFLE
    0x00E4,	// 0x8A LATIN SMALL LETTER A WITH DIAERESI
    0x00E3,	// 0x8B LATIN SMALL LETTER A WITH TILD
    0x00E5,	// 0x8C LATIN SMALL LETTER A WITH RING ABOV
    0x00E7,	// 0x8D LATIN SMALL LETTER C WITH CEDILL
    0x00E9,	// 0x8E LATIN SMALL LETTER E WITH ACUT
    0x00E8,	// 0x8F LATIN SMALL LETTER E WITH GRAV
    0x00EA,	// 0x90 LATIN SMALL LETTER E WITH CIRCUMFLE
    0x00EB,	// 0x91 LATIN SMALL LETTER E WITH DIAERESI
    0x00ED,	// 0x92 LATIN SMALL LETTER I WITH ACUT
    0x00EC,	// 0x93 LATIN SMALL LETTER I WITH GRAV
    0x00EE,	// 0x94 LATIN SMALL LETTER I WITH CIRCUMFLE
    0x00EF,	// 0x95 LATIN SMALL LETTER I WITH DIAERESI
    0x00F1,	// 0x96 LATIN SMALL LETTER N WITH TILD
    0x00F3,	// 0x97 LATIN SMALL LETTER O WITH ACUT
    0x00F2,	// 0x98 LATIN SMALL LETTER O WITH GRAV
    0x00F4,	// 0x99 LATIN SMALL LETTER O WITH CIRCUMFLE
    0x00F6,	// 0x9A LATIN SMALL LETTER O WITH DIAERESI
    0x00F5,	// 0x9B LATIN SMALL LETTER O WITH TILD
    0x00FA,	// 0x9C LATIN SMALL LETTER U WITH ACUT
    0x00F9,	// 0x9D LATIN SMALL LETTER U WITH GRAV
    0x00FB,	// 0x9E LATIN SMALL LETTER U WITH CIRCUMFLE
    0x00FC,	// 0x9F LATIN SMALL LETTER U WITH DIAERESI
    0x2020,	// 0xA0 DAGGE
    0x00B0,	// 0xA1 DEGREE SIG
    0x00A2,	// 0xA2 CENT SIG
    0x00A3,	// 0xA3 POUND SIG
    0x00A7,	// 0xA4 SECTION SIG
    0x2022,	// 0xA5 BULLE
    0x00B6,	// 0xA6 PILCROW SIG
    0x00DF,	// 0xA7 LATIN SMALL LETTER SHARP 
    0x00AE,	// 0xA8 REGISTERED SIG
    0x00A9,	// 0xA9 COPYRIGHT SIG
    0x2122,	// 0xAA TRADE MARK SIG
    0x00B4,	// 0xAB ACUTE ACCEN
    0x00A8,	// 0xAC DIAERESI
    0x2260,	// 0xAD NOT EQUAL T
    0x00C6,	// 0xAE LATIN CAPITAL LETTER A
    0x00D8,	// 0xAF LATIN CAPITAL LETTER O WITH STROK
    0x221E,	// 0xB0 INFINIT
    0x00B1,	// 0xB1 PLUS-MINUS SIG
    0x2264,	// 0xB2 LESS-THAN OR EQUAL T
    0x2265,	// 0xB3 GREATER-THAN OR EQUAL T
    0x00A5,	// 0xB4 YEN SIG
    0x00B5,	// 0xB5 MICRO SIG
    0x2202,	// 0xB6 PARTIAL DIFFERENTIA
    0x2211,	// 0xB7 N-ARY SUMMATIO
    0x220F,	// 0xB8 N-ARY PRODUC
    0x03C0,	// 0xB9 GREEK SMALL LETTER P
    0x222B,	// 0xBA INTEGRA
    0x00AA,	// 0xBB FEMININE ORDINAL INDICATO
    0x00BA,	// 0xBC MASCULINE ORDINAL INDICATO
    0x03A9,	// 0xBD GREEK CAPITAL LETTER OMEG
    0x00E6,	// 0xBE LATIN SMALL LETTER A
    0x00F8,	// 0xBF LATIN SMALL LETTER O WITH STROK
    0x00BF,	// 0xC0 INVERTED QUESTION MAR
    0x00A1,	// 0xC1 INVERTED EXCLAMATION MAR
    0x00AC,	// 0xC2 NOT SIG
    0x221A,	// 0xC3 SQUARE ROO
    0x0192,	// 0xC4 LATIN SMALL LETTER F WITH HOO
    0x2248,	// 0xC5 ALMOST EQUAL T
    0x2206,	// 0xC6 INCREMEN
    0x00AB,	// 0xC7 LEFT-POINTING DOUBLE ANGLE QUOTATION MAR
    0x00BB,	// 0xC8 RIGHT-POINTING DOUBLE ANGLE QUOTATION MAR
    0x2026,	// 0xC9 HORIZONTAL ELLIPSI
    0x00A0,	// 0xCA NO-BREAK SPAC
    0x00C0,	// 0xCB LATIN CAPITAL LETTER A WITH GRAV
    0x00C3,	// 0xCC LATIN CAPITAL LETTER A WITH TILD
    0x00D5,	// 0xCD LATIN CAPITAL LETTER O WITH TILD
    0x0152,	// 0xCE LATIN CAPITAL LIGATURE O
    0x0153,	// 0xCF LATIN SMALL LIGATURE O
    0x2013,	// 0xD0 EN DAS
    0x2014,	// 0xD1 EM DAS
    0x201C,	// 0xD2 LEFT DOUBLE QUOTATION MAR
    0x201D,	// 0xD3 RIGHT DOUBLE QUOTATION MAR
    0x2018,	// 0xD4 LEFT SINGLE QUOTATION MAR
    0x2019,	// 0xD5 RIGHT SINGLE QUOTATION MAR
    0x00F7,	// 0xD6 DIVISION SIG
    0x25CA,	// 0xD7 LOZENG
    0x00FF,	// 0xD8 LATIN SMALL LETTER Y WITH DIAERESI
    0x0178,	// 0xD9 LATIN CAPITAL LETTER Y WITH DIAERESI
    0x2044,	// 0xDA FRACTION SLAS
    0x20AC,	// 0xDB EURO SIG
    0x2039,	// 0xDC SINGLE LEFT-POINTING ANGLE QUOTATION MAR
    0x203A,	// 0xDD SINGLE RIGHT-POINTING ANGLE QUOTATION MAR
    0xFB01,	// 0xDE LATIN SMALL LIGATURE F
    0xFB02,	// 0xDF LATIN SMALL LIGATURE F
    0x2021,	// 0xE0 DOUBLE DAGGE
    0x00B7,	// 0xE1 MIDDLE DO
    0x201A,	// 0xE2 SINGLE LOW-9 QUOTATION MAR
    0x201E,	// 0xE3 DOUBLE LOW-9 QUOTATION MAR
    0x2030,	// 0xE4 PER MILLE SIG
    0x00C2,	// 0xE5 LATIN CAPITAL LETTER A WITH CIRCUMFLE
    0x00CA,	// 0xE6 LATIN CAPITAL LETTER E WITH CIRCUMFLE
    0x00C1,	// 0xE7 LATIN CAPITAL LETTER A WITH ACUT
    0x00CB,	// 0xE8 LATIN CAPITAL LETTER E WITH DIAERESI
    0x00C8,	// 0xE9 LATIN CAPITAL LETTER E WITH GRAV
    0x00CD,	// 0xEA LATIN CAPITAL LETTER I WITH ACUT
    0x00CE,	// 0xEB LATIN CAPITAL LETTER I WITH CIRCUMFLE
    0x00CF,	// 0xEC LATIN CAPITAL LETTER I WITH DIAERESI
    0x00CC,	// 0xED LATIN CAPITAL LETTER I WITH GRAV
    0x00D3,	// 0xEE LATIN CAPITAL LETTER O WITH ACUT
    0x00D4,	// 0xEF LATIN CAPITAL LETTER O WITH CIRCUMFLE
    0xF8FF,	// 0xF0 Apple logo (copyrighted
    0x00D2,	// 0xF1 LATIN CAPITAL LETTER O WITH GRAV
    0x00DA,	// 0xF2 LATIN CAPITAL LETTER U WITH ACUT
    0x00DB,	// 0xF3 LATIN CAPITAL LETTER U WITH CIRCUMFLE
    0x00D9,	// 0xF4 LATIN CAPITAL LETTER U WITH GRAV
    0x0131,	// 0xF5 LATIN SMALL LETTER DOTLESS 
    0x02C6,	// 0xF6 MODIFIER LETTER CIRCUMFLEX ACCEN
    0x02DC,	// 0xF7 SMALL TILD
    0x00AF,	// 0xF8 MACRO
    0x02D8,	// 0xF9 BREV
    0x02D9,	// 0xFA DOT ABOV
    0x02DA,	// 0xFB RING ABOV
    0x00B8,	// 0xFC CEDILL
    0x02DD,	// 0xFD DOUBLE ACUTE ACCEN
    0x02DB,	// 0xFE OGONE
    0x02C7	// 0xFF CARON

};

CharSetCvt::MapEnt CharSetCvtUTF8toMACROMAN::othermap[] = {

0x00A0,	0xCA,	// NO-BREAK SPACE
0x00A1,	0xC1,	// INVERTED EXCLAMATION MARK
0x00A2,	0xA2,	// CENT SIGN
0x00A3,	0xA3,	// POUND SIGN
0x00A5,	0xB4,	// YEN SIGN
0x00A7,	0xA4,	// SECTION SIGN
0x00A8,	0xAC,	// DIAERESIS
0x00A9,	0xA9,	// COPYRIGHT SIGN
0x00AA,	0xBB,	// FEMININE ORDINAL INDICATOR
0x00AB,	0xC7,	// LEFT-POINTING DOUBLE ANGLE QUOTATION MARK
0x00AC,	0xC2,	// NOT SIGN
0x00AE,	0xA8,	// REGISTERED SIGN
0x00AF,	0xF8,	// MACRON
0x00B0,	0xA1,	// DEGREE SIGN
0x00B1,	0xB1,	// PLUS-MINUS SIGN
0x00B4,	0xAB,	// ACUTE ACCENT
0x00B5,	0xB5,	// MICRO SIGN
0x00B6,	0xA6,	// PILCROW SIGN
0x00B7,	0xE1,	// MIDDLE DOT
0x00B8,	0xFC,	// CEDILLA
0x00BA,	0xBC,	// MASCULINE ORDINAL INDICATOR
0x00BB,	0xC8,	// RIGHT-POINTING DOUBLE ANGLE QUOTATION MARK
0x00BF,	0xC0,	// INVERTED QUESTION MARK
0x00C0,	0xCB,	// LATIN CAPITAL LETTER A WITH GRAVE
0x00C1,	0xE7,	// LATIN CAPITAL LETTER A WITH ACUTE
0x00C2,	0xE5,	// LATIN CAPITAL LETTER A WITH CIRCUMFLEX
0x00C3,	0xCC,	// LATIN CAPITAL LETTER A WITH TILDE
0x00C4,	0x80,	// LATIN CAPITAL LETTER A WITH DIAERESIS
0x00C5,	0x81,	// LATIN CAPITAL LETTER A WITH RING ABOVE
0x00C6,	0xAE,	// LATIN CAPITAL LETTER AE
0x00C7,	0x82,	// LATIN CAPITAL LETTER C WITH CEDILLA
0x00C8,	0xE9,	// LATIN CAPITAL LETTER E WITH GRAVE
0x00C9,	0x83,	// LATIN CAPITAL LETTER E WITH ACUTE
0x00CA,	0xE6,	// LATIN CAPITAL LETTER E WITH CIRCUMFLEX
0x00CB,	0xE8,	// LATIN CAPITAL LETTER E WITH DIAERESIS
0x00CC,	0xED,	// LATIN CAPITAL LETTER I WITH GRAVE
0x00CD,	0xEA,	// LATIN CAPITAL LETTER I WITH ACUTE
0x00CE,	0xEB,	// LATIN CAPITAL LETTER I WITH CIRCUMFLEX
0x00CF,	0xEC,	// LATIN CAPITAL LETTER I WITH DIAERESIS
0x00D1,	0x84,	// LATIN CAPITAL LETTER N WITH TILDE
0x00D2,	0xF1,	// LATIN CAPITAL LETTER O WITH GRAVE
0x00D3,	0xEE,	// LATIN CAPITAL LETTER O WITH ACUTE
0x00D4,	0xEF,	// LATIN CAPITAL LETTER O WITH CIRCUMFLEX
0x00D5,	0xCD,	// LATIN CAPITAL LETTER O WITH TILDE
0x00D6,	0x85,	// LATIN CAPITAL LETTER O WITH DIAERESIS
0x00D8,	0xAF,	// LATIN CAPITAL LETTER O WITH STROKE
0x00D9,	0xF4,	// LATIN CAPITAL LETTER U WITH GRAVE
0x00DA,	0xF2,	// LATIN CAPITAL LETTER U WITH ACUTE
0x00DB,	0xF3,	// LATIN CAPITAL LETTER U WITH CIRCUMFLEX
0x00DC,	0x86,	// LATIN CAPITAL LETTER U WITH DIAERESIS
0x00DF,	0xA7,	// LATIN SMALL LETTER SHARP S
0x00E0,	0x88,	// LATIN SMALL LETTER A WITH GRAVE
0x00E1,	0x87,	// LATIN SMALL LETTER A WITH ACUTE
0x00E2,	0x89,	// LATIN SMALL LETTER A WITH CIRCUMFLEX
0x00E3,	0x8B,	// LATIN SMALL LETTER A WITH TILDE
0x00E4,	0x8A,	// LATIN SMALL LETTER A WITH DIAERESIS
0x00E5,	0x8C,	// LATIN SMALL LETTER A WITH RING ABOVE
0x00E6,	0xBE,	// LATIN SMALL LETTER AE
0x00E7,	0x8D,	// LATIN SMALL LETTER C WITH CEDILLA
0x00E8,	0x8F,	// LATIN SMALL LETTER E WITH GRAVE
0x00E9,	0x8E,	// LATIN SMALL LETTER E WITH ACUTE
0x00EA,	0x90,	// LATIN SMALL LETTER E WITH CIRCUMFLEX
0x00EB,	0x91,	// LATIN SMALL LETTER E WITH DIAERESIS
0x00EC,	0x93,	// LATIN SMALL LETTER I WITH GRAVE
0x00ED,	0x92,	// LATIN SMALL LETTER I WITH ACUTE
0x00EE,	0x94,	// LATIN SMALL LETTER I WITH CIRCUMFLEX
0x00EF,	0x95,	// LATIN SMALL LETTER I WITH DIAERESIS
0x00F1,	0x96,	// LATIN SMALL LETTER N WITH TILDE
0x00F2,	0x98,	// LATIN SMALL LETTER O WITH GRAVE
0x00F3,	0x97,	// LATIN SMALL LETTER O WITH ACUTE
0x00F4,	0x99,	// LATIN SMALL LETTER O WITH CIRCUMFLEX
0x00F5,	0x9B,	// LATIN SMALL LETTER O WITH TILDE
0x00F6,	0x9A,	// LATIN SMALL LETTER O WITH DIAERESIS
0x00F7,	0xD6,	// DIVISION SIGN
0x00F8,	0xBF,	// LATIN SMALL LETTER O WITH STROKE
0x00F9,	0x9D,	// LATIN SMALL LETTER U WITH GRAVE
0x00FA,	0x9C,	// LATIN SMALL LETTER U WITH ACUTE
0x00FB,	0x9E,	// LATIN SMALL LETTER U WITH CIRCUMFLEX
0x00FC,	0x9F,	// LATIN SMALL LETTER U WITH DIAERESIS
0x00FF,	0xD8,	// LATIN SMALL LETTER Y WITH DIAERESIS
0x0131,	0xF5,	// LATIN SMALL LETTER DOTLESS I
0x0152,	0xCE,	// LATIN CAPITAL LIGATURE OE
0x0153,	0xCF,	// LATIN SMALL LIGATURE OE
0x0178,	0xD9,	// LATIN CAPITAL LETTER Y WITH DIAERESIS
0x0192,	0xC4,	// LATIN SMALL LETTER F WITH HOOK
0x02C6,	0xF6,	// MODIFIER LETTER CIRCUMFLEX ACCENT
0x02C7,	0xFF,	// CARON
0x02D8,	0xF9,	// BREVE
0x02D9,	0xFA,	// DOT ABOVE
0x02DA,	0xFB,	// RING ABOVE
0x02DB,	0xFE,	// OGONEK
0x02DC,	0xF7,	// SMALL TILDE
0x02DD,	0xFD,	// DOUBLE ACUTE ACCENT
0x03A9,	0xBD,	// GREEK CAPITAL LETTER OMEGA
0x03C0,	0xB9,	// GREEK SMALL LETTER PI
0x2013,	0xD0,	// EN DASH
0x2014,	0xD1,	// EM DASH
0x2018,	0xD4,	// LEFT SINGLE QUOTATION MARK
0x2019,	0xD5,	// RIGHT SINGLE QUOTATION MARK
0x201A,	0xE2,	// SINGLE LOW-9 QUOTATION MARK
0x201C,	0xD2,	// LEFT DOUBLE QUOTATION MARK
0x201D,	0xD3,	// RIGHT DOUBLE QUOTATION MARK
0x201E,	0xE3,	// DOUBLE LOW-9 QUOTATION MARK
0x2020,	0xA0,	// DAGGER
0x2021,	0xE0,	// DOUBLE DAGGER
0x2022,	0xA5,	// BULLET
0x2026,	0xC9,	// HORIZONTAL ELLIPSIS
0x2030,	0xE4,	// PER MILLE SIGN
0x2039,	0xDC,	// SINGLE LEFT-POINTING ANGLE QUOTATION MARK
0x203A,	0xDD,	// SINGLE RIGHT-POINTING ANGLE QUOTATION MARK
0x2044,	0xDA,	// FRACTION SLASH
0x20AC,	0xDB,	// EURO SIGN
0x2122,	0xAA,	// TRADE MARK SIGN
0x2202,	0xB6,	// PARTIAL DIFFERENTIAL
0x2206,	0xC6,	// INCREMENT
0x220F,	0xB8,	// N-ARY PRODUCT
0x2211,	0xB7,	// N-ARY SUMMATION
0x221A,	0xC3,	// SQUARE ROOT
0x221E,	0xB0,	// INFINITY
0x222B,	0xBA,	// INTEGRAL
0x2248,	0xC5,	// ALMOST EQUAL TO
0x2260,	0xAD,	// NOT EQUAL TO
0x2264,	0xB2,	// LESS-THAN OR EQUAL TO
0x2265,	0xB3,	// GREATER-THAN OR EQUAL TO
0x25CA,	0xD7,	// LOZENGE
0xF8FF,	0xF0,	// Apple logo (copyrighted)
0xFB01,	0xDE,	// LATIN SMALL LIGATURE FI
0xFB02,	0xDF	// LATIN SMALL LIGATURE FL

};

CharSetCvt *
CharSetCvtUTF8toMACROMAN::Clone()
{
    return new CharSetCvtUTF8toMACROMAN;
}

CharSetCvt *
CharSetCvtUTF8toMACROMAN::ReverseCvt()
{
    return new CharSetCvtMACROMANtoUTF8;
}

CharStep *
CharSetCvtUTF8toMACROMAN::FromCharStep(char *p)
{
    return new CharStepUTF8(p);
}

CharSetCvt *
CharSetCvtMACROMANtoUTF8::Clone()
{
    return new CharSetCvtMACROMANtoUTF8;
}

CharSetCvt *
CharSetCvtMACROMANtoUTF8::ReverseCvt()
{
    return new CharSetCvtUTF8toMACROMAN;
}

int
CharSetCvtUTF8toMACROMAN::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    return CvtUTF8toSimple(sourcestart, sourceend, targetstart, targetend,
			   othermap, sizeof(othermap)/sizeof(othermap[0]));
}

int
CharSetCvtMACROMANtoUTF8::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    return CvtSimpletoUTF8(sourcestart, sourceend, targetstart, targetend,
			   oddmap, 0x80);
}

unsigned short CharSetCvt8859_15toUTF8::oddmap[] = {

    0x00A0,	// 0xA0	NO-BREAK SPACE
    0x00A1,	// 0xA1	INVERTED EXCLAMATION MARK
    0x00A2,	// 0xA2	CENT SIGN
    0x00A3,	// 0xA3	POUND SIGN
    0x20AC,	// 0xA4	EURO SIGN
    0x00A5,	// 0xA5	YEN SIGN
    0x0160,	// 0xA6	LATIN CAPITAL LETTER S WITH CARON
    0x00A7,	// 0xA7	SECTION SIGN
    0x0161,	// 0xA8	LATIN SMALL LETTER S WITH CARON
    0x00A9,	// 0xA9	COPYRIGHT SIGN
    0x00AA,	// 0xAA	FEMININE ORDINAL INDICATOR
    0x00AB,	// 0xAB	LEFT-POINTING DOUBLE ANGLE QUOTATION MARK
    0x00AC,	// 0xAC	NOT SIGN
    0x00AD,	// 0xAD	SOFT HYPHEN
    0x00AE,	// 0xAE	REGISTERED SIGN
    0x00AF,	// 0xAF	MACRON
    0x00B0,	// 0xB0	DEGREE SIGN
    0x00B1,	// 0xB1	PLUS-MINUS SIGN
    0x00B2,	// 0xB2	SUPERSCRIPT TWO
    0x00B3,	// 0xB3	SUPERSCRIPT THREE
    0x017D,	// 0xB4	LATIN CAPITAL LETTER Z WITH CARON
    0x00B5,	// 0xB5	MICRO SIGN
    0x00B6,	// 0xB6	PILCROW SIGN
    0x00B7,	// 0xB7	MIDDLE DOT
    0x017E,	// 0xB8	LATIN SMALL LETTER Z WITH CARON
    0x00B9,	// 0xB9	SUPERSCRIPT ONE
    0x00BA,	// 0xBA	MASCULINE ORDINAL INDICATOR
    0x00BB,	// 0xBB	RIGHT-POINTING DOUBLE ANGLE QUOTATION MARK
    0x0152,	// 0xBC	LATIN CAPITAL LIGATURE OE
    0x0153,	// 0xBD	LATIN SMALL LIGATURE OE
    0x0178,	// 0xBE	LATIN CAPITAL LETTER Y WITH DIAERESIS
    0x00BF,	// 0xBF	INVERTED QUESTION MARK
    0x00C0,	// 0xC0	LATIN CAPITAL LETTER A WITH GRAVE
    0x00C1,	// 0xC1	LATIN CAPITAL LETTER A WITH ACUTE
    0x00C2,	// 0xC2	LATIN CAPITAL LETTER A WITH CIRCUMFLEX
    0x00C3,	// 0xC3	LATIN CAPITAL LETTER A WITH TILDE
    0x00C4,	// 0xC4	LATIN CAPITAL LETTER A WITH DIAERESIS
    0x00C5,	// 0xC5	LATIN CAPITAL LETTER A WITH RING ABOVE
    0x00C6,	// 0xC6	LATIN CAPITAL LETTER AE
    0x00C7,	// 0xC7	LATIN CAPITAL LETTER C WITH CEDILLA
    0x00C8,	// 0xC8	LATIN CAPITAL LETTER E WITH GRAVE
    0x00C9,	// 0xC9	LATIN CAPITAL LETTER E WITH ACUTE
    0x00CA,	// 0xCA	LATIN CAPITAL LETTER E WITH CIRCUMFLEX
    0x00CB,	// 0xCB	LATIN CAPITAL LETTER E WITH DIAERESIS
    0x00CC,	// 0xCC	LATIN CAPITAL LETTER I WITH GRAVE
    0x00CD,	// 0xCD	LATIN CAPITAL LETTER I WITH ACUTE
    0x00CE,	// 0xCE	LATIN CAPITAL LETTER I WITH CIRCUMFLEX
    0x00CF,	// 0xCF	LATIN CAPITAL LETTER I WITH DIAERESIS
    0x00D0,	// 0xD0	LATIN CAPITAL LETTER ETH
    0x00D1,	// 0xD1	LATIN CAPITAL LETTER N WITH TILDE
    0x00D2,	// 0xD2	LATIN CAPITAL LETTER O WITH GRAVE
    0x00D3,	// 0xD3	LATIN CAPITAL LETTER O WITH ACUTE
    0x00D4,	// 0xD4	LATIN CAPITAL LETTER O WITH CIRCUMFLEX
    0x00D5,	// 0xD5	LATIN CAPITAL LETTER O WITH TILDE
    0x00D6,	// 0xD6	LATIN CAPITAL LETTER O WITH DIAERESIS
    0x00D7,	// 0xD7	MULTIPLICATION SIGN
    0x00D8,	// 0xD8	LATIN CAPITAL LETTER O WITH STROKE
    0x00D9,	// 0xD9	LATIN CAPITAL LETTER U WITH GRAVE
    0x00DA,	// 0xDA	LATIN CAPITAL LETTER U WITH ACUTE
    0x00DB,	// 0xDB	LATIN CAPITAL LETTER U WITH CIRCUMFLEX
    0x00DC,	// 0xDC	LATIN CAPITAL LETTER U WITH DIAERESIS
    0x00DD,	// 0xDD	LATIN CAPITAL LETTER Y WITH ACUTE
    0x00DE,	// 0xDE	LATIN CAPITAL LETTER THORN
    0x00DF,	// 0xDF	LATIN SMALL LETTER SHARP S
    0x00E0,	// 0xE0	LATIN SMALL LETTER A WITH GRAVE
    0x00E1,	// 0xE1	LATIN SMALL LETTER A WITH ACUTE
    0x00E2,	// 0xE2	LATIN SMALL LETTER A WITH CIRCUMFLEX
    0x00E3,	// 0xE3	LATIN SMALL LETTER A WITH TILDE
    0x00E4,	// 0xE4	LATIN SMALL LETTER A WITH DIAERESIS
    0x00E5,	// 0xE5	LATIN SMALL LETTER A WITH RING ABOVE
    0x00E6,	// 0xE6	LATIN SMALL LETTER AE
    0x00E7,	// 0xE7	LATIN SMALL LETTER C WITH CEDILLA
    0x00E8,	// 0xE8	LATIN SMALL LETTER E WITH GRAVE
    0x00E9,	// 0xE9	LATIN SMALL LETTER E WITH ACUTE
    0x00EA,	// 0xEA	LATIN SMALL LETTER E WITH CIRCUMFLEX
    0x00EB,	// 0xEB	LATIN SMALL LETTER E WITH DIAERESIS
    0x00EC,	// 0xEC	LATIN SMALL LETTER I WITH GRAVE
    0x00ED,	// 0xED	LATIN SMALL LETTER I WITH ACUTE
    0x00EE,	// 0xEE	LATIN SMALL LETTER I WITH CIRCUMFLEX
    0x00EF,	// 0xEF	LATIN SMALL LETTER I WITH DIAERESIS
    0x00F0,	// 0xF0	LATIN SMALL LETTER ETH
    0x00F1,	// 0xF1	LATIN SMALL LETTER N WITH TILDE
    0x00F2,	// 0xF2	LATIN SMALL LETTER O WITH GRAVE
    0x00F3,	// 0xF3	LATIN SMALL LETTER O WITH ACUTE
    0x00F4,	// 0xF4	LATIN SMALL LETTER O WITH CIRCUMFLEX
    0x00F5,	// 0xF5	LATIN SMALL LETTER O WITH TILDE
    0x00F6,	// 0xF6	LATIN SMALL LETTER O WITH DIAERESIS
    0x00F7,	// 0xF7	DIVISION SIGN
    0x00F8,	// 0xF8	LATIN SMALL LETTER O WITH STROKE
    0x00F9,	// 0xF9	LATIN SMALL LETTER U WITH GRAVE
    0x00FA,	// 0xFA	LATIN SMALL LETTER U WITH ACUTE
    0x00FB,	// 0xFB	LATIN SMALL LETTER U WITH CIRCUMFLEX
    0x00FC,	// 0xFC	LATIN SMALL LETTER U WITH DIAERESIS
    0x00FD,	// 0xFD	LATIN SMALL LETTER Y WITH ACUTE
    0x00FE,	// 0xFE	LATIN SMALL LETTER THORN
    0x00FF	// 0xFF	LATIN SMALL LETTER Y WITH DIAERESIS

};

CharSetCvt::MapEnt CharSetCvtUTF8to8859_15::othermap[] = {

    0x00A0,	0xA0,	//	NO-BREAK SPACE
    0x00A1,	0xA1,	//	INVERTED EXCLAMATION MARK
    0x00A2,	0xA2,	//	CENT SIGN
    0x00A3,	0xA3,	//	POUND SIGN
    0x00A5,	0xA5,	//	YEN SIGN
    0x00A7,	0xA7,	//	SECTION SIGN
    0x00A9,	0xA9,	//	COPYRIGHT SIGN
    0x00AA,	0xAA,	//	FEMININE ORDINAL INDICATOR
    0x00AB,	0xAB,	//	LEFT-POINTING DOUBLE ANGLE QUOTATION MARK
    0x00AC,	0xAC,	//	NOT SIGN
    0x00AD,	0xAD,	//	SOFT HYPHEN
    0x00AE,	0xAE,	//	REGISTERED SIGN
    0x00AF,	0xAF,	//	MACRON
    0x00B0,	0xB0,	//	DEGREE SIGN
    0x00B1,	0xB1,	//	PLUS-MINUS SIGN
    0x00B2,	0xB2,	//	SUPERSCRIPT TWO
    0x00B3,	0xB3,	//	SUPERSCRIPT THREE
    0x00B5,	0xB5,	//	MICRO SIGN
    0x00B6,	0xB6,	//	PILCROW SIGN
    0x00B7,	0xB7,	//	MIDDLE DOT
    0x00B9,	0xB9,	//	SUPERSCRIPT ONE
    0x00BA,	0xBA,	//	MASCULINE ORDINAL INDICATOR
    0x00BB,	0xBB,	//	RIGHT-POINTING DOUBLE ANGLE QUOTATION MARK
    0x00BF,	0xBF,	//	INVERTED QUESTION MARK
    0x00C0,	0xC0,	//	LATIN CAPITAL LETTER A WITH GRAVE
    0x00C1,	0xC1,	//	LATIN CAPITAL LETTER A WITH ACUTE
    0x00C2,	0xC2,	//	LATIN CAPITAL LETTER A WITH CIRCUMFLEX
    0x00C3,	0xC3,	//	LATIN CAPITAL LETTER A WITH TILDE
    0x00C4,	0xC4,	//	LATIN CAPITAL LETTER A WITH DIAERESIS
    0x00C5,	0xC5,	//	LATIN CAPITAL LETTER A WITH RING ABOVE
    0x00C6,	0xC6,	//	LATIN CAPITAL LETTER AE
    0x00C7,	0xC7,	//	LATIN CAPITAL LETTER C WITH CEDILLA
    0x00C8,	0xC8,	//	LATIN CAPITAL LETTER E WITH GRAVE
    0x00C9,	0xC9,	//	LATIN CAPITAL LETTER E WITH ACUTE
    0x00CA,	0xCA,	//	LATIN CAPITAL LETTER E WITH CIRCUMFLEX
    0x00CB,	0xCB,	//	LATIN CAPITAL LETTER E WITH DIAERESIS
    0x00CC,	0xCC,	//	LATIN CAPITAL LETTER I WITH GRAVE
    0x00CD,	0xCD,	//	LATIN CAPITAL LETTER I WITH ACUTE
    0x00CE,	0xCE,	//	LATIN CAPITAL LETTER I WITH CIRCUMFLEX
    0x00CF,	0xCF,	//	LATIN CAPITAL LETTER I WITH DIAERESIS
    0x00D0,	0xD0,	//	LATIN CAPITAL LETTER ETH
    0x00D1,	0xD1,	//	LATIN CAPITAL LETTER N WITH TILDE
    0x00D2,	0xD2,	//	LATIN CAPITAL LETTER O WITH GRAVE
    0x00D3,	0xD3,	//	LATIN CAPITAL LETTER O WITH ACUTE
    0x00D4,	0xD4,	//	LATIN CAPITAL LETTER O WITH CIRCUMFLEX
    0x00D5,	0xD5,	//	LATIN CAPITAL LETTER O WITH TILDE
    0x00D6,	0xD6,	//	LATIN CAPITAL LETTER O WITH DIAERESIS
    0x00D7,	0xD7,	//	MULTIPLICATION SIGN
    0x00D8,	0xD8,	//	LATIN CAPITAL LETTER O WITH STROKE
    0x00D9,	0xD9,	//	LATIN CAPITAL LETTER U WITH GRAVE
    0x00DA,	0xDA,	//	LATIN CAPITAL LETTER U WITH ACUTE
    0x00DB,	0xDB,	//	LATIN CAPITAL LETTER U WITH CIRCUMFLEX
    0x00DC,	0xDC,	//	LATIN CAPITAL LETTER U WITH DIAERESIS
    0x00DD,	0xDD,	//	LATIN CAPITAL LETTER Y WITH ACUTE
    0x00DE,	0xDE,	//	LATIN CAPITAL LETTER THORN
    0x00DF,	0xDF,	//	LATIN SMALL LETTER SHARP S
    0x00E0,	0xE0,	//	LATIN SMALL LETTER A WITH GRAVE
    0x00E1,	0xE1,	//	LATIN SMALL LETTER A WITH ACUTE
    0x00E2,	0xE2,	//	LATIN SMALL LETTER A WITH CIRCUMFLEX
    0x00E3,	0xE3,	//	LATIN SMALL LETTER A WITH TILDE
    0x00E4,	0xE4,	//	LATIN SMALL LETTER A WITH DIAERESIS
    0x00E5,	0xE5,	//	LATIN SMALL LETTER A WITH RING ABOVE
    0x00E6,	0xE6,	//	LATIN SMALL LETTER AE
    0x00E7,	0xE7,	//	LATIN SMALL LETTER C WITH CEDILLA
    0x00E8,	0xE8,	//	LATIN SMALL LETTER E WITH GRAVE
    0x00E9,	0xE9,	//	LATIN SMALL LETTER E WITH ACUTE
    0x00EA,	0xEA,	//	LATIN SMALL LETTER E WITH CIRCUMFLEX
    0x00EB,	0xEB,	//	LATIN SMALL LETTER E WITH DIAERESIS
    0x00EC,	0xEC,	//	LATIN SMALL LETTER I WITH GRAVE
    0x00ED,	0xED,	//	LATIN SMALL LETTER I WITH ACUTE
    0x00EE,	0xEE,	//	LATIN SMALL LETTER I WITH CIRCUMFLEX
    0x00EF,	0xEF,	//	LATIN SMALL LETTER I WITH DIAERESIS
    0x00F0,	0xF0,	//	LATIN SMALL LETTER ETH
    0x00F1,	0xF1,	//	LATIN SMALL LETTER N WITH TILDE
    0x00F2,	0xF2,	//	LATIN SMALL LETTER O WITH GRAVE
    0x00F3,	0xF3,	//	LATIN SMALL LETTER O WITH ACUTE
    0x00F4,	0xF4,	//	LATIN SMALL LETTER O WITH CIRCUMFLEX
    0x00F5,	0xF5,	//	LATIN SMALL LETTER O WITH TILDE
    0x00F6,	0xF6,	//	LATIN SMALL LETTER O WITH DIAERESIS
    0x00F7,	0xF7,	//	DIVISION SIGN
    0x00F8,	0xF8,	//	LATIN SMALL LETTER O WITH STROKE
    0x00F9,	0xF9,	//	LATIN SMALL LETTER U WITH GRAVE
    0x00FA,	0xFA,	//	LATIN SMALL LETTER U WITH ACUTE
    0x00FB,	0xFB,	//	LATIN SMALL LETTER U WITH CIRCUMFLEX
    0x00FC,	0xFC,	//	LATIN SMALL LETTER U WITH DIAERESIS
    0x00FD,	0xFD,	//	LATIN SMALL LETTER Y WITH ACUTE
    0x00FE,	0xFE,	//	LATIN SMALL LETTER THORN
    0x00FF,	0xFF,	//	LATIN SMALL LETTER Y WITH DIAERESIS
    0x0152,	0xBC,	//	LATIN CAPITAL LIGATURE OE
    0x0153,	0xBD,	//	LATIN SMALL LIGATURE OE
    0x0160,	0xA6,	//	LATIN CAPITAL LETTER S WITH CARON
    0x0161,	0xA8,	//	LATIN SMALL LETTER S WITH CARON
    0x0178,	0xBE,	//	LATIN CAPITAL LETTER Y WITH DIAERESIS
    0x017D,	0xB4,	//	LATIN CAPITAL LETTER Z WITH CARON
    0x017E,	0xB8,	//	LATIN SMALL LETTER Z WITH CARON
    0x20AC,	0xA4	//	EURO SIGN

};

CharSetCvt *
CharSetCvtUTF8to8859_15::Clone()
{
    return new CharSetCvtUTF8to8859_15;
}

CharSetCvt *
CharSetCvtUTF8to8859_15::ReverseCvt()
{
    return new CharSetCvt8859_15toUTF8;
}

CharStep *
CharSetCvtUTF8to8859_15::FromCharStep(char *p)
{
    return new CharStepUTF8(p);
}

CharSetCvt *
CharSetCvt8859_15toUTF8::Clone()
{
    return new CharSetCvt8859_15toUTF8;
}

CharSetCvt *
CharSetCvt8859_15toUTF8::ReverseCvt()
{
    return new CharSetCvtUTF8to8859_15;
}

int
CharSetCvtUTF8to8859_15::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    return CvtUTF8toSimple(sourcestart, sourceend, targetstart, targetend,
			   othermap, sizeof(othermap)/sizeof(othermap[0]));
}

int
CharSetCvt8859_15toUTF8::Cvt(const char **sourcestart, const char *sourceend,
		char **targetstart, char *targetend)
{
    return CvtSimpletoUTF8(sourcestart, sourceend, targetstart, targetend,
			   oddmap, 0xa0);
}

CharSetApi::CharSet
CharSetApi::Lookup(const char *name)
{
    StrRef n(name);
    if (n == "utf8") return UTF_8;
    if (n == "utf16") return UTF_16;
    if (n == "iso8859-1") return ISO8859_1;
    if (n == "shiftjis") return SHIFTJIS;
    if (n == "eucjp") return EUCJP;
    if (n == "winansi") return WIN_US_ANSI;
    if (n == "winoem") return WIN_US_OEM;
    if (n == "macosroman") return MACOS_ROMAN;
    if (n == "none") return NOCONV;
    if (n == "iso8859-15") return ISO8859_15;
    return (CharSet)-1;
}
