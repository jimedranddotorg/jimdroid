#include "jimdroid/desktop_entry.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace jimdroid {

std::string DesktopEntryStore::default_apps_dir() {
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg) {
        return std::string(xdg) + "/applications";
    }
    if (const char* home = std::getenv("HOME"); home && *home) {
        return std::string(home) + "/.local/share/applications";
    }
    return "/tmp/jimdroid-applications";
}

std::string DesktopEntryStore::sanitize_token(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (unsigned char ch : raw) {
        if (std::isalnum(ch) || ch == '-' || ch == '_' || ch == '.') {
            out.push_back(static_cast<char>(ch));
        } else {
            out.push_back('_');
        }
    }
    return out.empty() ? "app" : out;
}

std::string DesktopEntryStore::render_desktop_file(const AndroidAppEntry& app) {
    const std::string label = app.label.empty() ? app.package_name : app.label;
    std::ostringstream o;
    o << "[Desktop Entry]\n"
      << "Type=Application\n"
      << "Name=" << label << '\n'
      << "Exec=jimdroid apk run --mode " << app.mode << " --instance " << sanitize_token(app.instance_id)
      << " " << sanitize_token(app.package_name) << '\n';
    if (!app.icon_path.empty()) {
        o << "Icon=" << app.icon_path << '\n';
    }
    o << "Categories=X-Jimdroid;Utility;\n"
      << "Comment=Android app managed by Jimdroid (" << app.mode << ")\n"
      << "Actions=app-settings;\n"
      << "\n[Desktop Action app-settings]\n"
      << "Name=App Settings\n"
      << "Exec=jimdroid apk settings --instance " << sanitize_token(app.instance_id)
      << " " << sanitize_token(app.package_name) << '\n';
    return o.str();
}

OpResult DesktopEntryStore::write_entry(const std::string& apps_dir, const AndroidAppEntry& app) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::create_directories(apps_dir, ec);
    if (ec) {
        return {false, "failed to create apps dir: " + ec.message()};
    }
    const std::string filename = "jimdroid-" + sanitize_token(app.instance_id) + "-" +
                                 sanitize_token(app.package_name) + ".desktop";
    const fs::path path = fs::path(apps_dir) / filename;
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) {
        return {false, "cannot write desktop entry: " + path.string()};
    }
    out << render_desktop_file(app);
    return out.good() ? OpResult{true, path.string()} : OpResult{false, "write failed: " + path.string()};
}

OpResult DesktopEntryStore::remove_entry(const std::string& apps_dir,
                                         const std::string& instance_id,
                                         const std::string& package_name) {
    namespace fs = std::filesystem;
    const std::string filename = "jimdroid-" + sanitize_token(instance_id) + "-" +
                                 sanitize_token(package_name) + ".desktop";
    std::error_code ec;
    const bool removed = fs::remove(fs::path(apps_dir) / filename, ec);
    if (ec) return {false, ec.message()};
    return {removed, removed ? ("removed " + filename) : ("not found: " + filename)};
}

std::vector<std::string> DesktopEntryStore::list_entries(const std::string& apps_dir) {
    namespace fs = std::filesystem;
    std::vector<std::string> out;
    std::error_code ec;
    if (!fs::is_directory(apps_dir, ec)) return out;
    for (const auto& e : fs::directory_iterator(apps_dir, ec)) {
        const std::string name = e.path().filename().string();
        if (name.rfind("jimdroid-", 0) == 0 && name.size() > 8 &&
            name.compare(name.size() - 8, 8, ".desktop") == 0) {
            out.push_back(name);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

} // namespace jimdroid
