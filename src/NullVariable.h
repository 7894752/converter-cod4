#ifndef NULLVARIABLE_H
#define NULLVARIABLE_H

#include "Variable.h"

class NullVariable : public Variable {
public:
	NullVariable();
	virtual void Updated();
	virtual void ValueUpdated(Variable *value);
};

#endif
