#include <algorithm>
#include "assertive.h"
#include "TypeEnum.h"
#include "ValueEnum.h"

TypeEnum::~TypeEnum() {
	if (m_values) {
		delete[] m_values;
		m_values = NULL;
	}
}

TypeEnum::TypeEnum(const char **valueNames, int *values, int numValues) {
#line 9
	assert(numValues >= 0);
	assert((!valueNames) == (!numValues));

	m_maxValue = -1;
	m_numValues = numValues;
	if (!valueNames) {
		m_values = NULL;
		return;
	}

	m_values = new TypeEnumEntry[numValues];
#line 22
	assert(m_values);

	for (int i = 0; i != numValues; i++) {
		int val = values ? values[i] : i;
		m_values[i].name = valueNames[i];
		m_values[i].value = val;
		m_maxValue = std::max(m_maxValue, val);
	}
}

Value *TypeEnum::CreateDefaultValue(Variable *var) {
	return new ValueEnum(var);
}

TypeEnum *TypeEnum::CastTypeEnum() {
	return this;
}

bool TypeEnum::GetValue(std::string &name, int *value) {
	for (int i = 0; i != m_numValues; i++) {
		if (m_values[i].name == name) {
			*value = m_values[i].value;
			return true;
		}
	}
	return false;
}

bool TypeEnum::GetName(int value, std::string &name) {
	for (int i = 0; i != m_numValues; i++) {
		if (m_values[i].value == value) {
			name = m_values[i].name;
			return true;
		}
	}
	return false;
}
