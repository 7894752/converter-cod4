#ifndef VARIABLEREF_H
#define VARIABLEREF_H

#include "Variable.h"

class VariableRef : public VariableIndirect {
public:
	Variable *m_mapVar;
	Variable *m_selVar;

	VariableRef(Variable *mapVar, Variable *selVar);
	virtual ~VariableRef();
	virtual void Updated();
	virtual void ValueUpdated(Variable *value);
	virtual void ValueDestroyed(Variable *value);
};

#endif
