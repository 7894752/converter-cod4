#ifndef TYPESTRING_H
#define TYPESTRING_H

#include <string>
#include "Type.h"

class TypeString : public Type {
public:
	std::string m_defaultValue;

	TypeString(std::string defaultValue);
	virtual Value *CreateDefaultValue(Variable *var);
	virtual TypeString *CastTypeString();
};

#endif
