#include <stdio.h>
#include "ValueColor.h"
#include "Variable.h"
#include "TypeColor.h"
#include "utils.h"

ValueColor::ValueColor(Variable *variable) : Value(variable) {
	m_r = variable->m_type->CastTypeColor()->m_defaultRed;
	m_g = variable->m_type->CastTypeColor()->m_defaultGreen;
	m_b = variable->m_type->CastTypeColor()->m_defaultBlue;
	m_a = variable->m_type->CastTypeColor()->m_defaultAlpha;
}

ValueColor::ValueColor(float r, float g, float b, float a, Variable *variable) : Value(variable) {
	m_r = r;
	m_g = g;
	m_b = b;
	m_a = a;
}

void ValueColor::toScript(int indent, stringBuffer *buf) {
	char text[128];
	sprintf(text, "\"%f %f %f %f\"\n", m_r, m_g, m_b, m_a);
	StringBufferAppend(buf, text, strlen(text));
}

void ValueColor::SetColor(unsigned long color) {
	m_r = (unsigned char)(color) * (1.0f / 255.0f);
	m_g = (unsigned char)((unsigned short)(color) >> 8) * (1.0f / 255.0f);
	m_b = (unsigned char)(color >> 16) * (1.0f / 255.0f);
	Updated();
}

void ValueColor::SetString(std::string &s) {
	sscanf(s.c_str(), "%f %f %f %f", &m_r, &m_g, &m_b, &m_a);
	Updated();
}

void ValueColor::fromString(std::string s) {
	SetString(s);
}

bool ValueColor::fromScript(const char **p) {
	std::string s;
	s = COM_Parse(p);
	SetString(s);
	return true;
}

std::string ValueColor::CastString() {
	char text[128];
	sprintf(text, "%f %f %f %f", m_r, m_g, m_b, m_a);
	return text;
}
