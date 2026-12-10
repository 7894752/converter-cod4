#ifndef PARSETREE_H
#define PARSETREE_H

#ifdef __cplusplus
class Type;
class VariableListBase;
#else
typedef struct Type Type;
typedef struct VariableListBase VariableListBase;
#endif

enum ParseNodeType {
	ENUM_main = 1,
	ENUM_logical_and = 14,
	ENUM_logical_or = 15,
	ENUM_enum = 18,
	ENUM_integer_type = 19,
	ENUM_float_type = 20,
	ENUM_color_type = 21,
	ENUM_float = 22,
	ENUM_integer = 23,
	ENUM_struct_type = 24,
	ENUM_map_type = 25,
	ENUM_simple_variable = 26,
	ENUM_var_init = 29,
	ENUM_noop_command = 30,
	ENUM_command_list = 31,
	ENUM_var_decl = 32,
	ENUM_command = 33,
	ENUM_string_empty = 34,
	ENUM_string_default = 35,
	ENUM_equality = 36,
	ENUM_inequality = 37,
	ENUM_string = 38,
	ENUM_int_const = 39,
	ENUM_null = 40,
	ENUM_conditional = 41,
	ENUM_type_init_var = 43,
	ENUM_data_type = 44,
	ENUM_string_type_alt = 48
};

struct sval_list_node;

typedef union sval_u {
	int type;
	const char *stringValue;
	int intValue;
	float floatValue;
	union sval_u *node;
	Type *typePtr;
} sval_u;

typedef struct sval_list_node {
	sval_u val;
	struct sval_list_node *next;
} sval_list_node;

typedef struct sval_list {
	sval_list_node *head;
	sval_list_node *tail;
} sval_list;

typedef struct stype_s {
	sval_u val;
	int pos;
} stype_t;

#ifdef __cplusplus
extern "C" {
#endif

sval_u node_string(const char *text);
sval_u node_int(int i);
sval_u node_pos(unsigned int pos);
sval_u node0(int type);
sval_u node1(int type, sval_u val1);
sval_u node2(int type, sval_u val1, sval_u val2);
sval_u node3(int type, sval_u val1, sval_u val2, sval_u val3);
sval_u node2_(sval_u val1, sval_u val2, sval_u val3);
sval_u node4(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4);
sval_u node5(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5);
sval_u node6(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6);
sval_u node7(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6, sval_u val7);
sval_u linked_list_end(sval_u val);
sval_u prepend_node(sval_u val1, sval_u val2);
sval_u append_node(sval_u val1, sval_u val2);
sval_u append_lists(sval_u val1, sval_u val2);
void *Parser_Alloc(int size);
int Parse(const char *sourceBuf, void (*errorCallback)(const char *), sval_u *parseData);

#ifdef __cplusplus
}
#endif

#endif
