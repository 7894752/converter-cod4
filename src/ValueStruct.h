#ifndef VALUESTRUCT_H
#define VALUESTRUCT_H

#include "Value.h"
#include "Variable.h"

class ValueStruct : public Value {
public:
	VariableList m_list;

	ValueStruct(Variable *variable);
	virtual void toScript(int indent, stringBuffer *buf);
	virtual bool fromScript(const char **p);
	virtual void fromString(std::string s);
	virtual void RemoveVariable(Variable *var);
	virtual VariableListBase *GetList();

	void CopyFrom(ValueStruct *other);
};

#endif
