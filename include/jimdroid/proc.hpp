#pragma once

#include <string>
#include <vector>

namespace jimdroid {

struct ProcResult {
    bool spawned = false;
    int exit_code = -1;
    std::string stdout_text;
    std::string stderr_text;
    std::string error;
};

class Proc {
public:
    // Executes argv directly via posix_spawn (no shell) and captures stdout/stderr.
    [[nodiscard]] static ProcResult run(const std::vector<std::string>& argv);
    [[nodiscard]] static std::string find_in_path(const std::string& exe);
};

} // namespace jimdroid
