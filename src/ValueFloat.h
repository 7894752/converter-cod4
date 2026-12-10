#ifndef VALUEFLOAT_H
#define VALUEFLOAT_H

#include "Value.h"

class ValueFloat : public Value {
public:
	double m_value;

	ValueFloat(Variable *variable);
	ValueFloat(double value, Variable *variable);
	void SetValue(double value);
	virtual void toScript(int indent, stringBuffer *buf);
	virtual bool fromScript(const char **p);
	virtual void fromString(std::string s);
	virtual std::string CastString();
};

#endif
