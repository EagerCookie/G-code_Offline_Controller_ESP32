#pragma once

const char WEB_PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>CNC Offline Control</title>
<style>
  :root {
    --bg-base: #0a0e17;
    --bg-sidebar: #111726;
    --bg-panel: #151c2e;
    --bg-surface: #1e273d;
    --border: #283552;
    --border-focus: #3e517a;
    --text-main: #f0f4f8;
    --text-muted: #8c9ba5;

    --accent: #f3b050;
    --accent-dim: rgba(243, 176, 80, 0.12);
    --sidebar-selected: #222f47;

    --success: #00e676;
    --warning: #ffb300;
    --danger: #ff5252;

    --axis-x: #ff5252;
    --axis-y: #25e679;
    --axis-z: #40c4ff;

    --radius-card: 12px;
    --radius-btn: 8px;
    --shadow: 0 8px 24px rgba(0, 0, 0, 0.3);
  }

  * { box-sizing: border-box; margin: 0; padding: 0; }

  body {
    background: var(--bg-base);
    color: var(--text-main);
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
    font-size: 14px;
    line-height: 1.5;
    display: flex;
    height: 100vh;
    overflow: hidden;
  }

  /* SIDEBAR */
  .sidebar {
    width: 240px;
    background: var(--bg-sidebar);
    flex-shrink: 0;
    display: flex;
    flex-direction: column;
    padding: 16px 0;
    border-right: 1px solid var(--border);
    transition: all 0.3s cubic-bezier(0.4, 0, 0.2, 1);
    z-index: 10;
  }

  body.sidebar-collapsed .sidebar {
    width: 0;
    padding: 16px 0;
    border-right: none;
    overflow: hidden;
  }

  .sidebar-brand {
    font-size: 16px;
    font-weight: 800;
    color: var(--accent);
    padding: 0 20px 16px 20px;
    border-bottom: 1px solid var(--border);
    margin-bottom: 12px;
    display: flex;
    align-items: center;
    gap: 10px;
    letter-spacing: 0.5px;
  }
  .sidebar-brand svg { width: 22px; height: 22px; }

  .nav-item {
    display: flex;
    align-items: center;
    gap: 12px;
    padding: 12px 20px;
    margin: 2px 10px;
    border-radius: var(--radius-btn);
    cursor: pointer;
    color: var(--text-muted);
    font-weight: 600;
    transition: all 0.2s ease;
  }
  .nav-item svg { width: 18px; height: 18px; flex-shrink: 0; }
  .nav-item:hover { background: rgba(255,255,255,0.05); color: var(--text-main); }
  .nav-item.active {
    background: var(--sidebar-selected);
    color: var(--accent);
    box-shadow: 0 2px 8px rgba(0,0,0,0.2);
  }

  .sidebar-status {
    margin-top: auto;
    padding: 16px 20px;
    border-top: 1px solid var(--border);
    font-size: 12px;
    background: rgba(0,0,0,0.15);
  }
  .status-row { display: flex; justify-content: space-between; padding: 4px 0; font-weight: 600; }
  .status-dot { width: 8px; height: 8px; border-radius: 50%; display: inline-block; margin-right: 6px; }
  .dot-ok { background: var(--success); box-shadow: 0 0 6px var(--success); }
  .dot-warn { background: var(--warning); box-shadow: 0 0 6px var(--warning); }
  .dot-bad { background: var(--danger); box-shadow: 0 0 6px var(--danger); }

  /* CONTENT AREA */
  .content {
    flex: 1;
    padding: 20px;
    overflow-y: auto;
    width: 100%;
    display: flex;
    flex-direction: column;
  }

  .page { display: none; height: 100%; }
  .page.active { display: flex; flex-direction: column; gap: 16px; }

  .page-header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding-bottom: 12px;
    border-bottom: 1px solid var(--border);
  }

  .page-title {
    font-size: 18px;
    font-weight: 700;
    display: flex;
    align-items: center;
    gap: 12px;
  }

  .header-badges { display: flex; align-items: center; gap: 8px; flex-wrap: wrap; }
  #stateBadge, .badge-pill {
    background: var(--accent-dim);
    color: var(--accent);
    padding: 6px 14px;
    border-radius: 20px;
    font-weight: 700;
    font-size: 12px;
    border: 1px solid rgba(243, 176, 80, 0.3);
    text-transform: uppercase;
    letter-spacing: 1px;
  }
  .badge-pill.badge-alarm { background: rgba(255, 82, 82, 0.22); color: #ff6b6b; border-color: var(--danger); box-shadow: 0 0 10px rgba(255, 82, 82, 0.25); }
  .badge-pill.badge-warn { background: rgba(255, 179, 0, 0.2); color: var(--warning); border-color: var(--warning); }
  .badge-pill.badge-ok { background: rgba(0, 230, 118, 0.16); color: var(--success); border-color: rgba(0, 230, 118, 0.45); }
  .badge-pill.badge-idle { background: rgba(64, 196, 255, 0.14); color: var(--axis-z); border-color: rgba(64, 196, 255, 0.35); }
  .badge-pill.badge-offline { background: rgba(140, 155, 165, 0.15); color: var(--text-muted); border-color: var(--border); }
  .wifi-badge {
    display: inline-flex; align-items: center; gap: 7px;
    text-transform: none; letter-spacing: 0.3px;
  }
  .wifi-bars { display: inline-flex; align-items: flex-end; gap: 2px; height: 12px; }
  .wifi-bar { width: 3px; border-radius: 1px; background: currentColor; opacity: 0.25; }
  .wifi-bar.on { opacity: 1; }
  .wifi-bar.b1 { height: 3px; }
  .wifi-bar.b2 { height: 6px; }
  .wifi-bar.b3 { height: 9px; }
  .wifi-bar.b4 { height: 12px; }

  /* GRID SYSTEM */
  .grid-dashboard {
    display: grid;
    grid-template-columns: 320px 1fr 320px;
    gap: 16px;
    align-items: start;
  }

  .grid-two-col {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 16px;
    align-items: start;
  }

  @media (max-width: 1280px) {
    .grid-dashboard { grid-template-columns: 300px 1fr; }
    .grid-dashboard .card-quick-jog { grid-column: span 2; }
  }

  @media (max-width: 850px) {
    .grid-dashboard, .grid-two-col { grid-template-columns: 1fr; }
    .grid-dashboard .card-quick-jog { grid-column: span 1; }
  }

  .card {
    background: var(--bg-panel);
    border-radius: var(--radius-card);
    padding: 16px;
    border: 1px solid var(--border);
    box-shadow: var(--shadow);
  }

  .card-header {
    font-size: 12px;
    font-weight: 700;
    color: var(--text-muted);
    margin-bottom: 12px;
    text-transform: uppercase;
    letter-spacing: 0.8px;
    display: flex;
    justify-content: space-between;
    align-items: center;
  }

  /* DRO DISPLAY */
  .dro-row {
    display: flex;
    justify-content: space-between;
    align-items: center;
    background: var(--bg-surface);
    padding: 10px 16px;
    border-radius: var(--radius-btn);
    margin-bottom: 10px;
    border: 1px solid rgba(255,255,255,0.03);
  }
  .dro-label { font-size: 18px; font-weight: 900; }
  .dro-label.x { color: var(--axis-x); }
  .dro-label.y { color: var(--axis-y); }
  .dro-label.z { color: var(--axis-z); }
  .dro-value-wrap { display: flex; flex-direction: column; align-items: flex-end; }
  .dro-value {
    font-family: "SFMono-Regular", Consolas, "Liberation Mono", Menlo, monospace;
    font-size: 22px;
    font-weight: 700;
    letter-spacing: 1px;
    line-height: 1.1;
  }
  .dro-sub {
    font-family: "SFMono-Regular", Consolas, "Liberation Mono", Menlo, monospace;
    font-size: 11px;
    color: var(--accent);
    margin-top: 2px;
  }

  /* CANVAS PREVIEW */
  .canvas-container {
    position: relative;
    width: 100%;
    height: 320px;
    background: #060911;
    border: 1px solid var(--border);
    border-radius: var(--radius-btn);
    overflow: hidden;
    cursor: grab;
  }
  .canvas-container:active { cursor: grabbing; }
  #pathCanvas, #pathCanvas3d { width: 100%; height: 100%; display: block; border: 0; }
  #pathCanvas3d { display: none; background: #060911; }

  .canvas-legend {
    position: absolute;
    top: 10px;
    left: 10px;
    display: flex;
    gap: 12px;
    background: rgba(15, 23, 42, 0.85);
    backdrop-filter: blur(4px);
    padding: 6px 12px;
    border-radius: 6px;
    border: 1px solid var(--border);
    font-size: 11px;
    z-index: 2;
  }
  .legend-item { display: flex; align-items: center; gap: 6px; font-weight: 700; }
  .legend-line { width: 18px; height: 3px; border-radius: 2px; }
  .legend-dot { width: 10px; height: 10px; border-radius: 50%; background: var(--success); border: 1.5px solid #fff; }
  .canvas-empty {
    position: absolute; inset: 0; display: flex; align-items: center; justify-content: center;
    pointer-events: none; color: var(--text-muted); font-size: 13px;
    background: rgba(6, 9, 17, 0.55); z-index: 1; text-align: center; padding: 16px;
  }
  .card.preview-expanded {
    position: fixed; inset: 14px; z-index: 120; margin: 0;
    height: calc(100vh - 28px); display: flex; flex-direction: column;
  }
  .card.preview-expanded .canvas-container { flex: 1; height: auto; min-height: 0; }

  .sim-bar {
    display: none; align-items: center; gap: 8px; flex-wrap: wrap;
    background: var(--bg-surface); border: 1px solid var(--border);
    border-radius: var(--radius-btn); padding: 8px 10px;
  }
  .card.preview-expanded .sim-bar.visible { display: flex; }
  .sim-bar button { padding: 5px 10px; font-size: 11px; }
  .sim-bar input[type="range"] { flex: 1; min-width: 140px; accent-color: var(--accent); cursor: pointer; }
  .sim-info { font-family: monospace; font-size: 11px; color: var(--text-muted); white-space: nowrap; }

  .preview-modal {
    position: fixed; inset: 0; z-index: 140;
    background: rgba(6, 9, 17, 0.88); backdrop-filter: blur(4px);
    display: none; padding: 16px; flex-direction: column; gap: 10px;
  }
  .preview-modal.open { display: flex; }
  .preview-modal-bar {
    display: flex; align-items: center; justify-content: space-between; gap: 12px; flex-wrap: wrap;
    background: var(--bg-panel); border: 1px solid var(--border); border-radius: var(--radius-card);
    padding: 10px 14px;
  }
  .preview-modal iframe {
    flex: 1; width: 100%; border: 1px solid var(--border); border-radius: var(--radius-card);
    background: #060911;
  }

  .canvas-tools {
    position: absolute;
    bottom: 10px;
    right: 10px;
    display: flex;
    gap: 6px;
    z-index: 2;
  }

  .canvas-tools button {
    padding: 4px 8px;
    font-size: 11px;
    background: rgba(15, 23, 42, 0.85);
    backdrop-filter: blur(4px);
  }

  /* JOB CONTROL CARD */
  .job-filename { font-size: 15px; font-weight: 700; color: #fff; margin-bottom: 4px; word-break: break-all; }
  .job-feed { font-size: 12px; color: var(--text-muted); margin-bottom: 12px; }

  .progress-track {
    background: var(--bg-surface);
    border-radius: 8px;
    height: 16px;
    overflow: hidden;
    margin-bottom: 8px;
    border: 1px solid var(--border);
    position: relative;
  }
  .progress-fill {
    background: linear-gradient(90deg, #f3b050, #ffca28);
    height: 100%;
    width: 0%;
    transition: width 0.2s ease;
    box-shadow: 0 0 12px rgba(243, 176, 80, 0.5);
  }
  .progress-stats { display: flex; justify-content: space-between; font-size: 12px; color: var(--text-muted); font-weight: 600; margin-bottom: 14px; }
  #progressPercent { color: var(--accent); font-weight: 800; }

  /* BUTTONS & CONTROLS */
  button {
    font-family: inherit;
    font-weight: 600;
    font-size: 13px;
    padding: 10px 14px;
    border: 1px solid var(--border);
    border-radius: var(--radius-btn);
    background: var(--bg-surface);
    color: var(--text-main);
    cursor: pointer;
    display: flex;
    align-items: center;
    justify-content: center;
    gap: 8px;
    transition: all 0.15s ease;
  }
  button:hover { background: var(--border-focus); color: #fff; border-color: rgba(255,255,255,0.2); }
  button:active { transform: translateY(1px); }
  button svg { width: 16px; height: 16px; }

  button.primary { background: var(--accent-dim); color: var(--accent); border-color: rgba(243, 176, 80, 0.4); }
  button.primary:hover { background: rgba(243, 176, 80, 0.25); }
  button.stop { background: rgba(255, 82, 82, 0.15); color: var(--danger); border-color: rgba(255, 82, 82, 0.4); }
  button.stop:hover { background: var(--danger); color: #fff; }

  .job-control-buttons { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 10px; }
  .sub-panel {
    margin-top: 12px; padding-top: 12px; border-top: 1px solid var(--border);
    display: flex; flex-direction: column; gap: 8px;
  }
  .inline-row { display: flex; align-items: center; justify-content: space-between; gap: 6px; font-size: 12px; }
  .inline-row label { color: var(--text-muted); font-weight: 600; white-space: nowrap; }
  .ov-group { display: flex; align-items: center; justify-content: space-between; gap: 6px; font-size: 11px; }
  .ov-label { color: var(--text-muted); font-weight: 700; min-width: 78px; white-space: nowrap; }
  .ov-label b { color: var(--accent); margin-left: 3px; }
  .ov-btns { display: flex; gap: 4px; flex: 1; justify-content: flex-end; }
  .ov-btns button { padding: 4px 6px; font-size: 11px; min-width: 34px; }
  .ov-btns button.active { background: var(--accent-dim); color: var(--accent); border-color: var(--accent); }

  /* JOG PADS */
  .step-selector { display: flex; gap: 8px; margin-bottom: 10px; }
  .step-btn { flex: 1; }
  .step-btn.active { background: var(--accent-dim); color: var(--accent); border-color: var(--accent); }
  .feed-bar { display: flex; flex-direction: column; gap: 6px; margin-bottom: 14px; }
  .feed-presets { display: grid; grid-template-columns: repeat(4, 1fr); gap: 6px; }
  .feed-btn { padding: 6px 4px; font-size: 11px; }
  .feed-btn.active { background: var(--accent-dim); color: var(--accent); border-color: var(--accent); }
  .feed-custom { display: flex; gap: 6px; }
  .jog-feed-input {
    flex: 1; min-width: 0; background: var(--bg-surface); border: 1px solid var(--border);
    color: var(--text-main); padding: 6px 8px; border-radius: var(--radius-btn); font-size: 12px; font-family: monospace;
  }
  .feed-custom button { padding: 6px 12px; font-size: 12px; }

  .jog-matrix { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 8px; margin-bottom: 12px; }
  .jog-z-matrix { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; margin-bottom: 12px; }
  .jog-action-matrix { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; margin-bottom: 12px; }
  .jog-zero-matrix { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 6px; }
  button.btn-unlock { background: rgba(243, 176, 80, 0.14); color: var(--accent); border-color: rgba(243, 176, 80, 0.4); }
  button.btn-unlock.alarm-active { background: rgba(255, 82, 82, 0.25); color: #fff; border-color: var(--danger); box-shadow: 0 0 10px rgba(255, 82, 82, 0.35); }

  /* WS2812 INTERACTIVE LED STRIP & REFERENCE */
  .led-mini-strip { display: inline-flex; align-items: center; gap: 5px; }
  .led-mini-dot {
    width: 9px; height: 9px; border-radius: 50%; background: #1e293b;
    border: 1px solid rgba(255,255,255,0.2); transition: background-color 0.08s linear;
  }
  .led-preview-box {
    background: #070b14; border: 1px solid var(--border); border-radius: var(--radius-btn);
    padding: 14px 12px; display: flex; flex-direction: column; gap: 12px;
  }
  .led-strip-row { display: grid; grid-template-columns: repeat(4, 1fr); gap: 10px; }
  .led-node {
    display: flex; flex-direction: column; align-items: center; gap: 6px;
    background: rgba(255,255,255,0.02); border: 1px solid rgba(255,255,255,0.05);
    border-radius: 8px; padding: 10px 6px; text-align: center;
  }
  .led-bulb {
    width: 28px; height: 28px; border-radius: 50%; background: #111827;
    border: 2px solid rgba(255,255,255,0.22); transition: background-color 0.06s linear, box-shadow 0.06s linear;
  }
  .led-node-title { font-size: 11px; font-weight: 700; color: var(--text-main); }
  .led-node-sub { font-size: 10px; color: var(--text-muted); line-height: 1.2; }
  .led-sim-pills { display: flex; flex-wrap: wrap; gap: 5px; }
  .led-sim-btn { padding: 4px 8px; font-size: 11px; border-radius: 6px; }
  .led-sim-btn.active { background: var(--accent-dim); color: var(--accent); border-color: var(--accent); }
  .led-ref-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 14px; }
  @media (max-width: 900px) { .led-ref-grid { grid-template-columns: 1fr; } }
  .led-ref-list { display: flex; flex-direction: column; gap: 8px; font-size: 12px; line-height: 1.45; }
  .led-ref-item {
    background: var(--bg-surface); border: 1px solid var(--border);
    border-radius: var(--radius-btn); padding: 9px 11px;
  }
  .led-ref-item b { color: var(--text-main); }
  .led-swatch {
    display: inline-block; width: 9px; height: 9px; border-radius: 50%;
    vertical-align: middle; margin: 0 4px 1px 2px; border: 1px solid rgba(255,255,255,0.3);
  }

  .btn-x { color: var(--axis-x); font-weight: 800; }
  .btn-y { color: var(--axis-y); font-weight: 800; }
  .btn-z { color: var(--axis-z); font-weight: 800; }

  /* FILES PAGE */
  .file-layout { display: grid; grid-template-columns: 1fr 300px; gap: 16px; }
  @media (max-width: 900px) { .file-layout { grid-template-columns: 1fr; } }

  .breadcrumb {
    background: var(--bg-surface);
    padding: 10px 14px;
    border-radius: var(--radius-btn);
    font-family: monospace;
    font-size: 13px;
    color: var(--accent);
    margin-bottom: 12px;
    border: 1px solid var(--border);
  }

  .file-list { background: var(--bg-surface); border-radius: var(--radius-btn); height: 380px; overflow-y: auto; border: 1px solid var(--border); }
  .file-list::-webkit-scrollbar { width: 6px; }
  .file-list::-webkit-scrollbar-thumb { background: var(--border); border-radius: 3px; }

  .file-row {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 10px 14px;
    border-bottom: 1px solid var(--border);
  }
  .file-row:last-child { border-bottom: none; }
  .file-row:hover { background: rgba(255,255,255,0.03); }

  .file-name { display: flex; align-items: center; gap: 10px; cursor: pointer; flex: 1; font-size: 13px; font-weight: 500; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
  .file-actions { display: flex; gap: 4px; }
  .file-actions button { padding: 6px; background: transparent; border: none; }
  .file-actions button:hover { background: var(--bg-panel); }

  .source-tabs { display: flex; gap: 8px; margin-bottom: 12px; }
  .source-tab { flex: 1; }
  .source-tab.active { background: var(--accent-dim); color: var(--accent); border-color: var(--accent); }

  .upload-area {
    background: rgba(243, 176, 80, 0.03);
    border: 1px dashed rgba(243, 176, 80, 0.3);
    border-radius: var(--radius-btn);
    padding: 16px;
    display: flex;
    flex-direction: column;
    gap: 12px;
  }

  input[type=file] { font-size: 12px; color: var(--text-muted); }
  input[type=file]::file-selector-button {
    background: var(--bg-surface); color: var(--text-main);
    border: 1px solid var(--border); padding: 8px 12px;
    border-radius: 6px; cursor: pointer; font-weight: 600; margin-right: 12px;
  }

  /* CONSOLE */
  .console-wrapper { display: flex; flex-direction: column; flex: 1; height: 100%; min-height: 250px; }
  .console-log {
    flex: 1;
    background: #060911;
    border: 1px solid var(--border);
    border-radius: var(--radius-btn);
    padding: 10px;
    font-family: "SFMono-Regular", Consolas, monospace;
    font-size: 12px;
    overflow-y: auto;
    margin-bottom: 10px;
    line-height: 1.5;
    height: 180px;
  }
  .console-line.out { color: var(--accent); }
  .console-line.out::before { content: "> "; opacity: 0.7; }
  .console-line.in { color: var(--text-muted); }
  .console-line.in::before { content: "< "; opacity: 0.7; }

  /* OVERLAY MOBILE */
  .sidebar-overlay { display: none; }
  @media (max-width: 768px) {
    .sidebar {
      position: fixed; top: 0; left: 0; height: 100vh;
      transform: translateX(-100%); width: 240px !important;
    }
    body.sidebar-collapsed .sidebar { transform: translateX(0); }
    body.sidebar-collapsed .sidebar-overlay {
      display: block; position: fixed; top: 0; left: 0; width: 100vw; height: 100vh;
      background: rgba(0, 0, 0, 0.7); z-index: 9; backdrop-filter: blur(2px);
    }
  }

  .btn-toggle-sidebar {
    background: var(--bg-surface);
    border: 1px solid var(--border);
    color: var(--text-main);
    padding: 6px 10px;
    border-radius: var(--radius-btn);
    cursor: pointer;
  }
</style>
</head>
<body>

<div class="sidebar-overlay" onclick="toggleSidebar()"></div>

<div class="sidebar">
  <div class="sidebar-brand">
    <svg viewBox="0 0 24 24" fill="currentColor"><path d="M19 3H5c-1.1 0-2 .9-2 2v14c0 1.1.9 2 2 2h14c1.1 0 2-.9 2-2V5c0-1.1-.9-2-2-2zm-7 9h-2V7h-2v5H6v2h2v5h2v-5h2v-2z"/></svg>
    <span>CNC CONTROL</span>
  </div>

  <div class="nav-item active" data-page="dashboard" onclick="showPage('dashboard', this)">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M3 12l9-9 9 9M5 10v10h14V10"/></svg>
    <span>Dashboard</span>
  </div>
  <div class="nav-item" data-page="jog" onclick="showPage('jog', this)">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M9 3H5a2 2 0 0 0-2 2v4m6-6h10a2 2 0 0 1 2 2v4M3 15v4a2 2 0 0 0 2 2h4m10-6v4a2 2 0 0 1-2 2h-4"/></svg>
    <span>Jog Control</span>
  </div>
  <div class="nav-item" data-page="files" onclick="showPage('files', this)">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M22 19a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h5l2 3h9a2 2 0 0 1 2 2z"/></svg>
    <span>Files</span>
  </div>
  <div class="nav-item" data-page="console" onclick="showPage('console', this)">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="4 17 10 11 4 5"/><line x1="12" y1="19" x2="20" y2="19"/></svg>
    <span>Console</span>
  </div>
  <div class="nav-item" data-page="settings" onclick="showPage('settings', this)">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9c.26.6.85 1 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg>
    <span>Settings</span>
  </div>

  <!-- Redirection Button to Task Manager / System Monitor -->
  <a href="/system" class="nav-item" style="text-decoration: none;">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="4" y="4" width="16" height="16" rx="2"/><rect x="9" y="9" width="6" height="6"/><line x1="9" y1="1" x2="9" y2="4"/><line x1="15" y1="1" x2="15" y2="4"/><line x1="9" y1="20" x2="9" y2="23"/><line x1="15" y1="20" x2="15" y2="23"/><line x1="20" y1="9" x2="23" y2="9"/><line x1="20" y1="15" x2="23" y2="15"/><line x1="1" y1="9" x2="4" y2="9"/><line x1="1" y1="15" x2="4" y2="15"/></svg>
    <span>System Monitor</span>
  </a>

  <div class="sidebar-status">
    <div class="status-row"><span>SD Card</span><span id="dotSd"><span class="status-dot dot-bad"></span>--</span></div>
    <div class="status-row"><span>USB Drive</span><span id="dotUsb"><span class="status-dot dot-bad"></span>--</span></div>
    <div class="status-row"><span>CNC</span><span id="dotMachine"><span class="status-dot dot-bad"></span>--</span></div>
    <div class="status-row"><span>Wi-Fi</span><span id="dotWifi"><span class="status-dot dot-bad"></span>--</span></div>
    <div class="status-row" style="cursor:pointer;" onclick="showPage('settings', document.querySelector('.nav-item[data-page=settings]'))" title="Open WS2812 LED Settings">
      <span>WS2812 LED</span>
      <span class="led-mini-strip" id="sidebarLedStrip"><span class="led-mini-dot"></span><span class="led-mini-dot"></span><span class="led-mini-dot"></span><span class="led-mini-dot"></span></span>
    </div>
    <button onclick="doRestartEsp32()" style="width:100%; margin-top:10px; padding:7px 10px; font-size:11px;">Restart ESP32</button>
  </div>
</div>

<div class="content">

  <!-- DASHBOARD -->
  <div class="page active" id="page-dashboard">
    <div class="page-header">
      <div class="page-title">
        <button class="btn-toggle-sidebar" onclick="toggleSidebar()">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" width="16" height="16"><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="18" x2="21" y2="18"/></svg>
        </button>
        <span>Dashboard</span>
      </div>
      <div class="header-badges">
        <span class="badge-pill wifi-badge badge-offline wifi-badge-slot">Wi-Fi: --</span>
        <span id="grblStateBadge" class="badge-pill badge-offline">GRBL: --</span>
        <span id="stateBadge">--</span>
      </div>
    </div>

    <div class="grid-dashboard">
      <!-- Left Column: DRO + Integrated Console -->
      <div style="display:flex; flex-direction:column; gap:16px;">
        <div class="card">
          <div class="card-header">
            <span id="coordTitle">Position (WPos · xyz)</span>
            <button onclick="toggleCoordMode()" id="coordToggleBtn" style="padding:3px 8px; font-size:11px;">WPos / MPos</button>
          </div>
          <div class="dro-row">
            <span class="dro-label x" id="droLblX">x</span>
            <div class="dro-value-wrap"><span class="dro-value" id="posX">0.000</span><span class="dro-sub" id="subPosX">MPos: 0.000</span></div>
          </div>
          <div class="dro-row">
            <span class="dro-label y" id="droLblY">y</span>
            <div class="dro-value-wrap"><span class="dro-value" id="posY">0.000</span><span class="dro-sub" id="subPosY">MPos: 0.000</span></div>
          </div>
          <div class="dro-row">
            <span class="dro-label z" id="droLblZ">z</span>
            <div class="dro-value-wrap"><span class="dro-value" id="posZ">0.000</span><span class="dro-sub" id="subPosZ">MPos: 0.000</span></div>
          </div>
        </div>

        <div class="card">
          <div class="card-header">Live Console</div>
          <div class="console-log" id="dashConsoleLog"></div>
          <div style="display:flex; gap:6px;">
            <input type="text" id="dashConsoleInput" placeholder="Command..." style="flex:1; background:var(--bg-surface); border:1px solid var(--border); color:var(--text-main); padding:8px; border-radius:var(--radius-btn); font-family:monospace; font-size:12px;">
            <button class="primary" style="padding:6px 12px;" onclick="sendConsoleCommandFromDash()">Send</button>
          </div>
        </div>
      </div>

      <!-- Center Column: Toolpath Viewer & Job Execution Control -->
      <div style="display:flex; flex-direction:column; gap:16px;">
        <div class="card" id="previewCard" style="display:flex; flex-direction:column; gap:12px;">
          <div class="card-header" style="gap:8px; flex-wrap:wrap;">
            <div style="display:flex; align-items:center; gap:8px; min-width:0;">
              <span id="previewTitle">2D View · Active Job</span>
              <span id="previewFileBadge" style="font-size:11px; color:var(--accent); font-weight:600; text-transform:none; letter-spacing:0; overflow:hidden; text-overflow:ellipsis; white-space:nowrap; max-width:190px;"></span>
            </div>
            <div style="display:flex; align-items:center; gap:6px; flex-wrap:wrap;">
              <button id="previewModeButton" onclick="togglePreviewMode()" style="padding:4px 9px; font-size:11px;">Use 3D browser</button>
              <button id="previewExpandBtn" onclick="toggleExpandPreview()" style="padding:4px 9px; font-size:11px;" title="Expand / collapse viewer">Expand</button>
              <span id="previewHint" style="font-size:10px; color:var(--text-muted); text-transform:none;">Drag: Move | Wheel: Zoom</span>
            </div>
          </div>

          <div class="canvas-container" id="canvasContainer">
            <div class="canvas-legend">
              <div class="legend-item"><div class="legend-line" style="background:#ff9100;"></div><span style="color:#ff9100;">G-Code Path</span></div>
              <div class="legend-item"><span class="legend-dot"></span><span style="color:var(--success);">Tool</span></div>
              <div class="legend-item"><div class="legend-line" style="border-top:2px dashed #38bdf8; height:0;"></div><span id="bedLegendTxt" style="color:#38bdf8;">Bed</span></div>
            </div>
            <div class="canvas-empty" id="canvasEmptyMsg" style="display:none;">No active job loaded</div>
            <canvas id="pathCanvas"></canvas>
            <iframe id="pathCanvas3d" title="3D view of active job"></iframe>
            <div class="canvas-tools">
              <button onclick="resetCanvasView()">Center</button>
              <button onclick="fitAllWithTool()">Fit Tool</button>
              <button onclick="fitToBed()">Bed</button>
              <button onclick="clearCanvasPath()">Clear Path</button>
            </div>
          </div>

          <div class="sim-bar visible" id="simBar">
            <button class="primary" id="simPlayBtn" onclick="toggleSimPlay()">▶ Play</button>
            <button onclick="stepSim(-1)" title="Previous segment">◀</button>
            <input type="range" id="simSlider" min="0" max="0" step="0.01" value="0" oninput="onSimScrub(this.value)">
            <button onclick="stepSim(1)" title="Next segment">▶</button>
            <button id="simSpeedBtn" onclick="cycleSimSpeed()" title="Playback speed">1x</button>
            <button id="simLiveBtn" class="primary" onclick="setSimLive()" title="Return to live tool tracking">Live</button>
            <span class="sim-info" id="simInfo">Live</span>
          </div>
        </div>

        <!-- Job Progress Card -->
        <div class="card">
          <div class="card-header">Job Execution Control</div>
          
          <div class="job-filename" id="filename">No file loaded</div>
          <div class="job-feed">Feedrate: <b id="feed" style="color:#fff;">0</b> mm/min</div>

          <div class="progress-track"><div id="progressBar" class="progress-fill"></div></div>
          <div class="progress-stats">
            <span id="progressText">0 / 0 lines</span>
            <span id="progressPercent">0%</span>
          </div>

          <div class="job-control-buttons">
            <button class="primary" onclick="sendControl('playpause')">
              <svg viewBox="0 0 24 24" fill="currentColor"><path d="M8 5v14l11-7z"/></svg> <span>Start / Pause</span>
            </button>
            <button onclick="sendControl('framing')">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M4 4h16v16H4z"/><path d="M4 12h16M12 4v16"/></svg> <span>Framing</span>
            </button>
            <button class="stop" onclick="sendControl('stop')">
              <svg viewBox="0 0 24 24" fill="currentColor"><path d="M6 6h12v12H6z"/></svg> <span>STOP</span>
            </button>
          </div>

          <div class="sub-panel">
            <div class="ov-group">
              <span class="ov-label" title="GRBL $32 Laser / Spindle Mode">Tool <b id="toolModeVal">$32</b></span>
              <div class="ov-btns">
                <button class="tool-mode-btn" id="btnToolSpindle" onclick="setToolMode('spindle')">Spindle (Motor)</button>
                <button class="tool-mode-btn" id="btnToolLaser" onclick="setToolMode('laser')">Laser</button>
              </div>
            </div>

            <div class="inline-row">
              <label for="framingFeedInput">Framing speed</label>
              <div style="display:flex; align-items:center; gap:6px; flex:1; max-width:170px;">
                <input type="number" id="framingFeedInput" class="jog-feed-input framing-feed-input" min="1" max="50000" step="50" value="2000" title="Framing speed (mm/min)">
                <button onclick="setFramingFeed(document.getElementById('framingFeedInput').value)" style="padding:5px 10px; font-size:11px;">Set</button>
              </div>
            </div>

            <div class="ov-group">
              <span class="ov-label">Feed <b id="ovFeedVal">100%</b></span>
              <div class="ov-btns">
                <button onclick="sendOverride('feed','-10')">-10</button>
                <button onclick="sendOverride('feed','-1')">-1</button>
                <button onclick="sendOverride('feed','reset')">100%</button>
                <button onclick="sendOverride('feed','1')">+1</button>
                <button onclick="sendOverride('feed','10')">+10</button>
              </div>
            </div>

            <div class="ov-group">
              <span class="ov-label" title="Rapid G0 positioning speed">Rapid G0 <b id="ovRapidVal">100%</b></span>
              <div class="ov-btns">
                <button class="ov-rapid-btn" data-rapid="25" onclick="sendOverride('rapid','25')">25%</button>
                <button class="ov-rapid-btn" data-rapid="50" onclick="sendOverride('rapid','50')">50%</button>
                <button class="ov-rapid-btn active" data-rapid="100" onclick="sendOverride('rapid','100')">100%</button>
              </div>
            </div>

            <div class="ov-group">
              <span class="ov-label" title="Laser power / Spindle speed override">Power <b id="ovSpindleVal">100%</b></span>
              <div class="ov-btns">
                <button onclick="sendOverride('spindle','-10')">-10</button>
                <button onclick="sendOverride('spindle','-1')">-1</button>
                <button onclick="sendOverride('spindle','reset')">100%</button>
                <button onclick="sendOverride('spindle','1')">+1</button>
                <button onclick="sendOverride('spindle','10')">+10</button>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- Right Column: Quick Jog + Work Zero Direct Access -->
      <div class="card card-quick-jog">
        <div class="card-header">Quick Jog</div>
        <div class="step-selector">
          <button class="step-btn active" data-step="0.1" onclick="selectStep(0.1, this)">0.1</button>
          <button class="step-btn" data-step="1" onclick="selectStep(1, this)">1</button>
          <button class="step-btn" data-step="10" onclick="selectStep(10, this)">10</button>
        </div>

        <div class="feed-bar">
          <div class="feed-presets">
            <button class="feed-btn" data-feed="200" onclick="setJogFeed(200)">200</button>
            <button class="feed-btn" data-feed="500" onclick="setJogFeed(500)">500</button>
            <button class="feed-btn" data-feed="1000" onclick="setJogFeed(1000)">1000</button>
            <button class="feed-btn" data-feed="2000" onclick="setJogFeed(2000)">2000</button>
          </div>
          <div class="feed-custom">
            <input type="number" id="quickJogFeed" class="jog-feed-input" min="1" max="50000" step="50" value="1000" placeholder="mm/min">
            <button onclick="setJogFeed(document.getElementById('quickJogFeed').value)">Set</button>
          </div>
        </div>

        <div class="jog-matrix">
          <div></div>
          <button class="btn-y" onclick="jog('Y', 1)">Y+</button>
          <div></div>

          <button class="btn-x" onclick="jog('X', -1)">X-</button>
          <button onclick="doHome()">HOME</button>
          <button class="btn-x" onclick="jog('X', 1)">X+</button>

          <div></div>
          <button class="btn-y" onclick="jog('Y', -1)">Y-</button>
          <div></div>
        </div>

        <div class="jog-z-matrix">
          <button class="btn-z" onclick="jog('Z', 1)">Z+</button>
          <button class="btn-z" onclick="jog('Z', -1)">Z-</button>
        </div>

        <div class="jog-action-matrix">
          <button class="btn-unlock" onclick="doUnlock()" style="padding:8px; font-size:12px;">UNLOCK ($X)</button>
          <button class="stop" onclick="doGrblReset()" style="padding:8px; font-size:12px;">RESET GRBL</button>
        </div>

        <div class="card-header" style="margin-top:14px; margin-bottom:8px;">Set Work Zero (WCS)</div>
        <div class="jog-zero-matrix">
          <button class="btn-x" onclick="setZero('X')" style="padding:6px; font-size:12px;">SET X0</button>
          <button class="btn-y" onclick="setZero('Y')" style="padding:6px; font-size:12px;">SET Y0</button>
          <button class="btn-z" onclick="setZero('Z')" style="padding:6px; font-size:12px;">SET Z0</button>
        </div>
        <div class="jog-action-matrix" style="margin-top:8px; margin-bottom:0;">
          <button onclick="goToZero('XY')" style="padding:7px; font-size:12px;">GO X0 Y0</button>
          <button onclick="goToZero('Z')" style="padding:7px; font-size:12px;">GO Z0</button>
        </div>
      </div>
    </div>
  </div>

  <!-- FULL JOG PAGE -->
  <div class="page" id="page-jog">
    <div class="page-header">
      <div class="page-title">
        <button class="btn-toggle-sidebar" onclick="toggleSidebar()">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" width="16" height="16"><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="18" x2="21" y2="18"/></svg>
        </button>
        <span>Jog Control</span>
      </div>
      <div class="header-badges">
        <span class="badge-pill wifi-badge badge-offline wifi-badge-slot">Wi-Fi: --</span>
        <span id="jogGrblStateBadge" class="badge-pill badge-offline">GRBL: --</span>
      </div>
    </div>

    <div class="grid-two-col">
      <div class="card">
        <div class="card-header">Step Distance (mm)</div>
        <div class="step-selector">
          <button class="step-btn active" data-step="0.1" onclick="selectStep(0.1, this)">0.1 mm</button>
          <button class="step-btn" data-step="1" onclick="selectStep(1, this)">1.0 mm</button>
          <button class="step-btn" data-step="10" onclick="selectStep(10, this)">10.0 mm</button>
        </div>

        <div class="card-header" style="margin-bottom:8px;">Jog Speed (mm/min)</div>
        <div class="feed-bar">
          <div class="feed-presets">
            <button class="feed-btn" data-feed="200" onclick="setJogFeed(200)">200</button>
            <button class="feed-btn" data-feed="500" onclick="setJogFeed(500)">500</button>
            <button class="feed-btn" data-feed="1000" onclick="setJogFeed(1000)">1000</button>
            <button class="feed-btn" data-feed="2000" onclick="setJogFeed(2000)">2000</button>
          </div>
          <div class="feed-custom">
            <input type="number" id="fullJogFeed" class="jog-feed-input" min="1" max="50000" step="50" value="1000" placeholder="mm/min">
            <button onclick="setJogFeed(document.getElementById('fullJogFeed').value)">Set</button>
          </div>
        </div>

        <div class="jog-matrix">
          <div></div>
          <button class="btn-y" onclick="jog('Y', 1)">Y+</button>
          <div></div>

          <button class="btn-x" onclick="jog('X', -1)">X-</button>
          <button onclick="doHome()">HOME</button>
          <button class="btn-x" onclick="jog('X', 1)">X+</button>

          <div></div>
          <button class="btn-y" onclick="jog('Y', -1)">Y-</button>
          <div></div>
        </div>

        <div class="jog-z-matrix">
          <button class="btn-z" onclick="jog('Z', 1)">Z+</button>
          <button class="btn-z" onclick="jog('Z', -1)">Z-</button>
        </div>

        <div class="jog-action-matrix" style="margin-bottom:0;">
          <button class="btn-unlock" onclick="doUnlock()">UNLOCK ($X)</button>
          <button class="stop" onclick="doGrblReset()">RESET GRBL (0x18)</button>
        </div>
      </div>

      <div class="card">
        <div class="card-header">Work Zero Controls</div>
        <div class="jog-zero-matrix" style="grid-template-columns: 1fr 1fr; gap:8px;">
          <button class="btn-x" onclick="setZero('X')">SET X0</button>
          <button class="btn-y" onclick="setZero('Y')">SET Y0</button>
          <button class="btn-z" onclick="setZero('Z')">SET Z0</button>
          <button onclick="setZero('ALL')">SET ALL ZERO</button>
        </div>

        <div class="jog-action-matrix" style="margin-top:10px; margin-bottom:0;">
          <button onclick="goToZero('XY')">GO X0 Y0</button>
          <button onclick="goToZero('Z')">GO Z0</button>
        </div>

        <button class="primary" style="width:100%; padding: 14px; margin-top: 14px;" onclick="probeZ()">Z-AXIS PROBE</button>
      </div>
    </div>
  </div>

  <!-- FILES PAGE -->
  <div class="page" id="page-files">
    <div class="page-header">
      <div class="page-title">
        <button class="btn-toggle-sidebar" onclick="toggleSidebar()">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" width="16" height="16"><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="18" x2="21" y2="18"/></svg>
        </button>
        <span>File Explorer</span>
      </div>
      <div class="header-badges">
        <span class="badge-pill wifi-badge badge-offline wifi-badge-slot">Wi-Fi: --</span>
      </div>
    </div>

    <div class="card file-layout">
      <div>
        <div class="source-tabs">
          <button class="source-tab active" id="tabSd" onclick="selectSource('sd')">SD Card</button>
          <button class="source-tab" id="tabUsb" onclick="selectSource('usb')">USB Memory</button>
        </div>

        <div id="breadcrumb" class="breadcrumb">/</div>
        <div id="fileList" class="file-list"></div>
      </div>

      <div style="display:flex; flex-direction:column; gap:16px;">
        <div>
          <div class="card-header">Actions</div>
          <button style="width:100%" onclick="createFolder()">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><line x1="12" y1="5" x2="12" y2="19"/><line x1="5" y1="12" x2="19" y2="12"/></svg> <span>Create Folder</span>
          </button>
        </div>

        <form id="uploadForm" class="upload-area">
          <div class="card-header" style="margin:0;">Upload G-Code File</div>
          <input type="file" id="fileInput" name="file" accept=".nc,.gcode,.ngc,.tap">
          <button type="submit" class="primary">
            <svg viewBox="0 0 24 24" fill="currentColor" style="width:16px;height:16px;"><path d="M9 16h6v-6h4l-7-7-7 7h4v6zm-4 2h14v2H5v-2z"/></svg> <span>Upload File</span>
          </button>
        </form>
      </div>
    </div>
  </div>

  <!-- CONSOLE PAGE -->
  <div class="page" id="page-console">
    <div class="page-header">
      <div class="page-title">
        <button class="btn-toggle-sidebar" onclick="toggleSidebar()">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" width="16" height="16"><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="18" x2="21" y2="18"/></svg>
        </button>
        <span>G-Code Console</span>
      </div>
      <div class="header-badges">
        <span class="badge-pill wifi-badge badge-offline wifi-badge-slot">Wi-Fi: --</span>
      </div>
    </div>

    <div class="card console-wrapper">
      <div class="console-log" id="consoleLog" style="height: calc(100vh - 220px);"></div>

      <div style="display:flex; gap:10px;">
        <input type="text" id="consoleInput" placeholder="Command..." style="flex:1; background:var(--bg-surface); border:1px solid var(--border); color:var(--text-main); padding:12px; border-radius:var(--radius-btn); font-family:monospace;">
        <button class="primary" onclick="sendConsoleCommand()">Send Command</button>
      </div>
    </div>
  </div>

  <!-- SETTINGS PAGE -->
  <div class="page" id="page-settings">
    <div class="page-header">
      <div class="page-title">
        <button class="btn-toggle-sidebar" onclick="toggleSidebar()">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" width="16" height="16"><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="18" x2="21" y2="18"/></svg>
        </button>
        <span>Controller Settings</span>
      </div>
      <div class="header-badges">
        <span class="badge-pill wifi-badge badge-offline wifi-badge-slot">Wi-Fi: --</span>
      </div>
    </div>

    <div class="grid-two-col">
      <div class="card">
        <div class="card-header">
          <span>WS2812 Status LED (GPIO 33)</span>
          <span id="ledSimBadge" class="badge-pill badge-idle" style="font-size:10px; padding:3px 8px;">LIVE ESP32</span>
        </div>
        <div style="display:flex; flex-direction:column; gap:12px;">
          <div class="led-preview-box">
            <div class="led-strip-row">
              <div class="led-node"><div class="led-bulb" id="ledBulb0"></div><div class="led-node-title">LED 1</div><div class="led-node-sub" id="ledSub0">CNC / GRBL</div></div>
              <div class="led-node"><div class="led-bulb" id="ledBulb1"></div><div class="led-node-title">LED 2</div><div class="led-node-sub" id="ledSub1">Wi-Fi</div></div>
              <div class="led-node"><div class="led-bulb" id="ledBulb2"></div><div class="led-node-title">LED 3</div><div class="led-node-sub" id="ledSub2">SD Card</div></div>
              <div class="led-node"><div class="led-bulb" id="ledBulb3"></div><div class="led-node-title">LED 4</div><div class="led-node-sub" id="ledSub3">Tool ($32)</div></div>
            </div>
            <div style="display:flex; flex-direction:column; gap:6px; border-top:1px solid var(--border); padding-top:8px;">
              <div style="display:flex; justify-content:space-between; align-items:center; font-size:11px; color:var(--text-muted);">
                <span>Interactive State Test</span>
                <span id="ledActiveSummary" style="color:var(--accent); font-family:monospace;">--</span>
              </div>
              <div class="led-sim-pills" id="ledSimPills">
                <button class="led-sim-btn active" data-sim="live" onclick="setLedPreviewScenario('live', this)">Live ESP32</button>
                <button class="led-sim-btn" data-sim="idle" onclick="setLedPreviewScenario('idle', this)">Idle</button>
                <button class="led-sim-btn" data-sim="running" onclick="setLedPreviewScenario('running', this)">Running</button>
                <button class="led-sim-btn" data-sim="paused" onclick="setLedPreviewScenario('paused', this)">Hold / Pause</button>
                <button class="led-sim-btn" data-sim="home" onclick="setLedPreviewScenario('home', this)">Homing</button>
                <button class="led-sim-btn" data-sim="framing" onclick="setLedPreviewScenario('framing', this)">Framing</button>
                <button class="led-sim-btn" data-sim="completed" onclick="setLedPreviewScenario('completed', this)">Completed</button>
                <button class="led-sim-btn" data-sim="alarm" onclick="setLedPreviewScenario('alarm', this)">ALARM</button>
                <button class="led-sim-btn" data-sim="ota" onclick="setLedPreviewScenario('ota', this)">OTA</button>
              </div>
              <label style="display:flex; align-items:center; gap:6px; font-size:11px; color:var(--text-muted); cursor:pointer; margin-top:2px;">
                <input type="checkbox" id="ledHardwareMirror" onchange="onLedHardwareMirrorToggle()" style="accent-color:var(--accent); cursor:pointer;">
                <span>Also play test pattern on real WS2812 LEDs (10s, no motor motion)</span>
              </label>
              <div id="ledSimPctWrap" style="display:none; align-items:center; gap:8px; font-size:11px; color:var(--text-muted); margin-top:2px;">
                <span>Job %:</span>
                <input type="range" id="ledSimPct" min="0" max="100" value="65" oninput="document.getElementById('ledSimPctVal').innerText=this.value+'%'; sendLedHardwarePreviewIfEnabled();" style="flex:1; accent-color:var(--accent); cursor:pointer;">
                <b id="ledSimPctVal" style="color:var(--accent); min-width:34px;">65%</b>
              </div>
            </div>
          </div>

          <div style="display:flex; flex-direction:column; gap:6px;">
            <label for="ledModeSelect" style="font-size:12px; color:var(--text-muted); font-weight:600;">Display Mode</label>
            <select id="ledModeSelect" onchange="saveLedSettings()" style="background:var(--bg-surface); color:var(--text-main); border:1px solid var(--border); border-radius:var(--radius-btn); padding:10px 12px; font-size:13px;">
              <option value="0">Off</option>
              <option value="1" selected>Smart (4 Channels Idle + Progress Bar)</option>
              <option value="2">4 Subsystems (Always 4 Channels)</option>
              <option value="3">Unified Beacon (All 4 LEDs Same Status)</option>
              <option value="4">Work Light (Warm White Illumination)</option>
            </select>
          </div>
          <div style="display:flex; flex-direction:column; gap:6px;">
            <div style="display:flex; justify-content:space-between; align-items:center; font-size:12px;">
              <span style="color:var(--text-muted); font-weight:600;">Brightness</span>
              <b id="ledSidePct" style="color:var(--accent); font-size:14px;">25%</b>
            </div>
            <input type="range" id="ledBrightSlider" min="0" max="100" value="25" oninput="document.getElementById('ledSidePct').innerText=this.value+'%'" onchange="saveLedSettings()" style="width:100%; accent-color:var(--accent); cursor:pointer;">
          </div>
        </div>
      </div>

      <div class="card">
        <div class="card-header">Motion &amp; Controller</div>
        <div style="display:flex; flex-direction:column; gap:12px;">
          <div style="display:flex; flex-direction:column; gap:6px;">
            <span style="font-size:12px; color:var(--text-muted); font-weight:600;">Active Tool Mode ($32)</span>
            <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px;">
              <button class="tool-mode-btn" id="btnSetToolSpindle" onclick="setToolMode('spindle')">Spindle / Motor ($32=0)</button>
              <button class="tool-mode-btn" id="btnSetToolLaser" onclick="setToolMode('laser')">Laser ($32=1)</button>
            </div>
            <select id="settingsToolProfile" onchange="selectToolProfile(this.value)" style="background:var(--bg-surface); color:var(--text-main); border:1px solid var(--border); border-radius:var(--radius-btn); padding:8px 10px; font-size:12px; margin-top:2px;">
              <option value="-1">No saved profile selected (Direct $32)</option>
            </select>
          </div>
          <div style="display:flex; flex-direction:column; gap:6px;">
            <label for="settingsJogFeed" style="font-size:12px; color:var(--text-muted); font-weight:600;">Default Jog Speed (mm/min)</label>
            <div style="display:flex; gap:8px;">
              <input type="number" id="settingsJogFeed" class="jog-feed-input" min="1" max="50000" step="50" value="1000" style="flex:1; background:var(--bg-surface); border:1px solid var(--border); color:var(--text-main); padding:8px 10px; border-radius:var(--radius-btn);">
              <button class="primary" onclick="setJogFeed(document.getElementById('settingsJogFeed').value)">Save</button>
            </div>
          </div>
          <div style="display:flex; flex-direction:column; gap:6px;">
            <label for="settingsFramingFeed" style="font-size:12px; color:var(--text-muted); font-weight:600;">Framing Speed (mm/min)</label>
            <div style="display:flex; gap:8px;">
              <input type="number" id="settingsFramingFeed" class="jog-feed-input framing-feed-input" min="1" max="50000" step="50" value="2000" style="flex:1; background:var(--bg-surface); border:1px solid var(--border); color:var(--text-main); padding:8px 10px; border-radius:var(--radius-btn);">
              <button class="primary" onclick="setFramingFeed(document.getElementById('settingsFramingFeed').value)">Save</button>
            </div>
          </div>
          <div style="display:flex; flex-direction:column; gap:6px;">
            <label for="settingsHostname" style="font-size:12px; color:var(--text-muted); font-weight:600;">Router Hostname &amp; mDNS (.local)</label>
            <div style="display:flex; gap:8px;">
              <input type="text" id="settingsHostname" maxlength="32" value="CNC-Machine" style="flex:1; background:var(--bg-surface); border:1px solid var(--border); color:var(--text-main); padding:8px 10px; border-radius:var(--radius-btn); font-family:monospace;">
              <button class="primary" onclick="saveHostname()">Save</button>
            </div>
            <span style="font-size:11px; color:var(--text-muted);">mDNS: <b id="settingsMdnsHost" style="color:var(--accent);">cnc-machine.local</b> (restart ESP32 to refresh router DHCP lease)</span>
          </div>
          <div style="display:flex; gap:8px; margin-top:4px; flex-wrap:wrap;">
            <a href="/system" style="text-decoration:none; flex:1;"><button style="width:100%;">Open System Monitor / OTA</button></a>
            <button class="stop" onclick="doRestartEsp32()" style="flex:1;">Restart ESP32</button>
          </div>
        </div>
      </div>
    </div>

    <div class="card" style="margin-top:16px;">
      <div class="card-header">WS2812 LED Reference Guide (Modes &amp; Colors)</div>
      <div class="led-ref-grid">
        <div class="led-ref-list">
          <div class="led-ref-item"><b>0 · Off</b> — Disables all 4 LEDs (including Alarm strobe).</div>
          <div class="led-ref-item"><b>1 · Smart (Panel + Bar)</b> — Shows 4 subsystem channels in idle; turns into a <b>4-segment job progress bar</b> (0–25–50–75–100%) during Running/Paused. Also runs Homing, Framing, Completed, and OTA animations.</div>
          <div class="led-ref-item"><b>2 · 4 Subsystems</b> — Always shows 4 individual hardware channels (SD flickers cyan when reading a job). Keeps Alarm &amp; OTA overrides.</div>
          <div class="led-ref-item"><b>3 · Unified Beacon</b> — All 4 LEDs mirror one overall machine status (green idle, running wave, amber hold blink, blue offline breath, plus Homing/Framing/Completed/OTA).</div>
          <div class="led-ref-item"><b>4 · Work Light</b> — Warm white illumination (<span class="led-swatch" style="background:#ffe1b9;"></span>) scaled by brightness for workspace lighting (Alarm strobe still overrides).</div>
        </div>
        <div class="led-ref-list">
          <div class="led-ref-item">
            <b>4 Subsystem Channels (Idle Smart / 4 Subsystems):</b><br>
            <b>LED 1 · CNC/GRBL:</b> <span class="led-swatch" style="background:#00b400;"></span>Idle · <span class="led-swatch" style="background:#00eb00;"></span>Run pulse · <span class="led-swatch" style="background:#e67d00;"></span>Hold blink · <span class="led-swatch" style="background:#00c3f0;"></span>Home · <span class="led-swatch" style="background:#0033dd;"></span>Offline<br>
            <b>LED 2 · Wi-Fi:</b> <span class="led-swatch" style="background:#00b400;"></span>Good (≥-68 dBm) · <span class="led-swatch" style="background:#dc9100;"></span>Fair · <span class="led-swatch" style="background:#e63200;"></span>Weak/Off · <span class="led-swatch" style="background:#008ce6;"></span>AP<br>
            <b>LED 3 · SD Card:</b> <span class="led-swatch" style="background:#00b400;"></span>Ready · <span class="led-swatch" style="background:#00d28c;"></span>Reading job · <span class="led-swatch" style="background:#d20000;"></span>Missing<br>
            <b>LED 4 · Tool ($32):</b> <span class="led-swatch" style="background:#eb4100;"></span>Laser ($32=1) · <span class="led-swatch" style="background:#5aafeb;"></span>Spindle ($32=0)
          </div>
          <div class="led-ref-item">
            <b>Priority Animations (Override Normal Mode):</b><br>
            <span class="led-swatch" style="background:#ff0000;"></span><b>Red Strobe:</b> ALARM or Job Error (all modes except Off)<br>
            <span class="led-swatch" style="background:#be00eb;"></span><b>Purple Scanner:</b> OTA firmware/SPIFFS update (except Work Light/Off)<br>
            <span class="led-swatch" style="background:#00c3f0;"></span><b>Cyan Scanner:</b> Homing ($H) · <span class="led-swatch" style="background:#afdc00;"></span><b>Lime Scanner:</b> Framing<br>
            <span class="led-swatch" style="background:#00ffaa;"></span><b>Emerald Wave (3s):</b> Job Completed
          </div>
        </div>
      </div>
    </div>
  </div>

</div>

<div class="preview-modal" id="inspect3dModal">
  <div class="preview-modal-bar">
    <div style="display:flex; align-items:center; gap:10px; min-width:0;">
      <span style="font-weight:700; color:var(--accent);">3D Preview (Read-Only)</span>
      <span id="inspect3dTitle" style="font-family:monospace; font-size:12px; color:var(--text-main); overflow:hidden; text-overflow:ellipsis; white-space:nowrap;"></span>
    </div>
    <div style="display:flex; align-items:center; gap:8px;">
      <button class="primary" id="inspect3dLoadBtn" onclick="loadFromInspectModal()" style="padding:6px 12px; font-size:12px;">Load to Dashboard</button>
      <button onclick="closeInspect3D()" style="padding:6px 12px; font-size:12px;">Close</button>
    </div>
  </div>
  <iframe id="inspect3dFrame" title="3D Inspect Viewer"></iframe>
</div>

<script>
const iconFolder = `<svg viewBox="0 0 24 24" width="16" height="16" fill="currentColor"><path d="M10 4H4c-1.1 0-1.99.9-1.99 2L2 18c0 1.1.9 2 2 2h16c1.1 0 2-.9 2-2V8c0-1.1-.9-2-2-2h-8l-2-2z"/></svg>`;
const iconFile   = `<svg viewBox="0 0 24 24" width="16" height="16" fill="currentColor"><path d="M14 2H6c-1.1 0-1.99.9-1.99 2L4 20c0 1.1.89 2 1.99 2H18c1.1 0 2-.9 2-2V8l-6-6zm2 16H8v-2h8v2zm0-4H8v-2h8v2zm-3-5V3.5L18.5 9H13z"/></svg>`;
const iconUp     = `<svg viewBox="0 0 24 24" width="16" height="16" fill="none" stroke="currentColor" stroke-width="2"><path d="M12 19V5M5 12l7-7 7 7"/></svg>`;
const iconEdit   = `<svg viewBox="0 0 24 24" width="14" height="14" fill="none" stroke="currentColor" stroke-width="2"><path d="M11 4H4a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2v-7"/><path d="M18.5 2.5a2.121 2.121 0 0 1 3 3L12 15l-4 1 1-4 9.5-9.5z"/></svg>`;
const iconTrash  = `<svg viewBox="0 0 24 24" width="14" height="14" fill="none" stroke="currentColor" stroke-width="2"><polyline points="3 6 5 6 21 6"/><path d="M19 6v14a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2V6m3 0V4a2 2 0 0 1 2-2h4a2 2 0 0 1 2 2v2"/></svg>`;
const iconLoad   = `<svg viewBox="0 0 24 24" width="14" height="14" fill="none" stroke="currentColor" stroke-width="2"><path d="M15 3h4a2 2 0 0 1 2 2v14a2 2 0 0 1-2 2h-4"/><polyline points="10 17 15 12 10 7"/><line x1="15" y1="12" x2="3" y2="12"/></svg>`;

let currentPath = '/';
let currentSource = 'sd';
let jogStep = 0.1;

// CANVAS TOOLPATH SYSTEM
const canvasContainer = document.getElementById('canvasContainer');
const canvas = document.getElementById('pathCanvas');
const ctx = canvas.getContext('2d');
const canvas3d = document.getElementById('pathCanvas3d');
let previewMode = 'esp32';
let browserViewerLoaded = false;
let inspectTarget = null;

let staticPath = null; // {minX, minY, maxX, maxY, cut:[], rapid:[], moves:[], moveCount}
let machineBed = null; // {w, h, d, minX, maxX, minY, maxY, minZ, maxZ}
let currentPos = { x: 0, y: 0 };
let userPanned = false;
let liveJobLine = 0;
let liveJobTotal = 0;
let liveJobActive = false;
let simActive = false;
let simPlaying = false;
let simPos = 0;
let simSpeedIdx = 0;
const SIM_SPEEDS = [1, 3, 10, 30];
let simRafId = 0;
let simLastTs = 0;
let canvasScale = 2; // base px per mm
let zoomLevel = 1.0;
let panX = 0;
let panY = 0;
let isDragging = false;
let startX = 0;
let startY = 0;
let lastLoadedFilename = '';

function parseGcode2D(text) {
  const cut = [], rapid = [], moves = [];
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  const st = { x: 0, y: 0, abs: true, unit: 1, motion: 0 };
  const addBounds = (x, y) => {
    minX = Math.min(minX, x); minY = Math.min(minY, y);
    maxX = Math.max(maxX, x); maxY = Math.max(maxY, y);
  };
  const lines = text.split(/\r?\n/);
  let lineNum = 0;
  for (const rawLine of lines) {
    lineNum++;
    const line = rawLine.replace(/;.*$/, '').replace(/\([^)]*\)/g, '');
    if (!line.trim()) continue;
    const w = {};
    const re = /([A-Za-z])\s*([-+]?(?:\d*\.\d+|\d+\.?)(?:[eE][-+]?\d+)?)/g;
    let m;
    while ((m = re.exec(line))) (w[m[1].toUpperCase()] ??= []).push(+m[2]);
    let nonWork = false;
    if (w.G) for (const raw of w.G) {
      const g = Math.round(raw);
      if (Math.abs(raw - g) > 0.05) continue;
      if (g === 90) st.abs = true;
      else if (g === 91) st.abs = false;
      else if (g === 20) st.unit = 25.4;
      else if (g === 21) st.unit = 1;
      else if (g === 0 || g === 1 || g === 2 || g === 3) st.motion = g;
      else if (g === 28 || g === 30 || g === 53) nonWork = true;
    }
    if (nonWork) continue;
    const hasMove = !!(w.X || w.Y || w.Z);
    const isArc = (st.motion === 2 || st.motion === 3) && !!(w.I || w.J || w.R);
    if (!hasMove && !isArc) continue;
    const ax = st.x, ay = st.y;
    const bx = w.X ? (st.abs ? w.X.at(-1) * st.unit : ax + w.X.at(-1) * st.unit) : ax;
    const by = w.Y ? (st.abs ? w.Y.at(-1) * st.unit : ay + w.Y.at(-1) * st.unit) : ay;
    const isRapid = st.motion === 0 ? 1 : 0;
    const out = isRapid ? rapid : cut;
    const pushSeg = (x0, y0, x1, y1) => {
      out.push(x0, y0, x1, y1);
      moves.push(x0, y0, x1, y1, isRapid, lineNum, st.motion);
      addBounds(x0, y0); addBounds(x1, y1);
    };
    if (isArc) {
      let cx = ax, cy = ay, valid = false;
      if (w.I || w.J) {
        cx = ax + (w.I ? w.I.at(-1) : 0) * st.unit;
        cy = ay + (w.J ? w.J.at(-1) : 0) * st.unit;
        valid = true;
      } else if (w.R) {
        const rv = w.R.at(-1) * st.unit, dx = bx - ax, dy = by - ay, d2 = dx * dx + dy * dy, rAbs = Math.abs(rv);
        if (d2 > 1e-9 && 4 * rAbs * rAbs >= d2) {
          const q = Math.sqrt(d2), h = Math.sqrt(Math.max(0, rAbs * rAbs - d2 / 4));
          const s = (rv > 0 ? 1 : -1) * (st.motion === 3 ? 1 : -1);
          cx = (ax + bx) / 2 + s * h * (-dy / q);
          cy = (ay + by) / 2 + s * h * (dx / q);
          valid = true;
        }
      }
      if (valid) {
        const r = Math.hypot(ax - cx, ay - cy), sa = Math.atan2(ay - cy, ax - cx), ea = Math.atan2(by - cy, bx - cx);
        const sameXY = Math.hypot(bx - ax, by - ay) < 1e-4;
        let d = sameXY ? (st.motion === 2 ? -Math.PI * 2 : Math.PI * 2) : (ea - sa);
        if (!sameXY) {
          if (st.motion === 2 && d >= 0) d -= Math.PI * 2;
          if (st.motion === 3 && d <= 0) d += Math.PI * 2;
        }
        const steps = Math.min(90, Math.max(2, Math.ceil(Math.abs(d) / (Math.PI / 18))));
        let px = ax, py = ay;
        for (let i = 1; i <= steps; i++) {
          const a = sa + d * (i / steps);
          const qx = cx + r * Math.cos(a), qy = cy + r * Math.sin(a);
          pushSeg(px, py, qx, qy);
          px = qx; py = qy;
        }
      } else {
        pushSeg(ax, ay, bx, by);
      }
    } else if (ax !== bx || ay !== by) {
      pushSeg(ax, ay, bx, by);
    }
    st.x = bx; st.y = by;
  }
  return isFinite(minX) ? { minX, minY, maxX, maxY, cut, rapid, moves, moveCount: moves.length / 7 } : null;
}

function fitCanvasToPath(includeTool = false, mode = 'auto') {
  if (!canvas.width || !canvas.height) return;
  let minX = 0, maxX = 0, minY = 0, maxY = 0;
  if (mode === 'bed' && machineBed) {
    minX = machineBed.minX; maxX = machineBed.maxX;
    minY = machineBed.minY; maxY = machineBed.maxY;
  } else if (staticPath) {
    minX = staticPath.minX ?? 0; maxX = staticPath.maxX ?? 0;
    minY = staticPath.minY ?? 0; maxY = staticPath.maxY ?? 0;
  } else if (machineBed) {
    minX = machineBed.minX; maxX = machineBed.maxX;
    minY = machineBed.minY; maxY = machineBed.maxY;
  }
  if (includeTool) {
    minX = Math.min(minX, currentPos.x, 0);
    maxX = Math.max(maxX, currentPos.x, 0);
    minY = Math.min(minY, currentPos.y, 0);
    maxY = Math.max(maxY, currentPos.y, 0);
  }
  const spanX = Math.max(10, maxX - minX);
  const spanY = Math.max(10, maxY - minY);
  canvasScale = Math.min((canvas.width * 0.84) / spanX, (canvas.height * 0.84) / spanY);
  zoomLevel = 1.0;
  const midX = (minX + maxX) / 2;
  const midY = (minY + maxY) / 2;
  panX = -midX * canvasScale;
  panY = midY * canvasScale;
}

function fitAllWithTool() {
  if (previewMode === 'browser') return;
  userPanned = false;
  fitCanvasToPath(true);
  drawToolpath();
}

function fitToBed() {
  if (previewMode === 'browser' || !machineBed) return;
  userPanned = false;
  fitCanvasToPath(false, 'bed');
  drawToolpath();
}

async function loadPreview() {
  const emptyEl = document.getElementById('canvasEmptyMsg');
  const badgeEl = document.getElementById('previewFileBadge');
  try {
    const activeRes = await fetch('/api/active-file', { cache: 'no-store' });
    if (activeRes.ok) {
      const targetJob = await activeRes.json();
      if (targetJob && targetJob.path) {
        if (badgeEl) badgeEl.textContent = targetJob.path.split('/').pop();
        const fileRes = await fetch('/api/file?name=' + encodeURIComponent(targetJob.path) + '&source=' + encodeURIComponent(targetJob.source || 'sd'), { cache: 'no-store' });
        if (fileRes.ok) {
          const gcodeText = await fileRes.text();
          staticPath = parseGcode2D(gcodeText);
          resetSimForPath();
          if (emptyEl) emptyEl.style.display = 'none';
          fitCanvasToPath(false);
          drawToolpath();
          return;
        }
      }
    }
    staticPath = null;
    resetSimForPath();
    if (badgeEl) badgeEl.textContent = machineBed ? `No file · Bed ${Math.round(machineBed.w)}×${Math.round(machineBed.h)} mm` : '';
    if (emptyEl) {
      if (previewMode === 'esp32' && !machineBed) {
        emptyEl.textContent = 'No active job loaded · Select a file in Files';
        emptyEl.style.display = 'flex';
      } else {
        emptyEl.style.display = 'none';
      }
    }
    fitCanvasToPath(false);
    drawToolpath();
  } catch (e) { console.error("Preview error:", e); }
}

function resizeCanvas() {
  if (!canvas || !canvasContainer) return;
  canvas.width = canvasContainer.clientWidth;
  canvas.height = canvasContainer.clientHeight;
  fitCanvasToPath();
  drawToolpath();
}

function resetCanvasView() {
  if (previewMode === 'browser') return;
  userPanned = false;
  fitCanvasToPath();
  drawToolpath();
}

function clearCanvasPath() {
  if (previewMode === 'browser') return;
  staticPath = null;
  drawToolpath();
}

function setPreviewMode(mode) {
  previewMode = mode;
  const browserMode = mode === 'browser';
  const emptyEl = document.getElementById('canvasEmptyMsg');
  const simBar = document.getElementById('simBar');
  canvas.style.display = browserMode ? 'none' : 'block';
  canvas3d.style.display = browserMode ? 'block' : 'none';
  document.querySelector('.canvas-legend').style.display = browserMode ? 'none' : 'flex';
  document.querySelector('.canvas-tools').style.display = browserMode ? 'none' : 'flex';
  if (simBar) simBar.classList.toggle('visible', !browserMode);
  if (browserMode) stopSimPlay();
  document.getElementById('previewTitle').textContent = browserMode ? '3D View · Active Job' : '2D View · Active Job';
  document.getElementById('previewModeButton').textContent = browserMode ? 'Use 2D ESP32' : 'Use 3D browser';
  document.getElementById('previewHint').textContent = browserMode ? 'Drag: orbit · Wheel: zoom' : 'Drag: Move | Wheel: Zoom';
  if (browserMode) {
    if (!browserViewerLoaded) loadActiveBrowser3DFile();
  } else {
    if (emptyEl) emptyEl.style.display = staticPath ? 'none' : 'flex';
    resizeCanvas();
  }
}

function togglePreviewMode() {
  setPreviewMode(previewMode === 'esp32' ? 'browser' : 'esp32');
}

function toggleExpandPreview() {
  const card = document.getElementById('previewCard');
  const btn = document.getElementById('previewExpandBtn');
  if (!card || !btn) return;
  const expanded = card.classList.toggle('preview-expanded');
  btn.textContent = expanded ? 'Collapse' : 'Expand';
  if (!expanded) stopSimPlay();
  if (previewMode === 'esp32') setTimeout(resizeCanvas, 30);
}

function resetSimForPath() {
  stopSimPlay();
  simActive = false;
  simPos = 0;
  const slider = document.getElementById('simSlider');
  if (slider) {
    slider.max = staticPath ? staticPath.moveCount : 0;
    slider.value = 0;
  }
  updateSimUI();
}

function stopSimPlay() {
  simPlaying = false;
  if (simRafId) { cancelAnimationFrame(simRafId); simRafId = 0; }
  const btn = document.getElementById('simPlayBtn');
  if (btn) btn.textContent = '▶ Play';
}

function toggleSimPlay() {
  if (!staticPath || !staticPath.moveCount) return;
  if (simPlaying) { stopSimPlay(); return; }
  if (!simActive || simPos >= staticPath.moveCount) simPos = 0;
  simActive = true;
  simPlaying = true;
  simLastTs = 0;
  document.getElementById('simPlayBtn').textContent = '❚❚ Pause';
  updateSimUI();
  simRafId = requestAnimationFrame(simTick);
}

function simTick(ts) {
  if (!simPlaying || !staticPath || !staticPath.moveCount) return;
  if (!simLastTs) simLastTs = ts;
  const dt = Math.min(0.1, (ts - simLastTs) / 1000);
  simLastTs = ts;
  const mult = SIM_SPEEDS[simSpeedIdx];
  const baseSegPerSec = Math.max(8, staticPath.moveCount / 22);
  simPos += dt * baseSegPerSec * mult;
  if (simPos >= staticPath.moveCount) {
    simPos = staticPath.moveCount;
    stopSimPlay();
  }
  const slider = document.getElementById('simSlider');
  if (slider) slider.value = simPos;
  updateSimUI();
  drawToolpath();
  if (simPlaying) simRafId = requestAnimationFrame(simTick);
}

function onSimScrub(val) {
  if (!staticPath || !staticPath.moveCount) return;
  stopSimPlay();
  simActive = true;
  simPos = Math.max(0, Math.min(staticPath.moveCount, Number(val) || 0));
  updateSimUI();
  drawToolpath();
}

function stepSim(delta) {
  if (!staticPath || !staticPath.moveCount) return;
  stopSimPlay();
  simActive = true;
  const base = Math.floor(simPos);
  simPos = Math.max(0, Math.min(staticPath.moveCount, base + delta));
  const slider = document.getElementById('simSlider');
  if (slider) slider.value = simPos;
  updateSimUI();
  drawToolpath();
}

function cycleSimSpeed() {
  simSpeedIdx = (simSpeedIdx + 1) % SIM_SPEEDS.length;
  document.getElementById('simSpeedBtn').textContent = SIM_SPEEDS[simSpeedIdx] + 'x';
}

function setSimLive() {
  stopSimPlay();
  simActive = false;
  updateSimUI();
  drawToolpath();
}

function getSimHead() {
  if (!staticPath || !staticPath.moveCount) return null;
  const n = staticPath.moveCount;
  const clamped = Math.max(0, Math.min(n, simPos));
  const idx = (clamped >= n) ? (n - 1) : Math.floor(clamped);
  const frac = (clamped >= n) ? 1 : (clamped - idx);
  const m = staticPath.moves;
  const base = idx * 7;
  const ax = m[base], ay = m[base + 1], bx = m[base + 2], by = m[base + 3];
  return {
    idx, frac, atEnd: clamped >= n,
    x: ax + (bx - ax) * frac,
    y: ay + (by - ay) * frac,
    isRapid: m[base + 4] === 1,
    line: m[base + 5],
    motion: m[base + 6]
  };
}

function updateSimUI() {
  const liveBtn = document.getElementById('simLiveBtn');
  const info = document.getElementById('simInfo');
  if (!info || !liveBtn) return;
  liveBtn.classList.toggle('primary', !simActive);
  if (!staticPath || !staticPath.moveCount) {
    info.textContent = 'No path';
    return;
  }
  if (simActive) {
    const h = getSimHead();
    const pct = Math.round((simPos / staticPath.moveCount) * 100);
    info.textContent = `Sim ${pct}% · L${h.line} · G${h.motion} · X${h.x.toFixed(1)} Y${h.y.toFixed(1)}`;
  } else if (liveJobActive && liveJobTotal > 0) {
    const pct = Math.round((liveJobLine / liveJobTotal) * 100);
    info.textContent = `Live · L${liveJobLine}/${liveJobTotal} (${pct}%)`;
  } else {
    info.textContent = `Live · X${currentPos.x.toFixed(1)} Y${currentPos.y.toFixed(1)}`;
  }
}

function setBrowser3DFile(path, source = currentSource) {
  canvas3d.src = '/viewer.html?v=8&embed=1&name=' + encodeURIComponent(path) + '&source=' + encodeURIComponent(source);
  browserViewerLoaded = true;
}

async function loadActiveBrowser3DFile() {
  const emptyEl = document.getElementById('canvasEmptyMsg');
  const badgeEl = document.getElementById('previewFileBadge');
  try {
    const response = await fetch('/api/active-file', { cache: 'no-store' });
    if (response.ok) {
      const job = await response.json();
      if (job && job.path) {
        if (badgeEl) badgeEl.textContent = job.path.split('/').pop();
        if (emptyEl) emptyEl.style.display = 'none';
        setBrowser3DFile(job.path, job.source);
        return;
      }
    }
    canvas3d.removeAttribute('src');
    browserViewerLoaded = false;
    if (badgeEl) badgeEl.textContent = '';
    if (emptyEl) {
      emptyEl.textContent = 'No active job loaded · Select a file in Files';
      emptyEl.style.display = 'flex';
    }
  } catch (error) {
    console.error('3D preview error:', error);
  }
}

// Mouse Pan and Zoom
canvasContainer.addEventListener('mousedown', (e) => {
  if (e.target.tagName === 'BUTTON') return;
  isDragging = true;
  userPanned = true;
  startX = e.clientX - panX;
  startY = e.clientY - panY;
});

window.addEventListener('mousemove', (e) => {
  if (!isDragging) return;
  panX = e.clientX - startX;
  panY = e.clientY - startY;
  drawToolpath();
});

window.addEventListener('mouseup', () => { isDragging = false; });

canvasContainer.addEventListener('wheel', (e) => {
  e.preventDefault();
  userPanned = true;
  const zoomFactor = e.deltaY < 0 ? 1.15 : 0.85;
  const nextZoom = Math.min(Math.max(0.01, zoomLevel * zoomFactor), 50.0);
  const ratio = nextZoom / zoomLevel;
  panX *= ratio;
  panY *= ratio;
  zoomLevel = nextZoom;
  drawToolpath();
}, { passive: false });

function drawToolpath() {
  if (!ctx || !canvas.width) return;

  ctx.clearRect(0, 0, canvas.width, canvas.height);

  const centerX = (canvas.width / 2) + panX;
  const centerY = (canvas.height / 2) + panY;
  const effectiveScale = canvasScale * zoomLevel;

  // Grid
  ctx.strokeStyle = '#1e273d';
  ctx.lineWidth = 1;
  let gridMm = 10;
  while (gridMm * effectiveScale < 18) gridMm *= 2;
  while (gridMm * effectiveScale > 90 && gridMm > 1) gridMm /= 2;
  const gridSize = gridMm * effectiveScale;
  if (gridSize > 5) {
    for (let x = ((centerX % gridSize) + gridSize) % gridSize; x < canvas.width; x += gridSize) {
      ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, canvas.height); ctx.stroke();
    }
    for (let y = ((centerY % gridSize) + gridSize) % gridSize; y < canvas.height; y += gridSize) {
      ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(canvas.width, y); ctx.stroke();
    }
  }

  // Ejes (Work Origin)
  ctx.strokeStyle = '#283552';
  ctx.lineWidth = 2;
  ctx.beginPath(); ctx.moveTo(centerX, 0); ctx.lineTo(centerX, canvas.height); ctx.stroke();
  ctx.beginPath(); ctx.moveTo(0, centerY); ctx.lineTo(canvas.width, centerY); ctx.stroke();

  // Machine Bed Envelope ($130 x $131 mm in Work Coordinates)
  if (machineBed) {
    const bx1 = centerX + machineBed.minX * effectiveScale;
    const bx2 = centerX + machineBed.maxX * effectiveScale;
    const by1 = centerY - machineBed.maxY * effectiveScale;
    const by2 = centerY - machineBed.minY * effectiveScale;
    const bw = bx2 - bx1;
    const bh = by2 - by1;
    const outOfBed = !!(staticPath && (
      staticPath.minX < machineBed.minX - 0.05 ||
      staticPath.maxX > machineBed.maxX + 0.05 ||
      staticPath.minY < machineBed.minY - 0.05 ||
      staticPath.maxY > machineBed.maxY + 0.05
    ));

    ctx.fillStyle = outOfBed ? 'rgba(248, 113, 113, 0.05)' : 'rgba(56, 189, 248, 0.045)';
    ctx.fillRect(bx1, by1, bw, bh);

    ctx.strokeStyle = outOfBed ? 'rgba(248, 113, 113, 0.85)' : 'rgba(56, 189, 248, 0.72)';
    ctx.lineWidth = 1.5;
    ctx.setLineDash([6, 4]);
    ctx.strokeRect(bx1, by1, bw, bh);
    ctx.setLineDash([]);

    if (bw > 48 && bh > 28) {
      ctx.font = 'bold 11px system-ui, sans-serif';
      ctx.fillStyle = outOfBed ? '#f87171' : '#7dd3fc';
      const wTxt = Math.round(machineBed.w);
      const hTxt = Math.round(machineBed.h);
      const topLabel = outOfBed ? `⚠ Exceeds Bed (${wTxt}×${hTxt} mm)` : `Bed ${wTxt}×${hTxt} mm`;
      ctx.textAlign = 'left';
      ctx.textBaseline = 'bottom';
      ctx.fillText(topLabel, bx1 + 4, Math.max(14, by1 - 4));

      ctx.font = '10px monospace';
      ctx.fillStyle = 'rgba(125, 211, 252, 0.85)';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'top';
      ctx.fillText(`${wTxt} mm`, bx1 + bw / 2, by2 + 4);

      ctx.save();
      ctx.translate(bx1 - 6, by1 + bh / 2);
      ctx.rotate(-Math.PI / 2);
      ctx.textAlign = 'center';
      ctx.textBaseline = 'bottom';
      ctx.fillText(`${hTxt} mm`, 0, 0);
      ctx.restore();
    }
  }

  if (staticPath && staticPath.moves && staticPath.moveCount > 0) {
    const m = staticPath.moves;
    const n = staticPath.moveCount;
    let head = null;
    let splitIdx = n;

    if (simActive) {
      head = getSimHead();
      splitIdx = head.atEnd ? n : head.idx;
    } else if (liveJobActive && liveJobLine > 0) {
      let k = 0;
      while (k < n && m[k * 7 + 5] <= liveJobLine) k++;
      splitIdx = k;
    }

    const drawBatch = (start, end, hx, hy, rapidStyle, cutStyle, cutWidth) => {
      if (start >= end && hx === null) return;
      ctx.strokeStyle = rapidStyle;
      ctx.lineWidth = 1;
      ctx.setLineDash([4, 4]);
      ctx.beginPath();
      for (let i = start; i < end; i++) {
        const b = i * 7;
        if (m[b + 4] !== 1) continue;
        ctx.moveTo(centerX + m[b] * effectiveScale, centerY - m[b + 1] * effectiveScale);
        ctx.lineTo(centerX + m[b + 2] * effectiveScale, centerY - m[b + 3] * effectiveScale);
      }
      if (hx !== null && m[splitIdx * 7 + 4] === 1) {
        const b = splitIdx * 7;
        ctx.moveTo(centerX + m[b] * effectiveScale, centerY - m[b + 1] * effectiveScale);
        ctx.lineTo(centerX + hx * effectiveScale, centerY - hy * effectiveScale);
      }
      ctx.stroke();
      ctx.setLineDash([]);

      ctx.strokeStyle = cutStyle;
      ctx.lineWidth = cutWidth;
      ctx.beginPath();
      for (let i = start; i < end; i++) {
        const b = i * 7;
        if (m[b + 4] !== 0) continue;
        ctx.moveTo(centerX + m[b] * effectiveScale, centerY - m[b + 1] * effectiveScale);
        ctx.lineTo(centerX + m[b + 2] * effectiveScale, centerY - m[b + 3] * effectiveScale);
      }
      if (hx !== null && m[splitIdx * 7 + 4] === 0) {
        const b = splitIdx * 7;
        ctx.moveTo(centerX + m[b] * effectiveScale, centerY - m[b + 1] * effectiveScale);
        ctx.lineTo(centerX + hx * effectiveScale, centerY - hy * effectiveScale);
      }
      ctx.stroke();
    };

    if (simActive || (liveJobActive && liveJobLine > 0)) {
      const remStart = (head && !head.atEnd) ? (splitIdx + 1) : splitIdx;
      drawBatch(remStart, n, null, null, 'rgba(140, 155, 165, 0.16)', 'rgba(255, 145, 0, 0.22)', 1.5);
      if (head && !head.atEnd) {
        const b = splitIdx * 7;
        ctx.strokeStyle = head.isRapid ? 'rgba(140, 155, 165, 0.16)' : 'rgba(255, 145, 0, 0.22)';
        ctx.lineWidth = head.isRapid ? 1 : 1.5;
        if (head.isRapid) ctx.setLineDash([4, 4]);
        ctx.beginPath();
        ctx.moveTo(centerX + head.x * effectiveScale, centerY - head.y * effectiveScale);
        ctx.lineTo(centerX + m[b + 2] * effectiveScale, centerY - m[b + 3] * effectiveScale);
        ctx.stroke();
        ctx.setLineDash([]);
      }
      drawBatch(0, splitIdx, (head && !head.atEnd) ? head.x : null, (head && !head.atEnd) ? head.y : null,
                'rgba(140, 155, 165, 0.55)', '#ff9100', 2);

      if (head) {
        const sx = centerX + head.x * effectiveScale;
        const sy = centerY - head.y * effectiveScale;
        ctx.strokeStyle = head.isRapid ? '#40c4ff' : '#ffca28';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(sx, sy, 9, 0, Math.PI * 2);
        ctx.stroke();

        ctx.fillStyle = head.isRapid ? '#40c4ff' : '#ffca28';
        ctx.beginPath();
        ctx.arc(sx, sy, 4.5, 0, Math.PI * 2);
        ctx.fill();
      }
    } else {
      drawBatch(0, n, null, null, 'rgba(140, 155, 165, 0.45)', '#ff9100', 2);
    }
  } else if (staticPath && staticPath.points && staticPath.points.length > 1) {
    ctx.strokeStyle = '#ff9100';
    ctx.lineWidth = 2;
    ctx.beginPath();

    staticPath.points.forEach((p, i) => {
      const px = centerX + p[0] * effectiveScale;
      const py = centerY - p[1] * effectiveScale;
      if (i === 0) ctx.moveTo(px, py);
      else ctx.lineTo(px, py);
    });

    ctx.stroke();
  }

  // Live tool marker + crosshair from /api/status
  const toolX = centerX + currentPos.x * effectiveScale;
  const toolY = centerY - currentPos.y * effectiveScale;

  ctx.strokeStyle = 'rgba(0, 230, 118, 0.55)';
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(toolX - 13, toolY); ctx.lineTo(toolX + 13, toolY);
  ctx.moveTo(toolX, toolY - 13); ctx.lineTo(toolX, toolY + 13);
  ctx.stroke();

  ctx.fillStyle = '#00e676';
  ctx.beginPath();
  ctx.arc(toolX, toolY, 5, 0, Math.PI * 2);
  ctx.fill();

  ctx.strokeStyle = '#ffffff';
  ctx.lineWidth = 1.5;
  ctx.beginPath();
  ctx.arc(toolX, toolY, 8, 0, Math.PI * 2);
  ctx.stroke();
}

window.addEventListener('resize', resizeCanvas);
setTimeout(resizeCanvas, 100);

function showPage(page, el) {
  document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));
  document.getElementById('page-' + page).classList.add('active');
  document.querySelectorAll('.nav-item').forEach(n => n.classList.remove('active'));
  if(el) el.classList.add('active');
  if(window.innerWidth <= 768) document.body.classList.remove('sidebar-collapsed');
  if(page === 'dashboard') setTimeout(resizeCanvas, 50);
  if(page === 'settings') fetchTools();
  else if (ledPreviewScenario !== 'live') {
    const liveBtn = document.querySelector('.led-sim-btn[data-sim="live"]');
    setLedPreviewScenario('live', liveBtn);
  }
}

function setDot(id, ok, label) {
  const el = document.getElementById(id);
  el.innerHTML = '<span class="status-dot ' + (ok ? 'dot-ok' : 'dot-bad') + '"></span>' + label;
}

function buildWifiBarsHtml(bars) {
  let html = '<span class="wifi-bars" aria-hidden="true">';
  for (let i = 1; i <= 4; i++) {
    html += '<span class="wifi-bar b' + i + (i <= bars ? ' on' : '') + '"></span>';
  }
  return html + '</span>';
}

function updateWifiIndicator(opts) {
  let cls = 'badge-offline';
  let dotCls = 'dot-bad';
  let bars = 0;
  let pillText = 'Wi-Fi: --';
  let sideText = '--';
  let tip = 'Wi-Fi link status';

  if (opts.offline) {
    cls = 'badge-alarm';
    dotCls = 'dot-bad';
    bars = 0;
    pillText = 'Wi-Fi: Lost';
    sideText = 'Lost';
    tip = 'No response from ESP32';
  } else if (opts.mode === 'AP') {
    cls = opts.rttMs > 600 ? 'badge-warn' : 'badge-idle';
    dotCls = opts.rttMs > 600 ? 'dot-warn' : 'dot-ok';
    bars = 4;
    pillText = 'Wi-Fi AP · ' + opts.rttMs + 'ms';
    sideText = 'AP · ' + opts.rttMs + 'ms';
    tip = 'Access Point mode | Ping: ' + opts.rttMs + ' ms';
  } else if (opts.mode === 'STA') {
    const rssi = Number(opts.rssi) || -100;
    const pct = Math.max(0, Math.min(100, 2 * (rssi + 100)));
    bars = rssi >= -60 ? 4 : rssi >= -70 ? 3 : rssi >= -80 ? 2 : 1;

    let quality = 'Weak';
    if (rssi >= -68 && opts.rttMs <= 500) {
      cls = 'badge-ok'; dotCls = 'dot-ok'; quality = 'Good';
    } else if (rssi >= -79 && opts.rttMs <= 800) {
      cls = 'badge-warn'; dotCls = 'dot-warn'; quality = rssi >= -68 ? 'Slow' : 'Fair';
    } else {
      cls = 'badge-alarm'; dotCls = 'dot-bad'; quality = rssi >= -79 ? 'Slow' : 'Weak';
    }

    pillText = 'Wi-Fi ' + pct + '% (' + rssi + ' dBm · ' + opts.rttMs + 'ms)';
    sideText = pct + '% (' + rssi + ' dBm)';
    tip = 'Mode: WiFi STA | Quality: ' + quality + ' (' + pct + '%) | RSSI: ' + rssi + ' dBm | Ping: ' + opts.rttMs + ' ms';
  } else {
    cls = 'badge-offline';
    dotCls = 'dot-bad';
    bars = 0;
    pillText = 'Wi-Fi: Off';
    sideText = 'Off';
    tip = 'Wi-Fi disconnected';
  }

  const barsHtml = buildWifiBarsHtml(bars);
  document.querySelectorAll('.wifi-badge-slot').forEach(el => {
    el.className = 'badge-pill wifi-badge ' + cls + ' wifi-badge-slot';
    el.title = tip;
    el.innerHTML = barsHtml + '<span>' + pillText + '</span>';
  });

  const dotWifi = document.getElementById('dotWifi');
  if (dotWifi) {
    dotWifi.title = tip;
    dotWifi.innerHTML = '<span class="status-dot ' + dotCls + '"></span>' + sideText;
  }
}

async function refreshStatus() {
  const t0 = performance.now();
  const ctrl = new AbortController();
  const timer = setTimeout(() => ctrl.abort(), 2500);
  try {
    const res = await fetch('/api/status', { signal: ctrl.signal, cache: 'no-store' });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    const data = await res.json();
    const rttMs = Math.max(1, Math.round(performance.now() - t0));

    updateWifiIndicator({
      offline: false,
      mode: data.wifiMode || 'STA',
      rssi: data.wifiRssi,
      rttMs
    });

    const state = data.state || 'Idle';
    const fn = data.filename || 'No file loaded';
    document.getElementById('stateBadge').innerText = state;
    document.getElementById('filename').innerText = fn;
    if (fn !== lastLoadedFilename) {
      lastLoadedFilename = fn;
      browserViewerLoaded = false;
      loadPreview();
      if (previewMode === 'browser') loadActiveBrowser3DFile();
    }
    document.getElementById('progressBar').style.width = data.percent + '%';
    document.getElementById('progressText').innerText = data.line + ' / ' + data.totalLines + ' lines';
    document.getElementById('progressPercent').innerText = data.percent + '%';
    
    const x = Number(data.x) || 0;
    const y = Number(data.y) || 0;
    const z = Number(data.z) || 0;
    const mx = Number(data.mx ?? data.x) || 0;
    const my = Number(data.my ?? data.y) || 0;
    const mz = Number(data.mz ?? data.z) || 0;

    lastDroCoords = { x, y, z, mx, my, mz };
    renderDroCoords();
    document.getElementById('feed').innerText = data.feed;

    currentPos = { x, y };
    if (typeof data.bedX === 'number' && data.bedX > 0 && typeof data.bedY === 'number' && data.bedY > 0) {
      const wcoX = mx - x, wcoY = my - y, wcoZ = mz - z;
      const bedD = Number(data.bedZ) || 0;
      const hadBed = !!machineBed;
      machineBed = {
        w: data.bedX,
        h: data.bedY,
        d: bedD,
        minX: -data.bedX - wcoX,
        maxX: -wcoX,
        minY: -data.bedY - wcoY,
        maxY: -wcoY,
        minZ: -bedD - wcoZ,
        maxZ: -wcoZ
      };
      const legTxt = document.getElementById('bedLegendTxt');
      if (legTxt) legTxt.textContent = `Bed ${Math.round(machineBed.w)}×${Math.round(machineBed.h)}`;
      if (!staticPath) {
        const badgeEl = document.getElementById('previewFileBadge');
        const emptyEl = document.getElementById('canvasEmptyMsg');
        if (badgeEl) badgeEl.textContent = `Bed ${Math.round(machineBed.w)}×${Math.round(machineBed.h)} mm`;
        if (emptyEl) emptyEl.style.display = 'none';
      }
      if (!hadBed && !staticPath && !userPanned) fitCanvasToPath(false);
    }
    liveJobLine = Number(data.line) || 0;
    liveJobTotal = Number(data.totalLines) || 0;
    liveJobActive = !data.framing && (state === 'RUNNING' || state === 'PAUSADO' || state === 'CORRIENDO' || state === 'PAUSED');
    updateSimUI();
    drawToolpath();

    setDot('dotSd', data.sdOk, data.sdOk ? 'OK' : 'N/A');
    setDot('dotUsb', data.usbOk, data.usbOk ? 'OK' : 'N/A');

    const grblState = data.grblState || (data.machineOk ? 'IDLE' : 'OFFLINE');
    const dotMachineOk = data.machineOk && grblState !== 'ALARM';
    setDot('dotMachine', dotMachineOk, data.machineOk ? grblState : 'OFFLINE');
    updateGrblBadges(data.machineOk, grblState);
    if (typeof data.jogFeed === 'number') syncJogFeedUI(data.jogFeed);
    if (typeof data.framingFeed === 'number') syncFramingFeedUI(data.framingFeed);
    syncOverridesUI(data.ovFeed, data.ovRapid, data.ovSpindle);
    syncLedSidebarUI(data.ledMode, data.ledBrightness);
    updateLiveLedTelemetry(data, grblState);
    syncToolModeUI(!!data.laserMode);
    if (typeof data.hostname === 'string') syncHostnameUI(data.hostname);
  } catch (e) {
    updateWifiIndicator({ offline: true });
    console.error("Status error:", e);
  } finally {
    clearTimeout(timer);
  }
}

let showMachinePrimary = false;
let lastDroCoords = { x: 0, y: 0, z: 0, mx: 0, my: 0, mz: 0 };

function renderDroCoords() {
  const c = lastDroCoords;
  document.getElementById('coordTitle').innerText = showMachinePrimary ? 'Position (MPos · XYZ)' : 'Position (WPos · xyz)';
  document.getElementById('droLblX').innerText = showMachinePrimary ? 'X' : 'x';
  document.getElementById('droLblY').innerText = showMachinePrimary ? 'Y' : 'y';
  document.getElementById('droLblZ').innerText = showMachinePrimary ? 'Z' : 'z';

  if (showMachinePrimary) {
    document.getElementById('posX').innerText = c.mx.toFixed(3);
    document.getElementById('posY').innerText = c.my.toFixed(3);
    document.getElementById('posZ').innerText = c.mz.toFixed(3);
    document.getElementById('subPosX').innerText = 'WPos: ' + c.x.toFixed(3);
    document.getElementById('subPosY').innerText = 'WPos: ' + c.y.toFixed(3);
    document.getElementById('subPosZ').innerText = 'WPos: ' + c.z.toFixed(3);
  } else {
    document.getElementById('posX').innerText = c.x.toFixed(3);
    document.getElementById('posY').innerText = c.y.toFixed(3);
    document.getElementById('posZ').innerText = c.z.toFixed(3);
    document.getElementById('subPosX').innerText = 'MPos: ' + c.mx.toFixed(3);
    document.getElementById('subPosY').innerText = 'MPos: ' + c.my.toFixed(3);
    document.getElementById('subPosZ').innerText = 'MPos: ' + c.mz.toFixed(3);
  }
}

function toggleCoordMode() {
  showMachinePrimary = !showMachinePrimary;
  renderDroCoords();
}

function syncJogFeedUI(feed) {
  document.querySelectorAll('.feed-btn').forEach(b => {
    b.classList.toggle('active', Number(b.dataset.feed) === feed);
  });
  document.querySelectorAll('.jog-feed-input:not(.framing-feed-input)').forEach(inp => {
    if (document.activeElement !== inp) inp.value = feed;
  });
}

function syncFramingFeedUI(feed) {
  document.querySelectorAll('.framing-feed-input').forEach(inp => {
    if (document.activeElement !== inp) inp.value = feed;
  });
}

function syncOverridesUI(ovFeed, ovRapid, ovSpindle) {
  if (typeof ovFeed === 'number') document.getElementById('ovFeedVal').textContent = ovFeed + '%';
  if (typeof ovRapid === 'number') {
    document.getElementById('ovRapidVal').textContent = ovRapid + '%';
    document.querySelectorAll('.ov-rapid-btn').forEach(b => {
      b.classList.toggle('active', Number(b.dataset.rapid) === ovRapid);
    });
  }
  if (typeof ovSpindle === 'number') document.getElementById('ovSpindleVal').textContent = ovSpindle + '%';
}

async function postFeedSetting(endpoint, value) {
  const feed = Math.round(Number(value));
  if (!Number.isFinite(feed) || feed < 1 || feed > 50000) {
    alert('Feed rate must be between 1 and 50000 mm/min');
    return null;
  }
  const res = await fetch(endpoint, {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'feed=' + feed
  });
  if (!res.ok) { alert(await res.text()); return null; }
  return feed;
}

async function setJogFeed(value) {
  const feed = await postFeedSetting('/api/jogfeed', value);
  if (feed !== null) syncJogFeedUI(feed);
}

async function setFramingFeed(value) {
  const feed = await postFeedSetting('/api/framingfeed', value);
  if (feed !== null) syncFramingFeedUI(feed);
}

async function sendOverride(type, value) {
  const res = await fetch('/api/override', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'type=' + encodeURIComponent(type) + '&value=' + encodeURIComponent(value)
  });
  if (!res.ok) { alert(await res.text()); return; }
  setTimeout(refreshStatus, 120);
}

function syncHostnameUI(host) {
  const inp = document.getElementById('settingsHostname');
  const mdns = document.getElementById('settingsMdnsHost');
  if (inp && host && document.activeElement !== inp) inp.value = host;
  if (mdns && host) mdns.innerText = host.toLowerCase() + '.local';
}

async function saveHostname() {
  const inp = document.getElementById('settingsHostname');
  if (!inp) return;
  const res = await fetch('/api/hostname', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'hostname=' + encodeURIComponent(inp.value)
  });
  if (!res.ok) { alert(await res.text()); return; }
  const data = await res.json();
  syncHostnameUI(data.hostname);
  alert(`Hostname saved as "${data.hostname}" (mDNS: ${data.mdns}). Restart ESP32 to update your router's DHCP table.`);
}

function syncLedSidebarUI(mode, brightness) {
  const sel = document.getElementById('ledModeSelect');
  const rng = document.getElementById('ledBrightSlider');
  const lbl = document.getElementById('ledSidePct');
  if (sel && typeof mode === 'number' && document.activeElement !== sel) sel.value = String(mode);
  if (rng && typeof brightness === 'number' && document.activeElement !== rng) {
    rng.value = brightness;
    if (lbl) lbl.innerText = brightness + '%';
  }
}

let liveLedTelemetry = {
  grblConnected: false, grblState: 'OFFLINE', jobState: 'READY', jobPercent: 0,
  framingActive: false, otaActive: false, sdOk: true, wifiMode: 'STA', wifiRssi: -55, laserMode: true,
  ledMode: 1, ledBrightness: 25
};
let ledPreviewScenario = 'live';
let lastJobStateForLed = '';
let ledCompletedUntil = 0;

function updateLiveLedTelemetry(data, grblState) {
  const st = data.state || 'READY';
  if (st === 'COMPLETED' && lastJobStateForLed !== 'COMPLETED') ledCompletedUntil = performance.now() + 3000;
  lastJobStateForLed = st;
  liveLedTelemetry = {
    grblConnected: !!data.machineOk,
    grblState,
    jobState: st,
    jobPercent: Number(data.percent) || 0,
    framingActive: !!data.framing,
    otaActive: false,
    sdOk: !!data.sdOk,
    wifiMode: data.wifiMode || 'OFF',
    wifiRssi: Number(data.wifiRssi) || -100,
    laserMode: !!data.laserMode,
    ledMode: (typeof data.ledMode === 'number') ? data.ledMode : 1,
    ledBrightness: (typeof data.ledBrightness === 'number') ? data.ledBrightness : 25
  };
}

function setLedPreviewScenario(scen, btn) {
  ledPreviewScenario = scen;
  document.querySelectorAll('.led-sim-btn').forEach(b => b.classList.toggle('active', b === btn));
  const pctWrap = document.getElementById('ledSimPctWrap');
  if (pctWrap) pctWrap.style.display = (scen === 'running' || scen === 'paused') ? 'flex' : 'none';
  const badge = document.getElementById('ledSimBadge');
  if (badge) {
    badge.innerText = scen === 'live' ? 'LIVE ESP32' : ('TEST: ' + scen.toUpperCase());
    badge.className = 'badge-pill ' + (scen === 'alarm' ? 'badge-alarm' : (scen === 'live' ? 'badge-idle' : 'badge-warn'));
  }
  sendLedHardwarePreviewIfEnabled();
  renderInteractiveLeds();
}

function onLedHardwareMirrorToggle() {
  const mirror = document.getElementById('ledHardwareMirror')?.checked;
  if (!mirror) {
    fetch('/api/led', { method: 'POST', headers: {'Content-Type':'application/x-www-form-urlencoded'}, body: 'preview=live' }).catch(() => {});
  } else {
    sendLedHardwarePreviewIfEnabled();
  }
}

function sendLedHardwarePreviewIfEnabled() {
  const mirror = document.getElementById('ledHardwareMirror')?.checked;
  if (!mirror && ledPreviewScenario !== 'live') return;
  const pct = Number(document.getElementById('ledSimPct')?.value) || 65;
  const body = 'preview=' + encodeURIComponent(mirror ? ledPreviewScenario : 'live') + '&percent=' + encodeURIComponent(pct);
  fetch('/api/led', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body
  }).catch(() => {});
}

