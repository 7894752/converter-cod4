#ifndef P4_CLIENTAPI_H
#define P4_CLIENTAPI_H

class StrBuf;
class StrDict;
class FileSys;
class ClientMerge;
enum FileSysType { FST_TEXT = 0 };

class StrPtr {
public:
	char *Text() const { return buffer; }

protected:
	char *buffer;
	int length;
};

class StrDict {
public:
	virtual ~StrDict();
	StrPtr *GetVar(const char *var);
	void SetArgv(int argc, char *const *argv);
};

class ErrorPrivate;

enum ErrorSeverity {
	E_EMPTY = 0,
	E_INFO = 1,
	E_WARN = 2,
	E_FAILED = 3,
	E_FATAL = 4
};

class Error {
public:
	Error() { ep = 0; severity = E_EMPTY; }
	~Error();

	int Test() const { return severity > E_INFO; }

private:
	ErrorSeverity severity;
	int genericCode;
	ErrorPrivate *ep;
};

class ClientUser {
public:
	ClientUser() { varList = 0; }
	virtual ~ClientUser();

	virtual void InputData(StrBuf *strbuf, Error *e);
	virtual void HandleError(Error *err);
	virtual void Message(Error *err);
	virtual void OutputError(char *errBuf);
	virtual void OutputInfo(char level, char *data);
	virtual void OutputBinary(char *data, int length);
	virtual void OutputText(char *data, int length);
	virtual void OutputStat(StrDict *varList);
	virtual void Prompt(const StrPtr &msg, StrBuf &rsp, int noEcho, Error *e);
	virtual void ErrorPause(char *errBuf, Error *e);
	virtual void Edit(FileSys *f1, Error *e);
	virtual void Diff(FileSys *f1, FileSys *f2, int doPage, char *diffFlags, Error *e);
	virtual void Merge(FileSys *base, FileSys *leg1, FileSys *leg2, FileSys *result, Error *e);
	virtual int Resolve(ClientMerge *m, Error *e);
	virtual void Help(char *const *help);
	virtual FileSys *File(FileSysType type);
	virtual void Finished() {}

private:
	void *editFile;
	void *output;
	StrDict *varList;
};

class Client;
class ClientApi : public StrDict {
public:
	ClientApi();
	virtual ~ClientApi();

	void Init(Error *e);
	void Run(const char *func, ClientUser *ui);
	int Final(Error *e);

private:
	Client *client;
	void *ui;
};

#endif
