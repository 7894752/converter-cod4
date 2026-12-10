#ifndef VARIABLE_H
#define VARIABLE_H

#include <string>
#include <map>
#include "Value.h"
#include "parser/parsetree.h"

class Type;
class Variable;
class VariableListBase;

struct ValueListenerNode {
	ValueListener *m_listener;
	ValueListenerNode *m_prev;
	ValueListenerNode *m_next;
};

struct InitExpr {
	sval_u expr;
	VariableListBase *scope;
};

class VariableBase {
public:
	virtual void ProcessEvent(Command *command) = 0;
};

class Variable : public VariableBase, public ValueListener {
public:
	std::string m_name;
	Type *m_type;
	Value *m_value;
	Variable *m_prev;
	Variable *m_next;
	InitExpr *m_initExpr;
	ValueListenerNode *m_listeners;

	Variable();
	virtual void ProcessEvent(Command *command);
	virtual ~Variable();
	virtual void CreateDefaultValue();
	virtual void DestroyValue();
	virtual void Updated();
	virtual void AddListener(ValueListener *listener);
	virtual void RemoveListener(ValueListener *listener);
	virtual void Destroy() {}
	virtual void ValueUpdated(Variable *value);

	void AddBefore(Variable *other);
	void Remove();
	void toScript(int indent, stringBuffer *buf);
	bool fromScript(const char **p);
	void fromString(std::string s);
	std::string GetName() { return m_name; }
};

class TempVariable : public Variable {
public:
	virtual void RemoveListener(ValueListener *listener);
	virtual void ValueDestroyed(Variable *value);
	virtual void Destroy() { delete this; }
};

class VariableIndirect : public Variable {
public:
	virtual void CreateDefaultValue();
	virtual void DestroyValue();
};

class VariableListBase {
public:
	virtual Variable *GetVariable(std::string &name) = 0;
	virtual Variable *CreateVariable(std::string name, Type *type) = 0;
};

class VariableList : public VariableListBase {
public:
	std::map<std::string, Variable *> set;
	Variable m_head;
	Value *m_parent;
	Variable *rover;

	VariableList();
	virtual Variable *GetVariable(std::string &name);
	virtual Variable *CreateVariable(std::string name, Type *type);
	virtual ~VariableList();

	void InitSet();
	void ResetVariableWalk();
	void CreateDefaultValues();
	void InitValues(Variable *parent);
	void CopyFrom(VariableList *value);
	void toScript(int indent, stringBuffer *buf);
	bool fromScript(const char **p);
	void RemoveVariable(std::string name);
	void Clear();
	void RenameVariable(std::string oldName, std::string newName);
	void DuplicateVariable(std::string oldName, std::string newName);
	Variable *GetNextVariable(std::string name);
};

#endif
