#ifndef VALUEINTEGER_H
#define VALUEINTEGER_H

#include "Value.h"

class ValueInteger : public Value {
public:
	int m_value;

	ValueInteger(Variable *variable);
	ValueInteger(int value, Variable *variable);
	void SetValue(int value);
	virtual void toScript(int indent, stringBuffer *buf);
	virtual bool fromScript(const char **p);
	virtual void fromString(std::string s);
	virtual std::string CastString();
};

#endif
