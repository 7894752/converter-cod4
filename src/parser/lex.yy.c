#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include "parsetree.h"
#include "y.tab.h"

extern void Error(int pos, const char *fmt, ...);

#define YY_END_OF_BUFFER_CHAR 0
#define YY_BUF_SIZE 16384
#define YY_READ_BUF_SIZE 8192
#define EOB_ACT_CONTINUE_SCAN 0
#define EOB_ACT_END_OF_FILE 1
#define EOB_ACT_LAST_MATCH 2
#define YY_END_OF_BUFFER 65
#define YY_START ((yy_start - 1) / 2)
#define BEGIN yy_start = 1 + 2 *
#define YY_STATE_EOF(state) (YY_END_OF_BUFFER + state + 1)
#define ECHO (void) fwrite( yytext, yyleng, 1, yyout )
#define YY_NEW_FILE yyrestart( yyin )
#define YY_BUFFER_NEW 0
#define YY_BUFFER_NORMAL 1
#define YY_BUFFER_EOF_PENDING 2
#define YY_FATAL_ERROR(msg) yy_fatal_error( msg )
#define YY_SC_TO_UI(c) ((unsigned int) (unsigned char) c)

typedef unsigned char YY_CHAR;
typedef int yy_state_type;
typedef unsigned int yy_size_t;

struct yy_buffer_state
{
	FILE *yy_input_file;
	char *yy_ch_buf;
	char *yy_buf_pos;
	yy_size_t yy_buf_size;
	int yy_n_chars;
	int yy_is_our_buffer;
	int yy_is_interactive;
	int yy_at_bol;
	int yy_fill_buffer;
	int yy_buffer_status;
};
typedef struct yy_buffer_state *YY_BUFFER_STATE;

static YY_BUFFER_STATE yy_current_buffer = 0;
static char yy_hold_char;
static int yy_n_chars;
int yyleng;
static char *yy_c_buf_p = (char *) 0;
static int yy_init = 1;
static int yy_start = 0;
static int yy_did_buffer_switch_on_eof;

FILE *yyin = (FILE *) 0, *yyout = (FILE *) 0;
char *yytext;
int line_count;

static const char *in_ptr;
static int prev_yylex;
static int success_pos;
static int out_pos;
static int parseError;
static void (*_scriptDisplayToken)(const char *, const char *);

static yy_state_type yy_last_accepting_state;
static char *yy_last_accepting_cpos;

static short int yy_accept[276] = {
	0, 0, 0, 0, 0, 0, 0, 65, 63, 1, 4, 16, 63, 63, 63, 10,
	11, 50, 63, 63, 63, 18, 55, 63, 54, 62, 62, 12, 13, 62, 62, 62,
	62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 8, 17, 9, 3, 3, 4,
	52, 0, 7, 0, 0, 0, 0, 0, 0, 0, 15, 0, 18, 19, 6, 5,
	0, 51, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62,
	62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 14, 2, 0, 0, 0, 0,
	0, 0, 5, 0, 19, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62,
	62, 31, 62, 62, 35, 62, 56, 62, 62, 62, 62, 62, 44, 0, 0, 0,
	0, 0, 53, 62, 62, 62, 57, 24, 30, 62, 41, 62, 62, 62, 62, 62,
	62, 62, 62, 62, 62, 62, 62, 62, 0, 43, 0, 0, 0, 62, 62, 33,
	62, 62, 40, 62, 62, 32, 62, 62, 62, 62, 62, 62, 62, 62, 62, 62,
	0, 0, 0, 0, 37, 62, 62, 62, 62, 62, 60, 62, 62, 62, 62, 62,
	62, 62, 62, 62, 42, 34, 62, 0, 0, 0, 0, 62, 62, 62, 62, 62,
	62, 62, 61, 36, 62, 62, 62, 62, 62, 62, 0, 0, 0, 49, 38, 62,
	58, 59, 28, 62, 62, 62, 62, 62, 62, 26, 62, 48, 0, 0, 0, 62,
	27, 62, 25, 62, 22, 62, 62, 0, 0, 0, 62, 20, 62, 62, 21, 45,
	46, 0, 39, 62, 62, 0, 62, 62, 0, 29, 23, 0, 0, 0, 0, 0,
	0, 0, 47, 0
};

static int yy_ec[256] = {
	0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 1, 1, 2, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	2, 4, 5, 6, 1, 1, 7, 1, 8, 9, 10, 11, 12, 13, 14, 15,
	16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 17, 1, 1, 18, 1, 19,
	1, 20, 20, 20, 20, 21, 20, 20, 20, 20, 20, 20, 22, 20, 23, 20,
	20, 20, 20, 20, 20, 24, 20, 20, 20, 20, 20, 25, 26, 27, 1, 28,
	1, 29, 30, 31, 32, 33, 34, 35, 36, 37, 20, 38, 39, 40, 41, 42,
	43, 20, 44, 45, 46, 47, 48, 49, 50, 51, 20, 52, 53, 54, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};

