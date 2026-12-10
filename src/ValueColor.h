#ifndef VALUECOLOR_H
#define VALUECOLOR_H

#include "Value.h"

class ValueColor : public Value {
public:
	float m_r, m_g, m_b, m_a;

	ValueColor(Variable *variable);
	ValueColor(float r, float g, float b, float a, Variable *variable);
	virtual void toScript(int indent, stringBuffer *buf);
	virtual bool fromScript(const char **p);
	virtual void fromString(std::string s);
	virtual std::string CastString();
	void SetColor(unsigned long color);
	void SetString(std::string &s);
};

#endif
