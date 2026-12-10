#include <vector>
#include <map>
#include "ValueData.h"
#include "Type.h"
#include "utils.h"
#include "profile.h"

bool EmitDef(ValueData *data);

ValueData::ValueData(Variable *variable) : Value(variable) {
#line 11
	assert(variable->m_type->CastTypeData());
	m_list = 0;
	Value::Updated();
}

ValueData::~ValueData() {
	if (m_list) {
		delete m_list;
	}
	m_list = 0;
}

void ValueData::ClearList() {
	if (m_list) {
		delete m_list;
	}
	m_list = 0;
}

VariableListBase *ValueData::GetList() {
	return this;
}

Variable *ValueData::GetVariable(std::string &name) {
#line 194
	assert(m_list);
	return m_list->GetVariable(name);
}

void ValueData::Reload() {
	ProfBegin(PROF_EMITDEF);
	bool success = EmitDef(this);
	ProfEnd();
	if (!success) {
		ClearList();
	}
}

void ValueData::fromString(std::string s) {
#line 130
	assertMsg("ValueData::fromString called");
}

Variable *ValueData::CreateVariable(std::string name, Type *type) {
#line 200
	assertMsg("ValueData::CreateVariable called");
	return 0;
}

void ValueData::toScript(int indent, stringBuffer *buf) {
	std::string s1;
	std::string s2;
	ProfBegin(PROF_TO_SCRIPT_DATA);
	if (m_typeName.length()) {
		StringBufferAppend(buf, "( \"", 3);
		s2 = ConvertToFileFormat(m_typeName);
		StringBufferAppend(buf, s2.c_str(), s2.length());
		StringBufferAppend(buf, "\" )\n", 4);
		MakeTabs(indent, buf);
		StringBufferAppend(buf, "{\n", 2);
		m_list->toScript(indent + 1, buf);
		MakeTabs(indent, buf);
		StringBufferAppend(buf, "}\n", 2);
	} else {
		StringBufferAppend(buf, "\n", 1);
		MakeTabs(indent, buf);
		StringBufferAppend(buf, "{\n", 2);
		m_list->toScript(indent + 1, buf);
		MakeTabs(indent, buf);
		StringBufferAppend(buf, "}\n", 2);
	}
	ProfEnd();
}

void ValueData::SetType(std::string typeName) {
	ProfBegin(PROF_FROM_SCRIPT_DATA_SETFILENAME);
	if (typeName == m_typeName) {
		ProfEnd();
		return;
	}
	m_typeName = typeName;
	if (!m_typeName.length()) {
		m_gdfName = "";
		ClearList();
		ProfEnd();
		return;
	}
	std::map<std::string, DefFileEntry *>::iterator iter;
	iter = g_defByFile.find(m_typeName);
	m_gdfName = (iter != g_defByFile.end()) ? iter->second->name : "";
	ClearList();
	m_list = new VariableList();
	m_list->m_parent = this;
	Reload();
	ProfEnd();
}

bool ValueData::fromScript(const char **p) {
	std::vector<Variable *> params;
	std::string token;
	ProfBegin(PROF_FROM_SCRIPT_DATA);
	token = COM_Parse(p);
	if (token == "(") {
		SetType(COM_Parse(p));
		Updated();
		token = COM_Parse(p);
		if (token != ")") {
			ProfEnd();
			return false;
		}
		token = COM_Parse(p);
	} else {
		SetType("");
	}
	if (token != "{") {
		ProfEnd();
		return false;
	}
	if (!m_list || !m_list->fromScript(p)) {
		ProfEnd();
		return false;
	}
	token = COM_Parse(p);
	if (token != "}") {
		ProfEnd();
		return false;
	}
	ProfEnd();
	return true;
}
