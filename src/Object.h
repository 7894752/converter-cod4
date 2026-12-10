#ifndef OBJECT_H
#define OBJECT_H

#include <string>
#include "Variable.h"

class Object : public Variable {
public:
	std::string m_strValue;

	Object(std::string value);
	virtual void Updated();
	virtual void ValueUpdated(Variable *value);
};

#endif
