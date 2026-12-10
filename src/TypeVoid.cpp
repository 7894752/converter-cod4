#include "assertive.h"
#include "TypeVoid.h"

TypeVoid::TypeVoid() {
}

Value *TypeVoid::CreateDefaultValue(Variable *var) {
#line 10
	assertMsg("TypeVoid::CreateDefaultValue was called");
	return 0;
}

TypeVoid *TypeVoid::CastTypeVoid() {
	return this;
}