function syncToolModeUI(isLaser) {
  const sp1 = document.getElementById('btnToolSpindle');
  const ls1 = document.getElementById('btnToolLaser');
  const sp2 = document.getElementById('btnSetToolSpindle');
  const ls2 = document.getElementById('btnSetToolLaser');
  const lbl = document.getElementById('toolModeVal');
  [sp1, sp2].forEach(b => { if (b) b.classList.toggle('primary', !isLaser); });
  [ls1, ls2].forEach(b => { if (b) b.classList.toggle('primary', !!isLaser); });
  if (lbl) lbl.innerText = isLaser ? 'Laser ($32=1)' : 'Spindle ($32=0)';
}

async function fetchTools() {
  try {
    const res = await fetch('/api/tool', { cache: 'no-store' });
    if (!res.ok) return;
    const d = await res.json();
    syncToolModeUI(!!d.laserMode);
    const sel = document.getElementById('settingsToolProfile');
    if (sel && Array.isArray(d.profiles)) {
      sel.innerHTML = '<option value="-1">Direct $32 Mode (No Profile)</option>';
      d.profiles.forEach(p => {
        const opt = document.createElement('option');
        opt.value = String(p.index);
        opt.textContent = `${p.name} (${p.type === 'laser' ? 'Laser' : 'Spindle'}, ${p.diameter}mm, ${p.power}%)`;
        if (p.index === d.activeIndex) opt.selected = true;
        sel.appendChild(opt);
      });
    }
  } catch (e) {}
}

