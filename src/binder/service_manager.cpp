#include "jimdroid/service_manager.hpp"

namespace jimdroid {

ServiceManagerClient::ServiceManagerClient(BinderClient& client)
    : client_(client) {}

BinderParcel ServiceManagerClient::build_get_service_parcel(std::string_view service_name) {
    BinderParcel p;
    p.write_interface_token(kDescriptor);
    p.write_string16(service_name);
    return p;
}

BinderParcel ServiceManagerClient::build_list_services_parcel(std::int32_t dump_priority) {
    BinderParcel p;
    p.write_interface_token(kDescriptor);
    p.write_int32(dump_priority);
    return p;
}

BinderParcel ServiceManagerClient::build_add_service_parcel(std::string_view service_name,
                                                            bool allow_isolated,
                                                            std::int32_t dump_priority) {
    BinderParcel p;
    p.write_interface_token(kDescriptor);
    p.write_string16(service_name);
    p.write_bool(allow_isolated);
    p.write_int32(dump_priority);
    return p;
}

OpResult ServiceManagerClient::get_service(std::string_view service_name, BinderParcel& reply) {
    const BinderParcel data = build_get_service_parcel(service_name);
    return client_.transact(kHandle, kTxGetService, 0, data, reply);
}

OpResult ServiceManagerClient::check_service(std::string_view service_name, BinderParcel& reply) {
    const BinderParcel data = build_get_service_parcel(service_name);
    return client_.transact(kHandle, kTxCheckService, 0, data, reply);
}

OpResult ServiceManagerClient::add_service(std::string_view service_name,
                                           bool allow_isolated,
                                           std::int32_t dump_priority,
                                           BinderParcel& reply) {
    const BinderParcel data = build_add_service_parcel(service_name, allow_isolated, dump_priority);
    return client_.transact(kHandle, kTxAddService, 0, data, reply);
}

OpResult ServiceManagerClient::list_services(std::int32_t dump_priority, BinderParcel& reply) {
    const BinderParcel data = build_list_services_parcel(dump_priority);
    return client_.transact(kHandle, kTxListServices, 0, data, reply);
}

bool ServiceManagerClient::is_boot_completed_value(std::string_view val) noexcept {
    while (!val.empty() && (val.back() == '\n' || val.back() == '\r' || val.back() == ' ')) {
        val.remove_suffix(1);
    }
    return val == "1";
}

} // namespace jimdroid
