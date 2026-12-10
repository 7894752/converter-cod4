#ifndef VALUEENUM_H
#define VALUEENUM_H

#include <string>
#include "Value.h"

class ValueEnum : public Value {
public:
	std::string m_value;

	ValueEnum(Variable *variable);
	ValueEnum(std::string value, Variable *variable);
	void SetValue(std::string &s);
	virtual void toScript(int indent, stringBuffer *buf);
	virtual bool fromScript(const char **p);
	virtual void fromString(std::string s);
	virtual std::string CastString();
};

#endif
