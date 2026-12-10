#include "Type.h"
#include "Variable.h"

Type::Type() {
	m_initExpr = 0;
}

Type::~Type() {
}

Variable *Type::CreateVariable() {
	Variable *var = new Variable();
	var->m_type = this;
	var->CreateDefaultValue();
	return var;
}

TypeVoid *Type::CastTypeVoid() {
	return 0;
}

TypeColor *Type::CastTypeColor() {
	return 0;
}

TypeData *Type::CastTypeData() {
	return 0;
}

TypeEnum *Type::CastTypeEnum() {
	return 0;
}

TypeFloat *Type::CastTypeFloat() {
	return 0;
}

TypeInteger *Type::CastTypeInteger() {
	return 0;
}

TypeMap *Type::CastTypeMap() {
	return 0;
}

TypeString *Type::CastTypeString() {
	return 0;
}

TypeStruct *Type::CastTypeStruct() {
	return 0;
}
