#include "jimdroid/image_manifest.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace jimdroid {

namespace {

std::string trim(std::string s) {
    auto not_ws = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_ws));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_ws).base(), s.end());
    return s;
}

std::string unquote(std::string s) {
    s = trim(std::move(s));
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

} // namespace

std::string ImageManifestCodec::serialize_toml(const ImageManifest& m) {
    std::ostringstream o;
    o << "# Unified Jimdroid / UAS image manifest\n"
      << "[image]\n"
      << "provider = \"" << m.provider << "\"\n"
      << "api_level = " << m.api_level << '\n'
      << "arch = \"" << m.arch << "\"\n"
      << "flavor = \"" << m.flavor << "\"\n"
      << "form_factor = \"" << m.form_factor << "\"\n"
      << "version = \"" << m.version << "\"\n"
      << "system_img = \"" << m.system_img << "\"\n"
      << "vendor_img = \"" << m.vendor_img << "\"\n"
      << "system_sha256 = \"" << m.system_sha256 << "\"\n"
      << "vendor_sha256 = \"" << m.vendor_sha256 << "\"\n"
      << "binder_mode = \"" << m.binder_mode << "\"\n";
    return o.str();
}

bool ImageManifestCodec::parse_toml(const std::string& toml, ImageManifest& out, std::string& err) {
    out = ImageManifest{};
    std::istringstream iss(toml);
    std::string line;
    bool saw_field = false;
    while (std::getline(iss, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == '[') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = trim(line.substr(0, eq));
        const std::string raw_val = trim(line.substr(eq + 1));
        const std::string val = unquote(raw_val);
        saw_field = true;

        if (key == "provider") out.provider = val;
        else if (key == "api_level") {
            try { out.api_level = std::stoi(val); }
            catch (...) { err = "invalid api_level: " + raw_val; return false; }
        } else if (key == "arch") out.arch = val;
        else if (key == "flavor") out.flavor = val;
        else if (key == "form_factor") out.form_factor = val;
        else if (key == "version") out.version = val;
        else if (key == "system_img") out.system_img = val;
        else if (key == "vendor_img") out.vendor_img = val;
        else if (key == "system_sha256") out.system_sha256 = val;
        else if (key == "vendor_sha256") out.vendor_sha256 = val;
        else if (key == "binder_mode") out.binder_mode = val;
    }
    if (!saw_field) {
        err = "empty jimdroid-image.toml manifest";
        return false;
    }
    if (out.api_level < 20) {
        err = "api_level must be >= 20 (Android 4.4+)";
        return false;
    }
    return true;
}

bool ImageManifestCodec::save_file(const std::string& path, const ImageManifest& m, std::string& err) {
    namespace fs = std::filesystem;
    const fs::path p(path);
    if (p.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        if (ec) { err = "mkdir failed: " + ec.message(); return false; }
    }
    std::ofstream out(p, std::ios::trunc);
    if (!out.is_open()) { err = "cannot write manifest: " + path; return false; }
    out << serialize_toml(m);
    return out.good();
}

bool ImageManifestCodec::load_file(const std::string& path, ImageManifest& out, std::string& err) {
    std::ifstream in(path);
    if (!in.is_open()) { err = "cannot open manifest: " + path; return false; }
    std::ostringstream oss;
    oss << in.rdbuf();
    return parse_toml(oss.str(), out, err);
}

} // namespace jimdroid
