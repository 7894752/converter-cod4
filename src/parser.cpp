#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <malloc.h>
#include <conio.h>
#include <string>
#include <vector>
#include <map>
#include "assertive.h"
#include "utils.h"
#include "profile.h"
#include "parser/parsetree.h"
#include "Variable.h"
#include "ValueData.h"
#include "NullVariable.h"
#include "Object.h"
#include "ObjectInfo.h"
#include "OpConditional.h"
#include "OpEquality.h"
#include "OpInequality.h"
#include "OpLogicalAnd.h"
#include "OpLogicalOr.h"
#include "TypeColor.h"
#include "TypeData.h"
#include "TypeEnum.h"
#include "TypeFloat.h"
#include "TypeInteger.h"
#include "TypeMap.h"
#include "TypeString.h"
#include "TypeStruct.h"

extern bool g_bPause;

extern "C" void Sys_ListFilteredFiles(const char *basedir, const char *subdirs, const char *filter, char **list, int *numfiles, int maxfiles);

Type *EmitType(sval_u val);

std::string g_baseDir;

static void DummyErrorCallback(const char *msg) {
}

extern "C" void Error(int unused, const char *fmt, ...) {
	char buf[1024];
	va_list argptr;

	va_start(argptr, fmt);
	vsprintf(buf, fmt, argptr);
	va_end(argptr);

	printf("ERROR: %s\n", buf);
	if (g_bPause) {
		printf("Conversion aborted.  Hit key to continue.\n");
		fflush(stdout);
		_getch();
	} else {
		fflush(stdout);
	}
	exit(0);
}

const char *GetVariableName(sval_u val) {
#line 103
	assert(val.node[0].type == ENUM_simple_variable);
	return val.node[1].stringValue;
}

Variable *EmitOpEquality(Variable *var1, Variable *var2) {
	return new OpEquality(var1, var2);
}

Variable *EmitOpInequality(Variable *var1, Variable *var2) {
	return new OpInequality(var1, var2);
}

Variable *EmitConstString(std::string s) {
	return new Object(s);
}

Variable *EmitConstInt(int i) {
	char buf[128];
	sprintf(buf, "%d", i);
	return new Object(buf);
}

Variable *EmitConstNull() {
	return new NullVariable();
}

static Variable *EmitOpConditional(Variable *var1, Variable *var2, Variable *var3) {
#line 138
	assert(var1->m_type->CastTypeInteger());
	return new OpConditional(var1, var2, var3);
}

Variable *EmitOpLogicalAnd(Variable *var1, Variable *var2) {
	return new OpLogicalAnd(var1, var2);
}

Variable *EmitOpLogicalOr(Variable *var1, Variable *var2) {
	return new OpLogicalOr(var1, var2);
}

Variable *GetVariable(sval_u val, VariableListBase *scope) {
	switch (val.node[0].type) {
	case ENUM_simple_variable:
		{
			std::string name(val.node[1].stringValue);
			return scope->GetVariable(name);
		}
	case ENUM_equality:
		return EmitOpEquality(GetVariable(val.node[1], scope), GetVariable(val.node[2], scope));
	case ENUM_inequality:
		return EmitOpInequality(GetVariable(val.node[1], scope), GetVariable(val.node[2], scope));
	case ENUM_string:
		return EmitConstString(val.node[1].stringValue);
	case ENUM_int_const:
		return EmitConstInt(val.node[1].intValue);
	case ENUM_null:
		return EmitConstNull();
	case ENUM_conditional:
		return EmitOpConditional(GetVariable(val.node[1], scope), GetVariable(val.node[2], scope), GetVariable(val.node[3], scope));
	case ENUM_logical_and:
		return EmitOpLogicalAnd(GetVariable(val.node[1], scope), GetVariable(val.node[2], scope));
	case ENUM_logical_or:
		return EmitOpLogicalOr(GetVariable(val.node[1], scope), GetVariable(val.node[2], scope));
	default:
#line 187
		assertMsg("unknown type in GetVariable");
		return NULL;
	}
}

void EmitParameterList(std::vector<Variable *> *params, sval_u val, VariableListBase *scope) {
	ProfBegin(PROF_EMITPARAMETERLIST);
	for (sval_u *node = val.node[0].node[1].node; node; node = node[1].node) {
		Variable *variable = GetVariable(node[0], scope);
#line 201
		assert(variable);
		params->push_back(variable);
	}
	ProfEnd();
}

Command *EmitCommand(sval_u val, VariableListBase *scope) {
	if (val.node[0].type != ENUM_command) {
		return NULL;
	}
	Command *cmd = new Command();
	cmd->name = val.node[1].stringValue;
	EmitParameterList(&cmd->params, val.node[2], scope);
	return cmd;
}

static void EmitObjectInfoCommands(ObjectInfo *info, sval_u val, VariableListBase *scope) {
	for (sval_u *node = val.node[0].node[1].node; node; node = node[1].node) {
		info->m_commands.push_back(EmitCommand(node[0], scope));
	}
}