static int yy_meta[55] = {
	0, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	3, 1, 1, 1, 3, 3, 3, 3, 3, 1, 1, 1, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 1, 1, 1
};

static short int yy_base[282] = {
	0, 308, 307, 0, 0, 52, 53, 309, 312, 312, 306, 289, 52, 26, 299, 312,
	312, 312, 45, 289, 54, 52, 312, 286, 312, 0, 279, 312, 312, 255, 34, 272,
	43, 40, 269, 258, 265, 260, 36, 263, 49, 264, 312, 241, 312, 312, 278, 290,
	312, 76, 312, 0, 252, 253, 260, 246, 258, 253, 312, 269, 73, 69, 312, 0,
	85, 312, 0, 262, 237, 249, 242, 234, 242, 231, 244, 243, 236, 232, 231, 226,
	220, 225, 226, 229, 233, 222, 225, 227, 219, 220, 312, 312, 222, 221, 219, 211,
	213, 212, 0, 239, 238, 231, 206, 220, 208, 220, 202, 207, 205, 214, 64, 215,
	202, 0, 209, 195, 0, 194, 0, 197, 195, 196, 62, 195, 312, 202, 201, 189,
	197, 186, 0, 188, 191, 184, 59, 0, 0, 181, 0, 193, 192, 178, 177, 181,
	191, 183, 180, 179, 184, 175, 184, 168, 185, 312, 181, 178, 173, 168, 178, 164,
	177, 168, 0, 172, 159, 169, 172, 153, 157, 70, 159, 164, 164, 160, 148, 164,
	159, 158, 144, 147, 0, 146, 150, 146, 152, 147, 0, 151, 145, 141, 130, 147,
	141, 147, 137, 138, 0, 0, 137, 123, 144, 143, 129, 119, 137, 134, 117, 119,
	127, 122, 0, 0, 125, 122, 118, 122, 112, 116, 110, 123, 73, 312, 0, 116,
	0, 0, 0, 107, 119, 105, 117, 99, 103, 0, 114, 312, 109, 108, 97, 110,
	0, 98, 0, 108, 0, 94, 95, 94, 93, 106, 91, 0, 102, 103, 0, 312,
	312, 104, 0, 94, 87, 97, 71, 66, 70, 0, 0, 69, 80, 66, 83, 76,
	69, 44, 312, 312, 118, 121, 124, 79, 127, 0
};

static short int yy_def[282] = {
	0, 276, 276, 275, 3, 277, 277, 275, 275, 275, 275, 275, 278, 275, 275, 275,
	275, 275, 275, 275, 275, 275, 275, 275, 275, 279, 279, 275, 275, 279, 279, 279,
	279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 275, 275, 275, 275, 275, 275,
	275, 278, 275, 278, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 280,
	275, 275, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279,
	279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 275, 275, 275, 275, 275, 275,
	275, 275, 280, 275, 275, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279,
	279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 275, 275, 275, 275,
	275, 275, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279,
	279, 279, 279, 279, 279, 279, 279, 279, 275, 275, 275, 275, 275, 279, 279, 279,
	279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279,
	275, 275, 275, 275, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279,
	279, 279, 279, 279, 279, 279, 279, 275, 275, 275, 275, 279, 279, 279, 279, 279,
	279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 275, 275, 275, 275, 279, 279,
	279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 279, 275, 275, 275, 275, 279,
	279, 279, 279, 279, 279, 279, 279, 275, 275, 275, 279, 279, 279, 279, 279, 275,
	275, 275, 279, 279, 279, 275, 279, 279, 275, 279, 279, 275, 275, 275, 275, 275,
	275, 275, 275, 0, 275, 275, 275, 275, 275, 0
};

