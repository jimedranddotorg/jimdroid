#include "jimdroid/web_server.hpp"

#include "jimdroid/adb_bridge.hpp"
#include "jimdroid/binder_allocator.hpp"
#include "jimdroid/docker_coexist.hpp"
#include "jimdroid/doctor.hpp"
#include "jimdroid/hardware_bridges.hpp"
#include "jimdroid/host_probe.hpp"
#include "jimdroid/image_provider.hpp"
#include "jimdroid/nested_container.hpp"
#include "jimdroid/nvidia_support.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netinet/in.h>
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>

namespace jimdroid {

namespace {

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

std::string query_param(const std::string& query, const std::string& key) {
    const std::string needle = key + "=";
    std::size_t pos = 0;
    while (pos < query.size()) {
        const auto amp = query.find('&', pos);
        const std::string part = query.substr(pos, amp == std::string::npos ? std::string::npos : amp - pos);
        if (part.rfind(needle, 0) == 0) {
            return part.substr(needle.size());
        }
        if (amp == std::string::npos) break;
        pos = amp + 1;
    }
    return {};
}

std::string http_response(int status, const char* content_type, const std::string& body) {
    const char* status_text = (status == 200) ? "OK"
                            : (status == 400) ? "Bad Request"
                            : (status == 404) ? "Not Found"
                            : (status == 405) ? "Method Not Allowed"
                            : "Internal Server Error";
    std::ostringstream o;
    o << "HTTP/1.1 " << status << ' ' << status_text << "\r\n"
      << "Content-Type: " << content_type << "\r\n"
      << "Content-Length: " << body.size() << "\r\n"
      << "Connection: close\r\n"
      << "X-Content-Type-Options: nosniff\r\n"
      << "X-Frame-Options: DENY\r\n"
      << "Cache-Control: no-store\r\n"
      << "\r\n"
      << body;
    return o.str();
}

} // namespace

WebServer::WebServer(GlobalConfig cfg, std::string instance_root)
    : cfg_(std::move(cfg)),
      instance_root_(instance_root.empty() ? ConfigStore::default_user_data_dir() : std::move(instance_root)) {}

WebServer::~WebServer() {
    stop();
}

std::string WebServer::build_dashboard_html() {
    return R"HTML(<!doctype html>
<html lang="en" data-theme="suse">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Jimdroid — Cockpit Console</title>
<style>
  /* SUSE (default) */
  :root, [data-theme="suse"] {
    --bg: #0f1b19;
    --sidebar: #0c322c;
    --sidebar-active: #164b42;
    --topbar: #122421;
    --card: #152926;
    --card-alt: #10201e;
    --line: #23453f;
    --fg: #eef3f2;
    --muted: #9eb5b0;
    --acc: #30ba78;
    --acc-fg: #062119;
    --ok: #30ba78;
    --warn: #fe7c3f;
    --err: #e05a5a;
    --btn-bg: #1b3833;
    --btn-hover: #244a44;
    --danger-bg: #3b1e1e;
    --danger-line: #7a3535;
  }
  /* SUSE Mono */
  [data-theme="suse-mono"] {
    --bg: #0d0d0d;
    --sidebar: #050505;
    --sidebar-active: #222222;
    --topbar: #111111;
    --card: #161616;
    --card-alt: #101010;
    --line: #2f2f2f;
    --fg: #f2f2f2;
    --muted: #a3a3a3;
    --acc: #f2f2f2;
    --acc-fg: #0a0a0a;
    --ok: #e5e5e5;
    --warn: #b8b8b8;
    --err: #ffffff;
    --btn-bg: #222222;
    --btn-hover: #303030;
    --danger-bg: #242424;
    --danger-line: #666666;
  }
  * { box-sizing: border-box; }
  html, body { margin:0; height:100%; font:14px/1.45 system-ui,-apple-system,sans-serif; background:var(--bg); color:var(--fg); }
  .shell { display:grid; grid-template-columns:224px 1fr; grid-template-rows:52px 1fr; min-height:100vh; }
  header.topbar {
    grid-column: 1 / -1;
    background: var(--topbar);
    border-bottom: 1px solid var(--line);
    display: flex; align-items: center; justify-content: space-between;
    padding: 0 18px; gap: 12px;
  }
  .brand { display:flex; align-items:center; gap:10px; font-weight:700; letter-spacing:.02em; }
  .brand-mark {
    display:inline-flex; align-items:center; justify-content:center;
    width:26px; height:26px; border-radius:4px;
    background:var(--acc); color:var(--acc-fg); font-weight:800; font-size:13px;
  }
  .top-actions { display:flex; align-items:center; gap:8px; flex-wrap:wrap; }
  .pill { font-size:12px; padding:2px 9px; border:1px solid var(--line); border-radius:4px; color:var(--muted); background:var(--card-alt); }
  nav.sidebar {
    background: var(--sidebar);
    border-right: 1px solid var(--line);
    padding: 12px 0;
    display: flex; flex-direction: column; gap: 2px;
  }
  .nav-group { font-size:11px; text-transform:uppercase; letter-spacing:.08em; color:var(--muted); padding:10px 16px 4px; }
  nav.sidebar button {
    appearance:none; border:0; background:transparent; color:var(--fg);
    text-align:left; padding:9px 16px; cursor:pointer; font:inherit; font-size:13px;
    border-left:3px solid transparent; width:100%; border-radius:0;
  }
  nav.sidebar button:hover { background:var(--sidebar-active); }
  nav.sidebar button.active { background:var(--sidebar-active); border-left-color:var(--acc); font-weight:600; }
  main.content { padding:20px 24px; overflow:auto; }
  .view { display:none; }
  .view.active { display:block; }
  h2.page-title { font-size:20px; font-weight:600; margin:0 0 16px; border-bottom:1px solid var(--line); padding-bottom:8px; }
  .cards { display:grid; grid-template-columns:repeat(auto-fit,minmax(220px,1fr)); gap:14px; margin-bottom:18px; }
  .panel { background:var(--card); border:1px solid var(--line); border-radius:4px; padding:16px; margin-bottom:16px; }
  .panel h3 { font-size:12px; text-transform:uppercase; letter-spacing:.06em; color:var(--acc); margin:0 0 10px; }
  .metric { font-size:22px; font-weight:700; margin:2px 0; }
  .sub { font-size:12px; color:var(--muted); }
  pre { margin:0; white-space:pre-wrap; word-break:break-word; color:var(--muted); font:12px/1.5 ui-monospace,monospace; max-height:360px; overflow:auto; }
  .row { display:flex; gap:8px; flex-wrap:wrap; margin-bottom:12px; }
  input, select, button.btn {
    font:inherit; font-size:13px; padding:6px 10px; border-radius:4px;
    border:1px solid var(--line); background:var(--card-alt); color:var(--fg);
  }
  button.btn { cursor:pointer; background:var(--btn-bg); }
  button.btn:hover { background:var(--btn-hover); }
  button.btn-primary { background:var(--acc); color:var(--acc-fg); border-color:var(--acc); font-weight:600; }
  button.btn-danger { background:var(--danger-bg); border-color:var(--danger-line); color:var(--fg); }
  table { width:100%; border-collapse:collapse; font-size:13px; }
  th, td { text-align:left; padding:8px 10px; border-bottom:1px solid var(--line); }
  th { color:var(--muted); font-weight:600; background:var(--card-alt); }
  .tag { display:inline-block; font-size:11px; padding:1px 7px; border-radius:3px; border:1px solid var(--line); }
  .tag.ok { color:var(--ok); border-color:var(--ok); }
  .tag.warn { color:var(--warn); border-color:var(--warn); }
  .tag.fail { color:var(--err); border-color:var(--err); }
  .msg { font-size:12px; color:var(--ok); margin-top:8px; min-height:18px; }
  .msg.err { color:var(--err); }
  @media (max-width:760px) {
    .shell { grid-template-columns:1fr; grid-template-rows:auto auto 1fr; }
    nav.sidebar { flex-direction:row; overflow-x:auto; padding:6px; border-right:0; border-bottom:1px solid var(--line); }
    .nav-group { display:none; }
    nav.sidebar button { border-left:0; border-bottom:2px solid transparent; white-space:nowrap; width:auto; }
    nav.sidebar button.active { border-bottom-color:var(--acc); }
  }
</style>
</head>
<body>
<div class="shell">
  <header class="topbar">
    <div class="brand">
      <span class="brand-mark">J</span>
      <span>Jimdroid Console</span>
      <span class="pill">)HTML" JIMDROID_VERSION R"HTML(</span>
    </div>
    <div class="top-actions">
      <select id="themeSelect" aria-label="Theme" onchange="applyTheme(this.value)">
        <option value="suse">SUSE</option>
        <option value="suse-mono">SUSE Mono</option>
      </select>
      <button class="btn" onclick="refreshAll()">Refresh</button>
    </div>
  </header>

  <nav class="sidebar" aria-label="Main navigation">
    <div class="nav-group">System</div>
    <button class="active" data-view="overview" onclick="showView('overview', this)">Overview</button>
    <button data-view="instances" onclick="showView('instances', this)">Instances</button>
    <div class="nav-group">Platform</div>
    <button data-view="bridges" onclick="showView('bridges', this)">Hardware Bridges</button>
    <button data-view="network" onclick="showView('network', this)">Networking &amp; Docker</button>
    <button data-view="host" onclick="showView('host', this)">Host &amp; Nested</button>
    <div class="nav-group">Images</div>
    <button data-view="providers" onclick="showView('providers', this)">Image Providers</button>
  </nav>

  <main class="content">
    <div id="view-overview" class="view active">
      <h2 class="page-title">Overview</h2>
      <div class="cards">
        <div class="panel"><h3>Binder / Minder</h3><div id="mBinder" class="metric">—</div><div id="mBinderSub" class="sub">loading...</div></div>
        <div class="panel"><h3>Instances</h3><div id="mInstances" class="metric">0</div><div class="sub">configured containers &amp; compat</div></div>
        <div class="panel"><h3>Doctor Checks</h3><div id="mDoctor" class="metric">—</div><div id="mDoctorSub" class="sub">loading...</div></div>
        <div class="panel"><h3>ADB Defaults</h3><div id="mAdb" class="metric">5505 / 5005</div><div class="sub">container / compat (localhost)</div></div>
      </div>
      <div class="panel"><h3>Runtime Status</h3><pre id="status">loading...</pre></div>
      <div class="panel"><h3>System Readiness</h3><pre id="doctorSummary">loading...</pre></div>
    </div>

    <div id="view-instances" class="view">
      <h2 class="page-title">Instances</h2>
      <div class="panel">
        <h3>Create Instance</h3>
        <div class="row">
          <input id="newId" placeholder="instance id (e.g. dev1)" maxlength="63">
          <select id="newBackend"><option value="lxc">lxc</option><option value="nspawn">nspawn</option><option value="compat">compat</option></select>
          <select id="newForm"><option value="pc">pc (1280x720)</option><option value="phone">phone (480x800)</option><option value="tablet">tablet (1280x800)</option><option value="tv">tv (1920x1080)</option><option value="wear">wear (600x600)</option><option value="xr">xr (1280x720)</option></select>
          <select id="newProvider"><option value="waydroid">waydroid</option><option value="lapis">lapis</option><option value="droidloom">droidloom</option><option value="jimdroid">jimdroid</option><option value="local-custom">local-custom</option></select>
          <button class="btn btn-primary" onclick="createInstance()">Create</button>
        </div>
        <div id="instMsg" class="msg"></div>
      </div>
      <div class="panel">
        <h3>Configured Instances</h3>
        <table>
          <thead><tr><th>ID</th><th>Backend</th><th>Provider</th><th>Form Factor</th><th>ADB Port</th><th>Action</th></tr></thead>
          <tbody id="instRows"><tr><td colspan="6" class="sub">loading...</td></tr></tbody>
        </table>
      </div>
    </div>

    <div id="view-bridges" class="view">
      <h2 class="page-title">Hardware Bridges</h2>
      <div class="panel">
        <h3>Host Integration Bridges</h3>
        <table>
          <thead><tr><th>Bridge</th><th>Status</th><th>Backend</th><th>Details</th></tr></thead>
          <tbody id="bridgeRows"><tr><td colspan="4" class="sub">loading...</td></tr></tbody>
        </table>
      </div>
    </div>

    <div id="view-network" class="view">
      <h2 class="page-title">Networking &amp; Docker Coexistence</h2>
      <div class="panel"><h3>nftables Ruleset</h3><pre id="rules">loading...</pre></div>
    </div>

    <div id="view-host" class="view">
      <h2 class="page-title">Host &amp; Nested Container Probe</h2>
      <div class="panel"><h3>Nested Container Readiness</h3><pre id="nested">loading...</pre></div>
      <div class="panel"><h3>Host Hardware Probe</h3><pre id="probe">loading...</pre></div>
    </div>

    <div id="view-providers" class="view">
      <h2 class="page-title">Image Providers</h2>
      <div class="panel">
        <h3>Unified Providers (Waydroid, Lapis, Droidloom, Jimdroid/UAS)</h3>
        <table>
          <thead><tr><th>Provider</th><th>OTA</th><th>Channel / Notes</th></tr></thead>
          <tbody id="providerRows"><tr><td colspan="3" class="sub">loading...</td></tr></tbody>
        </table>
      </div>
    </div>
  </main>
</div>

<script>
function applyTheme(theme) {
  const t = (theme === 'suse-mono') ? 'suse-mono' : 'suse';
  document.documentElement.setAttribute('data-theme', t);
  document.getElementById('themeSelect').value = t;
  try { localStorage.setItem('jimdroid-theme', t); } catch (_) {}
}
function showView(name, btn) {
  document.querySelectorAll('.view').forEach(v => v.classList.remove('active'));
  document.querySelectorAll('nav.sidebar button').forEach(b => b.classList.remove('active'));
  const target = document.getElementById('view-' + name);
  if (target) target.classList.add('active');
  if (btn) btn.classList.add('active');
}
function setMsg(txt, isErr) {
  const el = document.getElementById('instMsg');
  el.textContent = txt;
  el.className = isErr ? 'msg err' : 'msg';
}
async function getJson(url) {
  const r = await fetch(url);
  return r.json();
}
async function loadInstances() {
  const tb = document.getElementById('instRows');
  try {
    const d = await getJson('/api/instances');
    const list = d.instances || [];
    document.getElementById('mInstances').textContent = String(list.length);
    if (!list.length) {
      tb.innerHTML = '<tr><td colspan="6" class="sub">No instances configured yet.</td></tr>';
      return;
    }
    tb.innerHTML = '';
    for (const it of list) {
      const tr = document.createElement('tr');
      for (const val of [it.id, it.backend, it.provider, it.form_factor, it.adb_port]) {
        const td = document.createElement('td');
        td.textContent = String(val);
        tr.appendChild(td);
      }
      const tdAct = document.createElement('td');
      const btn = document.createElement('button');
      btn.className = 'btn btn-danger';
      btn.textContent = 'Remove';
      btn.onclick = () => removeInstance(it.id);
      tdAct.appendChild(btn);
      tr.appendChild(tdAct);
      tb.appendChild(tr);
    }
  } catch (e) {
    tb.innerHTML = '<tr><td colspan="6" class="sub">error loading instances</td></tr>';
  }
}
async function createInstance() {
  const id = document.getElementById('newId').value.trim();
  const backend = document.getElementById('newBackend').value;
  const form = document.getElementById('newForm').value;
  const provider = document.getElementById('newProvider').value;
  if (!id) { setMsg('Enter an instance id.', true); return; }
  const q = new URLSearchParams({id, backend, form_factor: form, provider});
  const r = await fetch('/api/instances/create?' + q.toString(), {method: 'POST'});
  const d = await r.json();
  if (!r.ok || d.ok === false) { setMsg(d.error || 'create failed', true); return; }
  document.getElementById('newId').value = '';
  setMsg('Created instance ' + id, false);
  loadInstances();
}
async function removeInstance(id) {
  const q = new URLSearchParams({id});
  const r = await fetch('/api/instances/remove?' + q.toString(), {method: 'POST'});
  const d = await r.json();
  if (!r.ok || d.ok === false) { setMsg(d.error || 'remove failed', true); return; }
  setMsg('Removed instance ' + id, false);
  loadInstances();
}
async function refreshAll() {
  loadInstances();
  try {
    const st = await getJson('/api/status');
    document.getElementById('mBinder').textContent = st.binder || 'none';
    document.getElementById('mBinderSub').textContent = 'proto=' + (st.binder_protocol ?? -1) + (st.docker_detected ? ' · docker active' : '');
    document.getElementById('status').textContent = JSON.stringify(st, null, 2);
  } catch (e) { document.getElementById('status').textContent = 'error: ' + e; }
  try {
    const doc = await getJson('/api/doctor');
    document.getElementById('mDoctor').textContent = `${doc.ok} ok / ${doc.warn} warn`;
    document.getElementById('mDoctorSub').textContent = `${doc.fail} failed`;
    document.getElementById('doctorSummary').textContent = (doc.checks || []).map(c => `[${c.level}] ${c.name}: ${c.detail}`).join('\n');
  } catch (e) { document.getElementById('doctorSummary').textContent = 'error: ' + e; }
  try {
    const br = await getJson('/api/bridges');
    const tb = document.getElementById('bridgeRows');
    tb.innerHTML = '';
    for (const b of (br.bridges || [])) {
      const tr = document.createElement('tr');
      const tdN = document.createElement('td'); tdN.textContent = b.name; tr.appendChild(tdN);
      const tdS = document.createElement('td');
      const tag = document.createElement('span');
      tag.className = 'tag ' + (b.available ? 'ok' : 'warn');
      tag.textContent = b.available ? 'ready' : 'fallback';
      tdS.appendChild(tag); tr.appendChild(tdS);
      const tdB = document.createElement('td'); tdB.textContent = b.backend; tr.appendChild(tdB);
      const tdD = document.createElement('td'); tdD.textContent = b.detail; tr.appendChild(tdD);
      tb.appendChild(tr);
    }
  } catch (e) {}
  try {
    const dr = await getJson('/api/docker/rules');
    document.getElementById('rules').textContent = dr.nftables || '';
  } catch (e) {}
  try {
    const nr = await getJson('/api/nested');
    document.getElementById('nested').textContent = JSON.stringify(nr, null, 2);
  } catch (e) {}
  try {
    const pr = await getJson('/api/probe');
    document.getElementById('probe').textContent = JSON.stringify(pr, null, 2);
  } catch (e) {}
  try {
    const pv = await getJson('/api/providers');
    const tb = document.getElementById('providerRows');
    tb.innerHTML = '';
    for (const p of (pv.providers || [])) {
      const tr = document.createElement('tr');
      const td1 = document.createElement('td'); td1.textContent = p.id; tr.appendChild(td1);
      const td2 = document.createElement('td');
      const tag = document.createElement('span');
      tag.className = 'tag ' + (p.has_live_ota ? 'ok' : 'warn');
      tag.textContent = p.has_live_ota ? 'OTA live' : 'local/future';
      td2.appendChild(tag); tr.appendChild(td2);
      const td3 = document.createElement('td'); td3.textContent = p.system_ota || p.notes; tr.appendChild(td3);
      tb.appendChild(tr);
    }
  } catch (e) {}
}
try {
  const saved = localStorage.getItem('jimdroid-theme');
  if (saved) applyTheme(saved);
} catch (_) {}
refreshAll();
</script>
</body>
</html>
)HTML";
}

