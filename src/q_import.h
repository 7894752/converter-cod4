#ifndef Q_IMPORT_H
#define Q_IMPORT_H

#ifdef __cplusplus
extern "C" {
#endif

char *COM_ParseExt(const char **data_p, int allowLineBreaks);
char *va(const char *format, ...);
void ProfInit();
void ProfShutdown();
void ProfPrint();
void ProfBegin(int profileId);
void ProfEnd();
void ProfPause();
void ProfResume();

#ifdef __cplusplus
}
#endif

#endif
