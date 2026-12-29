#include "jimdroid/bionic_shim.hpp"

namespace jimdroid {

std::vector<BionicSymbolEntry> BionicShim::table() {
    return {
        {"__libc_init", "jimdroid_bionic_init", "libc", true},
        {"__system_property_get", "jimdroid_prop_get", "property", true},
        {"__system_property_set", "jimdroid_prop_set", "property", true},
        {"__android_log_print", "jimdroid_log_print", "log", true},
        {"__android_log_write", "jimdroid_log_write", "log", true},
        {"__android_log_vprint", "jimdroid_log_vprint", "log", true},
        {"malloc", "malloc", "libc", true},
        {"free", "free", "libc", true},
        {"calloc", "calloc", "libc", true},
        {"realloc", "realloc", "libc", true},
        {"memcpy", "memcpy", "libc", true},
        {"memmove", "memmove", "libc", true},
        {"memset", "memset", "libc", true},
        {"strlen", "strlen", "libc", true},
        {"strcmp", "strcmp", "libc", true},
        {"snprintf", "snprintf", "libc", true},
        {"open", "open", "libc", true},
        {"read", "read", "libc", true},
        {"write", "write", "libc", true},
        {"close", "close", "libc", true},
        {"mmap", "mmap", "libc", true},
        {"munmap", "munmap", "libc", true},
        {"pthread_create", "pthread_create", "pthread", true},
        {"pthread_join", "pthread_join", "pthread", true},
        {"pthread_mutex_lock", "pthread_mutex_lock", "pthread", true},
        {"pthread_mutex_unlock", "pthread_mutex_unlock", "pthread", true},
        {"pthread_cond_wait", "pthread_cond_wait", "pthread", true},
        {"pthread_cond_signal", "pthread_cond_signal", "pthread", true},
        {"dlopen", "jimdroid_bionic_dlopen", "linker", true},
        {"dlsym", "jimdroid_bionic_dlsym", "linker", true},
        {"dlclose", "jimdroid_bionic_dlclose", "linker", true},
    };
}

bool BionicShim::lookup(std::string_view symbol, BionicSymbolEntry& out) {
    for (const auto& e : table()) {
        if (e.bionic_name == symbol) {
            out = e;
            return true;
        }
    }
    return false;
}

std::size_t BionicShim::implemented_count() {
    std::size_t count = 0;
    for (const auto& e : table()) {
        if (e.implemented) ++count;
    }
    return count;
}

} // namespace jimdroid
