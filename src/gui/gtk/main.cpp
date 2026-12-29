#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/doctor.hpp"
#include "jimdroid/hardware_bridges.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/image_provider.hpp"
#include "jimdroid/nested_container.hpp"

#include <adwaita.h>
#include <cstdlib>
#include <string>

using namespace jimdroid;

namespace {

struct AppState {
    GlobalConfig cfg;
    std::string root;
    GtkWidget* entry_id = nullptr;
    GtkWidget* drop_backend = nullptr;
    GtkWidget* drop_provider = nullptr;
    GtkWidget* drop_form = nullptr;
    GtkWidget* list_box = nullptr;
    GtkWidget* status_label = nullptr;
    GtkTextBuffer* doctor_buf = nullptr;
    GtkTextBuffer* bridges_buf = nullptr;
    GtkTextBuffer* docker_buf = nullptr;
};

const char* kBackends[] = {"lxc", "nspawn", "compat", nullptr};
const char* kProviders[] = {"waydroid", "lapis", "droidloom", "jimdroid", "local-custom", nullptr};
const char* kForms[] = {"pc", "phone", "tablet", "tv", "automotive", "wear", "xr", nullptr};

void set_text_buffer(GtkTextBuffer* buf, const std::string& text) {
    if (!buf) return;
    gtk_text_buffer_set_text(buf, text.c_str(), static_cast<int>(text.size()));
}

GtkWidget* make_scrolled_textview(GtkTextBuffer** out_buf) {
    GtkWidget* tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv), TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tv), GTK_WRAP_WORD_CHAR);
    gtk_widget_set_margin_top(tv, 12);
    gtk_widget_set_margin_bottom(tv, 12);
    gtk_widget_set_margin_start(tv, 12);
    gtk_widget_set_margin_end(tv, 12);
    *out_buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));

    GtkWidget* sc = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(sc), tv);
    gtk_widget_set_vexpand(sc, TRUE);
    return sc;
}

void refresh_ui(AppState* st);

void on_remove_clicked(GtkButton* btn, gpointer user_data) {
    auto* st = static_cast<AppState*>(user_data);
    const char* id = static_cast<const char*>(g_object_get_data(G_OBJECT(btn), "jimdroid-id"));
    if (!id) return;
    std::string err;
    if (!ConfigStore::remove_instance(st->root, id, err)) {
        gtk_label_set_text(GTK_LABEL(st->status_label), err.c_str());
        return;
    }
    gtk_label_set_text(GTK_LABEL(st->status_label), (std::string("Removed instance: ") + id).c_str());
    refresh_ui(st);
}

void refresh_ui(AppState* st) {
    // Clear list box
    while (GtkWidget* child = gtk_widget_get_first_child(st->list_box)) {
        gtk_list_box_remove(GTK_LIST_BOX(st->list_box), child);
    }

    const auto list = ConfigStore::list_instances(st->root);
    if (list.empty()) {
        GtkWidget* row = adw_action_row_new();
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), "No instances configured");
        adw_action_row_set_subtitle(ADW_ACTION_ROW(row), "Create one above to get started.");
        gtk_list_box_append(GTK_LIST_BOX(st->list_box), row);
    } else {
        for (const auto& it : list) {
            GtkWidget* row = adw_action_row_new();
            adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), it.id.c_str());
            const std::string sub = std::string(to_string(it.backend)) + " · " + it.image_provider +
                                    " · " + it.form_factor + " (" + std::to_string(it.width) + "x" +
                                    std::to_string(it.height) + ") · adb=" + std::to_string(it.adb_port);
            adw_action_row_set_subtitle(ADW_ACTION_ROW(row), sub.c_str());

            GtkWidget* rm = gtk_button_new_with_label("Remove");
            gtk_widget_set_valign(rm, GTK_ALIGN_CENTER);
            gtk_widget_add_css_class(rm, "destructive-action");
            g_object_set_data_full(G_OBJECT(rm), "jimdroid-id", g_strdup(it.id.c_str()), g_free);
            g_signal_connect(rm, "clicked", G_CALLBACK(on_remove_clicked), st);
            adw_action_row_add_suffix(ADW_ACTION_ROW(row), rm);

            gtk_list_box_append(GTK_LIST_BOX(st->list_box), row);
        }
    }

    const auto host = HostProbe::run();
    const auto doc = Doctor::run(st->cfg);
    set_text_buffer(st->doctor_buf,
                    "Init: " + host.init_system + " | Kernel: " + host.kernel_release +
                        " (" + host.arch + ") | Recommended: " + host.recommended_backend +
                        " (" + host.recommended_gpu_mode + " GPU)\n\n" + Doctor::format_text(doc));

    ContainerInstance def_inst;
    def_inst.id = "default";
    def_inst.backend = st->cfg.default_backend;
    def_inst.wifi_bridging = (st->cfg.wifi_mode == "wlan-bridge");
    const auto bplan = HardwareBridges::plan(host, def_inst);
    std::string btext;
    for (const auto& b : bplan.bridges) {
        btext += std::string(b.available ? "[ready] " : "[fallback] ") +
                 b.name + " (" + b.backend + ") — " + b.detail + "\n";
    }
    set_text_buffer(st->bridges_buf, btext);

    const auto drep = DockerCoexist::inspect(st->cfg.firewall, st->cfg.bridge_name);
    const auto nrep = NestedContainer::inspect();
    set_text_buffer(st->docker_buf,
                    NestedContainer::format_text(nrep) +
                        "\n--- Docker Coexistence (nftables) ---\n" + drep.nftables_ruleset +
                        "\n--- LXC Coexistence Snippet ---\n" + drep.lxc_coexist_snippet);
}