async function setToolMode(mode) {
  const res = await fetch('/api/tool', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'mode=' + encodeURIComponent(mode)
  });
  if (!res.ok) { alert(await res.text()); return; }
  const d = await res.json();
  syncToolModeUI(!!d.laserMode);
  fetchTools();
  refreshStatus();
}

async function selectToolProfile(index) {
  const res = await fetch('/api/tool', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'index=' + encodeURIComponent(index)
  });
  if (!res.ok) { alert(await res.text()); fetchTools(); return; }
  const d = await res.json();
  syncToolModeUI(!!d.laserMode);
  refreshStatus();
}

function computeLedFrame(mode, brightPct, s, now) {
  const px = [[0,0,0],[0,0,0],[0,0,0],[0,0,0]];
  if (mode === 0) return px;
  const scanner = (r, g, b, stepMs) => {
    const seq = [0,1,2,3,2,1];
    const active = seq[Math.floor(now / stepMs) % 6];
    for (let i = 0; i < 4; i++) px[i] = i === active ? [r,g,b] : [Math.round(r/10), Math.round(g/10), Math.round(b/10)];
  };
  const subsystems = () => {
    if (!s.grblConnected) {
      const w = 0.5 - 0.5 * Math.cos(((now % 2000) / 2000) * 2 * Math.PI);
      px[0] = [0, 0, Math.round(25 + w * 190)];
    } else if (s.grblState === 'HOLD' || s.grblState === 'DOOR') {
      px[0] = (Math.floor(now / 450) % 2 === 0) ? [230, 125, 0] : [0, 0, 0];
    } else if (s.grblState === 'RUN' || s.jobState === 'RUNNING') {
      const w = 0.5 - 0.5 * Math.cos(((now % 1400) / 1400) * 2 * Math.PI);
      px[0] = [0, Math.round(50 + w * 185), 0];
    } else if (s.grblState === 'HOME') {
      px[0] = (Math.floor(now / 200) % 2 === 0) ? [0, 195, 240] : [0, 35, 50];
    } else {
      px[0] = [0, 180, 0];
    }
    if (s.wifiMode === 'AP') px[1] = [0, 140, 230];
    else if (s.wifiMode === 'STA') px[1] = s.wifiRssi >= -68 ? [0, 180, 0] : (s.wifiRssi >= -79 ? [220, 145, 0] : [230, 50, 0]);
    else px[1] = [210, 0, 0];

    if (!s.sdOk) px[2] = [210, 0, 0];
    else if (s.jobState === 'RUNNING') px[2] = (Math.floor(now / 250) % 2 === 0) ? [0, 210, 140] : [0, 110, 60];
    else px[2] = [0, 180, 0];

    if (!s.grblConnected) px[3] = [0, 0, 0];
    else px[3] = s.laserMode ? [235, 65, 0] : [90, 175, 235];
  };

  if (s.grblState === 'ALARM' || s.jobState === 'ERROR') {
    const phA = Math.floor(now / 150) % 2 === 0;
    for (let i = 0; i < 4; i++) px[i] = ((i % 2 === 0) ? phA : !phA) ? [255, 0, 0] : [20, 0, 0];
    return px;
  }
  if (mode === 4) {
    for (let i = 0; i < 4; i++) px[i] = [255, 225, 185];
    return px;
  }
  if (s.otaActive) { scanner(190, 0, 235, 110); return px; }
  if (mode === 2) { subsystems(); return px; }
  if (s.completed) {
    for (let i = 0; i < 4; i++) {
      const ph = ((now % 700) / 700 + i * 0.22) % 1;
      const w = 0.5 - 0.5 * Math.cos(ph * 2 * Math.PI);
      px[i] = [0, Math.round(70 + w * 185), Math.round(30 + w * 150)];
    }
    return px;
  }
  if (s.grblState === 'HOME') { scanner(0, 195, 240, 130); return px; }
  if (s.framingActive) { scanner(175, 220, 0, 130); return px; }
  if (mode === 3) {
    if (!s.grblConnected) {
      const b = Math.round(20 + (0.5 - 0.5 * Math.cos(((now % 2000) / 2000) * 2 * Math.PI)) * 185);
      for (let i = 0; i < 4; i++) px[i] = [0, 0, b];
    } else if (s.jobState === 'PAUSED' || s.grblState === 'HOLD' || s.grblState === 'DOOR') {
      const c = (Math.floor(now / 450) % 2 === 0) ? [230, 125, 0] : [20, 10, 0];
      for (let i = 0; i < 4; i++) px[i] = c;
    } else if (s.jobState === 'RUNNING' || s.grblState === 'RUN') {
      for (let i = 0; i < 4; i++) {
        const ph = ((now % 1400) / 1400 + i * 0.18) % 1;
        const w = 0.5 - 0.5 * Math.cos(ph * 2 * Math.PI);
        px[i] = [0, Math.round(45 + w * 195), Math.round(w * 40)];
      }
    } else {
      for (let i = 0; i < 4; i++) px[i] = [0, 170, 0];
    }
    return px;
  }
  if (s.jobState === 'RUNNING' || s.jobState === 'PAUSED') {
    const pct = Math.max(0, Math.min(100, s.jobPercent));
    const w = 0.5 - 0.5 * Math.cos(((now % 1400) / 1400) * 2 * Math.PI);
    const paused = (s.jobState === 'PAUSED' || s.grblState === 'HOLD' || s.grblState === 'DOOR');
    const blinkOn = Math.floor(now / 450) % 2 === 0;
    for (let i = 0; i < 4; i++) {
      const s0 = i * 25, s1 = s0 + 25;
      if (pct >= s1) px[i] = paused ? (blinkOn ? [230,125,0] : [35,18,0]) : [0,210,45];
      else if (pct > s0 || (i === 0 && pct <= 0)) px[i] = paused ? (blinkOn ? [230,125,0] : [35,18,0]) : [0, Math.round(70 + w * 175), Math.round(35 + w * 110)];
      else px[i] = [0, 16, 8];
    }
    return px;
  }
  subsystems();
  return px;
}

