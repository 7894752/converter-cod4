#ifndef TYPEFLOAT_H
#define TYPEFLOAT_H

#include "Type.h"

class TypeFloat : public Type {
public:
	float m_min;
	float m_max;
	float m_defaultValue;

	TypeFloat(float defaultValue, float minValue, float maxValue);
	virtual Value *CreateDefaultValue(Variable *var);
	virtual TypeFloat *CastTypeFloat();
	float GetMin() { return m_min; }
	float GetMax() { return m_max; }
};

#endif