static short int yy_nxt[367] = {
	0, 8, 10, 9, 11, 12, 13, 14, 15, 16, 8, 8, 17, 18, 19, 20,
	21, 22, 23, 24, 25, 25, 25, 26, 25, 27, 8, 28, 25, 25, 29, 30,
	31, 32, 33, 25, 34, 35, 36, 37, 38, 25, 25, 25, 39, 40, 25, 25,
	41, 25, 25, 25, 42, 43, 44, 9, 9, 50, 52, 59, 53, 60, 46, 46,
	62, 82, 59, 54, 60, 63, 69, 55, 56, 64, 57, 72, 70, 76, 51, 77,
	85, 50, 66, 83, 73, 61, 86, 59, 274, 60, 64, 74, 87, 75, 64, 88,
	99, 139, 99, 149, 160, 100, 51, 191, 192, 237, 273, 161, 272, 150, 140, 271,
	270, 269, 268, 267, 266, 265, 238, 8, 8, 8, 45, 45, 45, 49, 264, 49,
	98, 263, 98, 262, 261, 260, 259, 258, 257, 256, 255, 254, 253, 252, 251, 250,
	249, 248, 247, 246, 245, 244, 243, 242, 241, 240, 239, 236, 235, 234, 233, 232,
	231, 230, 229, 228, 227, 226, 225, 224, 223, 222, 221, 220, 219, 218, 217, 216,
	215, 214, 213, 212, 211, 210, 209, 208, 207, 206, 205, 204, 203, 202, 201, 200,
	199, 198, 197, 196, 195, 194, 193, 190, 189, 188, 187, 186, 185, 184, 183, 182,
	181, 180, 179, 178, 177, 176, 175, 174, 173, 172, 171, 170, 169, 168, 167, 166,
	165, 164, 163, 162, 159, 158, 157, 156, 155, 154, 153, 152, 151, 148, 147, 146,
	145, 144, 143, 142, 141, 138, 137, 136, 135, 134, 133, 132, 131, 130, 100, 100,
	129, 128, 127, 126, 125, 124, 123, 122, 121, 120, 119, 118, 117, 116, 115, 114,
	113, 112, 111, 110, 109, 108, 107, 106, 105, 104, 103, 102, 101, 61, 97, 96,
	95, 94, 93, 92, 47, 91, 90, 89, 84, 81, 80, 79, 78, 71, 68, 67,
	65, 61, 58, 48, 47, 275, 9, 9, 7, 275, 275, 275, 275, 275, 275, 275,
	275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275,
	275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275,
	275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275
};

static short int yy_chk[367] = {
	0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 5, 6, 12, 13, 18, 13, 18, 5, 6,
	20, 38, 21, 13, 21, 20, 30, 13, 13, 21, 13, 32, 30, 33, 12, 33,
	40, 49, 279, 38, 32, 61, 40, 60, 273, 60, 61, 32, 40, 32, 60, 40,
	64, 110, 64, 122, 134, 64, 49, 169, 169, 220, 272, 134, 271, 122, 110, 270,
	269, 268, 267, 264, 263, 262, 220, 276, 276, 276, 277, 277, 277, 278, 261, 278,
	280, 260, 280, 259, 257, 253, 252, 250, 249, 248, 247, 246, 245, 243, 241, 239,
	238, 237, 236, 234, 232, 231, 230, 229, 228, 227, 223, 219, 218, 217, 216, 215,
	214, 213, 212, 209, 208, 207, 206, 205, 204, 203, 202, 201, 200, 199, 198, 195,
	194, 193, 192, 191, 190, 189, 188, 187, 185, 184, 183, 182, 181, 179, 178, 177,
	176, 175, 174, 173, 172, 171, 170, 168, 167, 166, 165, 164, 163, 161, 160, 159,
	158, 157, 156, 155, 154, 152, 151, 150, 149, 148, 147, 146, 145, 144, 143, 142,
	141, 140, 139, 137, 133, 132, 131, 129, 128, 127, 126, 125, 123, 121, 120, 119,
	117, 115, 114, 112, 111, 109, 108, 107, 106, 105, 104, 103, 102, 101, 100, 99,
	97, 96, 95, 94, 93, 92, 89, 88, 87, 86, 85, 84, 83, 82, 81, 80,
	79, 78, 77, 76, 75, 74, 73, 72, 71, 70, 69, 68, 67, 59, 57, 56,
	55, 54, 53, 52, 47, 46, 43, 41, 39, 37, 36, 35, 34, 31, 29, 26,
	23, 19, 14, 11, 10, 7, 2, 1, 275, 275, 275, 275, 275, 275, 275, 275,
	275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275,
	275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275,
	275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275, 275
};

static const char *tokenNames[] = {
	"TOKEN_EOL",
	"TOKEN_IDENTIFIER",
	"TOKEN_STRING",
	"TOKEN_LEFT_BRACES",
	"TOKEN_RIGHT_BRACES",
	"TOKEN_LEFT_BRACKET",
	"TOKEN_RIGHT_BRACKET",
	"TOKEN_LEFT_SQUARE_BRACKET",
	"TOKEN_RIGHT_SQUARE_BRACKET",
	"TOKEN_LOGICAL_OR",
	"TOKEN_LOGICAL_AND",
	"TOKEN_NOT",
	"TOKEN_ARITHMETIC_OR",
	"TOKEN_INTEGER",
	"TOKEN_FLOAT",
	"TOKEN_HCONTAINER",
	"TOKEN_VCONTAINER",
	"TOKEN_SCROLLBOX",
	"TOKEN_SIMPLELISTBOX",
	"TOKEN_EDIT",
	"TOKEN_MULTIEDIT",
	"TOKEN_SPINEDIT",
	"TOKEN_FLOATEDIT",
	"TOKEN_FILEEDIT",
	"TOKEN_MULTIFILEEDIT",
	"TOKEN_ENUM",
	"TOKEN_INT_TYPE",
	"TOKEN_FLOAT_TYPE",
	"TOKEN_COLOR_TYPE",
	"TOKEN_STRUCT",
	"TOKEN_MAP",
	"TOKEN_LISTBOX",
	"TOKEN_BUTTON",
	"TOKEN_CHECKBOX",
	"TOKEN_COLORPICKER",
	"TOKEN_EVENT",
	"TOKEN_EXEC",
	"TOKEN_COMMA",
	"TOKEN_STRING_TYPE",
	"TOKEN_EQUALITY",
	"TOKEN_INEQUALITY",
	"TOKEN_NULL",
	"TOKEN_CONDITIONAL",
	"TOKEN_COLON",
	"TOKEN_REF",
	"TOKEN_DATA",
	"TOKEN_DATANAME",
	"TOKEN_DATAVIEW",
	"TOKEN_FILTER",
	"TOKEN__DEFINE",
	"TOKEN_KEYENUM"
};

