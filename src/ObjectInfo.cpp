#include "ObjectInfo.h"

ObjectInfo::ObjectInfo(VariableBase *listener) {
	m_listener = listener;
}

void ObjectInfo::Process() {
	std::vector<Command *>::iterator iter;
	for (iter = m_commands.begin(); iter != m_commands.end(); iter++) {
		m_listener->ProcessEvent(*iter);
	}
}
