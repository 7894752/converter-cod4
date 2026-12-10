#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <io.h>
#include <windows.h>
#include <mmsystem.h>

#include "assertive.h"
#include "profile.h"


#define MAX_TOKEN_CHARS 1024
#define MAX_FILTER_LEN 1024
#define PROF_DEPTH 16

typedef struct {
	__int64 startTime;
	__int64 totalTime;
	__int64 selfTime;
	int index;
} ProfEntry;

static int com_lines;
static int backup_lines;
static const char *backup_text;
static char com_token[MAX_TOKEN_CHARS];

static int g_prof_type[PROF_DEPTH];
static int g_prof_depth = 0;
static ProfEntry g_prof[PROF_COUNT];
static int g_prof_start;
static int g_prof_total_time;

static const char *g_prof_names[PROF_COUNT] = {
	"unknown          ",
	"convert misc     ",
	"up to date misc  ",
	"mark files misc  ",
	"mkdir            ",
	"errors misc      ",
	"add key list misc",
	"add list total   ",
	"file open        ",
	"file seek        ",
	"file read        ",
	"file write       ",
	"file time check  ",
	"wildcard asset   ",
	"file list        ",
	"file delete      ",
	"file filter      ",
	"dll convert      ",
	"dll load         ",
	"compare gdt entry",
	"rel filename     ",
	"ref count        ",
	"cache file       ",
	"server perforce  ",
	"server sql       ",
	"server file copy ",
	"server checksum  ",
	"cache convert    ",
	"initialization   ",
	"add list process ",
	"add list cnstruct",
	"fromScript()     ",
	"data:fromScript()",
	"data:setFilename(",
	"data::toScript() ",
	"EmitDef()        ",
	"EmitVariables()  ",
	"EmitInfoList()   ",
	"EmitParameterList",
	"GetParseData()   ",
	"EmitEnumVariable ",
	"EmitEnumParamVar ",
	"EmitObjectInfo   "
};

void ProfBegin(int profileId);
void ProfEnd(void);

void COM_RestoreParseSession(const char **data_p) {
	com_lines = backup_lines;
	*data_p = backup_text;
}

static const char *SkipWhitespace(const char *data, int *hasNewLines) {
	int c;

	while ((c = *data) <= ' ') {
		if (c == '\n') {
			com_lines++;
			*hasNewLines = 1;
		} else if (!c) {
			return NULL;
		}
		data++;
	}

	return data;
}

char *COM_ParseExt(const char **data_p, int allowLineBreaks) {
	int c = 0, len;
	int hasNewLines = 0;
	const char *data;

	data = *data_p;
	len = 0;
	com_token[0] = 0;

	if (!data) {
		*data_p = NULL;
		return com_token;
	}

	backup_lines = com_lines;
	backup_text = *data_p;

	while (1) {
		data = SkipWhitespace(data, &hasNewLines);
		if (!data) {
			*data_p = NULL;
			return com_token;
		}
		if (hasNewLines && !allowLineBreaks) {
			*data_p = data;
			return com_token;
		}

		c = *data;

		if (c == '/' && data[1] == '/') {
			data += 2;
			while (*data && *data != '\n') {
				data++;
			}
		} else if (c == '/' && data[1] == '*') {
			data += 2;
			while (*data && (*data != '*' || data[1] != '/')) {
				data++;
			}
			if (*data) {
				data += 2;
			}
		} else {
			break;
		}
	}

	if (c == '\"') {
		data++;
		while (1) {
			c = *data++;
			if (c == '\"' || !c) {
				com_token[len] = 0;
				*data_p = data;
				return com_token;
			}
			if (c == '\\') {
				c = *data++;
				switch (c) {
				case '\"':
				case '\\':
					break;
				case 'n':
					c = '\n';
					break;
				case 't':
					c = '\t';
					break;
				case 'r':
					c = '\r';
					break;
				default:
					com_token[0] = 0;
					*data_p = NULL;
					return com_token;
				}
			}
			if (len < MAX_TOKEN_CHARS) {
				com_token[len] = (char)c;
				len++;
			}
		}
	}

	do {
		if (len < MAX_TOKEN_CHARS) {
			com_token[len] = (char)c;
			len++;
		}
		data++;
		c = *data;
		if (c == '\n') {
			com_lines++;
			break;
		}
	} while (c > 32);

	if (len == MAX_TOKEN_CHARS) {
		len = 0;
	}
	com_token[len] = 0;

	*data_p = data;
	return com_token;
}

