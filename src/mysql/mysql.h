#ifndef MYSQL_H
#define MYSQL_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned __int64 my_ulonglong;
typedef char **MYSQL_ROW;

typedef struct st_mysql {
	my_ulonglong align8;
	unsigned char opaque[0x218];
} MYSQL;

typedef struct st_mysql_res MYSQL_RES;

MYSQL * __stdcall mysql_init(MYSQL *mysql);
MYSQL * __stdcall mysql_real_connect(MYSQL *mysql, const char *host, const char *user,
	const char *passwd, const char *db, unsigned int port, const char *unix_socket,
	unsigned long clientflag);
void __stdcall mysql_close(MYSQL *sock);
int __stdcall mysql_query(MYSQL *mysql, const char *q);
const char * __stdcall mysql_error(MYSQL *mysql);
MYSQL_RES * __stdcall mysql_store_result(MYSQL *mysql);
MYSQL_ROW __stdcall mysql_fetch_row(MYSQL_RES *result);
void __stdcall mysql_free_result(MYSQL_RES *result);
my_ulonglong __stdcall mysql_affected_rows(MYSQL *mysql);

#ifdef __cplusplus
}
#endif

#endif
