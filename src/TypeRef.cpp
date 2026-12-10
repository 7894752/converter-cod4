#include "assertive.h"
#include "TypeRef.h"

TypeIndirect::TypeIndirect() {
	m_type = 0;
}

TypeVoid *TypeIndirect::CastTypeVoid() {
#line 12
	assert(m_type);
	return m_type->CastTypeVoid();
}

TypeColor *TypeIndirect::CastTypeColor() {
#line 18
	assert(m_type);
	return m_type->CastTypeColor();
}

TypeData *TypeIndirect::CastTypeData() {
#line 24
	assert(m_type);
	return m_type->CastTypeData();
}

TypeEnum *TypeIndirect::CastTypeEnum() {
#line 30
	assert(m_type);
	return m_type->CastTypeEnum();
}

TypeFloat *TypeIndirect::CastTypeFloat() {
#line 36
	assert(m_type);
	return m_type->CastTypeFloat();
}

TypeInteger *TypeIndirect::CastTypeInteger() {
#line 42
	assert(m_type);
	return m_type->CastTypeInteger();
}

TypeMap *TypeIndirect::CastTypeMap() {
#line 48
	assert(m_type);
	return m_type->CastTypeMap();
}

TypeString *TypeIndirect::CastTypeString() {
#line 54
	assert(m_type);
	return m_type->CastTypeString();
}

TypeStruct *TypeIndirect::CastTypeStruct() {
#line 60
	assert(m_type);
	return m_type->CastTypeStruct();
}

Value *TypeIndirect::CreateDefaultValue(Variable *var) {
#line 66
	assertMsg("TypeIndirect::CreateDefaultValue called");
	return 0;
}
