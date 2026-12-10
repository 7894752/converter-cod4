#include <vector>
#include "Variable.h"

Variable *archiveData;
#include "Type.h"
#include "utils.h"

void EmitObjectInfoList(VariableBase *listener, sval_u val, VariableListBase *scope);

void ValueListener::ValueDestroyed(Variable *value) {
	value->RemoveListener(this);
}

Variable::Variable() {
	m_listeners = 0;
	m_value = 0;
	m_type = 0;
	m_next = this;
	m_prev = this;
	m_initExpr = 0;
}

Variable::~Variable() {
	while (m_listeners) {
		m_listeners->m_listener->ValueDestroyed(this);
	}
	if (m_value) {
		delete m_value;
		m_value = 0;
	}
#line 38
	assert(m_prev == this);
	assert(m_next == this);
}

void Variable::DestroyValue() {
	if (m_value) {
		delete m_value;
		m_value = 0;
	}
}

void Variable::AddBefore(Variable *other) {
	m_prev = other->m_prev;
	m_next = other;
	other->m_prev->m_next = this;
	other->m_prev = this;
}

void Variable::Remove() {
	m_prev->m_next = m_next;
	m_next->m_prev = m_prev;
	m_prev = this;
	m_next = this;
}

void Variable::AddListener(ValueListener *listener) {
	ValueListenerNode *node = new ValueListenerNode();
	node->m_listener = listener;
	if (!m_listeners) {
		node->m_next = node;
		node->m_prev = node;
		m_listeners = node;
		return;
	}
	node->m_next = m_listeners;
	node->m_prev = m_listeners->m_prev;
	m_listeners->m_prev->m_next = node;
	m_listeners->m_prev = node;
}

void Variable::RemoveListener(ValueListener *listener) {
	if (!m_listeners) {
		return;
	}
	ValueListenerNode *oldListener = m_listeners;
	do {
		if (oldListener->m_listener == listener) {
			break;
		}
		oldListener = oldListener->m_next;
	} while (oldListener != m_listeners);
	if (m_listeners == oldListener) {
		if (m_listeners == oldListener->m_next) {
#line 113
			assert(oldListener == oldListener->m_prev);
			m_listeners = 0;
		} else {
			m_listeners = oldListener->m_next;
		}
	}
	oldListener->m_prev->m_next = oldListener->m_next;
	oldListener->m_next->m_prev = oldListener->m_prev;
	delete oldListener;
}

void Variable::Updated() {
	std::vector<ValueListener *> list;
	ValueListenerNode *node = m_listeners;
	if (!node) {
		return;
	}
	do {
		list.push_back(node->m_listener);
		node = node->m_next;
	} while (node != m_listeners);
	std::vector<ValueListener *>::iterator iter;
	for (iter = list.begin(); iter != list.end(); iter++) {
		(*iter)->ValueUpdated(this);
	}
}

void Variable::CreateDefaultValue() {
#line 163
	assert(!m_value);
	m_value = m_type->CreateDefaultValue(this);
}

void Variable::toScript(int indent, stringBuffer *buf) {
	std::string s;
	MakeTabs(indent, buf);
	StringBufferAppend(buf, "\"", 1);
	s = ConvertToFileFormat(m_name);
	StringBufferAppend(buf, s.c_str(), s.length());
	StringBufferAppend(buf, "\" ", 2);
	m_value->toScript(indent, buf);
}

bool Variable::fromScript(const char **p) {
	return m_value->fromScript(p);
}

void Variable::fromString(std::string s) {
	m_value->fromString(s);
}

void Variable::ProcessEvent(Command *command) {
#line 208
	assert(m_value);
	m_value->ProcessEvent(command, this);
}

void Variable::ValueUpdated(Variable *value) {
	Updated();
}

void TempVariable::RemoveListener(ValueListener *listener) {
	Variable::RemoveListener(listener);
	if (!m_listeners) {
		delete this;
	}
}

void TempVariable::ValueDestroyed(Variable *value) {
	delete this;
}

VariableList::VariableList() {
	rover = &m_head;
	m_parent = 0;
}

VariableList::~VariableList() {
	Clear();
}

void VariableList::InitSet() {
	if (!rover) {
		return;
	}
	rover = 0;
#line 259
	assert(!set.size());
	for (Variable *var = m_head.m_prev; var != &m_head; var = var->m_prev) {
		set[var->m_name] = var;
	}
}

void VariableList::ResetVariableWalk() {
	if (!rover) {
		set.clear();
	}
	rover = &m_head;
}

Variable *VariableList::CreateVariable(std::string name, Type *type) {
	Variable *var = type->CreateVariable();
	if (!rover) {
		set[name] = var;
	}
	var->m_name = name;
	var->AddBefore(&m_head);
	var->m_type = type;
	return var;
}

void VariableList::RemoveVariable(std::string name) {
	Variable *variable = GetVariable(name);
#line 288
	assert(variable);
	variable->Remove();
	if (!rover) {
		set.erase(name);
	}
	delete variable;
}

