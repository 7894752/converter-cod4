#ifndef TYPECOLOR_H
#define TYPECOLOR_H

#include "Type.h"

class TypeColor : public Type {
public:
	float m_defaultRed;
	float m_defaultGreen;
	float m_defaultBlue;
	float m_defaultAlpha;

	TypeColor(float r, float g, float b, float a);
	virtual Value *CreateDefaultValue(Variable *var);
	virtual TypeColor *CastTypeColor();
};

#endif
