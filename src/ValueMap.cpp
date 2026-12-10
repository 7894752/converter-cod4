#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ValueMap.h"
#include "utils.h"

ValueMap::ValueMap(Variable *variable, Type *type) : Value(variable) {
	m_type = type;
	m_list.m_parent = this;
}

static int SortStrings(const void *a, const void *b) {
	return stricmp(*(const char **)a, *(const char **)b);
}

ValueMap::~ValueMap() {
	Clear();
}

void ValueMap::Clear() {
	m_list.Clear();
}

void ValueMap::RemoveVariable(Variable *var) {
	m_list.InitValues(var);
}

void ValueMap::fromString(std::string s) {
#line 618
	assertMsg("ValueMap::fromString called");
}

Variable *ValueMap::CreateEntry(std::string name) {
	return m_list.CreateVariable(name, m_type);
}

void ValueMap::toScript(int indent, stringBuffer *buf) {
	StringBufferAppend(buf, "\n", 1);
	MakeTabs(indent, buf);
	StringBufferAppend(buf, "{\n", 2);
	int count = 0;
	for (Variable *var = m_list.m_head.m_next; var != &m_list.m_head; var = var->m_next) {
		count++;
	}
	if (count) {
		const char **names = new const char *[count];
		int i = 0;
		for (Variable *var = m_list.m_head.m_next; var != &m_list.m_head; var = var->m_next) {
			names[i++] = var->m_name.c_str();
		}
#line 66
		assert(i == count);
		qsort(names, count, sizeof(const char *), SortStrings);
		m_list.InitSet();
		std::map<std::string, Variable *>::iterator setEnd = m_list.set.end();
		for (int i = 0; i < count; i++) {
			std::map<std::string, Variable *>::iterator entryIter = m_list.set.find(names[i]);
#line 75
			assert(entryIter != setEnd);
			entryIter->second->toScript(indent + 1, buf);
		}
		delete[] names;
	}
	MakeTabs(indent, buf);
	StringBufferAppend(buf, "}\n", 2);
}

bool ValueMap::fromScript(const char **p) {
	std::string token;
	token = COM_Parse(p);
	if (token != "{") {
		return false;
	}
	while (1) {
		token = COM_Parse(p);
		if (!*p) {
			break;
		}
		if (token == "}") {
			COM_RestoreParseSession(p);
			break;
		}
		if (m_list.GetVariable(token)) {
			printf("duplicate entry '%s'\n", token.c_str());
			return false;
		}
		Variable *var = CreateEntry(token);
		if (!var) {
			return false;
		}
		if (!var->fromScript(p)) {
			return false;
		}
	}
	token = COM_Parse(p);
	if (token != "}") {
		return false;
	}
	Updated();
	return true;
}

void ValueMap::ProcessEvent(Command *command, Variable *var) {
	if (command->name == "newentry") {
		std::string name;
#line 376
		assert(command->params.size() == 1);
		name = command->params[0]->m_value->CastString();
		if (!m_list.GetVariable(name)) {
			CreateEntry(name);
			Updated();
		}
	} else {
		Value::ProcessEvent(command, var);
	}
}
