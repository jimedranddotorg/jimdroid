#include "jimdroid/init_services.hpp"

#include <filesystem>
#include <fstream>
#include <sys/stat.h>

namespace jimdroid {

namespace {

bool write_file(const std::filesystem::path& path, const std::string& content, bool executable, std::string& err) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    if (ec) {
        err = "mkdir failed for " + path.parent_path().string() + ": " + ec.message();
        return false;
    }
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) {
        err = "cannot write " + path.string();
        return false;
    }
    out << content;
    out.close();
    if (!out) {
        err = "write failed for " + path.string();
        return false;
    }
    if (executable) {
        ::chmod(path.c_str(), 0755);
    }
    return true;
}

} // namespace

std::string InitServices::render_systemd_unit() {
    return R"UNIT([Unit]
Description=Jimdroid Android Runtime Daemon
After=network-online.target docker.service
Wants=network-online.target

[Service]
Type=simple
ExecStart=/usr/bin/jimdroidd --socket /run/jimdroid/control.sock
Restart=on-failure
RestartSec=3
RuntimeDirectory=jimdroid
RuntimeDirectoryMode=0755

[Install]
WantedBy=multi-user.target
)UNIT";
}

std::string InitServices::render_openrc_script() {
    return R"SH(#!/sbin/openrc-run
name="jimdroidd"
description="Jimdroid Android Runtime Daemon"
command="/usr/bin/jimdroidd"
command_args="--socket /run/jimdroid/control.sock"
command_background="yes"
pidfile="/run/jimdroidd.pid"

depend() {
    need net
    after docker
}

start_pre() {
    checkpath --directory --mode 0755 /run/jimdroid
}
)SH";
}

std::string InitServices::render_runit_run() {
    return R"SH(#!/bin/sh
mkdir -p /run/jimdroid
exec /usr/bin/jimdroidd --socket /run/jimdroid/control.sock 2>&1
)SH";
}

std::string InitServices::render_s6_run() {
    return R"SH(#!/bin/execlineb -P
foreground { mkdir -p /run/jimdroid }
/usr/bin/jimdroidd --socket /run/jimdroid/control.sock
)SH";
}

std::string InitServices::render_dinit_service() {
    return R"DINIT(type = process
command = /usr/bin/jimdroidd --socket /run/jimdroid/control.sock
smooth-recovery = true
depends-on = network.target
)DINIT";
}

OpResult InitServices::write_all(const std::string& packaging_dir) {
    namespace fs = std::filesystem;
    const fs::path base(packaging_dir);
    std::string err;

    if (!write_file(base / "systemd" / "jimdroidd.service", render_systemd_unit(), false, err)) return {false, err};
    if (!write_file(base / "openrc" / "jimdroidd", render_openrc_script(), true, err)) return {false, err};
    if (!write_file(base / "runit" / "run", render_runit_run(), true, err)) return {false, err};
    if (!write_file(base / "s6" / "run", render_s6_run(), true, err)) return {false, err};
    if (!write_file(base / "dinit" / "jimdroidd", render_dinit_service(), false, err)) return {false, err};

    return {true, "wrote init service definitions for systemd, openrc, runit, s6, dinit under " + packaging_dir};
}

} // namespace jimdroid
