#ifndef PARSER_H
#define PARSER_H

#include <string.h>
#include <string>
#include <vector>
#include "../assertive.h"

class Variable;

struct stringBuffer {
	int maxsize;
	char *string;
	char *curpos;
};

struct Command {
	std::string name;
	std::vector<Variable *> params;
};

#ifdef __cplusplus
extern "C" {
#endif
char *COM_Parse(const char **data_p);
void COM_RestoreParseSession(const char **data_p);
void ProfBegin(int id);
void ProfEnd();
#ifdef __cplusplus
}
#endif

void StringBufferInit(stringBuffer *buf, char *string, int maxsize);
void MakeTabs(int indent, stringBuffer *buf);

#line 29 "c:\\trees\\cod3-pc\\cod3-modtools\\src\\asset_manager\\asset_manager\\parser/parser.h"
inline void StringBufferAppend(stringBuffer *buf, const char *str, int numChars) {
	assert(buf->maxsize - (buf->curpos - buf->string) > numChars);
	memcpy(buf->curpos, str, numChars);
	buf->curpos += numChars;
	*buf->curpos = 0;
}

#endif