function getEffectiveLedState(scen) {
  if (scen === 'live') return { ...liveLedTelemetry, completed: performance.now() < ledCompletedUntil };
  const simPct = Number(document.getElementById('ledSimPct')?.value) || 65;
  const base = { ...liveLedTelemetry, grblConnected: true, otaActive: false, framingActive: false, completed: false, jobPercent: simPct };
  if (scen === 'idle') { base.grblState = 'IDLE'; base.jobState = 'READY'; }
  else if (scen === 'running') { base.grblState = 'RUN'; base.jobState = 'RUNNING'; }
  else if (scen === 'paused') { base.grblState = 'HOLD'; base.jobState = 'PAUSED'; }
  else if (scen === 'home') { base.grblState = 'HOME'; base.jobState = 'READY'; }
  else if (scen === 'framing') { base.grblState = 'RUN'; base.jobState = 'READY'; base.framingActive = true; }
  else if (scen === 'completed') { base.grblState = 'IDLE'; base.jobState = 'READY'; base.completed = true; }
  else if (scen === 'alarm') { base.grblState = 'ALARM'; base.jobState = 'READY'; }
  else if (scen === 'ota') { base.otaActive = true; }
  return base;
}

function applyBulbVisual(el, rgb, brightPct, sizeGlow) {
  if (!el) return;
  const factor = brightPct <= 0 ? 0 : (0.28 + 0.72 * (brightPct / 100));
  const r = Math.round(rgb[0] * factor), g = Math.round(rgb[1] * factor), b = Math.round(rgb[2] * factor);
  const lit = (r + g + b) > 12;
  el.style.backgroundColor = lit ? `rgb(${r},${g},${b})` : '#111827';
  el.style.boxShadow = lit ? `0 0 ${sizeGlow}px rgba(${rgb[0]},${rgb[1]},${rgb[2]},${(0.35 + 0.55 * brightPct / 100).toFixed(2)})` : 'none';
}

