#include "assertive.h"
#include "OpConditional.h"
#include "ValueInteger.h"

OpConditional::OpConditional(Variable *var1, Variable *var2, Variable *var3) {
#line 8
	assert(var1);
	assert(var2);
	assert(var3);
	m_name = "";
	m_var1 = var1;
	m_var2 = var2;
	m_var3 = var3;
	m_type = var3->m_type;
	m_var1->AddListener(this);
	m_var2->AddListener(this);
	m_var3->AddListener(this);
	Updated();
}

OpConditional::~OpConditional() {
	m_var3->RemoveListener(this);
	m_var2->RemoveListener(this);
	m_var1->RemoveListener(this);
}

void OpConditional::ValueUpdated(Variable *value) {
#line 34
	assert(value == m_var1 || value == m_var2 || value == m_var3);
	Updated();
}

void OpConditional::Updated() {
	if (((ValueInteger *)m_var1->m_value)->m_value) {
		m_name = m_var2->m_name;
		m_value = m_var2->m_value;
	} else {
		m_name = m_var3->m_name;
		m_value = m_var3->m_value;
	}
	Variable::Updated();
}
