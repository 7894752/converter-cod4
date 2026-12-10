#ifndef VALUESCOPE_H
#define VALUESCOPE_H

#include "Value.h"

class ValueScope : public Value {
public:
	Variable *m_scope;

	ValueScope(Variable *variable, Variable *scope);
	virtual void toScript(int indent, stringBuffer *buf);
	virtual bool fromScript(const char **p);
	virtual void fromString(std::string s);
};

#endif