char *COM_Parse(const char **data_p) {
	return COM_ParseExt(data_p, 1);
}

void Q_strncpyz(char *dest, const char *src, int destsize) {
	if (!src) {
#line 276
		assertMsg("Q_strncpyz: NULL src");
	}
	if (destsize < 1) {
#line 280
		assertMsg("Q_strncpyz: destsize < 1");
	}

	strncpy(dest, src, destsize - 1);
	dest[destsize - 1] = 0;
}

int Q_islower(int c) {
	if (c >= 'a' && c <= 'z') {
		return 1;
	}
	return 0;
}

int Q_stricmpn(const char *s1, const char *s2, int n) {
	int c1, c2;

	do {
		c1 = *s1++;
		c2 = *s2++;

		if (!n--) {
			return 0;
		}

		if (c1 != c2) {
			if (c1 >= 'a' && c1 <= 'z') {
				c1 -= ('a' - 'A');
			}
			if (c2 >= 'a' && c2 <= 'z') {
				c2 -= ('a' - 'A');
			}
			if (c1 != c2) {
				return c1 < c2 ? -1 : 1;
			}
		}
	} while (c1);

	return 0;
}

int Q_stricmp(const char *s1, const char *s2) {
	return (s1 && s2) ? Q_stricmpn(s1, s2, 99999) : -1;
}

char *va(const char *format, ...) {
	va_list argptr;
	static char string[32000];
	static char temp_buffer[32000];
	static int index = 0;
	char *buf;
	int len;

	va_start(argptr, format);
	vsprintf(temp_buffer, format, argptr);
	va_end(argptr);

	len = strlen(temp_buffer);
	if (len >= 32000) {
#line 350
		assertMsg("Attempted to overrun string in call to va()");
	}

	if (index + len >= 31999) {
		index = 0;
	}

	buf = &string[index];
	memcpy(buf, temp_buffer, len + 1);
	index += len + 1;

	return buf;
}

void Com_sprintf(char *dest, int size, const char *fmt, ...) {
	int len;
	va_list argptr;
	char bigbuffer[32000];

	va_start(argptr, fmt);
	len = vsprintf(bigbuffer, fmt, argptr);
	va_end(argptr);
	if ((unsigned)len >= sizeof(bigbuffer)) {
#line 377
		assertMsg("Com_sprintf: overflowed bigbuffer");
	}
	if (len >= size) {
#line 381
		assertMsg(va("Com_sprintf: overflow of %i in %i\n", len, size));
	}
	Q_strncpyz(dest, bigbuffer, size);
}

char *CopyString(const char *in) {
	char *out;

	out = (char *)malloc(strlen(in) + 1);
	strcpy(out, in);
	return out;
}

static const char *Com_StringContains(const char *s1, const char *s2, int casesensitive) {
	int l1, l2, i, j, len;

	l1 = strlen(s1);
	l2 = strlen(s2);
	len = l1 - l2;
	for (i = 0; i <= len; i++, s1++) {
		for (j = 0; s2[j]; j++) {
			if (casesensitive) {
				if (s1[j] != s2[j]) {
					break;
				}
			} else {
				if (toupper(s1[j]) != toupper(s2[j])) {
					break;
				}
			}
		}
		if (!s2[j]) {
			return s1;
		}
	}
	return NULL;
}

