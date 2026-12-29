#pragma once

#include <cstdarg>
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

// Android log priorities matching <android/log.h>.
enum JimdroidLogPriority {
    JIMDROID_LOG_UNKNOWN = 0,
    JIMDROID_LOG_DEFAULT = 1,
    JIMDROID_LOG_VERBOSE = 2,
    JIMDROID_LOG_DEBUG = 3,
    JIMDROID_LOG_INFO = 4,
    JIMDROID_LOG_WARN = 5,
    JIMDROID_LOG_ERROR = 6,
    JIMDROID_LOG_FATAL = 7,
    JIMDROID_LOG_SILENT = 8,
};

#define JIMDROID_PROP_NAME_MAX 32
#define JIMDROID_PROP_VALUE_MAX 92

int jimdroid_bionic_init(int argc, char** argv, int (*entry_fn)(int, char**));
int jimdroid_prop_set(const char* name, const char* value);
int jimdroid_prop_get(const char* name, char* value_out);
void jimdroid_prop_clear(void);

int jimdroid_log_write(int prio, const char* tag, const char* text);
int jimdroid_log_vprint(int prio, const char* tag, const char* fmt, va_list ap);
int jimdroid_log_print(int prio, const char* tag, const char* fmt, ...);

void* jimdroid_bionic_dlopen(const char* filename, int flags);
void* jimdroid_bionic_dlsym(void* handle, const char* symbol);
int jimdroid_bionic_dlclose(void* handle);

#ifdef __cplusplus
}
#endif
