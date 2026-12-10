#include "VariableDataname.h"
#include "Type.h"
#include "ValueData.h"
#include "ValueString.h"

VariableDataname::VariableDataname(Variable *dataVar) {
#line 8
	assert(dataVar->m_type->CastTypeData());
	m_value = 0;
	m_dataVar = dataVar;
	dataVar->AddListener(this);
	Updated();
}

VariableDataname::~VariableDataname() {
	if (m_dataVar) {
		m_dataVar->RemoveListener(this);
	}
}

void VariableDataname::ValueUpdated(Variable *value) {
#line 26
	assert(value == m_dataVar);
	Updated();
}

void VariableDataname::ValueDestroyed(Variable *value) {
#line 33
	assert(value == m_dataVar);
	m_value = 0;
	m_dataVar->RemoveListener(this);
	m_dataVar = 0;
}

void VariableDataname::Updated() {
	std::string name;
	if (m_dataVar->m_value) {
		name = ((ValueData *)m_dataVar->m_value)->m_gdfName;
		if (m_value) {
			if (m_value->CastString() == name) {
				return;
			}
			delete m_value;
		}
		m_value = new ValueString(this);
		m_value->fromString(name);
	} else {
		if (!m_value) {
			return;
		}
		delete m_value;
		m_value = 0;
	}
	Variable::Updated();
}