function renderInteractiveLeds() {
  const now = performance.now();
  const livePx = computeLedFrame(liveLedTelemetry.ledMode, liveLedTelemetry.ledBrightness, getEffectiveLedState('live'), now);
  const miniDots = document.querySelectorAll('#sidebarLedStrip .led-mini-dot');
  miniDots.forEach((dot, i) => applyBulbVisual(dot, livePx[i], liveLedTelemetry.ledBrightness, 6));

  const settingsActive = document.getElementById('page-settings')?.classList.contains('active');
  if (!settingsActive) return;

  const modeEl = document.getElementById('ledModeSelect');
  const rngEl = document.getElementById('ledBrightSlider');
  const mode = modeEl ? Number(modeEl.value) : liveLedTelemetry.ledMode;
  const bright = rngEl ? Number(rngEl.value) : liveLedTelemetry.ledBrightness;
  const s = getEffectiveLedState(ledPreviewScenario);
  const px = computeLedFrame(mode, bright, s, now);

  for (let i = 0; i < 4; i++) {
    applyBulbVisual(document.getElementById('ledBulb' + i), px[i], bright, 14);
    const sub = document.getElementById('ledSub' + i);
    if (!sub) continue;
    if (mode === 0) sub.innerText = 'Off';
    else if (mode === 4) sub.innerText = 'Work Light';
    else if (mode === 1 && (s.jobState === 'RUNNING' || s.jobState === 'PAUSED') && s.grblState !== 'ALARM' && !s.framingActive && !s.otaActive && !s.completed) {
      sub.innerText = `${i * 25}–${(i + 1) * 25}%`;
    } else if (mode === 2 || (mode === 1 && s.grblState !== 'ALARM' && s.grblState !== 'HOME' && !s.framingActive && !s.otaActive && !s.completed)) {
      sub.innerText = ['CNC / GRBL', 'Wi-Fi', 'SD Card', s.laserMode ? 'Laser ($32=1)' : 'Spindle ($32=0)'][i];
    } else {
      sub.innerText = 'Beacon';
    }
  }
  const sum = document.getElementById('ledActiveSummary');
  if (sum) {
    const extra = s.otaActive ? 'OTA' : (s.completed ? 'COMPLETED' : (s.framingActive ? 'FRAMING' : (s.jobState === 'ERROR' ? 'ERROR' : s.grblState)));
    sum.innerText = `Mode ${mode} · ${bright}% · ${extra}`;
  }
}
setInterval(renderInteractiveLeds, 60);

