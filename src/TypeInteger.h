#ifndef TYPEINTEGER_H
#define TYPEINTEGER_H

#include "Type.h"

class TypeInteger : public Type {
public:
	int m_min;
	int m_max;
	int m_defaultValue;

	TypeInteger(int defaultValue, int minValue, int maxValue);
	virtual Value *CreateDefaultValue(Variable *var);
	virtual TypeInteger *CastTypeInteger();
	int GetMin() { return m_min; }
	int GetMax() { return m_max; }
};

#endif