void yyrestart( FILE *input_file );
void yy_switch_to_buffer( YY_BUFFER_STATE new_buffer );
void yy_load_buffer_state( void );
YY_BUFFER_STATE yy_create_buffer( FILE *file, int size );
void yy_delete_buffer( YY_BUFFER_STATE b );
void yy_init_buffer( YY_BUFFER_STATE b, FILE *file );
void yy_flush_buffer( YY_BUFFER_STATE b );
YY_BUFFER_STATE yy_scan_buffer( char *base, yy_size_t size );
YY_BUFFER_STATE yy_scan_string( const char *yy_str );
YY_BUFFER_STATE yy_scan_bytes( const char *bytes, int len );
static void *yy_flex_alloc( yy_size_t size );
static void *yy_flex_realloc( void *ptr, yy_size_t size );
static void yy_flex_free( void *ptr );
static yy_state_type yy_get_previous_state( void );
static yy_state_type yy_try_NUL_trans( yy_state_type current_state );
static int yy_get_next_buffer( void );
static void yy_fatal_error( const char msg[] );
int yywrap( void );

static void PrintToken( void )
{
	_scriptDisplayToken( tokenNames[prev_yylex - 257], yytext );
}

static void SetStringValue( const char *text, int len )
{
	yylval.val.stringValue = (char *)malloc( len + 1 );
	strncpy( (char *)yylval.val.stringValue, text, len );
	((char *)yylval.val.stringValue)[len] = '\0';
}

static void SetEscapedStringValue( const char *text, int len )
{
	char *dst = (char *)malloc( len + 1 );
	yylval.val.stringValue = dst;
	while ( len )
	{
		if ( *text != '\\' )
		{
			len--;
			*dst++ = *text;
		}
		else
		{
			len--;
			if ( !len )
				break;
			text++;
			switch ( *text )
			{
			case 'n':
				*dst = '\n';
				break;
			case 'r':
				*dst = '\r';
				break;
			case 't':
				*dst = '\t';
				break;
			default:
				*dst = *text;
				break;
			}
			dst++;
			len--;
		}
		text++;
	}
	*dst = '\0';
}

static void SetIntValue( const char *text )
{
	sscanf( text, "%d", &yylval.val.intValue );
}

static void SetFloatValue( const char *text )
{
	sscanf( text, "%f", &yylval.val.floatValue );
}

#define YY_USER_ACTION \
	yylval.pos = out_pos; \
	success_pos = out_pos; \
	out_pos += yyleng;

#define RETURN_TOKEN(tok) \
	prev_yylex = tok; \
	if ( _scriptDisplayToken ) PrintToken(); \
	return tok;

#define YY_INPUT(buf, result, max_size) \
	{ \
		char c = '*'; \
		int n; \
		for ( n = 0; n < max_size && (c = *in_ptr++) != '\0' && c != '\n'; ++n ) \
			buf[n] = c; \
		if ( c == '\n' ) \
			buf[n++] = c; \
		else if ( c == '\0' ) \
			--in_ptr; \
		result = n; \
	}

#define YY_DO_BEFORE_ACTION \
	yytext = yy_bp; \
	yyleng = (int) (yy_cp - yy_bp); \
	yy_hold_char = *yy_cp; \
	*yy_cp = '\0'; \
	yy_c_buf_p = yy_cp;

