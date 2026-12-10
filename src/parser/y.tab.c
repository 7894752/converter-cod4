#include <stdlib.h>
#include "parsetree.h"
#include "y.tab.h"

#define YYFINAL 186
#define YYFLAG -32768
#define YYNTBASE 54
#define YYLAST 348
#define YYEMPTY -2
#define YYEOF 0
#define YYINITDEPTH 200
#define YYMAXDEPTH 10000

#define YYTRANSLATE(x) ((unsigned)(x) <= 307 ? yytranslate[x] : 77)

static sval_u parseValue;
static int braces_count;
sval_u dummyVal;
int yychar;
YYSTYPE yylval;
int yynerrs;

static char yytranslate[] = {
	0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17,
	18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33,
	34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49,
	50, 51, 52, 53
};

static short yyr1[] = {
	0, 54, 54, 54, 55, 55, 56, 57, 57, 57, 57, 57, 57, 57, 57, 57,
	57, 57, 57, 57, 57, 57, 57, 58, 58, 59, 60, 60, 61, 61, 62, 62,
	63, 64, 65, 65, 66, 66, 67, 68, 68, 69, 69, 69, 70, 70, 71, 71,
	71, 71, 71, 71, 71, 71, 71, 71, 71, 71, 72, 73, 73, 73, 73, 73,
	73, 73, 73, 73, 73, 74, 74, 74, 75, 75, 76, 76
};

static short yyr2[] = {
	0, 2, 3, 2, 2, 0, 3, 2, 2, 4, 4, 4, 4, 8, 8, 4,
	4, 6, 6, 4, 4, 4, 4, 2, 0, 3, 3, 1, 3, 1, 1, 0,
	1, 1, 3, 1, 1, 0, 4, 2, 0, 5, 4, 6, 2, 0, 4, 4,
	4, 5, 4, 2, 1, 2, 4, 1, 1, 4, 1, 1, 3, 3, 1, 1,
	1, 5, 3, 3, 3, 2, 5, 4, 2, 0, 1, 1
};

static short yydefact[] = {
	5, 73, 0, 4, 24, 1, 3, 0, 0, 0, 0, 0, 0, 52, 0, 55,
	56, 0, 6, 0, 72, 2, 32, 31, 0, 74, 75, 0, 0, 73, 51, 53,
	0, 37, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 23, 58, 69, 45, 27, 29, 30, 0, 0, 0, 0, 0, 0, 62, 0,
	63, 64, 36, 0, 59, 35, 7, 24, 8, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 45, 37, 0, 0, 0, 33, 46, 47, 48, 0,
	50, 54, 0, 0, 57, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 71, 0, 0, 0, 44, 26,
	28, 49, 66, 34, 68, 67, 60, 61, 0, 25, 9, 10, 11, 12, 0, 0,
	15, 16, 0, 0, 19, 20, 21, 22, 70, 0, 40, 0, 0, 0, 0, 0,
	0, 40, 0, 0, 65, 0, 0, 17, 18, 0, 0, 42, 39, 0, 0, 0,
	41, 37, 0, 13, 14, 0, 43, 38, 0, 0, 0, 0
};

static short yydefgoto[] = {
	3, 1, 184, 49, 18, 70, 54, 55, 56, 71, 92, 66, 67, 172, 162, 126,
	88, 19, 68, 69, 20, 4, 27
};

static short yypact[] = {
	-32768, -47, 4, -32768, 295, 5, -32768, 10, 42, 6, 6, 10, 295, 41, 65, -32768,
	-32768, 68, 285, 78, 73, -32768, -32768, 81, 71, -32768, -32768, 6, 6, -32768, -32768, -32768,
	295, 3, 10, 10, 80, 82, 83, 84, 86, 89, 91, 94, 96, 97, 103, 104,
	106, 79, -32768, 107, -32768, -32768, 95, 76, 110, 114, 6, 6, 31, 109, -32768, 3,
	-32768, -32768, 92, 132, -32768, 32, -32768, -32768, -32768, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 140, 3, 3, 3, -32768, 3, 1, 142, 81, -32768, -32768, -32768, -32768, 6,
	-32768, -32768, 58, 3, -32768, 3, 3, 3, 3, 3, 102, 122, 131, 137, 145, 213,
	219, 150, 157, 231, 111, 172, 185, 192, 30, 133, -32768, 148, 10, 152, -32768, -32768,
	95, -32768, -32768, 32, 53, 0, 118, -32768, 206, -32768, -32768, -32768, -32768, -32768, 155, 6,
	-32768, -32768, 3, 163, -32768, -32768, -32768, -32768, -32768, 10, -32768, 3, 3, 135, 138, 197,
	168, -32768, 17, 253, 257, 156, 6, -32768, -32768, 17, 175, -32768, -32768, 78, 177, 180,
	-32768, 3, 182, -32768, -32768, 187, -32768, -32768, 203, 207, -32768, 0
};

