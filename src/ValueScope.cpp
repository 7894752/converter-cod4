#include "ValueScope.h"
#include "assertive.h"

ValueScope::ValueScope(Variable *variable, Variable *scope) : Value(variable) {
	m_scope = scope;
}

#line 11
void ValueScope::toScript(int indent, stringBuffer *buf) {
	assertMsg("ValueScope::toScript was called");
}

#line 16
bool ValueScope::fromScript(const char **p) {
	assertMsg("ValueScope::fromScript was called");
	return false;
}

#line 22
void ValueScope::fromString(std::string s) {
	assertMsg("ValueScope::fromString was called");
}
