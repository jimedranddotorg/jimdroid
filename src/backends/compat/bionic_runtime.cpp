#include "jimdroid/bionic_runtime.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <mutex>
#include <string>
#include <unordered_map>

namespace {

std::mutex g_prop_mu;
std::unordered_map<std::string, std::string> g_props;

char prio_char(int prio) noexcept {
    switch (prio) {
        case JIMDROID_LOG_VERBOSE: return 'V';
        case JIMDROID_LOG_DEBUG: return 'D';
        case JIMDROID_LOG_INFO: return 'I';
        case JIMDROID_LOG_WARN: return 'W';
        case JIMDROID_LOG_ERROR: return 'E';
        case JIMDROID_LOG_FATAL: return 'F';
        default: return 'I';
    }
}

void* resolve_shim_symbol(const char* symbol) noexcept {
    if (!symbol) return nullptr;
    const std::string_view s(symbol);
    if (s == "__libc_init") return reinterpret_cast<void*>(&jimdroid_bionic_init);
    if (s == "__system_property_get") return reinterpret_cast<void*>(&jimdroid_prop_get);
    if (s == "__system_property_set") return reinterpret_cast<void*>(&jimdroid_prop_set);
    if (s == "__android_log_write") return reinterpret_cast<void*>(&jimdroid_log_write);
    if (s == "__android_log_print") return reinterpret_cast<void*>(&jimdroid_log_print);
    if (s == "__android_log_vprint") return reinterpret_cast<void*>(&jimdroid_log_vprint);
    if (s == "dlopen") return reinterpret_cast<void*>(&jimdroid_bionic_dlopen);
    if (s == "dlsym") return reinterpret_cast<void*>(&jimdroid_bionic_dlsym);
    if (s == "dlclose") return reinterpret_cast<void*>(&jimdroid_bionic_dlclose);
    return nullptr;
}

} // namespace

extern "C" {

int jimdroid_bionic_init(int argc, char** argv, int (*entry_fn)(int, char**)) {
    if (!entry_fn) return -1;
    return entry_fn(argc, argv);
}

int jimdroid_prop_set(const char* name, const char* value) {
    if (!name || !value) return -1;
    const std::size_t nlen = std::strlen(name);
    const std::size_t vlen = std::strlen(value);
    if (nlen == 0 || nlen >= JIMDROID_PROP_NAME_MAX || vlen >= JIMDROID_PROP_VALUE_MAX) {
        return -1;
    }
    std::lock_guard<std::mutex> lock(g_prop_mu);
    g_props[std::string(name, nlen)] = std::string(value, vlen);
    return 0;
}

int jimdroid_prop_get(const char* name, char* value_out) {
    if (!name || !value_out) return 0;
    std::lock_guard<std::mutex> lock(g_prop_mu);
    const auto it = g_props.find(name);
    if (it == g_props.end()) {
        value_out[0] = '\0';
        return 0;
    }
    const std::size_t n = it->second.size() < (JIMDROID_PROP_VALUE_MAX - 1)
                              ? it->second.size()
                              : (JIMDROID_PROP_VALUE_MAX - 1);
    std::memcpy(value_out, it->second.data(), n);
    value_out[n] = '\0';
    return static_cast<int>(n);
}

void jimdroid_prop_clear(void) {
    std::lock_guard<std::mutex> lock(g_prop_mu);
    g_props.clear();
}

int jimdroid_log_write(int prio, const char* tag, const char* text) {
    if (prio == JIMDROID_LOG_SILENT) return 0;
    const char* t = tag ? tag : "jimdroid";
    const char* msg = text ? text : "";
    return std::fprintf(stderr, "%c/%s: %s\n", prio_char(prio), t, msg);
}

int jimdroid_log_vprint(int prio, const char* tag, const char* fmt, va_list ap) {
    if (!fmt || prio == JIMDROID_LOG_SILENT) return 0;
    char buf[1024];
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    return jimdroid_log_write(prio, tag, buf);
}

int jimdroid_log_print(int prio, const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int rc = jimdroid_log_vprint(prio, tag, fmt, ap);
    va_end(ap);
    return rc;
}

void* jimdroid_bionic_dlopen(const char* filename, int flags) {
    return ::dlopen(filename, flags);
}

void* jimdroid_bionic_dlsym(void* handle, const char* symbol) {
    if (void* shim = resolve_shim_symbol(symbol)) {
        return shim;
    }
    return ::dlsym(handle, symbol);
}

int jimdroid_bionic_dlclose(void* handle) {
    if (!handle) return 0;
    return ::dlclose(handle);
}

} // extern "C"