async function saveLedSettings() {
  const mode = document.getElementById('ledModeSelect').value;
  const brightness = document.getElementById('ledBrightSlider').value;
  const res = await fetch('/api/led', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'mode=' + encodeURIComponent(mode) + '&brightness=' + encodeURIComponent(brightness)
  });
  if (!res.ok) alert(await res.text());
  refreshStatus();
}

function updateGrblBadges(machineOk, grblState) {
  const badges = [
    document.getElementById('grblStateBadge'),
    document.getElementById('jogGrblStateBadge')
  ];
  let cls = 'badge-pill ';
  const label = machineOk ? ('GRBL: ' + grblState) : 'GRBL: OFFLINE';
  if (!machineOk) cls += 'badge-offline';
  else if (grblState === 'ALARM') cls += 'badge-alarm';
  else if (grblState === 'HOLD' || grblState === 'DOOR') cls += 'badge-warn';
  else if (grblState === 'RUN' || grblState === 'HOME') cls += 'badge-ok';
  else cls += 'badge-idle';

  badges.forEach(el => {
    if (!el) return;
    el.className = cls;
    el.innerText = label;
  });

  document.querySelectorAll('.btn-unlock').forEach(btn => {
    btn.classList.toggle('alarm-active', !!(machineOk && grblState === 'ALARM'));
  });
}

