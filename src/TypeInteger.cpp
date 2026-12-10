#include "TypeInteger.h"
#include "ValueInteger.h"

TypeInteger::TypeInteger(int defaultValue, int minValue, int maxValue) {
	if (defaultValue < minValue || defaultValue > maxValue) {
		throw "default value out of range";
	}
	m_max = maxValue;
	m_defaultValue = defaultValue;
	m_min = minValue;
}

Value *TypeInteger::CreateDefaultValue(Variable *var) {
	return new ValueInteger(var);
}

TypeInteger *TypeInteger::CastTypeInteger() {
	return this;
}
