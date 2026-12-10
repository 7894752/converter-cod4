#include "ValueString.h"
#include "Variable.h"
#include "TypeString.h"
#include "utils.h"

#line 8
ValueString::ValueString(Variable *variable) : Value(variable) {
	assert(variable->m_type->CastTypeString());
	m_value = variable->m_type->CastTypeString()->m_defaultValue;
}

void ValueString::toScript(int indent, stringBuffer *buf) {
	std::string s;
	s = ConvertToFileFormat(m_value);
	StringBufferAppend(buf, "\"", 1);
	StringBufferAppend(buf, s.c_str(), s.length());
	StringBufferAppend(buf, "\"\n", 2);
}

bool ValueString::fromScript(const char **p) {
	m_value = COM_Parse(p);
	Updated();
	return true;
}

void ValueString::fromString(std::string s) {
	m_value = s;
	Updated();
}

std::string ValueString::CastString() {
	return m_value;
}
