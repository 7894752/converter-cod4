#ifndef OPLOGICALAND_H
#define OPLOGICALAND_H

#include "Variable.h"

class OpLogicalAnd : public TempVariable {
public:
	Variable *m_var1;
	Variable *m_var2;
	Value *m_defaultValue;

	OpLogicalAnd(Variable *var1, Variable *var2);
	virtual ~OpLogicalAnd();
	virtual void Updated();
	virtual void ValueUpdated(Variable *value);
};

#endif
