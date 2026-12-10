#include <stdio.h>
#include <stdlib.h>
#include "ValueFloat.h"
#include "Variable.h"
#include "TypeFloat.h"
#include "utils.h"

ValueFloat::ValueFloat(Variable *variable) : Value(variable) {
	m_value = variable->m_type->CastTypeFloat()->m_defaultValue;
}

ValueFloat::ValueFloat(double value, Variable *variable) : Value(variable) {
	m_value = value;
}

void ValueFloat::toScript(int indent, stringBuffer *buf) {
	char text[128];
	if (m_value < m_parent->m_type->CastTypeFloat()->GetMin()) {
		SetValue(m_parent->m_type->CastTypeFloat()->GetMin());
	} else if (m_value > m_parent->m_type->CastTypeFloat()->GetMax()) {
		SetValue(m_parent->m_type->CastTypeFloat()->GetMax());
	}
	sprintf(text, "\"%g\"\n", m_value);
	StringBufferAppend(buf, text, strlen(text));
}

bool ValueFloat::fromScript(const char **p) {
	SetValue(atof(COM_Parse(p)));
	return true;
}

void ValueFloat::fromString(std::string s) {
	SetValue(atof(s.c_str()));
}

std::string ValueFloat::CastString() {
	char text[128];
	sprintf(text, "%g", m_value);
	return text;
}

void ValueFloat::SetValue(double value) {
	m_value = value;
	Updated();
}
