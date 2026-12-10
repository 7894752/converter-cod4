#include "assertive.h"
#include "TypeMap.h"
#include "ValueMap.h"

TypeMap::TypeMap() {
	m_type = 0;
}

TypeMap::TypeMap(Type *type) {
	m_type = type;
}

Value *TypeMap::CreateDefaultValue(Variable *var) {
#line 17
	assert(m_type);
	return new ValueMap(var, m_type);
}

TypeMap *TypeMap::CastTypeMap() {
	return this;
}
