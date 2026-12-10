#include "TypeString.h"
#include "ValueString.h"

TypeString::TypeString(std::string defaultValue) {
	m_defaultValue = defaultValue;
}

Value *TypeString::CreateDefaultValue(Variable *var) {
	return new ValueString(var);
}

TypeString *TypeString::CastTypeString() {
	return this;
}
