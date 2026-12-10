#include "TypeColor.h"
#include "ValueColor.h"

TypeColor::TypeColor(float r, float g, float b, float a) {
	if (0.0f > r || 1.0f < r) {
		throw "red value must be in the range 0 to 1";
	}
	if (0.0f > g || 1.0f < g) {
		throw "green value must be in the range 0 to 1";
	}
	if (0.0f > b || 1.0f < b) {
		throw "blue value must be in the range 0 to 1";
	}
	if (0.0f > a || 1.0f < a) {
		throw "alpha value must be in the range 0 to 1";
	}
	m_defaultRed = r;
	m_defaultGreen = g;
	m_defaultBlue = b;
	m_defaultAlpha = a;
}

Value *TypeColor::CreateDefaultValue(Variable *var) {
	return new ValueColor(var);
}

TypeColor *TypeColor::CastTypeColor() {
	return this;
}
