#ifndef TYPEMAP_H
#define TYPEMAP_H

#include "Type.h"

class TypeMap : public Type {
public:
	Type *m_type;

	TypeMap();
	TypeMap(Type *type);
	virtual Value *CreateDefaultValue(Variable *var);
	virtual TypeMap *CastTypeMap();
};

#endif
