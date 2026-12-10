#include "Object.h"
#include "TypeString.h"
#include "ValueString.h"

void Object::ValueUpdated(Variable *value) {
	Updated();
}

void Object::Updated() {
	((ValueString *)m_value)->m_value = m_strValue;
	Variable::Updated();
}

Object::Object(std::string value) {
	m_name = "\"" + value + "\"";
	m_strValue = value;
	m_type = new TypeString(m_strValue);
	CreateDefaultValue();
	((ValueString *)m_value)->m_value = m_strValue;
	Variable::Updated();
}
