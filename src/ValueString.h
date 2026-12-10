#ifndef VALUESTRING_H
#define VALUESTRING_H

#include <string>
#include "Value.h"

class ValueString : public Value {
public:
	std::string m_value;

	ValueString(Variable *variable);
	virtual void toScript(int indent, stringBuffer *buf);
	virtual bool fromScript(const char **p);
	virtual void fromString(std::string s);
	virtual std::string CastString();
	std::string GetValue() { return m_value; }
};

#endif
