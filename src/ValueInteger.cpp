#include <stdio.h>
#include <stdlib.h>
#include "ValueInteger.h"
#include "Variable.h"
#include "TypeInteger.h"
#include "utils.h"

ValueInteger::ValueInteger(Variable *variable) : Value(variable) {
	m_value = variable->m_type->CastTypeInteger()->m_defaultValue;
}

ValueInteger::ValueInteger(int value, Variable *variable) : Value(variable) {
	m_value = value;
}

void ValueInteger::toScript(int indent, stringBuffer *buf) {
	char text[128];
	if (m_value < m_parent->m_type->CastTypeInteger()->GetMin()) {
		SetValue(m_parent->m_type->CastTypeInteger()->GetMin());
	} else if (m_value > m_parent->m_type->CastTypeInteger()->GetMax()) {
		SetValue(m_parent->m_type->CastTypeInteger()->GetMax());
	}
	sprintf(text, "\"%d\"\n", m_value);
	StringBufferAppend(buf, text, strlen(text));
}

bool ValueInteger::fromScript(const char **p) {
	SetValue(atoi(COM_Parse(p)));
	return true;
}

void ValueInteger::fromString(std::string s) {
	SetValue(atoi(s.c_str()));
}

std::string ValueInteger::CastString() {
	char text[128];
	sprintf(text, "%d", m_value);
	return text;
}

void ValueInteger::SetValue(int value) {
	m_value = value;
	Updated();
}