int Com_Filter(const char *filter, const char *name, int casesensitive) {
	char buf[MAX_TOKEN_CHARS];
	const char *ptr;
	int i, found;

	while (*filter) {
		if (*filter == '*') {
			filter++;
			if (*filter) {
				for (i = 0; *filter; i++) {
					if (*filter == '*' || *filter == '?') {
						break;
					}
					buf[i] = *filter;
					filter++;
				}
				buf[i] = '\0';
				if (strlen(buf)) {
					ptr = Com_StringContains(name, buf, casesensitive);
					if (!ptr) {
						return 0;
					}
					name = ptr + strlen(buf);
				}
			} else {
				while (*name && *name != '.') {
					name++;
				}
			}
		} else if (*filter == '?') {
			filter++;
			name++;
		} else if (*filter == '[' && *(filter + 1) == '[') {
			filter++;
		} else if (*filter == '[') {
			filter++;
			found = 0;
			while (*filter && !found) {
				if (*filter == ']' && *(filter + 1) != ']') {
					break;
				}
				if (*(filter + 1) == '-' && *(filter + 2) && (*(filter + 2) != ']' || *(filter + 3) == ']')) {
					if (casesensitive) {
						if (*name >= *filter && *name <= *(filter + 2)) {
							found = 1;
						}
					} else {
						if (toupper(*name) >= toupper(*filter) &&
							toupper(*name) <= toupper(*(filter + 2))) {
							found = 1;
						}
					}
					filter += 3;
				} else {
					if (casesensitive) {
						if (*filter == *name) {
							found = 1;
						}
					} else {
						if (toupper(*filter) == toupper(*name)) {
							found = 1;
						}
					}
					filter++;
				}
			}
			if (!found) {
				return 0;
			}
			while (*filter) {
				if (*filter == ']' && *(filter + 1) != ']') {
					break;
				}
				filter++;
			}
			filter++;
			name++;
		} else {
			if (casesensitive) {
				if (*filter != *name) {
					return 0;
				}
			} else {
				if (toupper(*filter) != toupper(*name)) {
					return 0;
				}
			}
			filter++;
			name++;
		}
	}
	return *name == '\0';
}

int Com_FilterPath(const char *filter, const char *name, int casesensitive) {
	int i;
	char new_filter[64];
	char new_name[64];

	for (i = 0; i < 63 && filter[i]; i++) {
		if (filter[i] == '\\' || filter[i] == ':') {
			new_filter[i] = '/';
		} else {
			new_filter[i] = filter[i];
		}
	}
	new_filter[i] = '\0';
	for (i = 0; i < 63 && name[i]; i++) {
		if (name[i] == '\\' || name[i] == ':') {
			new_name[i] = '/';
		} else {
			new_name[i] = name[i];
		}
	}
	new_name[i] = '\0';
	return Com_Filter(new_filter, new_name, casesensitive);
}

void Sys_ListFilteredFiles(const char *basedir, const char *subdirs, const char *filter, char **list, int *numfiles, int maxfiles) {
	char search[256], filename[256];
	int findhandle;
	int res;
	struct _finddata_t findinfo;

	if (*numfiles >= maxfiles) {
		return;
	}

	if (strlen(subdirs)) {
		Com_sprintf(search, sizeof(search), "%s\\%s\\*", basedir, subdirs);
	} else {
		Com_sprintf(search, sizeof(search), "%s\\*", basedir);
	}

	ProfBegin(PROF_FILE_LIST);
	findhandle = _findfirst(search, &findinfo);
	ProfEnd();
	if (findhandle == -1) {
		return;
	}

	do {
		if (!(findinfo.attrib & _A_SUBDIR)) {
			if (*numfiles >= maxfiles) {
				break;
			}
			ProfBegin(PROF_FILE_FILTER);
			if (*subdirs) {
				Com_sprintf(filename, sizeof(filename), "%s\\%s", subdirs, findinfo.name);
			} else {
				strcpy(filename, findinfo.name);
			}
			if (Com_FilterPath(filter, filename, 0)) {
				list[*numfiles] = CopyString(filename);
				(*numfiles)++;
			}
			ProfEnd();
		}
		ProfBegin(PROF_FILE_LIST);
		res = _findnext(findhandle, &findinfo);
		ProfEnd();
	} while (res != -1);

	ProfBegin(PROF_FILE_LIST);
	_findclose(findhandle);
	ProfEnd();
}

