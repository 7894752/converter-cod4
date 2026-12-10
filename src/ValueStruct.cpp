#include "ValueStruct.h"
#include "TypeStruct.h"
#include "utils.h"

ValueStruct::ValueStruct(Variable *variable) : Value(variable) {
	std::map<std::string, Type *>::iterator fromVar;
	m_list.m_parent = this;
	for (fromVar = variable->m_type->CastTypeStruct()->m_list.begin();
		 fromVar != variable->m_type->CastTypeStruct()->m_list.end();
		 fromVar++) {
#line 14
		assert(fromVar->first.length());
		m_list.CreateVariable(fromVar->first, fromVar->second);
	}
}

void ValueStruct::toScript(int indent, stringBuffer *buf) {
	StringBufferAppend(buf, "\n", 1);
	MakeTabs(indent, buf);
	StringBufferAppend(buf, "{\n", 2);
	m_list.toScript(indent + 1, buf);
	MakeTabs(indent, buf);
	StringBufferAppend(buf, "}\n", 2);
}

void ValueStruct::CopyFrom(ValueStruct *other) {
	m_list.CopyFrom(other ? &other->m_list : 0);
}

void ValueStruct::RemoveVariable(Variable *var) {
	m_list.InitValues(var);
}

VariableListBase *ValueStruct::GetList() {
	return &m_list;
}

void ValueStruct::fromString(std::string s) {
#line 51
	assertMsg("ValueStruct::fromString called");
}

bool ValueStruct::fromScript(const char **p) {
	std::string token;
	token = COM_Parse(p);
	if (token != "{") {
		return false;
	}
	if (!m_list.fromScript(p)) {
		return false;
	}
	token = COM_Parse(p);
	if (token != "}") {
		return false;
	}
	Updated();
	return true;
}
