#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/config.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/doctor.hpp"
#include "jimdroid/hardware_bridges.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/image_provider.hpp"
#include "jimdroid/nested_container.hpp"

#include <QApplication>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

using namespace jimdroid;

class JimdroidWindow final : public QMainWindow {
public:
    explicit JimdroidWindow(QWidget* parent = nullptr)
        : QMainWindow(parent),
          root_(ConfigStore::default_user_data_dir()) {
        std::string err;
        (void)ConfigStore::load_global(ConfigStore::default_global_config_path(), cfg_, err);

        setWindowTitle(QString("Jimdroid Control Panel (%1)").arg(JIMDROID_VERSION));
        resize(960, 620);

        auto* tabs = new QTabWidget(this);
        tabs->addTab(build_instances_tab(), "Instances");
        tabs->addTab(build_doctor_tab(), "Doctor & Status");
        tabs->addTab(build_bridges_tab(), "Hardware Bridges");
        tabs->addTab(build_docker_nested_tab(), "Docker & Nested");
        setCentralWidget(tabs);

        refresh_all();
    }

private:
    QWidget* build_instances_tab() {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);

        auto* controls = new QHBoxLayout();
        id_edit_ = new QLineEdit(page);
        id_edit_->setPlaceholderText("Instance ID (e.g. dev1)");
        backend_box_ = new QComboBox(page);
        backend_box_->addItems({"lxc", "nspawn", "compat"});
        provider_box_ = new QComboBox(page);
        for (const auto& p : ImageProviders::all()) {
            provider_box_->addItem(QString::fromStdString(p.id));
        }
        form_box_ = new QComboBox(page);
        form_box_->addItems({"pc", "phone", "tablet", "tv", "automotive", "wear", "xr"});

        auto* create_btn = new QPushButton("Create", page);
        auto* remove_btn = new QPushButton("Remove Selected", page);
        auto* refresh_btn = new QPushButton("Refresh", page);

        controls->addWidget(id_edit_, 2);
        controls->addWidget(backend_box_);
        controls->addWidget(provider_box_);
        controls->addWidget(form_box_);
        controls->addWidget(create_btn);
        controls->addWidget(remove_btn);
        controls->addWidget(refresh_btn);
        layout->addLayout(controls);

        table_ = new QTableWidget(0, 6, page);
        table_->setHorizontalHeaderLabels({"ID", "Backend", "Provider", "Form Factor", "Resolution", "ADB Port"});
        table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table_->setSelectionBehavior(QAbstractItemView::SelectRows);
        table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(table_, 1);

        status_label_ = new QLabel(page);
        layout->addWidget(status_label_);

