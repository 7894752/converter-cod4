#ifndef TYPEENUM_H
#define TYPEENUM_H

#include <string>
#include "Type.h"

struct TypeEnumEntry {
	std::string name;
	int value;

	~TypeEnumEntry() {}
	TypeEnumEntry() : value(0) {}
};

class TypeEnum : public Type {
public:
	int m_numValues;
	TypeEnumEntry *m_values;
	int m_maxValue;

	TypeEnum(const char **valueNames, int *values, int numValues);
	virtual ~TypeEnum();
	virtual Value *CreateDefaultValue(Variable *var);
	virtual TypeEnum *CastTypeEnum();

	bool GetValue(std::string &name, int *value);
	bool GetName(int value, std::string &name);
	int GetMaxValue() { return m_maxValue + 1; }
};

#endif
