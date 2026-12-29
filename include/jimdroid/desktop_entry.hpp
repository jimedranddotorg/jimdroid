#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <string>
#include <vector>

namespace jimdroid {

struct AndroidAppEntry {
    std::string instance_id;
    std::string package_name;
    std::string label;
    std::string icon_path;
    std::string mode = "container"; // container | compat
};

class DesktopEntryStore {
public:
    [[nodiscard]] static std::string default_apps_dir();
    [[nodiscard]] static std::string sanitize_token(const std::string& raw);
    [[nodiscard]] static std::string render_desktop_file(const AndroidAppEntry& app);

    [[nodiscard]] static OpResult write_entry(const std::string& apps_dir, const AndroidAppEntry& app);
    [[nodiscard]] static OpResult remove_entry(const std::string& apps_dir,
                                               const std::string& instance_id,
                                               const std::string& package_name);
    [[nodiscard]] static std::vector<std::string> list_entries(const std::string& apps_dir);
};

} // namespace jimdroid
