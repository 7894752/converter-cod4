#ifndef OPEQUALITY_H
#define OPEQUALITY_H

#include "Variable.h"

class OpEquality : public TempVariable {
public:
	Variable *m_var1;
	Variable *m_var2;

	OpEquality(Variable *var1, Variable *var2);
	virtual ~OpEquality();
	virtual void Updated();
	virtual void ValueUpdated(Variable *value);
};

#endif
