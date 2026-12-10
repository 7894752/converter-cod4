/*
 * Copyright 1995, 1996 Perforce Software.  All rights reserved.
 *
 * This file is part of Perforce - the FAST SCM System.
 */

# include <stdhdrs.h>

# include <debug.h>
# include <strbuf.h>
# include <strdict.h>
# include <strtable.h>
# include <error.h>
# include <i18napi.h>
# include <charset.h>
# include <charcvt.h>
# include <transdict.h>
# include <options.h>
# include <handler.h>
# include <rpc.h>
# include <ident.h>
# include <enviro.h>

# include <filesys.h>

# include <msgclient.h>
# include <p4tags.h>

# include "clientuser.h"
# include "clientservice.h"
# include "clientmerge.h"
# include "client.h"
# include "regexp.h"
void
Client::SetTrans( int output,
		  int content,
		  int fnames,
		  int dialog )
{
	CharSetCvt *converter;

	if (dialog == -2)
	    dialog = output;
	if (content == -2)
	    content = output;
	if (fnames == -2)
	    fnames = content;

	// if we were already in unicode mode, take that down
	if( is_unicode )
	    CleanupTrans();

	// if all args are 0, disable translation
	if( !( output | content | fnames | dialog ) )
	{
	    FileSys::SetCharSet( 0 );
	    return;
	}

	// we are in unicode mode now...
	is_unicode = 1;

	enviro->SetCharSet(output);
	FileSys::SetCharSet(fnames);
	// our concept of current directory could change at this point
	cwd = "";
	enviro->Config( GetCwd() );

	if (output != 0 && output != CharSetCvt::UTF_8)
	{
	    converter = CharSetCvt::FindCvt( CharSetCvt::UTF_8,
				     (CharSetCvt::CharSet)output );
	    if (converter)
	    {
                    // TransDict will delete the converter
		translated = new TransDict( this, converter );
                if (fnames == output)
                    transfname = translated;
		if (content == output)
		{
		    fromTrans = converter->Clone();
		    toTrans = converter->ReverseCvt();
		}
		if (dialog == output)
		{
		    fromTransDialog = fromTrans;
		    toTransDialog = toTrans;
		}
	    }
	}
	if ( content != 0 && content != output && content != CharSetCvt::UTF_8)
	{
	    fromTrans = CharSetCvt::FindCvt( CharSetCvt::UTF_8,
				     (CharSetCvt::CharSet)content );
	    if (fromTrans)
	    {
		toTrans = fromTrans->ReverseCvt();
		if (dialog == content)
		{
		    fromTransDialog = fromTrans;
		    toTransDialog = toTrans;
		}
		if (fnames == content)
		    transfname = new TransDict( this, fromTrans->Clone() );
	    }
	}
	if ( dialog != 0 && dialog != content && dialog != output &&
	     dialog != CharSetCvt::UTF_8)
	{
	    fromTransDialog = CharSetCvt::FindCvt( CharSetCvt::UTF_8,
					 (CharSetCvt::CharSet)content );
	    if (fromTransDialog)
	    {
		toTransDialog = fromTransDialog->ReverseCvt();
		if (fnames == dialog)
		    transfname = new TransDict( this, fromTransDialog->Clone() );
	    }
	}
	if ( fnames != 0 && fnames != dialog && fnames != content &&
	     fnames != output && fnames != CharSetCvt::UTF_8 )
	{
	    converter = CharSetCvt::FindCvt( CharSetCvt::UTF_8,
				     (CharSetCvt::CharSet)fnames );
	    if (converter)
	    {
                    // TransDict will delete the converter
		transfname = new TransDict( this, converter );
	    }
	}
}
void
Client::CleanupTrans()
{
	if (transfname != this && transfname != translated)
	    delete transfname;
	if (translated != this)
	    delete translated;
	if (fromTransDialog != fromTrans)
	    delete fromTransDialog;
	if (toTransDialog != toTrans)
	    delete toTransDialog;

	delete fromTrans;
	delete toTrans;

	fromTrans = toTrans = NULL;
	fromTransDialog = toTransDialog = NULL;
	translated = this;
	transfname = this;

	is_unicode = 0;
 	enviro->SetCharSet( 0 );
}
