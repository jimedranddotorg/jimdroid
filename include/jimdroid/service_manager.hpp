#pragma once

#include "jimdroid/binder_client.hpp"
#include "jimdroid/runtime_backend.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace jimdroid {

// Android android.os.IServiceManager AIDL wire wrapper over BinderClient (handle 0).
class ServiceManagerClient {
public:
    static constexpr std::uint32_t kHandle = 0;
    static constexpr std::string_view kDescriptor = "android.os.IServiceManager";

    static constexpr std::uint32_t kTxGetService = 1;
    static constexpr std::uint32_t kTxCheckService = 2;
    static constexpr std::uint32_t kTxAddService = 3;
    static constexpr std::uint32_t kTxListServices = 4;

    explicit ServiceManagerClient(BinderClient& client);

    // Builds the wire parcel for getService/checkService/listServices/addService (testable offline).
    [[nodiscard]] static BinderParcel build_get_service_parcel(std::string_view service_name);
    [[nodiscard]] static BinderParcel build_list_services_parcel(std::int32_t dump_priority = 0x7fffffff);
    [[nodiscard]] static BinderParcel build_add_service_parcel(std::string_view service_name,
                                                               bool allow_isolated = false,
                                                               std::int32_t dump_priority = 0);

    OpResult get_service(std::string_view service_name, BinderParcel& reply);
    OpResult check_service(std::string_view service_name, BinderParcel& reply);
    OpResult add_service(std::string_view service_name,
                         bool allow_isolated,
                         std::int32_t dump_priority,
                         BinderParcel& reply);
    OpResult list_services(std::int32_t dump_priority, BinderParcel& reply);

    // Parses sys.boot_completed property text ("1" => true).
    [[nodiscard]] static bool is_boot_completed_value(std::string_view val) noexcept;

private:
    BinderClient& client_;
};

} // namespace jimdroid