static short yypgoto[] = {
	-32768, -32768, -32768, -32768, 141, 173, 121, -32768, -32768, -5, -56, -32768, -84, -32768, 52, -32768,
	130, 2, -18, -48, -32768, 191, -10
};

static short yytable[] = {
	28, 51, 23, 121, 96, 2, 29, 50, 62, 5, 21, 63, 122, 102, 30, 98,
	22, 58, 59, 64, 6, 170, 25, 26, 91, 107, 108, 109, 110, 111, 112, 113,
	114, 115, 61, 117, 118, 119, 91, 123, 124, 151, 103, 104, 101, 102, 31, 65,
	94, 95, 137, 131, 125, 132, 133, 134, 135, 136, 24, 7, 8, 9, 10, 11,
	12, 101, 102, 130, 123, 124, 101, 102, 13, 32, 103, 104, 33, 105, 14, 15,
	16, 125, 50, 52, 17, 129, 53, 57, 73, 86, 74, 75, 76, 181, 77, 103,
	104, 78, 159, 79, 103, 104, 80, 105, 81, 82, 171, 163, 164, 91, 89, 83,
	84, 176, 85, 87, 90, 91, 97, 154, 34, 35, 36, 37, 38, 39, 40, 41,
	42, 43, 93, 138, 99, 158, 101, 102, 44, 45, 46, 47, 139, 100, 152, 101,
	102, 116, 140, 127, 161, 101, 102, 147, 48, 153, 141, 178, 175, 101, 102, 144,
	155, 104, 101, 102, 103, 104, 145, 105, 160, 101, 102, 157, 174, 103, 104, 165,
	105, 168, 166, 103, 104, 148, 105, 177, 101, 102, 179, 103, 104, 180, 105, 182,
	103, 104, 149, 105, 183, 101, 102, 103, 104, 150, 105, 185, 101, 102, 167, 186,
	72, 101, 102, 128, 106, 169, 103, 104, 120, 105, 101, 102, 60, 0, 0, 0,
	0, 101, 102, 103, 104, 0, 105, 101, 102, 0, 103, 104, 0, 105, 0, 103,
	104, 0, 105, 101, 102, 0, 0, 0, 103, 104, 0, 105, 156, 142, 0, 103,
	104, 0, 105, 143, 0, 103, 104, 0, 105, 101, 102, 0, 0, 101, 102, 146,
	0, 103, 104, 0, 105, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 173, 0, 103, 104, 0, 105, 103, 104, 0, -32768, 34,
	35, 36, 37, 38, 39, 40, 41, 42, 43, 0, 0, 0, 0, 0, 0, 44,
	45, 46, 47, 7, 8, 9, 10, 11, 12, 0, 0, 0, 0, 0, 0, 48,
	13, 0, 0, 0, 0, 0, 14, 15, 16, 0, 0, 0, 17
};