int yylex( void )
{
	register yy_state_type yy_current_state;
	register char *yy_cp, *yy_bp;
	register int yy_act;

	if ( yy_init )
	{
		yy_init = 0;

		if ( ! yy_start )
			yy_start = 1;

		if ( ! yyin )
			yyin = stdin;

		if ( ! yyout )
			yyout = stdout;

		if ( ! yy_current_buffer )
			yy_current_buffer = yy_create_buffer( yyin, YY_BUF_SIZE );

		yy_load_buffer_state();
	}

	while ( 1 )
	{
		yy_cp = yy_c_buf_p;
		*yy_cp = yy_hold_char;
		yy_bp = yy_cp;

		yy_current_state = yy_start;
yy_match:
		do
		{
			register YY_CHAR yy_c = yy_ec[YY_SC_TO_UI(*yy_cp)];
			if ( yy_accept[yy_current_state] )
			{
				yy_last_accepting_state = yy_current_state;
				yy_last_accepting_cpos = yy_cp;
			}
			while ( yy_chk[yy_base[yy_current_state] + yy_c] != yy_current_state )
			{
				yy_current_state = (int) yy_def[yy_current_state];
				if ( yy_current_state >= 276 )
					yy_c = yy_meta[(unsigned int) yy_c];
			}
			yy_current_state = yy_nxt[yy_base[yy_current_state] + (unsigned int) yy_c];
			++yy_cp;
		}
		while ( yy_base[yy_current_state] != 312 );

yy_find_action:
		yy_act = yy_accept[yy_current_state];
		if ( yy_act == 0 )
		{
			yy_cp = yy_last_accepting_cpos;
			yy_current_state = yy_last_accepting_state;
			yy_act = yy_accept[yy_current_state];
		}

		YY_DO_BEFORE_ACTION;

do_action:
		switch ( yy_act )
		{
		case 0:
			*yy_cp = yy_hold_char;
			yy_cp = yy_last_accepting_cpos;
			yy_current_state = yy_last_accepting_state;
			goto yy_find_action;

		case 1:
			YY_USER_ACTION
			line_count++;
			break;
		case 2:
			YY_USER_ACTION
			BEGIN(1);
			break;
		case 3:
		case 4:
		case 5:
			YY_USER_ACTION
			break;
		case 6:
			YY_USER_ACTION
			BEGIN(2);
			break;
		case 7:
			YY_USER_ACTION
			SetEscapedStringValue(yytext + 1, yyleng - 2);
			RETURN_TOKEN(TOKEN_STRING);
			break;
		case 8:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_LEFT_BRACES);
			break;
		case 9:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_RIGHT_BRACES);
			break;
		case 10:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_LEFT_BRACKET);
			break;
		case 11:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_RIGHT_BRACKET);
			break;
		case 12:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_LEFT_SQUARE_BRACKET);
			break;
		case 13:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_RIGHT_SQUARE_BRACKET);
			break;
		case 14:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_LOGICAL_OR);
			break;
		case 15:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_LOGICAL_AND);
			break;
		case 16:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_NOT);
			break;
		case 17:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_ARITHMETIC_OR);
			break;
		case 18:
			YY_USER_ACTION
			SetIntValue(yytext);
			RETURN_TOKEN(TOKEN_INTEGER);
			break;
		case 19:
			YY_USER_ACTION
			SetFloatValue(yytext);
			RETURN_TOKEN(TOKEN_FLOAT);
			break;
		case 20:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_HCONTAINER);
			break;
		case 21:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_VCONTAINER);
			break;
		case 22:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_SCROLLBOX);
			break;
		case 23:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_SIMPLELISTBOX);
			break;
		case 24:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_EDIT);
			break;
		case 25:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_MULTIEDIT);
			break;
		case 26:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_SPINEDIT);
			break;
		case 27:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_FLOATEDIT);
			break;
		case 28:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_FILEEDIT);
			break;
		case 29:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_MULTIFILEEDIT);
			break;
		case 30:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_ENUM);
			break;
		case 31:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_INT_TYPE);
			break;
		case 32:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_FLOAT_TYPE);
			break;
		case 33:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_COLOR_TYPE);
			break;
		case 34:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_STRUCT);
			break;
		case 35:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_MAP);
			break;
		case 36:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_LISTBOX);
			break;
		case 37:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_BUTTON);
			break;
		case 38:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_CHECKBOX);
			break;
		case 39:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_COLORPICKER);
			break;
		case 40:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_EVENT);
			break;
		case 41:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_EXEC);
			break;
		case 42:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_STRING_TYPE);
			break;
		case 43:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN__DEFINE);
			break;
		case 44:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN__DEFINE);
			break;
		case 45:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN__DEFINE);
			break;
		case 46:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN__DEFINE);
			break;
		case 47:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN__DEFINE);
			break;
		case 48:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN__DEFINE);
			break;
		case 49:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN__DEFINE);
			break;
		case 50:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_COMMA);
			break;
		case 51:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_EQUALITY);
			break;
		case 52:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_INEQUALITY);
			break;
		case 53:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_NULL);
			break;
		case 54:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_CONDITIONAL);
			break;
		case 55:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_COLON);
			break;
		case 56:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_REF);
			break;
		case 57:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_DATA);
			break;
		case 58:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_DATANAME);
			break;
		case 59:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_DATAVIEW);
			break;
		case 60:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_FILTER);
			break;
		case 61:
			YY_USER_ACTION
			RETURN_TOKEN(TOKEN_KEYENUM);
			break;
		case 62:
			YY_USER_ACTION
			SetStringValue(yytext, yyleng);
			RETURN_TOKEN(TOKEN_IDENTIFIER);
			break;
		case 63:
			YY_USER_ACTION
			parseError = 1;
			Error(success_pos, "bad token:\n%s:\n%s\n", tokenNames[prev_yylex - 257], yytext);
			break;
		case 64:
			YY_USER_ACTION
			ECHO;
			break;

		case YY_STATE_EOF(0):
		case YY_STATE_EOF(1):
		case YY_STATE_EOF(2):
			return 0;

		case YY_END_OF_BUFFER:
		{
			int yy_amount_of_matched_text = (int) (yy_cp - yytext) - 1;
			*yy_cp = yy_hold_char;

			if ( yy_current_buffer->yy_buffer_status == YY_BUFFER_NEW )
			{
				yy_n_chars = yy_current_buffer->yy_n_chars;
				yy_current_buffer->yy_input_file = yyin;
				yy_current_buffer->yy_buffer_status = YY_BUFFER_NORMAL;
			}

			if ( yy_c_buf_p <= &yy_current_buffer->yy_ch_buf[yy_n_chars] )
			{
				yy_state_type yy_next_state;

				yy_c_buf_p = yytext + yy_amount_of_matched_text;
				yy_current_state = yy_get_previous_state();
				yy_next_state = yy_try_NUL_trans( yy_current_state );
				yy_bp = yytext;

				if ( yy_next_state )
				{
					yy_cp = ++yy_c_buf_p;
					yy_current_state = yy_next_state;
					goto yy_match;
				}
				else
				{
					yy_cp = yy_c_buf_p;
					goto yy_find_action;
				}
			}
			else switch ( yy_get_next_buffer() )
			{
			case EOB_ACT_END_OF_FILE:
			{
				yy_did_buffer_switch_on_eof = 0;
				if ( yywrap() )
				{
					yy_c_buf_p = yytext;
					yy_act = YY_STATE_EOF(YY_START);
					goto do_action;
				}
				else
				{
					if ( ! yy_did_buffer_switch_on_eof )
						YY_NEW_FILE;
				}
				break;
			}
			case EOB_ACT_CONTINUE_SCAN:
				yy_c_buf_p = yytext + yy_amount_of_matched_text;
				yy_current_state = yy_get_previous_state();
				yy_cp = yy_c_buf_p;
				yy_bp = yytext;
				goto yy_match;
			case EOB_ACT_LAST_MATCH:
				yy_c_buf_p = &yy_current_buffer->yy_ch_buf[yy_n_chars];
				yy_current_state = yy_get_previous_state();
				yy_cp = yy_c_buf_p;
				yy_bp = yytext;
				goto yy_find_action;
			}
			break;
		}

		default:
			YY_FATAL_ERROR( "fatal flex scanner internal error--no action found" );
		}
	}
}

