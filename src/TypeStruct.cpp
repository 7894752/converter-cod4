#include "TypeStruct.h"
#include "ValueStruct.h"

TypeStruct::TypeStruct() {
}

Value *TypeStruct::CreateDefaultValue(Variable *var) {
	return new ValueStruct(var);
}

TypeStruct *TypeStruct::CastTypeStruct() {
	return this;
}
