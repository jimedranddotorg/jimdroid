#include "jimdroid/ota_downloader.hpp"

#include "jimdroid/image_store.hpp"
#include "jimdroid/proc.hpp"

#include <cctype>
#include <cstdlib>
#include <filesystem>

namespace jimdroid {

namespace {

std::string extract_json_string(const std::string& obj, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    auto pos = obj.find(needle);
    if (pos == std::string::npos) return {};
    pos = obj.find(':', pos + needle.size());
    if (pos == std::string::npos) return {};
    pos = obj.find('"', pos + 1);
    if (pos == std::string::npos) return {};
    ++pos;
    std::string out;
    while (pos < obj.size()) {
        char c = obj[pos++];
        if (c == '\\' && pos < obj.size()) {
            char esc = obj[pos++];
            if (esc == '/' || esc == '"' || esc == '\\') out.push_back(esc);
            else if (esc == 'n') out.push_back('\n');
            else if (esc == 't') out.push_back('\t');
            else out.push_back(esc);
        } else if (c == '"') {
            break;
        } else {
            out.push_back(c);
        }
    }
    return out;
}

std::int64_t extract_json_int(const std::string& obj, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    auto pos = obj.find(needle);
    if (pos == std::string::npos) return 0;
    pos = obj.find(':', pos + needle.size());
    if (pos == std::string::npos) return 0;
    ++pos;
    while (pos < obj.size() && std::isspace(static_cast<unsigned char>(obj[pos]))) ++pos;
    bool neg = false;
    if (pos < obj.size() && obj[pos] == '-') {
        neg = true;
        ++pos;
    }
    std::int64_t val = 0;
    while (pos < obj.size() && std::isdigit(static_cast<unsigned char>(obj[pos]))) {
        val = val * 10 + (obj[pos] - '0');
        ++pos;
    }
    return neg ? -val : val;
}

} // namespace

std::vector<OtaEntry> OtaDownloader::parse_manifest_json(const std::string& json) {
    std::vector<OtaEntry> entries;
    const auto arr_key = json.find("\"response\"");
    if (arr_key == std::string::npos) return entries;
    const auto arr_start = json.find('[', arr_key);
    const auto arr_end = (arr_start == std::string::npos) ? std::string::npos : json.find(']', arr_start);
    if (arr_start == std::string::npos || arr_end == std::string::npos) return entries;

    std::size_t pos = arr_start + 1;
    while (pos < arr_end) {
        const auto obj_start = json.find('{', pos);
        if (obj_start == std::string::npos || obj_start >= arr_end) break;
        const auto obj_end = json.find('}', obj_start);
        if (obj_end == std::string::npos || obj_end > arr_end) break;

        const std::string obj = json.substr(obj_start, obj_end - obj_start + 1);
        OtaEntry e;
        e.filename = extract_json_string(obj, "filename");
        e.url = extract_json_string(obj, "url");
        e.sha256 = extract_json_string(obj, "id");
        e.version = extract_json_string(obj, "version");
        e.datetime = extract_json_int(obj, "datetime");
        if (!e.url.empty()) {
            entries.push_back(std::move(e));
        }
        pos = obj_end + 1;
    }
    return entries;
}

OpResult OtaDownloader::download_file(const std::string& url,
                                      const std::string& dest_path,
                                      const std::string& expected_sha256) {
    if (Proc::find_in_path("curl").empty()) {
        return {false, "curl not found in PATH"};
    }
    std::error_code ec;
    const std::filesystem::path p(dest_path);
    if (p.has_parent_path()) {
        std::filesystem::create_directories(p.parent_path(), ec);
    }

    const auto pr = Proc::run({
        "curl",
        "-fSL",
        "-C", "-",
        "--retry", "3",
        "--retry-delay", "2",
        "-o", dest_path,
        url,
    });
    if (!pr.spawned || pr.exit_code != 0) {
        return {false, "curl download failed: " + (pr.stderr_text.empty() ? pr.error : pr.stderr_text)};
    }

    if (!expected_sha256.empty()) {
        std::string actual, err;
        if (!Sha256::hash_file(dest_path, actual, err)) {
            return {false, err};
        }
        if (actual != expected_sha256) {
            return {false, "SHA-256 mismatch for " + dest_path + " (got " + actual + ")"};
        }
    }
    return {true, "downloaded and verified " + dest_path};
}

} // namespace jimdroid
