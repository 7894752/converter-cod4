#ifndef VALUEMAP_H
#define VALUEMAP_H

#include "Value.h"
#include "Variable.h"

class Type;

class ValueMap : public Value {
public:
	Type *m_type;
	VariableList m_list;

	ValueMap(Variable *variable, Type *type);
	virtual ~ValueMap();
	virtual void toScript(int indent, stringBuffer *buf);
	virtual bool fromScript(const char **p);
	virtual void fromString(std::string s);
	virtual void ProcessEvent(Command *command, Variable *var);
	virtual void RemoveVariable(Variable *var);

	void Clear();
	Variable *CreateEntry(std::string name);
};

#endif