Type *EmitTypeEnum(sval_u val) {
	sval_u *outer;
	sval_u *inner;
	int count = 0;
	for (outer = val.node[0].node[1].node; outer; outer = outer[1].node) {
		for (inner = outer[0].node[0].node[1].node; inner; inner = inner[1].node) {
			count++;
		}
	}
	const char **names = count ? (const char **)_alloca(count * sizeof(const char *)) : NULL;
	int *values = count ? (int *)_alloca(count * sizeof(int)) : NULL;
	int idx = 0;
	int group = 0;
	for (outer = val.node[0].node[1].node; outer; outer = outer[1].node) {
		for (inner = outer[0].node[0].node[1].node; inner; inner = inner[1].node) {
			names[idx] = inner[0].stringValue;
			values[idx] = group;
			idx++;
		}
		group++;
	}
	return new TypeEnum(names, values, idx);
}

Type *EmitTypeInteger(int defVal, int minVal, int maxVal) {
	return new TypeInteger(defVal, minVal, maxVal);
}

Type *EmitTypeFloat(float defVal, float minVal, float maxVal) {
	return new TypeFloat(defVal, minVal, maxVal);
}

Type *EmitTypeColor(float r, float g, float b, float a) {
	return new TypeColor(r, g, b, a);
}

void EmitTypeStructFields(TypeStruct *typeStruct, sval_u val) {
	std::string name;
	for (sval_u *node = val.node[0].node[1].node; node; node = node[1].node) {
		sval_u item = node[0];
		name = GetVariableName(item.node[2]);
		typeStruct->m_list[name] = EmitType(item.node[1]);
	}
}

Type *EmitTypeStruct(sval_u val) {
	TypeStruct *t = new TypeStruct();
	EmitTypeStructFields(t, val);
	return t;
}

Type *EmitTypeMap(sval_u val) {
	return new TypeMap(EmitType(val));
}

Type *EmitTypeString() {
	return new TypeString("");
}

Type *EmitTypeStringDefault(const char *s) {
	return new TypeString(s);
}

Type *EmitTypeData() {
	return new TypeData();
}

float GetFloat(sval_u val) {
	switch (val.node[0].type) {
	case ENUM_float:
		return val.node[1].floatValue;
	case ENUM_integer:
		return (float)val.node[1].intValue;
	default:
#line 394
		assertMsg("unknown type in GetFloat");
		return 0.0f;
	}
}

Type *EmitType(sval_u val) {
	switch (val.node[0].type) {
	case ENUM_enum:
		return EmitTypeEnum(val.node[1]);
	case ENUM_integer_type:
		return EmitTypeInteger(val.node[1].intValue, val.node[2].intValue, val.node[3].intValue);
	case ENUM_float_type:
		return EmitTypeFloat(GetFloat(val.node[1]), GetFloat(val.node[2]), GetFloat(val.node[3]));
	case ENUM_color_type:
		return EmitTypeColor(GetFloat(val.node[1]), GetFloat(val.node[2]), GetFloat(val.node[3]), GetFloat(val.node[4]));
	case ENUM_struct_type:
		return EmitTypeStruct(val.node[1]);
	case ENUM_map_type:
		return EmitTypeMap(val.node[1]);
	case ENUM_string_default:
		return EmitTypeStringDefault(val.node[1].stringValue);
	case ENUM_data_type:
		return EmitTypeData();
	case ENUM_string_empty:
	case ENUM_string_type_alt:
		return EmitTypeString();
	default:
#line 447
		assertMsg("unknown type in EmitType");
		return NULL;
	}
}

Variable *CreateVariable(sval_u val, const char *name, Type *type, VariableListBase *scope) {
	try {
		return scope->CreateVariable(name, type);
	} catch (const char *err) {
		Error(0, "%s\nwhile processing '%s'\n", err, name);
		return NULL;
	}
}

Variable *EmitVariable(sval_u val, VariableListBase *scope) {
#line 473
	assert(scope);
	switch (val.node[0].type) {
	case ENUM_type_init_var:
		{
			Type *type = val.node[6].typePtr;
			if (!type) {
				val.node[5].stringValue = GetVariableName(val.node[2]);
				type = EmitType(val.node[1]);
				val.node[6].typePtr = type;
				type->m_initExpr = new InitExpr();
				type->m_initExpr->expr = val.node[3];
			}
			type->m_initExpr->scope = scope;
			return CreateVariable(val.node[2], val.node[5].stringValue, val.node[6].typePtr, scope);
		}
	case ENUM_var_decl:
		if (!val.node[5].typePtr) {
			val.node[4].stringValue = GetVariableName(val.node[2]);
			val.node[5].typePtr = EmitType(val.node[1]);
		}
		return CreateVariable(val.node[2], val.node[4].stringValue, val.node[5].typePtr, scope);
	case ENUM_var_init:
		{
			Variable *v = EmitVariable(val.node[1], scope);
			v->m_initExpr = new InitExpr();
			v->m_initExpr->expr = val.node[2];
			v->m_initExpr->scope = scope;
			return v;
		}
	default:
		return NULL;
	}
}