static short yycheck[] = {
	10, 19, 7, 87, 60, 52, 11, 4, 5, 5, 5, 8, 11, 13, 12, 63,
	6, 27, 28, 16, 16, 4, 16, 17, 7, 73, 74, 75, 76, 77, 78, 79,
	80, 81, 32, 83, 84, 85, 7, 38, 39, 11, 42, 43, 12, 13, 5, 44,
	58, 59, 106, 99, 51, 101, 102, 103, 104, 105, 16, 28, 29, 30, 31, 32,
	33, 12, 13, 9, 38, 39, 12, 13, 41, 8, 42, 43, 8, 45, 47, 48,
	49, 51, 4, 10, 53, 95, 5, 16, 8, 10, 8, 8, 8, 177, 8, 42,
	43, 8, 146, 8, 42, 43, 8, 45, 8, 8, 162, 155, 156, 7, 15, 8,
	8, 169, 8, 8, 40, 7, 9, 124, 18, 19, 20, 21, 22, 23, 24, 25,
	26, 27, 16, 9, 40, 143, 12, 13, 34, 35, 36, 37, 9, 9, 9, 12,
	13, 5, 9, 5, 153, 12, 13, 40, 50, 5, 9, 173, 166, 12, 13, 9,
	8, 43, 12, 13, 42, 43, 9, 45, 5, 12, 13, 16, 16, 42, 43, 40,
	45, 9, 40, 42, 43, 9, 45, 8, 12, 13, 9, 42, 43, 9, 45, 9,
	42, 43, 9, 45, 9, 12, 13, 42, 43, 9, 45, 0, 12, 13, 9, 0,
	35, 12, 13, 90, 71, 161, 42, 43, 86, 45, 12, 13, 29, -1, -1, -1,
	-1, 12, 13, 42, 43, -1, 45, 12, 13, -1, 42, 43, -1, 45, -1, 42,
	43, -1, 45, 12, 13, -1, -1, -1, 42, 43, -1, 45, 46, 40, -1, 42,
	43, -1, 45, 40, -1, 42, 43, -1, 45, 12, 13, -1, -1, 12, 13, 40,
	-1, 42, 43, -1, 45, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, 40, -1, 42, 43, -1, 45, 42, 43, -1, 45, 18,
	19, 20, 21, 22, 23, 24, 25, 26, 27, -1, -1, -1, -1, -1, -1, 34,
	35, 36, 37, 28, 29, 30, 31, 32, 33, -1, -1, -1, -1, -1, -1, 50,
	41, -1, -1, -1, -1, -1, 47, 48, 49, -1, -1, -1, 53
};

static void __yy_memcpy(char *to, char *from, unsigned int count)
{
	register char *f = from;
	register char *t = to;
	register int i = count;

	while (i-- > 0)
		*t++ = *f++;
}