std::string WebServer::handle_api_request(const std::string& method,
                                          const std::string& raw_path,
                                          int& status_out) const {
    const auto qpos = raw_path.find('?');
    const std::string path = (qpos == std::string::npos) ? raw_path : raw_path.substr(0, qpos);
    const std::string query = (qpos == std::string::npos) ? std::string{} : raw_path.substr(qpos + 1);

    if (method == "POST") {
        if (path == "/api/instances/create") {
            const std::string id = query_param(query, "id");
            if (!ConfigStore::is_valid_instance_id(id)) {
                status_out = 400;
                return R"({"ok":false,"error":"invalid instance id"})";
            }
            ContainerInstance inst;
            inst.id = id;
            const std::string backend = query_param(query, "backend");
            if (backend == "nspawn") inst.backend = BackendKind::Nspawn;
            else if (backend == "compat") {
                inst.backend = BackendKind::Compat;
                inst.adb_port = cfg_.adb_compat_port;
                inst.wifi_bridging = true;
            } else {
                inst.backend = BackendKind::Lxc;
                inst.adb_port = cfg_.adb_container_port;
            }
            const std::string provider = query_param(query, "provider");
            if (!provider.empty()) {
                ImageProviderInfo info;
                if (!ImageProviders::find(provider, info)) {
                    status_out = 400;
                    return R"({"ok":false,"error":"unknown image provider"})";
                }
                inst.image_provider = info.id;
            }
            const std::string form = query_param(query, "form_factor");
            if (!form.empty()) {
                inst.form_factor = form;
                if (form == "wear") { inst.width = 600; inst.height = 600; }
                else if (form == "phone") { inst.width = 480; inst.height = 800; }
                else if (form == "tablet") { inst.width = 1280; inst.height = 800; }
                else if (form == "tv") { inst.width = 1920; inst.height = 1080; }
                else { inst.width = 1280; inst.height = 720; }
            }
            inst.use_overlayfs = cfg_.overlayfs;
            std::string err;
            if (!ConfigStore::save_instance(instance_root_, inst, err)) {
                status_out = 400;
                return "{\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
            }
            status_out = 200;
            return "{\"ok\":true,\"created\":\"" + json_escape(id) + "\"}";
        }
        if (path == "/api/instances/remove") {
            const std::string id = query_param(query, "id");
            std::string err;
            if (!ConfigStore::remove_instance(instance_root_, id, err)) {
                status_out = 400;
                return "{\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
            }
            status_out = 200;
            return "{\"ok\":true,\"removed\":\"" + json_escape(id) + "\"}";
        }
        status_out = 404;
        return R"({"ok":false,"error":"not found"})";
    }

    if (method != "GET") {
        status_out = 405;
        return R"({"ok":false,"error":"method not allowed"})";
    }

    status_out = 200;
    if (path == "/api/status") {
        BinderAllocation alloc;
        const auto res = BinderAllocator::allocate("default", cfg_.binder_mode, alloc);
        const auto docker = DockerCoexist::inspect(cfg_.firewall, cfg_.bridge_name);
        const auto lxc_adb = AdbBridge::default_for(BackendKind::Lxc, "default");
        const auto compat_adb = AdbBridge::default_for(BackendKind::Compat, "default");
        std::ostringstream o;
        o << "{\"version\":\"" << JIMDROID_VERSION
          << "\",\"binder\":\"" << to_string(alloc.mode)
          << "\",\"binder_protocol\":" << alloc.protocol_version
          << ",\"binder_message\":\"" << json_escape(res.message)
          << "\",\"docker_detected\":" << (docker.docker_detected ? "true" : "false")
          << ",\"subnet_conflict\":" << (docker.subnet_conflict ? "true" : "false")
          << ",\"cgroup_v2\":" << (docker.cgroup_v2 ? "true" : "false")
          << ",\"adb_container\":\"" << lxc_adb.tcp_address()
          << "\",\"adb_compat\":\"" << compat_adb.tcp_address() << "\"}";
        return o.str();
    }
    if (path == "/api/doctor") {
        return Doctor::to_json(Doctor::run(cfg_));
    }
    if (path == "/api/bridges") {
        ContainerInstance inst;
        inst.id = "default";
        inst.backend = cfg_.default_backend;
        inst.wifi_bridging = (cfg_.wifi_mode == "wlan-bridge");
        return HardwareBridges::to_json(HardwareBridges::plan(HostProbe::run(), inst));
    }
    if (path == "/api/nested") {
        return NestedContainer::to_json(NestedContainer::inspect());
    }
    if (path == "/api/nvidia") {
        return NvidiaSupport::to_json(NvidiaSupport::inspect(
            HostProbe::run(), cfg_.nvidia_mode, cfg_.nvidia_native_gl));
    }
    if (path == "/api/probe") {
        return HostProbe::to_json(HostProbe::run());
    }
    if (path == "/api/providers") {
        std::ostringstream o;
        o << "{\"providers\":[";
        const auto list = ImageProviders::all();
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (i) o << ',';
            o << "{\"id\":\"" << json_escape(list[i].id)
              << "\",\"has_live_ota\":" << (list[i].has_live_ota ? "true" : "false")
              << ",\"system_ota\":\"" << json_escape(list[i].system_ota)
              << "\",\"notes\":\"" << json_escape(list[i].notes) << "\"}";
        }
        o << "]}";
        return o.str();
    }
    if (path == "/api/instances") {
        const auto list = ConfigStore::list_instances(instance_root_);
        std::ostringstream o;
        o << "{\"instances\":[";
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (i) o << ',';
            o << "{\"id\":\"" << json_escape(list[i].id)
              << "\",\"backend\":\"" << to_string(list[i].backend)
              << "\",\"provider\":\"" << json_escape(list[i].image_provider)
              << "\",\"form_factor\":\"" << json_escape(list[i].form_factor)
              << "\",\"adb_port\":" << list[i].adb_port << "}";
        }
        o << "]}";
        return o.str();
    }
    if (path == "/api/docker/rules") {
        const auto docker = DockerCoexist::inspect(cfg_.firewall, cfg_.bridge_name);
        std::ostringstream o;
        o << "{\"docker_detected\":" << (docker.docker_detected ? "true" : "false")
          << ",\"subnet_conflict\":" << (docker.subnet_conflict ? "true" : "false")
          << ",\"nftables\":\"" << json_escape(docker.nftables_ruleset) << "\"}";
        return o.str();
    }

    status_out = 404;
    return R"({"ok":false,"error":"not found"})";
}

