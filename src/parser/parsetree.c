#include <stdlib.h>
#include "parsetree.h"

sval_u node_string(const char *text) {
	sval_u val;
	val.stringValue = text;
	return val;
}

sval_u node_int(int i) {
	sval_u val;
	val.intValue = i;
	return val;
}

sval_u node_pos(unsigned int pos) {
	sval_u val;
	val.intValue = pos;
	return val;
}

sval_u node0(int type) {
	sval_u val;
	val.node = (sval_u *)malloc(sizeof(sval_u));
	val.node[0].type = type;
	return val;
}

sval_u node1(int type, sval_u val1) {
	sval_u val;
	val.node = (sval_u *)malloc(sizeof(sval_u) * 2);
	val.node[0].type = type;
	val.node[1] = val1;
	return val;
}

sval_u node2(int type, sval_u val1, sval_u val2) {
	sval_u val;
	val.node = (sval_u *)malloc(sizeof(sval_u) * 3);
	val.node[0].type = type;
	val.node[1] = val1;
	val.node[2] = val2;
	return val;
}

sval_u node3(int type, sval_u val1, sval_u val2, sval_u val3) {
	sval_u val;
	val.node = (sval_u *)malloc(sizeof(sval_u) * 4);
	val.node[0].type = type;
	val.node[1] = val1;
	val.node[2] = val2;
	val.node[3] = val3;
	return val;
}

sval_u node2_(sval_u val1, sval_u val2, sval_u val3) {
	sval_u val;
	val.node = (sval_u *)malloc(sizeof(sval_u) * 3);
	val.node[0] = val1;
	val.node[1] = val2;
	val.node[2] = val3;
	return val;
}

sval_u node4(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4) {
	sval_u val;
	val.node = (sval_u *)malloc(sizeof(sval_u) * 5);
	val.node[0].type = type;
	val.node[1] = val1;
	val.node[2] = val2;
	val.node[3] = val3;
	val.node[4] = val4;
	return val;
}

sval_u node5(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5) {
	sval_u val;
	val.node = (sval_u *)malloc(sizeof(sval_u) * 6);
	val.node[0].type = type;
	val.node[1] = val1;
	val.node[2] = val2;
	val.node[3] = val3;
	val.node[4] = val4;
	val.node[5] = val5;
	return val;
}

sval_u node6(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6) {
	sval_u val;
	val.node = (sval_u *)malloc(sizeof(sval_u) * 7);
	val.node[0].type = type;
	val.node[1] = val1;
	val.node[2] = val2;
	val.node[3] = val3;
	val.node[4] = val4;
	val.node[5] = val5;
	val.node[6] = val6;
	return val;
}

sval_u node7(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6, sval_u val7) {
	sval_u val;
	val.node = (sval_u *)malloc(sizeof(sval_u) * 8);
	val.node[0].type = type;
	val.node[1] = val1;
	val.node[2] = val2;
	val.node[3] = val3;
	val.node[4] = val4;
	val.node[5] = val5;
	val.node[6] = val6;
	val.node[7] = val7;
	return val;
}

sval_u linked_list_end(sval_u val) {
	sval_u *node = (sval_u *)malloc(sizeof(sval_u) * 2);
	sval_u res;
	node[0] = val;
	node[1].node = 0;
	res.node = (sval_u *)malloc(sizeof(sval_u) * 2);
	res.node[0].node = node;
	res.node[1].node = node;
	return res;
}

sval_u prepend_node(sval_u val1, sval_u val2) {
	sval_u *node = (sval_u *)malloc(sizeof(sval_u) * 2);
	node[0] = val1;
	node[1].node = val2.node[0].node;
	val2.node[0].node = node;
	return val2;
}

sval_u append_node(sval_u val1, sval_u val2) {
	sval_u *node = (sval_u *)malloc(sizeof(sval_u) * 2);
	node[0] = val2;
	node[1].node = 0;
	val1.node[1].node[1].node = node;
	val1.node[1].node = node;
	return val1;
}

sval_u append_lists(sval_u val1, sval_u val2) {
	val1.node[1].node[1].node = val2.node[0].node;
	val1.node[1].node = val2.node[1].node;
	return val1;
}

void *Parser_Alloc(int size) {
	return malloc(size);
}
