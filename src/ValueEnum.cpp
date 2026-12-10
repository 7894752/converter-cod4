#include "ValueEnum.h"
#include "Variable.h"
#include "TypeEnum.h"
#include "utils.h"

std::string g_emptyString = "";

#line 12
ValueEnum::ValueEnum(Variable *variable) : Value(variable) {
	std::string s;
	TypeEnum *type = variable->m_type->CastTypeEnum();
	if (type->GetMaxValue() > 0) {
		bool success = type->GetName(0, m_value);
#line 22
		assert(success);
	} else {
		m_value = g_emptyString;
	}
}

ValueEnum::ValueEnum(std::string value, Variable *variable) : Value(variable) {
	SetValue(value);
}

void ValueEnum::SetValue(std::string &s) {
	TypeEnum *type = m_parent->m_type->CastTypeEnum();
	int value;
	if (type->GetValue(s, &value)) {
		bool success = type->GetName(value, m_value);
#line 49
		assert(success);
	}
}

void ValueEnum::toScript(int indent, stringBuffer *buf) {
	std::string s;
	s = "\"" + ConvertToFileFormat(m_value) + "\"\n";
	StringBufferAppend(buf, s.c_str(), s.length());
}

bool ValueEnum::fromScript(const char **p) {
	std::string s;
	s = COM_Parse(p);
	SetValue(s);
	Updated();
	return true;
}

void ValueEnum::fromString(std::string s) {
	SetValue(s);
	Updated();
}

std::string ValueEnum::CastString() {
	return m_value;
}
