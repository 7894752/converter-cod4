#ifndef VARIABLEDATANAME_H
#define VARIABLEDATANAME_H

#include "Variable.h"

class VariableDataname : public VariableIndirect {
public:
	Variable *m_dataVar;

	VariableDataname(Variable *dataVar);
	virtual ~VariableDataname();
	virtual void Updated();
	virtual void ValueUpdated(Variable *value);
	virtual void ValueDestroyed(Variable *value);
};

#endif
