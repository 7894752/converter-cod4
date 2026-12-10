#include "TypeFloat.h"
#include "ValueFloat.h"

TypeFloat::TypeFloat(float defaultValue, float minValue, float maxValue) {
	if (defaultValue < minValue || defaultValue > maxValue) {
		throw "default value out of range";
	}
	m_defaultValue = defaultValue;
	m_min = minValue;
	m_max = maxValue;
}

Value *TypeFloat::CreateDefaultValue(Variable *var) {
	return new ValueFloat(var);
}

TypeFloat *TypeFloat::CastTypeFloat() {
	return this;
}