void EmitVariables(sval_u val, VariableListBase *scope, std::vector<Variable *> *vars) {
#line 532
	assert(vars);
	for (sval_u *node = val.node[0].node[1].node; node; node = node[1].node) {
		vars->push_back(EmitVariable(node[0], scope));
	}
}

static std::map<std::string, sval_u> g_parsedDefData;
static std::map<std::string, bool> g_parsedDefValid;

sval_u *GetParseData(std::string &gdfName) {
	std::string path;
	std::map<std::string, bool>::iterator iter;
	iter = g_parsedDefValid.find(gdfName);
	if (iter != g_parsedDefValid.end()) {
		if (!iter->second) {
			return NULL;
		}
		return &g_parsedDefData[gdfName];
	}

	path = g_baseDir + "deffiles" + "/" + gdfName;
	FILE *f = fopen(path.c_str(), "rb");
	if (!f) {
		g_parsedDefValid[gdfName] = false;
		return NULL;
	}
	fseek(f, 0, SEEK_END);
	int size = ftell(f);
	if (size <= 0) {
		g_parsedDefValid[gdfName] = false;
		return NULL;
	}
	fseek(f, 0, SEEK_SET);
	char *buf = (char *)malloc(size + 2);
	buf[size] = '\n';
	buf[size + 1] = 0;
	fread(buf, 1, size, f);
	fclose(f);

	sval_u parseData;
	if (!Parse(buf, DummyErrorCallback, &parseData)) {
		g_parsedDefValid[gdfName] = false;
		return NULL;
	}
	g_parsedDefValid[gdfName] = true;
	g_parsedDefData[gdfName] = parseData;
	return &g_parsedDefData[gdfName];
}

bool EmitDef(ValueData *data) {
	std::vector<Variable *> vars;
	std::vector<Variable *>::iterator iter;
	ProfBegin(PROF_GETPARSEDATA);
	sval_u *parseData = GetParseData(data->m_typeName);
	ProfEnd();
	if (!parseData) {
		return false;
	}
#line 619
	assert(parseData->node[0].type == ENUM_main);
	ProfBegin(PROF_EMITVARIABLES);
	EmitVariables(parseData->node[1], data->m_list, &vars);
	ProfEnd();
	ProfBegin(PROF_EMITINFOLIST);
	data->m_list->InitValues(0);
	ProfEnd();
	return true;
}

static void EmitObjectInfo(VariableBase *listener, sval_u val, VariableListBase *scope) {
	switch (val.node[0].type) {
	case ENUM_noop_command:
		break;
	case ENUM_command_list:
		{
			ObjectInfo info(listener);
			EmitObjectInfoCommands(&info, val.node[1], scope);
			info.Process();
		}
		break;
	default:
#line 703
		assertMsg("unknown command in EmitObjectInfo");
		break;
	}
}

void EmitObjectInfoList(VariableBase *listener, sval_u val, VariableListBase *scope) {
	for (sval_u *node = val.node[0].node[1].node; node; node = node[1].node) {
		EmitObjectInfo(listener, node[0], scope);
	}
}

void GetErrorLineInfo(const char *sourceBuf, const char *pos, int *line, std::string *lineText, std::string *caretLine) {
	*line = 1;
	int column = 0;
	const char *lineStart = sourceBuf;
	const char *p = sourceBuf;
	while ((p < pos || (*p && *p <= ' ')) && *p) {
		if (*p == '\n') {
			(*line)++;
			lineStart = p + 1;
			column = 0;
		} else {
			column++;
		}
		p++;
	}

	const char *end = lineStart;
	while (*end && *end != '\n') {
		end++;
	}
	int len = end - lineStart;
	char *buf = (char *)_alloca(len + 2);
	memcpy(buf, lineStart, len);
	buf[len] = 0;
	*lineText = buf;

#line 752
	assert(column <= len);
	buf[column] = '^';
	buf[column + 1] = 0;
	*caretLine = buf;
}

static void ProcessGdtDir(void (*callback)(const std::string &), std::string dir) {
	char *files[4096];
	int numFiles = 0;
	Sys_ListFilteredFiles((g_baseDir + dir).c_str(), "", "*.gdt", files, &numFiles, 4096);
	for (int i = 0; i < numFiles; i++) {
		callback(dir + "\\" + files[i]);
		free(files[i]);
	}
}

void ProcessAllGdtDirs(void (*callback)(const std::string &)) {
	std::string path;
	path = g_baseDir + "bin\\converter_gdt_dirs_0.txt";
	FILE *f = fopen(path.c_str(), "rt");
	if (!f) {
		return;
	}
	char buf[1024];
	char *line;
	while ((line = NextFileInList(f, buf, sizeof(buf))) != NULL) {
		ProcessGdtDir(callback, line);
	}
	fclose(f);
}
