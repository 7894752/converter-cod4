#ifndef VALUE_H
#define VALUE_H

#include <string>
#include "assertive.h"

class Variable;
class VariableListBase;
struct stringBuffer;
struct Command;

class ValueListener {
public:
	virtual void ValueUpdated(Variable *value) {}
	virtual void ValueDestroyed(Variable *value);
};

class Value {
public:
	Variable *m_parent;

	Value(Variable *variable);
	virtual ~Value();
	virtual void toScript(int indent, stringBuffer *buf) = 0;
	virtual bool fromScript(const char **p) = 0;
	virtual void fromString(std::string s) = 0;
	virtual void ProcessEvent(Command *command, Variable *var);
	virtual std::string CastString();
	virtual void RemoveVariable(Variable *var);
	virtual void Updated();
#line 30
	virtual VariableListBase *GetList() {
		assertMsg("bad type");
		return 0;
	}
};

#endif
