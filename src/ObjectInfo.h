#ifndef OBJECTINFO_H
#define OBJECTINFO_H

#include <vector>
#include "parser/parser.h"
#include "Variable.h"

class ObjectInfo {
public:
	VariableBase *m_listener;
	std::vector<Command *> m_commands;

	ObjectInfo(VariableBase *listener);
	void Process();
};

#endif
