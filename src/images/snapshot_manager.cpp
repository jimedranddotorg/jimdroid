#include "jimdroid/snapshot_manager.hpp"

#include "jimdroid/config.hpp"

#include <algorithm>
#include <filesystem>

namespace jimdroid {

namespace {

namespace fs = std::filesystem;

std::uint64_t count_files(const fs::path& dir) {
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return 0;
    std::uint64_t n = 0;
    for (const auto& entry : fs::recursive_directory_iterator(dir, ec)) {
        if (entry.is_regular_file(ec)) ++n;
    }
    return n;
}

fs::path overlay_upper_path(const std::string& root_dir, const std::string& instance_id) {
    return fs::path(ConfigStore::instances_dir(root_dir)) / instance_id / "overlay";
}

fs::path snapshots_base_path(const std::string& root_dir, const std::string& instance_id) {
    return fs::path(ConfigStore::instances_dir(root_dir)) / instance_id / "snapshots";
}

} // namespace

OpResult SnapshotManager::create(const std::string& root_dir,
                                 const std::string& instance_id,
                                 const std::string& snapshot_name) {
    if (!ConfigStore::is_valid_instance_id(instance_id) ||
        !ConfigStore::is_valid_instance_id(snapshot_name)) {
        return {false, "invalid instance or snapshot name"};
    }
    std::error_code ec;
    const fs::path src = overlay_upper_path(root_dir, instance_id);
    if (!fs::is_directory(src, ec)) {
        return {false, "overlay directory not found for instance '" + instance_id + "'"};
    }
    const fs::path dst = snapshots_base_path(root_dir, instance_id) / snapshot_name;
    if (fs::exists(dst, ec)) {
        return {false, "snapshot already exists: " + snapshot_name};
    }
    fs::create_directories(dst.parent_path(), ec);
    if (ec) return {false, "mkdir failed: " + ec.message()};

    fs::copy(src, dst, fs::copy_options::recursive | fs::copy_options::copy_symlinks, ec);
    if (ec) return {false, "snapshot copy failed: " + ec.message()};
    return {true, "created snapshot '" + snapshot_name + "' for '" + instance_id + "'"};
}

OpResult SnapshotManager::restore(const std::string& root_dir,
                                  const std::string& instance_id,
                                  const std::string& snapshot_name) {
    if (!ConfigStore::is_valid_instance_id(instance_id) ||
        !ConfigStore::is_valid_instance_id(snapshot_name)) {
        return {false, "invalid instance or snapshot name"};
    }
    std::error_code ec;
    const fs::path snap = snapshots_base_path(root_dir, instance_id) / snapshot_name;
    if (!fs::is_directory(snap, ec)) {
        return {false, "snapshot not found: " + snapshot_name};
    }
    const fs::path dst = overlay_upper_path(root_dir, instance_id);
    fs::remove_all(dst, ec);
    fs::create_directories(dst.parent_path(), ec);
    fs::copy(snap, dst, fs::copy_options::recursive | fs::copy_options::copy_symlinks, ec);
    if (ec) return {false, "snapshot restore failed: " + ec.message()};
    return {true, "restored snapshot '" + snapshot_name + "' to '" + instance_id + "'"};
}

OpResult SnapshotManager::remove(const std::string& root_dir,
                                 const std::string& instance_id,
                                 const std::string& snapshot_name) {
    if (!ConfigStore::is_valid_instance_id(instance_id) ||
        !ConfigStore::is_valid_instance_id(snapshot_name)) {
        return {false, "invalid instance or snapshot name"};
    }
    std::error_code ec;
    const fs::path snap = snapshots_base_path(root_dir, instance_id) / snapshot_name;
    if (!fs::exists(snap, ec)) {
        return {false, "snapshot not found: " + snapshot_name};
    }
    fs::remove_all(snap, ec);
    if (ec) return {false, "snapshot remove failed: " + ec.message()};
    return {true, "removed snapshot '" + snapshot_name + "'"};
}

OpResult SnapshotManager::clone_instance(const std::string& root_dir,
                                         const std::string& src_instance_id,
                                         const std::string& dst_instance_id) {
    if (!ConfigStore::is_valid_instance_id(src_instance_id) ||
        !ConfigStore::is_valid_instance_id(dst_instance_id)) {
        return {false, "invalid source or destination instance id"};
    }
    ContainerInstance inst;
    std::string err;
    if (!ConfigStore::load_instance(root_dir, src_instance_id, inst, err)) {
        return {false, err};
    }
    std::error_code ec;
    const fs::path dst_dir = fs::path(ConfigStore::instances_dir(root_dir)) / dst_instance_id;
    if (fs::exists(dst_dir, ec)) {
        return {false, "destination instance already exists: " + dst_instance_id};
    }

    inst.id = dst_instance_id;
    inst.ipv4.clear(); // allocate fresh lease on next boot
    if (!ConfigStore::save_instance(root_dir, inst, err)) {
        return {false, err};
    }

    const fs::path src_ov = overlay_upper_path(root_dir, src_instance_id);
    if (fs::is_directory(src_ov, ec)) {
        const fs::path dst_ov = overlay_upper_path(root_dir, dst_instance_id);
        fs::copy(src_ov, dst_ov, fs::copy_options::recursive | fs::copy_options::copy_symlinks, ec);
        if (ec) return {false, "overlay clone failed: " + ec.message()};
    }
    return {true, "cloned '" + src_instance_id + "' -> '" + dst_instance_id + "'"};
}

std::vector<SnapshotInfo> SnapshotManager::list(const std::string& root_dir,
                                                const std::string& instance_id) {
    std::vector<SnapshotInfo> out;
    if (!ConfigStore::is_valid_instance_id(instance_id)) return out;
    std::error_code ec;
    const fs::path base = snapshots_base_path(root_dir, instance_id);
    if (!fs::is_directory(base, ec)) return out;
    for (const auto& entry : fs::directory_iterator(base, ec)) {
        if (!entry.is_directory(ec)) continue;
        out.push_back({
            .instance_id = instance_id,
            .name = entry.path().filename().string(),
            .path = entry.path().string(),
            .file_count = count_files(entry.path()),
        });
    }
    std::sort(out.begin(), out.end(),
              [](const SnapshotInfo& a, const SnapshotInfo& b) { return a.name < b.name; });
    return out;
}

} // namespace jimdroid
