/* ================================================================ */
/*
File:   cvtutf.h
Author: Mark E. Davis
Copyright (C) 1994 Taligent, Inc. All rights reserved.
*/
/* ================================================================ */

#ifndef CVTUTF_H
#define CVTUTF_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long   UCS4;
typedef unsigned short  UCS2;
typedef unsigned short  UTF16;
typedef unsigned char   UTF8;

typedef enum {
    ok,                 /* conversion successful */
    sourceExhausted,    /* partial character in source, but hit end */
    targetExhausted     /* insuff. room in target for conversion */
} ConversionResult;

ConversionResult ConvertUCS4toUTF16 (
        UCS4** sourceStart, const UCS4* sourceEnd,
        UTF16** targetStart, const UTF16* targetEnd);

ConversionResult ConvertUTF16toUCS4 (
        UTF16** sourceStart, UTF16* sourceEnd,
        UCS4** targetStart, const UCS4* targetEnd);

ConversionResult ConvertUTF16toUTF8 (
        UTF16** sourceStart, const UTF16* sourceEnd,
        UTF8** targetStart, const UTF8* targetEnd);

ConversionResult ConvertUTF8toUTF16 (
        UTF8** sourceStart, UTF8* sourceEnd,
        UTF16** targetStart, const UTF16* targetEnd);

ConversionResult ConvertUCS4toUTF8 (
        UCS4** sourceStart, const UCS4* sourceEnd,
        UTF8** targetStart, const UTF8* targetEnd);

ConversionResult ConvertUTF8toUCS4 (
        UTF8** sourceStart, UTF8* sourceEnd,
        UCS4** targetStart, const UCS4* targetEnd);

#ifdef __cplusplus
}
#endif

#endif
