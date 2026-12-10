#ifndef OPCONDITIONAL_H
#define OPCONDITIONAL_H

#include "Variable.h"

class OpConditional : public TempVariable {
public:
	Variable *m_var1;
	Variable *m_var2;
	Variable *m_var3;

	OpConditional(Variable *var1, Variable *var2, Variable *var3);
	virtual ~OpConditional();
	virtual void Updated();
	virtual void ValueUpdated(Variable *value);
};

#endif
