#include "TypeData.h"
#include "ValueData.h"

TypeData::TypeData() {
}

Value *TypeData::CreateDefaultValue(Variable *var) {
	return new ValueData(var);
}

TypeData *TypeData::CastTypeData() {
	return this;
}
