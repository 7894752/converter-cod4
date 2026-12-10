#ifndef TYPEREF_H
#define TYPEREF_H

#include "Type.h"

class TypeIndirect : public Type {
public:
	Type *m_type;

	TypeIndirect();
	virtual Value *CreateDefaultValue(Variable *var);
	virtual TypeVoid *CastTypeVoid();
	virtual TypeColor *CastTypeColor();
	virtual TypeData *CastTypeData();
	virtual TypeEnum *CastTypeEnum();
	virtual TypeFloat *CastTypeFloat();
	virtual TypeInteger *CastTypeInteger();
	virtual TypeMap *CastTypeMap();
	virtual TypeString *CastTypeString();
	virtual TypeStruct *CastTypeStruct();
};

#endif
