#ifndef TYPESTRUCT_H
#define TYPESTRUCT_H

#include <map>
#include <string>
#include "Type.h"

class TypeStruct : public Type {
public:
	std::map<std::string, Type *> m_list;

	TypeStruct();
	virtual Value *CreateDefaultValue(Variable *var);
	virtual TypeStruct *CastTypeStruct();
};

#endif