static int yy_get_next_buffer( void )
{
	register char *dest = yy_current_buffer->yy_ch_buf;
	register char *source = yytext;
	register int number_to_move, i;
	int ret_val;

	if ( yy_c_buf_p > &yy_current_buffer->yy_ch_buf[yy_n_chars + 1] )
		YY_FATAL_ERROR( "fatal flex scanner internal error--end of buffer missed" );

	if ( yy_current_buffer->yy_fill_buffer == 0 )
	{
		if ( yy_c_buf_p - yytext == 1 )
			return EOB_ACT_END_OF_FILE;
		else
			return EOB_ACT_LAST_MATCH;
	}

	number_to_move = (int) (yy_c_buf_p - yytext) - 1;
	for ( i = 0; i < number_to_move; ++i )
		*(dest++) = *(source++);

	if ( yy_current_buffer->yy_buffer_status == YY_BUFFER_EOF_PENDING )
		yy_current_buffer->yy_n_chars = yy_n_chars = 0;
	else
	{
		int num_to_read = yy_current_buffer->yy_buf_size - number_to_move - 1;
		while ( num_to_read <= 0 )
		{
			YY_BUFFER_STATE b = yy_current_buffer;
			int yy_c_buf_p_offset = (int) (yy_c_buf_p - b->yy_ch_buf);
			if ( b->yy_is_our_buffer )
			{
				int new_size = b->yy_buf_size * 2;
				if ( new_size <= 0 )
					b->yy_buf_size += b->yy_buf_size / 8;
				else
					b->yy_buf_size *= 2;
				b->yy_ch_buf = (char *) yy_flex_realloc( (void *) b->yy_ch_buf, b->yy_buf_size + 2 );
			}
			else
				b->yy_ch_buf = 0;

			if ( ! b->yy_ch_buf )
				YY_FATAL_ERROR( "fatal error - scanner input buffer overflow" );

			yy_c_buf_p = &b->yy_ch_buf[yy_c_buf_p_offset];
			num_to_read = yy_current_buffer->yy_buf_size - number_to_move - 1;
		}

		if ( num_to_read > YY_READ_BUF_SIZE )
			num_to_read = YY_READ_BUF_SIZE;

		YY_INPUT( (&yy_current_buffer->yy_ch_buf[number_to_move]), yy_n_chars, num_to_read );
		yy_current_buffer->yy_n_chars = yy_n_chars;
	}

	if ( yy_n_chars == 0 )
	{
		if ( number_to_move == 0 )
		{
			ret_val = EOB_ACT_END_OF_FILE;
			yyrestart( yyin );
		}
		else
		{
			ret_val = EOB_ACT_LAST_MATCH;
			yy_current_buffer->yy_buffer_status = YY_BUFFER_EOF_PENDING;
		}
	}
	else
		ret_val = EOB_ACT_CONTINUE_SCAN;

	yy_n_chars += number_to_move;
	yy_current_buffer->yy_ch_buf[yy_n_chars] = YY_END_OF_BUFFER_CHAR;
	yy_current_buffer->yy_ch_buf[yy_n_chars + 1] = YY_END_OF_BUFFER_CHAR;
	yytext = &yy_current_buffer->yy_ch_buf[0];

	return ret_val;
}

