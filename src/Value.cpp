#include "Value.h"
#include "Variable.h"

#line 6
Value::Value(Variable *variable) {
	assert(variable);
	m_parent = variable;
}

Value::~Value() {
}

void Value::ProcessEvent(Command *command, Variable *var) {
}

std::string Value::CastString() {
	return "";
}

void Value::RemoveVariable(Variable *var) {
}

#line 30
void Value::Updated() {
	assert(m_parent);
	m_parent->Updated();
}