void on_create_clicked(GtkButton*, gpointer user_data) {
    auto* st = static_cast<AppState*>(user_data);
    const char* raw_id = gtk_editable_get_text(GTK_EDITABLE(st->entry_id));
    const std::string id = raw_id ? raw_id : "";
    if (!ConfigStore::is_valid_instance_id(id)) {
        gtk_label_set_text(GTK_LABEL(st->status_label), "Invalid ID (use alphanumeric, '-', '_').");
        return;
    }

    ContainerInstance inst;
    inst.id = id;
    const auto bi = gtk_drop_down_get_selected(GTK_DROP_DOWN(st->drop_backend));
    const std::string backend = (bi < 3) ? kBackends[bi] : "lxc";
    if (backend == "nspawn") inst.backend = BackendKind::Nspawn;
    else if (backend == "compat") {
        inst.backend = BackendKind::Compat;
        inst.adb_port = st->cfg.adb_compat_port;
        inst.wifi_bridging = true;
    } else {
        inst.backend = BackendKind::Lxc;
        inst.adb_port = st->cfg.adb_container_port;
    }

    const auto pi = gtk_drop_down_get_selected(GTK_DROP_DOWN(st->drop_provider));
    inst.image_provider = (pi < 5) ? kProviders[pi] : "waydroid";

    const auto fi = gtk_drop_down_get_selected(GTK_DROP_DOWN(st->drop_form));
    inst.form_factor = (fi < 7) ? kForms[fi] : "pc";
    if (inst.form_factor == "wear") { inst.width = 600; inst.height = 600; }
    else if (inst.form_factor == "phone") { inst.width = 480; inst.height = 800; }
    else if (inst.form_factor == "tablet") { inst.width = 1280; inst.height = 800; }
    else if (inst.form_factor == "tv") { inst.width = 1920; inst.height = 1080; }
    else { inst.width = 1280; inst.height = 720; }
    inst.use_overlayfs = st->cfg.overlayfs;

    std::string err;
    if (!ConfigStore::save_instance(st->root, inst, err)) {
        gtk_label_set_text(GTK_LABEL(st->status_label), err.c_str());
        return;
    }
    gtk_editable_set_text(GTK_EDITABLE(st->entry_id), "");
    gtk_label_set_text(GTK_LABEL(st->status_label), (std::string("Created instance: ") + id).c_str());
    refresh_ui(st);
}

void on_refresh_clicked(GtkButton*, gpointer user_data) {
    refresh_ui(static_cast<AppState*>(user_data));
}