async function sendControl(action) {
  const res = await fetch('/api/control', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'action=' + action
  });
  if (!res.ok) alert(await res.text());
  refreshStatus();
}

function selectStep(step, btn) {
  jogStep = step;
  document.querySelectorAll('.step-btn').forEach(b => b.classList.remove('active'));
  btn.classList.add('active');
}

async function jog(axis, direction) {
  await fetch('/api/jog', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'axis=' + axis + '&distance=' + (jogStep * direction)
  });
}

async function doHome() {
  if (!confirm("Perform machine zero search (homing)?")) return;
  await fetch('/api/home', { method: 'POST' });
}

async function doUnlock() {
  const res = await fetch('/api/unlock', { method: 'POST' });
  if (!res.ok) alert(await res.text());
  refreshStatus();
}

async function doGrblReset() {
  await fetch('/api/reset', { method: 'POST' });
  refreshStatus();
}

async function doRestartEsp32() {
  if (!confirm("Restart the ESP32 controller?")) return;
  await fetch('/api/restart', { method: 'POST' });
}

async function setZero(axis) {
  const label = axis === 'ALL' ? 'all axes (X, Y, Z)' : axis;
  if (!confirm(`Set ${label} work zero at the current position?`)) return;
  const res = await fetch('/api/setzero', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'axis=' + encodeURIComponent(axis)
  });
  if (!res.ok) alert(await res.text());
  refreshStatus();
}