int yyparse(void)
{
	register int yystate;
	register int yyn;
	register short *yyssp;
	register YYSTYPE *yyvsp;
	int yyerrstatus;
	int yychar1 = 0;

	short yyssa[YYINITDEPTH];
	YYSTYPE yyvsa[YYINITDEPTH];

	short *yyss = yyssa;
	YYSTYPE *yyvs = yyvsa;
	int yystacksize = YYINITDEPTH;
	int yyfree_stacks = 0;

	YYSTYPE yyval;
	int yylen;

	yystate = 0;
	yyerrstatus = 0;
	yynerrs = 0;
	yychar = YYEMPTY;

	yyssp = yyss - 1;
	yyvsp = yyvs;

yynewstate:
	*++yyssp = (short)yystate;

	if (yyssp >= yyss + yystacksize - 1)
	{
		YYSTYPE *yyvs1 = yyvs;
		short *yyss1 = yyss;
		int size = yyssp - yyss + 1;

		if (yystacksize >= YYMAXDEPTH)
		{
			yyerror("parser stack overflow");
			if (yyfree_stacks)
			{
				free(yyss);
				free(yyvs);
			}
			return 2;
		}
		yystacksize *= 2;
		if (yystacksize > YYMAXDEPTH)
			yystacksize = YYMAXDEPTH;
		yyfree_stacks = 1;
		yyss = (short *)malloc(yystacksize * sizeof(*yyssp));
		__yy_memcpy((char *)yyss, (char *)yyss1, size * (unsigned int)sizeof(*yyssp));
		yyvs = (YYSTYPE *)malloc(yystacksize * sizeof(*yyvsp));
		__yy_memcpy((char *)yyvs, (char *)yyvs1, size * (unsigned int)sizeof(*yyvsp));

		yyssp = yyss + size - 1;
		yyvsp = yyvs + size - 1;

		if (yyssp >= yyss + yystacksize - 1)
			goto yyabortlab;
	}

	goto yybackup;

yybackup:
	yyn = yypact[yystate];
	if (yyn == YYFLAG)
		goto yydefault;

	if (yychar == YYEMPTY)
	{
		yychar = yylex();
	}

	if (yychar <= 0)
	{
		yychar1 = 0;
		yychar = YYEOF;
	}
	else
	{
		yychar1 = YYTRANSLATE(yychar);
	}

	yyn += yychar1;
	if (yyn < 0 || yyn > YYLAST || yycheck[yyn] != yychar1)
		goto yydefault;

	yyn = yytable[yyn];
	if (yyn < 0)
	{
		if (yyn == YYFLAG)
			goto yyerrlab;
		yyn = -yyn;
		goto yyreduce;
	}
	else if (yyn == 0)
		goto yyerrlab;

	if (yyn == YYFINAL)
		goto yyacceptlab;

	if (yychar != YYEOF)
		yychar = YYEMPTY;

	*++yyvsp = yylval;

	if (yyerrstatus)
		yyerrstatus--;

	yystate = yyn;
	goto yynewstate;

yydefault:
	yyn = yydefact[yystate];
	if (yyn == 0)
		goto yyerrlab;

yyreduce:
	yylen = yyr2[yyn];
	if (yylen > 0)
		yyval = yyvsp[1 - yylen];

	switch (yyn) {
	case 6:
		parseValue = node2(1, yyvsp[-1].val, yyvsp[0].val);
		break;
	case 7:
		yyval.val = node2(2, yyvsp[0].val, node_int(yyval.pos));
		break;
	case 8:
		yyval.val = node2(3, yyvsp[0].val, node_int(yyval.pos));
		break;
	case 9:
		yyval.val = node2(4, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 10:
		yyval.val = node2(5, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 11:
		yyval.val = node2(6, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 12:
		yyval.val = node2(7, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 13:
		yyval.val = node4(10, yyvsp[-5].val, yyvsp[-3].val, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 14:
		yyval.val = node4(11, yyvsp[-5].val, yyvsp[-3].val, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 15:
		yyval.val = node2(12, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 16:
		yyval.val = node2(13, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 17:
		yyval.val = node3(27, yyvsp[-3].val, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 18:
		yyval.val = node3(28, yyvsp[-3].val, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 19:
		yyval.val = node2(9, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 20:
		yyval.val = node2(8, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 21:
		yyval.val = node2(46, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 22:
		yyval.val = node2(29, yyval.val, yyvsp[-1].val);
		break;
	case 23:
		yyval.val = append_node(yyval.val, yyvsp[0].val);
		break;
	case 24:
		yyval.val = linked_list_end(node0(0));
		break;
	case 25:
		yyval.val = yyvsp[-1].val;
		break;
	case 26:
		yyval.val = append_node(yyval.val, yyvsp[0].val);
		break;
	case 27:
		yyval.val = append_node(linked_list_end(node0(0)), yyval.val);
		break;
	case 28:
		yyval.val = append_node(yyval.val, yyvsp[0].val);
		break;
	case 29:
		yyval.val = append_node(linked_list_end(node0(0)), yyval.val);
		break;
	case 31:
		yyval.val = linked_list_end(node0(0));
		break;
	case 32:
		braces_count++;
		break;
	case 33:
		braces_count--;
		break;
	case 34:
		yyval.val = append_node(yyval.val, yyvsp[0].val);
		break;
	case 35:
		yyval.val = append_node(linked_list_end(node0(0)), yyval.val);
		break;
	case 37:
		yyval.val = linked_list_end(node0(0));
		break;
	case 38:
		yyval.val = node2(33, yyval.val, yyvsp[-1].val);
		break;
	case 39:
		yyval.val = append_node(yyval.val, yyvsp[0].val);
		break;
	case 40:
		yyval.val = linked_list_end(node0(0));
		break;
	case 41:
		yyval.val = node2(30, yyvsp[-3].val, yyvsp[-1].val);
		break;
	case 42:
		yyval.val = node1(31, yyvsp[-1].val);
		break;
	case 43:
		yyval.val = node3(47, yyvsp[-3].val, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 44:
		yyval.val = append_node(yyval.val, yyvsp[0].val);
		break;
	case 45:
		yyval.val = linked_list_end(node0(0));
		break;
	case 46:
		yyval.val = node2(18, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 47:
		yyval.val = node4(19, yyvsp[-2].val, yyvsp[-1].val, yyvsp[0].val, node_int(yyval.pos));
		break;
	case 48:
		yyval.val = node4(20, yyvsp[-2].val, yyvsp[-1].val, yyvsp[0].val, node_int(yyval.pos));
		break;
	case 49:
		yyval.val = node5(21, yyvsp[-3].val, yyvsp[-2].val, yyvsp[-1].val, yyvsp[0].val, node_int(yyval.pos));
		break;
	case 50:
		yyval.val = node2(24, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 51:
		yyval.val = node2(25, yyvsp[0].val, node_int(yyval.pos));
		break;
	case 52:
		yyval.val = node0(34);
		break;
	case 53:
		yyval.val = node1(35, yyvsp[0].val);
		break;
	case 54:
		yyval.val = node2(42, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 55:
		yyval.val = node1(44, node_int(yyval.pos));
		break;
	case 56:
		yyval.val = node1(45, node_int(yyval.pos));
		break;
	case 57:
		yyval.val = node2(48, yyvsp[-1].val, node_int(yyval.pos));
		break;
	case 58:
		yyval.val = node2(26, yyval.val, node_int(yyval.pos));
		break;
	case 60:
		yyval.val = node3(36, yyval.val, yyvsp[0].val, node_int(yyvsp[-1].pos));
		break;
	case 61:
		yyval.val = node3(37, yyval.val, yyvsp[0].val, node_int(yyvsp[-1].pos));
		break;
	case 62:
		yyval.val = node2(38, yyval.val, node_int(yyval.pos));
		break;
	case 63:
		yyval.val = node2(39, yyval.val, node_int(yyval.pos));
		break;
	case 64:
		yyval.val = node1(40, node_int(yyval.pos));
		break;
	case 65:
		yyval.val = node4(41, yyval.val, yyvsp[-2].val, yyvsp[0].val, node_int(yyvsp[-3].pos));
		break;
	case 66:
		yyval = yyvsp[-1];
		break;
	case 67:
		yyval.val = node3(14, yyval.val, yyvsp[0].val, node_int(yyvsp[-1].pos));
		break;
	case 68:
		yyval.val = node3(15, yyval.val, yyvsp[0].val, node_int(yyvsp[-1].pos));
		break;
	case 69:
		yyval.val = node6(32, yyval.val, yyvsp[0].val, node_int(yyval.pos), dummyVal, dummyVal, dummyVal);
		break;
	case 70:
		yyval.val = node7(43, yyval.val, yyvsp[-3].val, yyvsp[-1].val, node_int(yyval.pos), dummyVal, dummyVal, dummyVal);
		break;
	case 71:
		yyval.val = node2(29, yyval.val, yyvsp[-1].val);
		break;
	case 72:
		yyval.val = append_node(yyval.val, yyvsp[0].val);
		break;
	case 73:
		yyval.val = linked_list_end(node0(0));
		break;
	case 74:
		yyval.val = node2(23, yyval.val, node_int(yyval.pos));
		break;
	case 75:
		yyval.val = node2(22, yyval.val, node_int(yyval.pos));
		break;
	}

	yyvsp -= yylen;
	yyssp -= yylen;
	*++yyvsp = yyval;

	yyn = yyr1[yyn];
	yystate = yypgoto[yyn - YYNTBASE] + *yyssp;
	if (yystate >= 0 && yystate <= YYLAST && yycheck[yystate] == *yyssp)
		yystate = yytable[yystate];
	else
		yystate = yydefgoto[yyn - YYNTBASE];

	goto yynewstate;

yyerrlab:
	if (!yyerrstatus)
	{
		++yynerrs;
		yyerror("parse error");
	}
	else if (yyerrstatus == 3)
	{
		if (yychar == YYEOF)
			goto yyabortlab;
		yychar = YYEMPTY;
	}

	yyerrstatus = 3;

yyerrhandle:
	yyn = yypact[yystate];
	if (yyn == YYFLAG)
		goto yyerrdefault;

	yyn += 1;
	if (yyn < 0 || yyn > YYLAST || yycheck[yyn] != 1)
		goto yyerrdefault;

	yyn = yytable[yyn];
	if (yyn < 0)
	{
		if (yyn == YYFLAG)
			goto yyerrpop;
		yyn = -yyn;
		goto yyreduce;
	}
	else if (yyn == 0)
		goto yyerrpop;

	if (yyn == YYFINAL)
		goto yyacceptlab;

	*++yyvsp = yylval;
	yystate = yyn;
	goto yynewstate;

yyerrdefault:
yyerrpop:
	if (yyssp == yyss)
		goto yyabortlab;
	yyvsp--;
	yystate = *--yyssp;
	goto yyerrhandle;

yyacceptlab:
	if (yyfree_stacks)
	{
		free(yyss);
		free(yyvs);
	}
	return 0;

yyabortlab:
	if (yyfree_stacks)
	{
		free(yyss);
		free(yyvs);
	}
	return 1;
}