void on_activate(GtkApplication* app, gpointer user_data) {
    auto* st = static_cast<AppState*>(user_data);

    GtkWidget* win = adw_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), "Jimdroid");
    gtk_window_set_default_size(GTK_WINDOW(win), 920, 600);

    GtkWidget* toolbar = adw_toolbar_view_new();
    GtkWidget* header = adw_header_bar_new();
    GtkWidget* stack = adw_view_stack_new();
    GtkWidget* switcher = adw_view_switcher_new();
    adw_view_switcher_set_stack(ADW_VIEW_SWITCHER(switcher), ADW_VIEW_STACK(stack));
    adw_view_switcher_set_policy(ADW_VIEW_SWITCHER(switcher), ADW_VIEW_SWITCHER_POLICY_WIDE);
    adw_header_bar_set_title_widget(ADW_HEADER_BAR(header), switcher);

    GtkWidget* refresh_btn = gtk_button_new_from_icon_name("view-refresh-symbolic");
    gtk_widget_set_tooltip_text(refresh_btn, "Refresh");
    g_signal_connect(refresh_btn, "clicked", G_CALLBACK(on_refresh_clicked), st);
    adw_header_bar_pack_end(ADW_HEADER_BAR(header), refresh_btn);

    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(toolbar), header);

    // Instances page
    GtkWidget* inst_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(inst_page, 16);
    gtk_widget_set_margin_bottom(inst_page, 16);
    gtk_widget_set_margin_start(inst_page, 16);
    gtk_widget_set_margin_end(inst_page, 16);

    GtkWidget* bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    st->entry_id = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(st->entry_id), "Instance ID (e.g. dev1)");
    gtk_widget_set_hexpand(st->entry_id, TRUE);
    st->drop_backend = gtk_drop_down_new_from_strings(kBackends);
    st->drop_provider = gtk_drop_down_new_from_strings(kProviders);
    st->drop_form = gtk_drop_down_new_from_strings(kForms);
    GtkWidget* create_btn = gtk_button_new_with_label("Create");
    gtk_widget_add_css_class(create_btn, "suggested-action");
    g_signal_connect(create_btn, "clicked", G_CALLBACK(on_create_clicked), st);

    gtk_box_append(GTK_BOX(bar), st->entry_id);
    gtk_box_append(GTK_BOX(bar), st->drop_backend);
    gtk_box_append(GTK_BOX(bar), st->drop_provider);
    gtk_box_append(GTK_BOX(bar), st->drop_form);
    gtk_box_append(GTK_BOX(bar), create_btn);
    gtk_box_append(GTK_BOX(inst_page), bar);

    st->list_box = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(st->list_box), GTK_SELECTION_NONE);
    gtk_widget_add_css_class(st->list_box, "boxed-list");
    GtkWidget* sc_list = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(sc_list), st->list_box);
    gtk_widget_set_vexpand(sc_list, TRUE);
    gtk_box_append(GTK_BOX(inst_page), sc_list);

    st->status_label = gtk_label_new(("Jimdroid " + std::string(JIMDROID_VERSION) + " — GPL-2.0-or-later").c_str());
    gtk_label_set_xalign(GTK_LABEL(st->status_label), 0.0f);
    gtk_box_append(GTK_BOX(inst_page), st->status_label);

    adw_view_stack_add_titled_with_icon(ADW_VIEW_STACK(stack), inst_page, "instances", "Instances", "application-x-executable-symbolic");
    adw_view_stack_add_titled_with_icon(ADW_VIEW_STACK(stack), make_scrolled_textview(&st->doctor_buf), "doctor", "Doctor", "dialog-information-symbolic");
    adw_view_stack_add_titled_with_icon(ADW_VIEW_STACK(stack), make_scrolled_textview(&st->bridges_buf), "bridges", "Bridges", "preferences-system-devices-symbolic");
    adw_view_stack_add_titled_with_icon(ADW_VIEW_STACK(stack), make_scrolled_textview(&st->docker_buf), "docker", "Docker & Nested", "network-workgroup-symbolic");

    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(toolbar), stack);
    adw_application_window_set_content(ADW_APPLICATION_WINDOW(win), toolbar);

    refresh_ui(st);
    gtk_window_present(GTK_WINDOW(win));

    if (std::getenv("JIMDROID_GUI_SELFTEST") != nullptr) {
        g_application_quit(G_APPLICATION(app));
    }
}

} // namespace

int main(int argc, char** argv) {
    AppState st;
    st.root = ConfigStore::default_user_data_dir();
    std::string err;
    (void)ConfigStore::load_global(ConfigStore::default_global_config_path(), st.cfg, err);

    AdwApplication* app = adw_application_new("org.jimdroid.ControlPanel", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &st);
    const int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