static yy_state_type yy_get_previous_state( void )
{
	register yy_state_type yy_current_state;
	register char *yy_cp;

	yy_current_state = yy_start;
	for ( yy_cp = yytext; yy_cp < yy_c_buf_p; ++yy_cp )
	{
		register YY_CHAR yy_c = (*yy_cp ? yy_ec[YY_SC_TO_UI(*yy_cp)] : 1);
		if ( yy_accept[yy_current_state] )
		{
			yy_last_accepting_state = yy_current_state;
			yy_last_accepting_cpos = yy_cp;
		}
		while ( yy_chk[yy_base[yy_current_state] + yy_c] != yy_current_state )
		{
			yy_current_state = (int) yy_def[yy_current_state];
			if ( yy_current_state >= 276 )
				yy_c = yy_meta[(unsigned int) yy_c];
		}
		yy_current_state = yy_nxt[yy_base[yy_current_state] + (unsigned int) yy_c];
	}
	return yy_current_state;
}

static yy_state_type yy_try_NUL_trans( yy_state_type yy_current_state )
{
	register int yy_is_jam;
	register char *yy_cp = yy_c_buf_p;
	register YY_CHAR yy_c = 1;

	if ( yy_accept[yy_current_state] )
	{
		yy_last_accepting_state = yy_current_state;
		yy_last_accepting_cpos = yy_cp;
	}
	while ( yy_chk[yy_base[yy_current_state] + yy_c] != yy_current_state )
	{
		yy_current_state = (int) yy_def[yy_current_state];
		if ( yy_current_state >= 276 )
			yy_c = yy_meta[(unsigned int) yy_c];
	}
	yy_current_state = yy_nxt[yy_base[yy_current_state] + (unsigned int) yy_c];
	yy_is_jam = (yy_current_state == 275);
	return yy_is_jam ? 0 : yy_current_state;
}

void yyrestart( FILE *input_file )
{
	if ( ! yy_current_buffer )
		yy_current_buffer = yy_create_buffer( yyin, YY_BUF_SIZE );
	yy_init_buffer( yy_current_buffer, input_file );
	yy_load_buffer_state();
}

void yy_switch_to_buffer( YY_BUFFER_STATE new_buffer )
{
	if ( yy_current_buffer == new_buffer )
		return;

	if ( yy_current_buffer )
	{
		*yy_c_buf_p = yy_hold_char;
		yy_current_buffer->yy_buf_pos = yy_c_buf_p;
		yy_current_buffer->yy_n_chars = yy_n_chars;
	}

	yy_current_buffer = new_buffer;
	yy_load_buffer_state();
	yy_did_buffer_switch_on_eof = 1;
}

void yy_load_buffer_state( void )
{
	yy_n_chars = yy_current_buffer->yy_n_chars;
	yytext = yy_c_buf_p = yy_current_buffer->yy_buf_pos;
	yyin = yy_current_buffer->yy_input_file;
	yy_hold_char = *yy_c_buf_p;
}

YY_BUFFER_STATE yy_create_buffer( FILE *file, int size )
{
	YY_BUFFER_STATE b;

	b = (YY_BUFFER_STATE) yy_flex_alloc( sizeof( struct yy_buffer_state ) );
	if ( ! b )
		YY_FATAL_ERROR( "out of dynamic memory in yy_create_buffer()" );

	b->yy_buf_size = size;
	b->yy_ch_buf = (char *) yy_flex_alloc( b->yy_buf_size + 2 );
	if ( ! b->yy_ch_buf )
		YY_FATAL_ERROR( "out of dynamic memory in yy_create_buffer()" );

	b->yy_is_our_buffer = 1;
	yy_init_buffer( b, file );
	return b;
}