bool WebServer::serve(std::string& err) {
    stop_requested_ = false;
    listen_fd_ = ::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (listen_fd_ < 0) {
        err = std::string("socket(AF_INET) failed: ") + std::strerror(errno);
        return false;
    }

    int opt = 1;
    (void)::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(cfg_.web_port);
    if (::inet_pton(AF_INET, cfg_.web_bind.c_str(), &addr.sin_addr) != 1) {
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    }

    if (::bind(listen_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        err = std::string("bind failed: ") + std::strerror(errno);
        ::close(listen_fd_);
        listen_fd_ = -1;
        return false;
    }

    socklen_t alen = sizeof(addr);
    if (::getsockname(listen_fd_, reinterpret_cast<struct sockaddr*>(&addr), &alen) == 0) {
        bound_port_ = ntohs(addr.sin_port);
    }

    if (::listen(listen_fd_, 16) != 0) {
        err = std::string("listen failed: ") + std::strerror(errno);
        ::close(listen_fd_);
        listen_fd_ = -1;
        return false;
    }

    while (!stop_requested_) {
        const int cfd = ::accept4(listen_fd_, nullptr, nullptr, SOCK_CLOEXEC);
        if (cfd < 0) {
            if (stop_requested_ || errno == EBADF || errno == EINVAL) break;
            if (errno == EINTR) continue;
            err = std::string("accept failed: ") + std::strerror(errno);
            break;
        }

        char buf[4096];
        const ssize_t n = ::read(cfd, buf, sizeof(buf) - 1);
        std::string method = "GET";
        std::string path = "/";
        if (n > 0) {
            buf[n] = '\0';
            std::istringstream iss(buf);
            iss >> method >> path;
        }

        std::string resp;
        if (method == "GET" && (path == "/" || path == "/index.html")) {
            resp = http_response(200, "text/html; charset=utf-8", build_dashboard_html());
        } else {
            int status = 200;
            const std::string json = handle_api_request(method, path, status);
            resp = http_response(status, "application/json", json);
        }
        (void)::write(cfd, resp.data(), resp.size());
        ::close(cfd);
    }

    if (listen_fd_ >= 0) {
        ::close(listen_fd_);
        listen_fd_ = -1;
    }
    return true;
}

void WebServer::stop() noexcept {
    stop_requested_ = true;
    if (listen_fd_ >= 0) {
        ::shutdown(listen_fd_, SHUT_RDWR);
        ::close(listen_fd_);
        listen_fd_ = -1;
    }
}

} // namespace jimdroid
