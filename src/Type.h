#ifndef TYPE_H
#define TYPE_H

class Value;
class Variable;
struct InitExpr;
class TypeVoid;
class TypeColor;
class TypeData;
class TypeEnum;
class TypeFloat;
class TypeInteger;
class TypeMap;
class TypeString;
class TypeStruct;

class Type {
public:
	InitExpr *m_initExpr;

	Type();
	virtual ~Type();
	virtual Value *CreateDefaultValue(Variable *var) = 0;
	virtual Variable *CreateVariable();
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