void VariableList::RenameVariable(std::string oldName, std::string newName) {
#line 303
	assert(!GetVariable(newName));
	Variable *variable = GetVariable(oldName);
#line 306
	assert(variable);
	InitSet();
	set.erase(oldName);
	set[newName] = variable;
	variable->m_name = newName;
}

void VariableList::DuplicateVariable(std::string oldName, std::string newName) {
	Variable *variable = GetVariable(oldName);
#line 324
	assert(variable);
	char text[20000];
	stringBuffer buf;
	StringBufferInit(&buf, text, sizeof(text));
	variable->m_value->toScript(0, &buf);
	variable = GetVariable(newName);
	assert(variable);
	const char *p = text;
	variable->m_value->fromScript(&p);
}

Variable *VariableList::GetNextVariable(std::string name) {
	std::map<std::string, Variable *>::iterator iter;
	InitSet();
	iter = set.find(name);
#line 343
	assert(iter != set.end());
	iter++;
	if (iter != set.end()) {
		return iter->second;
	}
	iter = set.find(name);
#line 350
	assert(iter != set.end());
	if (iter == set.begin()) {
		return 0;
	}
	iter--;
	return iter->second;
}

void VariableList::toScript(int indent, stringBuffer *buf) {
	std::string s;
	for (Variable *variable = m_head.m_next; variable != &m_head; variable = variable->m_next) {
#line 411
		assert(variable->m_name != "}");
		variable->toScript(indent, buf);
	}
}

bool SkipBlock(const char **p);

bool SkipParameters(const char **p) {
	std::string token;
	for (;;) {
		token = COM_Parse(p);
		if (token == "") {
			if (!*p) {
				return false;
			}
			continue;
		}
		switch (token[0]) {
		case '{':
			if (!SkipBlock(p)) {
				return false;
			}
			break;
		case '(':
			if (!SkipParameters(p)) {
				return false;
			}
			break;
		case '}':
			return false;
		case ')':
			return true;
		}
	}
}

bool SkipBlock(const char **p) {
	std::string token;
	for (;;) {
		token = COM_Parse(p);
		if (token == "") {
			if (!*p) {
				return false;
			}
			continue;
		}
		switch (token[0]) {
		case '{':
			if (!SkipBlock(p)) {
				return false;
			}
			break;
		case '(':
			if (!SkipParameters(p)) {
				return false;
			}
			break;
		case '}':
			return true;
		case ')':
			return false;
		}
	}
}

bool SkipValue(const char **p) {
	std::string token;
	token = COM_Parse(p);
	if (token == "") {
		if (!*p) {
			return false;
		}
		return true;
	}
	switch (token[0]) {
	case '{':
		return SkipBlock(p);
	case '(':
		return SkipParameters(p);
	case '}':
	case ')':
		return false;
	default:
		return true;
	}
}

bool VariableList::fromScript(const char **p) {
	std::string token;
	for (;;) {
		token = COM_Parse(p);
		if (!*p) {
			break;
		}
		if (token == "}") {
			COM_RestoreParseSession(p);
			break;
		}
		Variable *var = GetVariable(token);
		if (!var) {
			if (!SkipValue(p)) {
				return false;
			}
		} else {
			if (!var->fromScript(p)) {
				return false;
			}
		}
	}
	return true;
}

void VariableList::Clear() {
	while (m_head.m_next != &m_head) {
		Variable *var = m_head.m_next;
		var->Remove();
		if (!rover) {
			set.erase(var->GetName());
		}
		delete var;
	}
#line 547
	assert(!set.size());
}

void VariableList::CreateDefaultValues() {
	for (Variable *var = m_head.m_next; var != &m_head; var = var->m_next) {
		var->CreateDefaultValue();
	}
}

void VariableList::InitValues(Variable *parent) {
	for (Variable *var = m_head.m_next; var != &m_head; var = var->m_next) {
		if (var->m_initExpr) {
			EmitObjectInfoList(var, var->m_initExpr->expr, var->m_initExpr->scope);
			var->m_initExpr = 0;
		}
		if (var->m_value) {
			var->m_value->RemoveVariable(var);
		}
	}
}

void VariableList::CopyFrom(VariableList *value) {
#line 586
	assert(value);
	for (Variable *fromVar = value->m_head.m_next; fromVar != &value->m_head; fromVar = fromVar->m_next) {
#line 590
		assert(!fromVar->m_value);
		if (fromVar->m_name != "") {
			Variable *newVar = CreateVariable(fromVar->m_name, fromVar->m_type);
			newVar->m_initExpr = fromVar->m_initExpr;
		}
	}
}

void VariableIndirect::CreateDefaultValue() {
#line 609
	assertMsg("VariableIndirect::CreateDefaultValue called");
}

void VariableIndirect::DestroyValue() {
	m_value = 0;
}

Variable *VariableList::GetVariable(std::string &name) {
	if (rover) {
		while ((rover = rover->m_next) != &m_head) {
			if (name == rover->m_name) {
				return rover;
			}
		}
		InitSet();
	}
#line 383
	assert(!rover);
	std::map<std::string, Variable *>::iterator iter;
	iter = set.find(name);
	if (iter != set.end()) {
		return iter->second;
	}
	return 0;
}
