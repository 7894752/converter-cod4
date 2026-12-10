#include "NullVariable.h"
#include "TypeVoid.h"

void NullVariable::ValueUpdated(Variable *value) {
	Updated();
}

void NullVariable::Updated() {
	m_value = NULL;
	Variable::Updated();
}

NullVariable::NullVariable() {
	m_name = "NULL";
	m_type = new TypeVoid();
	m_value = NULL;
	Variable::Updated();
}
