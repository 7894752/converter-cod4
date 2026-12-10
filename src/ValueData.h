#ifndef VALUEDATA_H
#define VALUEDATA_H

#include <string>
#include "Value.h"
#include "Variable.h"

class ValueData : public Value, public ValueListener, public VariableListBase {
public:
	std::string m_gdfName;
	VariableList *m_list;
	std::string m_typeName;

	ValueData(Variable *variable);
	virtual ~ValueData();
	virtual void toScript(int indent, stringBuffer *buf);
	virtual bool fromScript(const char **p);
	virtual void fromString(std::string s);
	virtual VariableListBase *GetList();
	virtual Variable *GetVariable(std::string &name);
	virtual Variable *CreateVariable(std::string name, Type *type);

	void ClearList();
	void Reload();
	void SetType(std::string typeName);
};

#endif