char **Sys_ListFiles(const char *directory, const char *filter, int *numfiles) {
	int nfiles;
	char **listCopy;
	char *list[4096 + 1];
	char filterBuf[MAX_FILTER_LEN];
	char *s;
	char *next;
	int i;

#line 662
	assert(filter);
#line 664
	assert(strlen(filter) < MAX_FILTER_LEN);

	strcpy(filterBuf, filter);
	s = filterBuf;
	nfiles = 0;

	while ((next = strstr(s, ";")) != NULL) {
		*next = '\0';
		Sys_ListFilteredFiles(directory, "", s, list, &nfiles, 4096);
		s += strlen(s) + 1;
	}
	Sys_ListFilteredFiles(directory, "", s, list, &nfiles, 4096);

	list[nfiles] = NULL;
	*numfiles = nfiles;

	if (!nfiles) {
		return NULL;
	}

	listCopy = (char **)malloc((nfiles + 1) * sizeof(*listCopy));
	for (i = 0; i < nfiles; i++) {
		listCopy[i] = list[i];
	}
	listCopy[i] = NULL;

	return listCopy;
}

void Sys_FreeFileList(char **list) {
	int i;

	if (!list) {
		return;
	}

	for (i = 0; list[i]; i++) {
		free(list[i]);
	}

	free(list);
}

void ProfInit(void) {
	int i;

	memset(g_prof, 0, sizeof(g_prof));
	g_prof_depth = 0;
	for (i = 0; i < PROF_COUNT; i++) {
		g_prof[i].index = i;
	}
	g_prof_total_time = 0;
	g_prof_start = timeGetTime();
	ProfBegin(PROF_TOTAL);
}

void ProfShutdown(void) {
	ProfEnd();
#line 745
	assert(!g_prof_depth);
	g_prof_total_time += timeGetTime() - g_prof_start;
}

static int prof_compare(const void *a, const void *b) {
	const ProfEntry *pa = (const ProfEntry *)a;
	const ProfEntry *pb = (const ProfEntry *)b;

	if (pa->selfTime >= pb->selfTime) {
		return 1;
	}
	return -1;
}

void ProfPrint(void) {
	int i;
	__int64 total;
	float secs;

	printf("profile:\n\n");
	total = g_prof[0].totalTime;
	qsort(g_prof, PROF_COUNT, sizeof(g_prof[0]), prof_compare);
	for (i = 0; i < PROF_COUNT; i++) {
		secs = (float)g_prof[i].selfTime * g_prof_total_time * 0.001f / (float)total;
		if (secs < 0.5f) {
			continue;
		}
		printf("%s: %6.1f\n", g_prof_names[g_prof[i].index], secs);
	}
	printf("total            : %6.1f\n", g_prof_total_time * 0.001f);
}

static __int64 RDTSC64(void) {
	unsigned int lo;
	unsigned int hi;

	__asm {
		push eax
		push edx
		rdtsc
		mov lo, eax
		mov hi, edx
		pop edx
		pop eax
	}
	return ((__int64)hi * 0x100000000i64) + lo;
}

void ProfBegin(int profileId) {
#line 815
	assert(g_prof_depth < PROF_DEPTH);
	g_prof_type[g_prof_depth] = profileId;
	g_prof_depth++;
	g_prof[profileId].startTime = RDTSC64();
}

void ProfEnd(void) {
	__int64 now;
	__int64 dt;
	int id;

	now = RDTSC64();
#line 831
	assert(g_prof_depth > 0);
	g_prof_depth--;
	id = g_prof_type[g_prof_depth];
	dt = now - g_prof[id].startTime;
	g_prof[id].totalTime += dt;
	g_prof[id].selfTime += dt;
	if (g_prof_depth) {
		g_prof[g_prof_type[g_prof_depth - 1]].selfTime -= dt;
	}
}

void ProfPause(void) {
	__int64 now;
	int i;
	int depth;

	now = RDTSC64();
	g_prof_total_time += timeGetTime() - g_prof_start;
	depth = g_prof_depth;
	for (i = 0; i < depth; i++) {
		__int64 dt = now - g_prof[g_prof_type[i]].startTime;
		g_prof[g_prof_type[i]].totalTime += dt;
		g_prof[g_prof_type[i]].selfTime += dt;
		if (i) {
			g_prof[g_prof_type[i - 1]].selfTime -= dt;
		}
	}
}

void ProfResume(void) {
	__int64 now;
	int i;

	g_prof_start = timeGetTime();
	now = RDTSC64();
	for (i = 0; i < g_prof_depth; i++) {
		g_prof[g_prof_type[i]].startTime = now;
	}
}
