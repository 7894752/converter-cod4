#ifndef TYPEVOID_H
#define TYPEVOID_H

#include "Type.h"

class TypeVoid : public Type {
public:
	TypeVoid();
	virtual Value *CreateDefaultValue(Variable *var);
	virtual TypeVoid *CastTypeVoid();
};

#endif