async function goToZero(axis) {
  if (axis === 'Z' && !confirm("Move Z axis to 0 (G90 G0 Z0)? Ensure clearance!")) return;
  const res = await fetch('/api/gotozero', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'axis=' + axis
  });
  if (!res.ok) alert(await res.text());
}

async function probeZ() {
  if (!confirm("Run Z-Probe sequence (G38.2 Z-15 F100)?")) return;
  await fetch('/api/probez', { method: 'POST' });
}

function selectSource(source) {
  currentSource = source;
  currentPath = '/';
  document.getElementById('tabSd').classList.toggle('active', source === 'sd');
  document.getElementById('tabUsb').classList.toggle('active', source === 'usb');
  refreshFiles();
}

function joinPath(base, name) { return base === '/' ? '/' + name : base + '/' + name; }
function parentPath(path) {
  if (path === '/' || path === '') return '/';
  const idx = path.lastIndexOf('/');
  return idx <= 0 ? '/' : path.substring(0, idx);
}

async function refreshFiles() {
  try {
    const res = await fetch('/api/files?path=' + encodeURIComponent(currentPath) + '&source=' + currentSource);
    const data = await res.json();

    document.getElementById('breadcrumb').innerText = currentSource.toUpperCase() + ': ' + data.path;
    const list = document.getElementById('fileList');
    list.innerHTML = '';

    if (currentPath !== '/') {
      const upRow = document.createElement('div');
      upRow.className = 'file-row';
      upRow.innerHTML = `<div class="file-name" style="color:var(--text-muted)">${iconUp} Up</div>`;
      upRow.onclick = () => { currentPath = parentPath(currentPath); refreshFiles(); };
      list.appendChild(upRow);
    }

    data.entries.forEach(entry => {
      const fullPath = entry.name.startsWith('/') ? entry.name : joinPath(currentPath, entry.name);
      const shortName = entry.name.startsWith('/') ? entry.name.split('/').pop() : entry.name;
      const row = document.createElement('div');
      row.className = 'file-row';

      const infoDiv = document.createElement('div');
      infoDiv.className = 'file-name';
      const actionsDiv = document.createElement('div');
      actionsDiv.className = 'file-actions';

      if (entry.isDir) {
        infoDiv.innerHTML = `${iconFolder} ${shortName}`;
        infoDiv.onclick = () => { currentPath = fullPath; refreshFiles(); };
        actionsDiv.innerHTML =
          `<button title="Rename folder" onclick="renamePrompt('${fullPath}')">${iconEdit}</button>` +
          `<button title="Delete folder" onclick="deleteEntry('${fullPath}')">${iconTrash}</button>`;
      } else {
        infoDiv.innerHTML = `${iconFile} ${shortName}`;
        infoDiv.title = 'Click to load file to Dashboard';
        infoDiv.onclick = () => selectFile(fullPath);
        actionsDiv.innerHTML =
          `<button title="Inspect 3D preview (read-only)" onclick="open3DViewer('${fullPath}')">◈</button>` +
          `<button title="Load to Dashboard" onclick="selectFile('${fullPath}')">${iconLoad}</button>` +
          `<button title="Rename file" onclick="renamePrompt('${fullPath}')">${iconEdit}</button>` +
          `<button title="Delete file" onclick="deleteEntry('${fullPath}')">${iconTrash}</button>`;
      }

      row.appendChild(infoDiv);
      row.appendChild(actionsDiv);
      list.appendChild(row);
    });
  } catch (e) { console.error("Files error:", e); }
}

async function deleteEntry(path) {
  if (!confirm(`Delete ${path}?`)) return;
  await fetch('/api/delete', { method: 'POST', headers: {'Content-Type':'application/x-www-form-urlencoded'}, body: 'path=' + encodeURIComponent(path) + '&source=' + currentSource });
  refreshFiles();
}

async function renamePrompt(path) {
  const newName = prompt("New name:");
  if (!newName) return;
  await fetch('/api/rename', { method: 'POST', headers: {'Content-Type':'application/x-www-form-urlencoded'}, body: 'path=' + encodeURIComponent(path) + '&newName=' + encodeURIComponent(newName) + '&source=' + currentSource });
  refreshFiles();
}

async function createFolder() {
  const name = prompt("Folder name:");
  if (!name) return;
  await fetch('/api/mkdir', { method: 'POST', headers: {'Content-Type':'application/x-www-form-urlencoded'}, body: 'path=' + encodeURIComponent(joinPath(currentPath, name)) + '&source=' + currentSource });
  refreshFiles();
}

async function selectFile(path, source = currentSource) {
  if (!confirm(`Load ${path} to Dashboard? (It will not start running automatically)`)) return;
  try {
    const res = await fetch('/api/select', {
      method: 'POST',
      headers: {'Content-Type':'application/x-www-form-urlencoded'},
      body: 'path=' + encodeURIComponent(path) + '&source=' + encodeURIComponent(source)
    });
    if (!res.ok) {
      alert(await res.text());
      return;
    }
    closeInspect3D();
    lastLoadedFilename = '';
    browserViewerLoaded = false;
    showPage('dashboard', document.querySelector('.nav-item[data-page="dashboard"]'));
    await refreshStatus();
  } catch (e) {
    alert('Failed to load file: ' + (e.message || e));
  }
}

function open3DViewer(path) {
  inspectTarget = { path, source: currentSource };
  document.getElementById('inspect3dTitle').textContent = path;
  document.getElementById('inspect3dFrame').src = '/viewer.html?v=8&embed=1&name=' + encodeURIComponent(path) + '&source=' + encodeURIComponent(currentSource);
  document.getElementById('inspect3dModal').classList.add('open');
}

function closeInspect3D() {
  const modal = document.getElementById('inspect3dModal');
  if (!modal || !modal.classList.contains('open')) return;
  modal.classList.remove('open');
  document.getElementById('inspect3dFrame').removeAttribute('src');
  inspectTarget = null;
}

function loadFromInspectModal() {
  if (!inspectTarget) return;
  selectFile(inspectTarget.path, inspectTarget.source);
}

window.addEventListener('keydown', (e) => {
  if (e.key !== 'Escape') return;
  closeInspect3D();
  const card = document.getElementById('previewCard');
  if (card && card.classList.contains('preview-expanded')) toggleExpandPreview();
});

document.getElementById('uploadForm').addEventListener('submit', async (e) => {
  e.preventDefault();
  const fileInput = document.getElementById('fileInput');
  if (!fileInput.files.length) return;

  const btn = e.target.querySelector('button');
  const originalText = btn.innerHTML;
  btn.innerHTML = 'Uploading...'; btn.disabled = true;

  const formData = new FormData();
  formData.append('file', fileInput.files[0]);

  try {
    await fetch('/api/upload?path=' + encodeURIComponent(currentPath) + '&source=' + currentSource, { method: 'POST', body: formData });
    fileInput.value = '';
  } catch(err) { alert('Error uploading file.'); }
  finally { btn.innerHTML = originalText; btn.disabled = false; refreshFiles(); }
});

function toggleSidebar() {
  document.body.classList.toggle('sidebar-collapsed');
  setTimeout(resizeCanvas, 300);
}

let lastConsoleVersion = -1;

async function refreshConsole() {
  try {
    const res = await fetch('/api/console');
    const data = await res.json();

    if (data.version === lastConsoleVersion) return;
    lastConsoleVersion = data.version;

    const formattedLines = data.entries.map(e =>
      `<div class="console-line ${e.out ? 'out' : 'in'}">${escapeHtml(e.text)}</div>`
    ).join('');

    const log1 = document.getElementById('consoleLog');
    const log2 = document.getElementById('dashConsoleLog');

    if (log1) {
      const wasAtBottom = log1.scrollTop + log1.clientHeight >= log1.scrollHeight - 10;
      log1.innerHTML = formattedLines;
      if (wasAtBottom) log1.scrollTop = log1.scrollHeight;
    }

    if (log2) {
      const wasAtBottom = log2.scrollTop + log2.clientHeight >= log2.scrollHeight - 10;
      log2.innerHTML = formattedLines;
      if (wasAtBottom) log2.scrollTop = log2.scrollHeight;
    }
  } catch (e) { console.error("Console error:", e); }
}

function escapeHtml(text) {
  const div = document.createElement('div');
  div.innerText = text;
  return div.innerHTML;
}

async function sendConsoleCommandFromDash() {
  const input = document.getElementById('dashConsoleInput');
  await executeConsoleCommand(input.value.trim());
  input.value = '';
}

async function sendConsoleCommand() {
  const input = document.getElementById('consoleInput');
  await executeConsoleCommand(input.value.trim());
  input.value = '';
}

async function executeConsoleCommand(command) {
  if (!command) return;
  const res = await fetch('/api/console/send', {
    method: 'POST',
    headers: {'Content-Type':'application/x-www-form-urlencoded'},
    body: 'command=' + encodeURIComponent(command)
  });

  if (!res.ok) {
    const msg = await res.text();
    alert('Error: ' + msg);
  }
}

document.getElementById('consoleInput').addEventListener('keypress', (e) => {
  if (e.key === 'Enter') sendConsoleCommand();
});
document.getElementById('dashConsoleInput').addEventListener('keypress', (e) => {
  if (e.key === 'Enter') sendConsoleCommandFromDash();
});
document.querySelectorAll('.jog-feed-input:not(.framing-feed-input)').forEach(inp => {
  inp.addEventListener('keypress', (e) => {
    if (e.key === 'Enter') setJogFeed(inp.value);
  });
});
document.querySelectorAll('.framing-feed-input').forEach(inp => {
  inp.addEventListener('keypress', (e) => {
    if (e.key === 'Enter') setFramingFeed(inp.value);
  });
});

setInterval(refreshConsole, 500);
refreshConsole();

setInterval(refreshStatus, 1000);
setInterval(refreshFiles, 5000);
refreshStatus();
refreshFiles();
loadPreview();
</script>
</body>
</html>
)rawliteral";