        connect(create_btn, &QPushButton::clicked, this, [this]() { create_instance(); });
        connect(remove_btn, &QPushButton::clicked, this, [this]() { remove_selected_instance(); });
        connect(refresh_btn, &QPushButton::clicked, this, [this]() { refresh_all(); });
        return page;
    }

    QWidget* build_doctor_tab() {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);
        doctor_view_ = new QPlainTextEdit(page);
        doctor_view_->setReadOnly(true);
        layout->addWidget(doctor_view_);
        return page;
    }

    QWidget* build_bridges_tab() {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);
        bridges_view_ = new QPlainTextEdit(page);
        bridges_view_->setReadOnly(true);
        layout->addWidget(bridges_view_);
        return page;
    }

    QWidget* build_docker_nested_tab() {
        auto* page = new QWidget(this);
        auto* layout = new QVBoxLayout(page);
        docker_view_ = new QPlainTextEdit(page);
        docker_view_->setReadOnly(true);
        layout->addWidget(docker_view_);
        return page;
    }

    void refresh_all() {
        // Instances table
        const auto list = ConfigStore::list_instances(root_);
        table_->setRowCount(static_cast<int>(list.size()));
        for (int i = 0; i < static_cast<int>(list.size()); ++i) {
            const auto& it = list[static_cast<std::size_t>(i)];
            table_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(it.id)));
            table_->setItem(i, 1, new QTableWidgetItem(QString::fromUtf8(to_string(it.backend).data(),
                                                                          static_cast<qsizetype>(to_string(it.backend).size()))));
            table_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(it.image_provider)));
            table_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(it.form_factor)));
            table_->setItem(i, 4, new QTableWidgetItem(QString("%1x%2").arg(it.width).arg(it.height)));
            table_->setItem(i, 5, new QTableWidgetItem(QString::number(it.adb_port)));
        }

        const auto host = HostProbe::run();
        const auto doc = Doctor::run(cfg_);
        doctor_view_->setPlainText(
            QString("Init: %1 | Kernel: %2 (%3) | Recommended: %4 (%5 GPU)\n\n%6")
                .arg(QString::fromStdString(host.init_system),
                     QString::fromStdString(host.kernel_release),
                     QString::fromStdString(host.arch),
                     QString::fromStdString(host.recommended_backend),
                     QString::fromStdString(host.recommended_gpu_mode),
                     QString::fromStdString(Doctor::format_text(doc))));

        ContainerInstance def_inst;
        def_inst.id = "default";
        def_inst.backend = cfg_.default_backend;
        def_inst.wifi_bridging = (cfg_.wifi_mode == "wlan-bridge");
        const auto bplan = HardwareBridges::plan(host, def_inst);
        QString btext;
        for (const auto& b : bplan.bridges) {
            btext += QString("[%1] %2 (%3) — %4\n")
                         .arg(b.available ? "ready" : "fallback",
                              QString::fromStdString(b.name),
                              QString::fromStdString(b.backend),
                              QString::fromStdString(b.detail));
        }
        bridges_view_->setPlainText(btext);

        const auto drep = DockerCoexist::inspect(cfg_.firewall, cfg_.bridge_name);
        const auto nrep = NestedContainer::inspect();
        docker_view_->setPlainText(
            QString("%1\n--- Docker Coexistence (nftables) ---\n%2\n--- LXC Coexistence Snippet ---\n%3")
                .arg(QString::fromStdString(NestedContainer::format_text(nrep)),
                     QString::fromStdString(drep.nftables_ruleset),
                     QString::fromStdString(drep.lxc_coexist_snippet)));

        BinderAllocation alloc;
        (void)BinderAllocator::allocate("default", cfg_.binder_mode, alloc);
        status_label_->setText(
            QString("Binder: %1 (proto=%2) | Docker: %3 | Instances: %4")
                .arg(QString::fromUtf8(to_string(alloc.mode).data(), static_cast<qsizetype>(to_string(alloc.mode).size())))
                .arg(alloc.protocol_version)
                .arg(drep.docker_detected ? "detected" : "no")
                .arg(list.size()));
    }

    void create_instance() {
        const std::string id = id_edit_->text().trimmed().toStdString();
        if (!ConfigStore::is_valid_instance_id(id)) {
            QMessageBox::warning(this, "Invalid ID", "Use alphanumeric characters, '-', or '_' (not starting with '-'/'_').");
            return;
        }
        ContainerInstance inst;
        inst.id = id;
        const std::string backend = backend_box_->currentText().toStdString();
        if (backend == "nspawn") inst.backend = BackendKind::Nspawn;
        else if (backend == "compat") {
            inst.backend = BackendKind::Compat;
            inst.adb_port = cfg_.adb_compat_port;
            inst.wifi_bridging = true;
        } else {
            inst.backend = BackendKind::Lxc;
            inst.adb_port = cfg_.adb_container_port;
        }
        inst.image_provider = provider_box_->currentText().toStdString();
        inst.form_factor = form_box_->currentText().toStdString();
        if (inst.form_factor == "wear") { inst.width = 600; inst.height = 600; }
        else if (inst.form_factor == "phone") { inst.width = 480; inst.height = 800; }
        else if (inst.form_factor == "tablet") { inst.width = 1280; inst.height = 800; }
        else if (inst.form_factor == "tv") { inst.width = 1920; inst.height = 1080; }
        else { inst.width = 1280; inst.height = 720; }
        inst.use_overlayfs = cfg_.overlayfs;

        std::string err;
        if (!ConfigStore::save_instance(root_, inst, err)) {
            QMessageBox::critical(this, "Error", QString::fromStdString(err));
            return;
        }
        id_edit_->clear();
        refresh_all();
    }

    void remove_selected_instance() {
        const int row = table_->currentRow();
        if (row < 0) return;
        const auto* item = table_->item(row, 0);
        if (!item) return;
        std::string err;
        if (!ConfigStore::remove_instance(root_, item->text().toStdString(), err)) {
            QMessageBox::critical(this, "Error", QString::fromStdString(err));
            return;
        }
        refresh_all();
    }

    GlobalConfig cfg_;
    std::string root_;
    QLineEdit* id_edit_ = nullptr;
    QComboBox* backend_box_ = nullptr;
    QComboBox* provider_box_ = nullptr;
    QComboBox* form_box_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* status_label_ = nullptr;
    QPlainTextEdit* doctor_view_ = nullptr;
    QPlainTextEdit* bridges_view_ = nullptr;
    QPlainTextEdit* docker_view_ = nullptr;
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    JimdroidWindow win;
    win.show();
    if (qEnvironmentVariableIsSet("JIMDROID_GUI_SELFTEST")) {
        return 0;
    }
    return app.exec();
}
