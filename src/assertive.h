#ifndef ASSERTIVE_H
#define ASSERTIVE_H

#ifdef __cplusplus
extern "C" {
#endif

int MyAssertHandler(const char *exp, const char *filename, int line, int type);
void Reminder(const char *msg);

#ifdef __cplusplus
}
#endif

#define assert(exp) \
	do { \
		static int ignore = 0; \
		if (!ignore && !(exp)) { \
			int result = MyAssertHandler(#exp, __FILE__, __LINE__, 0); \
			if (result < 0) { \
				ignore = 1; \
			} else if (result > 0) { \
				__asm { int 3 } \
			} \
		} \
	} while (0)

#define assertMsg(msg) \
	do { \
		static int ignore = 0; \
		if (!ignore) { \
			int result = MyAssertHandler(msg, __FILE__, __LINE__, 0); \
			if (result < 0) { \
				ignore = 1; \
			} else if (result > 0) { \
				__asm { int 3 } \
			} \
		} \
	} while (0)

#define assertx(exp, msg) \
	do { \
		static int ignore = 0; \
		if (!ignore && !(exp)) { \
			char buf[16384] = #exp "\n\tMessage: "; \
			strcat(buf, msg); \
			int result = MyAssertHandler(buf, __FILE__, __LINE__, 0); \
			if (result < 0) { \
				ignore = 1; \
			} else if (result > 0) { \
				__asm { int 3 } \
			} \
		} \
	} while (0)

#endif
