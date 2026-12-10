/*
 * Copyright 2001 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

class CharStep;

/*
 * CharSetCvt.h - Character set converters
 */

class CharSetCvt : public CharSetApi {
public:
    enum Errors {
	NONE = 0, NOMAPPING, PARTIALCHAR
    };

    static CharSetCvt *FindCvt(CharSet from, CharSet to);

    virtual ~CharSetCvt();

    // If you call reverse or clone you must delete the charset
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);

    virtual int LastErr();

    virtual void ResetErr();

    /* convert buffer into an allocated buffer, caller must free result */
    virtual char *CvtBuffer(const char *, int len, int *retlen = 0);

    /* convert buffer into an managed buffer, caller must copy result
       out before calling this again */
    virtual const char *FastCvt(const char *, int len, int *retlen = 0);

    /* convert buffer into an managed buffer, caller must copy result
       out before calling this again - substitute '?' for bad mappings */
    virtual const char *FastCvtQues(const char *, int len, int *retlen = 0);

    struct MapEnt {
	unsigned short cfrom, cto;
    };

protected:
    CharSetCvt() : lasterr(0), fastbuf(0), fastsize(0) {}

    int lasterr;

    void doverify( MapEnt *, int, MapEnt *, int );
    void dodump( MapEnt *, int );
    virtual void printmap( unsigned short, unsigned short, unsigned short );
    virtual void printmap( unsigned short, unsigned short );
    virtual CharStep *FromCharStep(char *);

    static unsigned short MapThru( unsigned short, MapEnt *,
		int, unsigned short );

    int CvtUTF8toSimple( const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend,
		    MapEnt *map, int mapsize );

    int CvtSimpletoUTF8( const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend,
		    unsigned short *map, int off );

private:
    char *fastbuf;
    int fastsize;

    CharSetCvt(const CharSetCvt &);	// to prevent copys
    void operator =(const CharSetCvt &);	// to prevent assignment
};

class CharSetCvtUTF816 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
};

class CharSetCvtUTF168 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
};

class CharSetCvtUTF8to8859_1 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    virtual CharStep *FromCharStep(char *);
};

class CharSetCvt8859_1toUTF8 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
};

class CharSetCvtUTF8toWINANSI : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    virtual CharStep *FromCharStep(char *);
    static MapEnt othermap[];
};

class CharSetCvtWINANSItoUTF8 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    static unsigned short oddmap[];
};

class CharSetCvtUTF8toWINCP : public CharSetCvt {
public:
    CharSetCvtUTF8toWINCP(int cp = 0);

    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    int cp;
    virtual CharStep *FromCharStep(char *);
    static MapEnt othermap[];
};

class CharSetCvtWINCPtoUTF8 : public CharSetCvt {
public:
    CharSetCvtWINCPtoUTF8(int cp = 0);

    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    int cp;
    static unsigned short oddmap[];
};

class CharSetCvtUTF8toMACROMAN : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    virtual CharStep *FromCharStep(char *);
    static MapEnt othermap[];
};

class CharSetCvtMACROMANtoUTF8 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    static unsigned short oddmap[];
};

class CharSetCvtUTF8to8859_15 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    virtual CharStep *FromCharStep(char *);
    static MapEnt othermap[];
};

class CharSetCvt8859_15toUTF8 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    static unsigned short oddmap[];
};

class CharSetCvtUTF8toShiftJis : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    virtual CharStep *FromCharStep(char *);
    virtual void printmap( unsigned short, unsigned short, unsigned short );
    virtual void printmap( unsigned short, unsigned short );
    static MapEnt UCS2toShiftJis[];
    static int MapCount();
};

class CharSetCvtShiftJistoUTF8 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    virtual void printmap( unsigned short, unsigned short, unsigned short );
    virtual void printmap( unsigned short, unsigned short );
    static MapEnt ShiftJistoUCS2[];
    static int MapCount();
};

class CharSetCvtUTF8toEUCJP : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    virtual CharStep *FromCharStep(char *);
    virtual void printmap( unsigned short, unsigned short, unsigned short );
    virtual void printmap( unsigned short, unsigned short );
    static MapEnt UCS2toEUCJP[];
    static int MapCount();
};

class CharSetCvtEUCJPtoUTF8 : public CharSetCvt {
public:
    virtual CharSetCvt *Clone();

    virtual CharSetCvt *ReverseCvt();

    virtual int Cvt(const char **sourcestart, const char *sourceend,
		    char **targetstart, char *targetend);
private:
    virtual void printmap( unsigned short, unsigned short, unsigned short );
    virtual void printmap( unsigned short, unsigned short );
    static MapEnt EUCJPtoUCS2[];
    static int MapCount();
};

extern "C" {
extern char bytesFromUTF8[];
extern unsigned long offsetsFromUTF8[];
}
