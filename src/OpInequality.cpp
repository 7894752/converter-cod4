#include <string.h>
#include "assertive.h"
#include "OpInequality.h"
#include "TypeInteger.h"
#include "ValueInteger.h"
#include "utils.h"

OpInequality::OpInequality(Variable *var1, Variable *var2) {
#line 8
	assert(var1);
	assert(var2);
	m_name = "(" + var1->m_name + " != " + var2->m_name + ")";
	m_var1 = var1;
	m_var2 = var2;
	m_type = new TypeInteger(0, 0, 1);
	CreateDefaultValue();
	m_var1->AddListener(this);
	m_var2->AddListener(this);
	Updated();
}

OpInequality::~OpInequality() {
	m_var1->RemoveListener(this);
	m_var2->RemoveListener(this);
}

void OpInequality::ValueUpdated(Variable *value) {
#line 32
	assert(value == m_var1 || value == m_var2);
	Updated();
}

void OpInequality::Updated() {
	if (m_var1->m_value && m_var2->m_value) {
		stringBuffer buf1;
		stringBuffer buf2;
		char raw1[20000];
		char raw2[20000];

		StringBufferInit(&buf1, raw1, sizeof(raw1));
		StringBufferInit(&buf2, raw2, sizeof(raw2));
		m_var1->m_value->toScript(0, &buf1);
		m_var2->m_value->toScript(0, &buf2);
		((ValueInteger *)m_value)->m_value = (strcmp(buf1.string, buf2.string) != 0);
	} else {
		((ValueInteger *)m_value)->m_value = (m_var1->m_value != m_var2->m_value);
	}
	Variable::Updated();
}
