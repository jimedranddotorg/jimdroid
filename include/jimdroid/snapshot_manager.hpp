#pragma once

#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace jimdroid {

struct SnapshotInfo {
    std::string instance_id;
    std::string name;
    std::string path;
    std::uint64_t file_count = 0;
};

// Manages OverlayFS upperdir snapshots, rollback, and cloning for fast APK testing.
class SnapshotManager {
public:
    [[nodiscard]] static OpResult create(const std::string& root_dir,
                                         const std::string& instance_id,
                                         const std::string& snapshot_name);
    [[nodiscard]] static OpResult restore(const std::string& root_dir,
                                          const std::string& instance_id,
                                          const std::string& snapshot_name);
    [[nodiscard]] static OpResult remove(const std::string& root_dir,
                                         const std::string& instance_id,
                                         const std::string& snapshot_name);
    [[nodiscard]] static OpResult clone_instance(const std::string& root_dir,
                                                 const std::string& src_instance_id,
                                                 const std::string& dst_instance_id);
    [[nodiscard]] static std::vector<SnapshotInfo> list(const std::string& root_dir,
                                                        const std::string& instance_id);
};

} // namespace jimdroid