void yy_delete_buffer( YY_BUFFER_STATE b )
{
	if ( ! b )
		return;
	if ( b == yy_current_buffer )
		yy_current_buffer = (YY_BUFFER_STATE) 0;
	if ( b->yy_is_our_buffer )
		yy_flex_free( (void *) b->yy_ch_buf );
	yy_flex_free( (void *) b );
}

void yy_init_buffer( YY_BUFFER_STATE b, FILE *file )
{
	yy_flush_buffer( b );
	b->yy_input_file = file;
	b->yy_fill_buffer = 1;
	b->yy_is_interactive = file ? (isatty( fileno(file) ) > 0) : 0;
}

void yy_flush_buffer( YY_BUFFER_STATE b )
{
	if ( ! b )
		return;
	b->yy_n_chars = 0;
	b->yy_ch_buf[0] = YY_END_OF_BUFFER_CHAR;
	b->yy_ch_buf[1] = YY_END_OF_BUFFER_CHAR;
	b->yy_buf_pos = &b->yy_ch_buf[0];
	b->yy_at_bol = 1;
	b->yy_buffer_status = YY_BUFFER_NEW;
	if ( b == yy_current_buffer )
		yy_load_buffer_state();
}

YY_BUFFER_STATE yy_scan_buffer( char *base, yy_size_t size )
{
	YY_BUFFER_STATE b;

	if ( size < 2 || base[size - 2] != YY_END_OF_BUFFER_CHAR || base[size - 1] != YY_END_OF_BUFFER_CHAR )
		return 0;

	b = (YY_BUFFER_STATE) yy_flex_alloc( sizeof( struct yy_buffer_state ) );
	if ( ! b )
		YY_FATAL_ERROR( "out of dynamic memory in yy_scan_buffer()" );

	b->yy_buf_size = size - 2;
	b->yy_buf_pos = b->yy_ch_buf = base;
	b->yy_is_our_buffer = 0;
	b->yy_input_file = 0;
	b->yy_n_chars = b->yy_buf_size;
	b->yy_is_interactive = 0;
	b->yy_at_bol = 1;
	b->yy_fill_buffer = 0;
	b->yy_buffer_status = YY_BUFFER_NEW;

	yy_switch_to_buffer( b );
	return b;
}

YY_BUFFER_STATE yy_scan_string( const char *yy_str )
{
	int len;
	for ( len = 0; yy_str[len]; ++len )
		;
	return yy_scan_bytes( yy_str, len );
}

YY_BUFFER_STATE yy_scan_bytes( const char *bytes, int len )
{
	YY_BUFFER_STATE b;
	char *buf;
	yy_size_t n;
	int i;

	n = len + 2;
	buf = (char *) yy_flex_alloc( n );
	if ( ! buf )
		YY_FATAL_ERROR( "out of dynamic memory in yy_scan_bytes()" );

	for ( i = 0; i < len; ++i )
		buf[i] = bytes[i];

	buf[len] = buf[len + 1] = YY_END_OF_BUFFER_CHAR;

	b = yy_scan_buffer( buf, n );
	if ( ! b )
		YY_FATAL_ERROR( "bad buffer in yy_scan_bytes()" );

	b->yy_is_our_buffer = 1;
	return b;
}

static void yy_fatal_error( const char msg[] )
{
	(void) fprintf( stderr, "%s\n", msg );
	exit( 2 );
}

static void *yy_flex_alloc( yy_size_t size )
{
	return (void *) malloc( size );
}

static void *yy_flex_realloc( void *ptr, yy_size_t size )
{
	return (void *) realloc( (char *) ptr, size );
}

static void yy_flex_free( void *ptr )
{
	free( ptr );
}

int yyerror( const char *s )
{
	parseError = 1;
	if ( !yychar )
	{
		if ( braces_count )
			Error( success_pos, "unmatching {} pair" );
		Error( success_pos, "unexpected end of file found" );
	}
	else
	{
		Error( success_pos, "bad token:\n%s:\n%s\n", tokenNames[prev_yylex - 257], yytext );
	}
	return 0;
}

int Parse( const char *sourceBuf, void (*tokenCallback)(const char *, const char *), sval_u *outData )
{
	parseError = 0;
	in_ptr = sourceBuf;
	prev_yylex = TOKEN_EOL;
	_scriptDisplayToken = tokenCallback;
	out_pos = 0;
	success_pos = 0;
	BEGIN(1);
	braces_count = 0;
	line_count = 0;
	if ( !yyparse() && !parseError )
	{
		*outData = parseValue;
		return 1;
	}
	return 0;
}

int yywrap( void )
{
	return 1;
}
