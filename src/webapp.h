// Generated from web/app.html by tools/embed_webapp.py. Don't edit here:
// edit web/app.html and build (PlatformIO regenerates this file).
#pragma once
#include <Arduino.h>

static const char WEBAPP_HTML[] PROGMEM = R"WEBAPP(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0b0d10">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<title>Flight Display</title>
<!-- Maps load from the internet on the phone; everything else works without them. -->
<link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css" crossorigin="">
<style>
:root{
  --bg:#0b0d10;--card:#14171c;--card2:#1b1f26;--line:#262b33;--text:#ece9e2;--muted:#8b919b;
  --amber:#ffb000;--amber-d:#3a2a00;--green:#5bd68a;--red:#ff5d5d;--blue:#6cb6ff;
  --mono:ui-monospace,"SF Mono",SFMono-Regular,Menlo,Consolas,monospace;
  --r:14px;--nav:64px;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;background:var(--bg);color:var(--text);
  font:15px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
body{padding-bottom:calc(var(--nav) + env(safe-area-inset-bottom) + 12px)}
header{position:sticky;top:0;z-index:20;background:rgba(11,13,16,.92);backdrop-filter:blur(10px);
  padding:calc(env(safe-area-inset-top) + 10px) 16px 10px;display:flex;align-items:center;gap:10px;
  border-bottom:1px solid var(--line)}
header h1{font-size:17px;margin:0;font-weight:650;letter-spacing:.2px;flex:1;display:flex;align-items:center;gap:8px}
header h1 svg{color:var(--amber)}
.pill{font-size:12px;padding:4px 10px;border-radius:99px;background:var(--card2);color:var(--muted);
  display:flex;align-items:center;gap:6px;white-space:nowrap}
.pill i{width:7px;height:7px;border-radius:50%;background:var(--muted);display:inline-block}
.pill.ok i{background:var(--green);box-shadow:0 0 6px var(--green)}
.pill.bad i{background:var(--red)}
.pill.sleep i{background:var(--blue)}
main{max-width:640px;margin:0 auto;padding:14px 14px 0}
.tab{display:none}.tab.on{display:block}
h2{font-size:13px;text-transform:uppercase;letter-spacing:.08em;color:var(--muted);margin:22px 4px 8px;font-weight:600}
h2:first-child{margin-top:4px}
.card{background:var(--card);border:1px solid var(--line);border-radius:var(--r);padding:14px;margin-bottom:12px}
.card.flush{padding:0;overflow:hidden}

/* LED preview */
.led{background:#050607;border-radius:var(--r);padding:10px;border:1px solid #1d2026;position:relative;
  box-shadow:inset 0 0 30px rgba(0,0,0,.8)}
.led canvas{width:100%;display:block;aspect-ratio:2/1;image-rendering:auto}
.led .cap{position:absolute;right:14px;bottom:10px;font-size:11px;color:#555b64;font-family:var(--mono)}
.led.dim canvas{opacity:.35}

/* map */
.map{height:260px;background:#101317}
.map.tall{height:300px}
.nomap{padding:20px;color:var(--muted);font-size:13px;text-align:center}
.leaflet-container{background:#101317;font:inherit}
.leaflet-control-attribution{background:rgba(11,13,16,.7)!important;color:#777!important;font-size:10px!important}
.leaflet-control-attribution a{color:#999!important}
.plane-ico{color:var(--text);filter:drop-shadow(0 1px 2px #000)}
.plane-ico.on{color:var(--amber);filter:drop-shadow(0 0 6px rgba(255,176,0,.8))}
.home-ico{width:18px;height:18px;border-radius:50%;background:var(--amber);border:3px solid #0b0d10;
  box-shadow:0 0 0 2px var(--amber)}

/* plane list */
.plane{display:grid;grid-template-columns:44px 1fr;gap:12px;padding:14px;border-bottom:1px solid var(--line);cursor:pointer}
.plane:last-child{border-bottom:0}
.plane.on{background:linear-gradient(90deg,rgba(255,176,0,.09),transparent 70%)}
.logo{width:44px;height:44px;border-radius:10px;overflow:hidden;background:#000;display:grid;place-items:center;
  font:700 15px var(--mono);color:#fff}
.logo canvas{width:44px;height:44px;image-rendering:pixelated}
.pl-top{display:flex;align-items:baseline;gap:8px;min-width:0}
.pl-fn{font:650 15px var(--mono)}
.pl-air{color:var(--muted);font-size:13px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;flex:1}
.badge{font-size:10px;font-weight:700;letter-spacing:.06em;padding:2px 7px;border-radius:99px;background:var(--amber);color:#000}
.badge.pin{background:transparent;color:var(--amber);border:1px solid var(--amber)}
.route{display:grid;grid-template-columns:auto minmax(24px,120px) auto;justify-content:start;align-items:center;text-align:center;gap:0 8px;margin:4px 0 2px;font:600 22px var(--mono);letter-spacing:.5px}
.route .arr{height:2px;background:linear-gradient(90deg,var(--line),var(--muted));position:relative}
.route .arr:after{content:"";position:absolute;right:-1px;top:-4px;border:5px solid transparent;border-left:7px solid var(--muted);border-right:0}
.route .city{color:var(--muted);font:12.5px system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;letter-spacing:0}
.route .city:last-child{grid-column:3}
summary{cursor:pointer;padding:6px 0}
.chips{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px}
.chip{font:12px var(--mono);background:var(--card2);padding:3px 8px;border-radius:6px;color:#cfd3d9}
.chip b{color:var(--muted);font-weight:500;margin-right:4px;font-family:system-ui,sans-serif;font-size:11px}
.pl-actions{display:none;margin-top:10px;gap:8px}
.plane.open .pl-actions{display:flex}
.empty{padding:28px 16px;text-align:center;color:var(--muted)}
.empty svg{opacity:.4;margin-bottom:6px}

/* form controls */
[hidden]{display:none!important}
/* OpenStreetMap only has light tiles */
.leaflet-tile-pane{filter:invert(1) hue-rotate(180deg) brightness(.85) contrast(.9)}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:11px 0;border-bottom:1px solid var(--line)}
.row:last-child{border-bottom:0}.row:first-child{padding-top:2px}
.row label,.row .lbl{flex:1}
.row small,.hint{display:block;color:var(--muted);font-size:12px;margin-top:2px}
.val{font:13px var(--mono);color:var(--amber);min-width:56px;text-align:right}
input[type=number],input[type=text],input[type=password],select{background:var(--card2);color:var(--text);border:1px solid var(--line);
  border-radius:10px;padding:9px 10px;font:inherit;font-size:15px;width:100%}
input[type=number]{width:110px;text-align:right;font-family:var(--mono)}
select{width:auto;max-width:60%}
input:focus,select:focus{outline:2px solid var(--amber);outline-offset:-1px}
input[type=range]{-webkit-appearance:none;appearance:none;width:100%;background:transparent;margin:10px 0 2px}
input[type=range]::-webkit-slider-runnable-track{height:6px;border-radius:3px;background:var(--card2)}
input[type=range]::-moz-range-track{height:6px;border-radius:3px;background:var(--card2)}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:24px;height:24px;border-radius:50%;
  background:var(--amber);margin-top:-9px;border:3px solid var(--bg)}
input[type=range]::-moz-range-thumb{width:20px;height:20px;border-radius:50%;background:var(--amber);border:3px solid var(--bg)}
.slider-row{padding:10px 0;border-bottom:1px solid var(--line)}
.slider-row:last-child{border-bottom:0}
.slider-row .top{display:flex;justify-content:space-between;align-items:baseline}
.row label.sw,.sw{position:relative;width:50px;height:30px;flex:none}
.sw input{opacity:0;width:0;height:0;position:absolute}
.sw span{position:absolute;inset:0;background:var(--card2);border-radius:99px;transition:.2s;border:1px solid var(--line)}
.sw span:before{content:"";position:absolute;width:24px;height:24px;left:2px;top:2px;background:#c9ccd2;border-radius:50%;transition:.2s}
.sw input:checked+span{background:var(--amber);border-color:var(--amber)}
.sw input:checked+span:before{transform:translateX(20px);background:#1a1300}
.seg{display:flex;background:var(--card2);border-radius:10px;padding:3px;gap:3px}
.seg button{flex:1;white-space:nowrap;background:none;border:0;color:var(--muted);font:inherit;font-size:13.5px;padding:8px 6px;border-radius:8px;cursor:pointer}
.seg button.on{background:var(--amber);color:#160f00;font-weight:650}
.chipsel{display:flex;flex-wrap:wrap;gap:8px}
.chipsel button{background:var(--card2);color:var(--muted);border:1px solid var(--line);border-radius:99px;
  padding:8px 13px;font:inherit;font-size:13.5px;cursor:pointer}
.chipsel button.on{background:var(--amber-d);color:var(--amber);border-color:var(--amber)}
.pair{display:flex;gap:8px;align-items:center}
.pair span{color:var(--muted)}
.btn{background:var(--card2);color:var(--text);border:1px solid var(--line);border-radius:10px;padding:10px 14px;
  font:inherit;font-size:14px;cursor:pointer;display:inline-flex;align-items:center;gap:6px}
.btn.pri{background:var(--amber);color:#160f00;border-color:var(--amber);font-weight:650}
.btn.danger{color:var(--red)}
.btn:active{transform:scale(.98)}
.btns{display:flex;gap:8px;flex-wrap:wrap}
.metrics{display:grid;grid-template-columns:1fr 1fr;gap:6px}
.metrics select{max-width:none;width:100%;font-size:13px;padding:8px 4px}
.themes{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.themes button{background:#000;border:2px solid var(--line);border-radius:12px;padding:10px 6px 8px;cursor:pointer;color:var(--muted);font:inherit;font-size:12.5px}
.themes button.on{border-color:var(--amber);color:var(--text)}
.themes .sample{font:700 15px var(--mono);margin-bottom:4px;letter-spacing:1px}
.logos{display:grid;grid-template-columns:repeat(auto-fill,minmax(62px,1fr));gap:10px}
.lg{text-align:center;font:11px var(--mono);color:var(--muted);position:relative}
.lg canvas{width:52px;height:52px;border-radius:10px;image-rendering:pixelated;background:#000;display:block;margin:0 auto 3px}
.lg button{position:absolute;top:-6px;right:0;width:22px;height:22px;border-radius:50%;border:0;background:#2a2f38;color:#ddd;cursor:pointer;font-size:13px;line-height:22px;padding:0}
.upl{display:flex;gap:10px;align-items:center;margin-top:12px}
.upl canvas{width:52px;height:52px;border-radius:10px;image-rendering:pixelated;background:#000;flex:none}
.info{display:grid;grid-template-columns:auto 1fr;gap:6px 14px;font-size:13.5px}
.info dt{color:var(--muted)}.info dd{margin:0;font-family:var(--mono);text-align:right;overflow:hidden;text-overflow:ellipsis}
.warn{color:#ffc857;font-size:12px}

nav{position:fixed;left:0;right:0;bottom:0;z-index:30;display:flex;justify-content:center;
  background:rgba(14,16,20,.95);backdrop-filter:blur(12px);border-top:1px solid var(--line);
  padding-bottom:env(safe-area-inset-bottom)}
nav div{display:flex;max-width:640px;width:100%}
nav button{flex:1;height:var(--nav);background:none;border:0;color:var(--muted);font:inherit;font-size:11.5px;
  display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px;cursor:pointer}
nav button.on{color:var(--amber)}
nav svg{width:23px;height:23px}
.sheet-bg{position:fixed;inset:0;background:rgba(0,0,0,.6);z-index:50;display:none;align-items:flex-end;justify-content:center}
.sheet-bg.on{display:flex}
.sheet{background:var(--card);border:1px solid var(--line);border-radius:18px 18px 0 0;width:100%;max-width:640px;
  padding:18px 16px calc(18px + env(safe-area-inset-bottom));max-height:85vh;overflow:auto}
.sheet h3{margin:0 0 4px;font-size:17px}
.cands{display:grid;grid-template-columns:repeat(auto-fill,minmax(96px,1fr));gap:12px;margin:14px 0}
.cand{background:none;border:2px solid var(--line);border-radius:14px;padding:8px;cursor:pointer;color:var(--text);font:inherit;font-size:12.5px;text-align:center}
.cand canvas{width:72px;height:72px;image-rendering:pixelated;border-radius:8px;background:#000;display:block;margin:0 auto 6px}
.cand.cur{border-color:var(--amber)}
.cand small{display:block;color:var(--muted);font-size:11px}
.lg{cursor:pointer}
.toast{position:fixed;left:50%;bottom:calc(var(--nav) + env(safe-area-inset-bottom) + 14px);transform:translate(-50%,20px);
  background:#262b33;color:var(--text);padding:9px 16px;border-radius:99px;font-size:13.5px;opacity:0;transition:.25s;pointer-events:none;z-index:40}
.toast.show{opacity:1;transform:translate(-50%,0)}
.toast.err{background:#5a1f1f}
</style>
</head>
<body>
<header>
  <h1><svg width="20" height="20" viewBox="0 0 24 24" fill="currentColor"><path d="M21 16v-2l-8-5V3.5a1.5 1.5 0 0 0-3 0V9l-8 5v2l8-2.5V19l-2 1.5V22l3.5-1 3.5 1v-1.5L13 19v-5.5z"/></svg>Flight Display</h1>
  <div class="pill" id="status"><i></i><span>Connecting…</span></div>
</header>

<main>
<!-- ================= LIVE ================= -->
<section class="tab on" id="t-live">
  <div class="led" id="led"><canvas id="frame" width="1024" height="512"></canvas><span class="cap" id="ledcap">live</span></div>
  <h2>Follow a flight</h2>
  <div class="card">
    <form class="row" id="followForm"><label for="followNo">Flight number<small>Stays on the display, anywhere in the world, until it lands</small></label>
      <span class="pair"><input type="text" id="followNo" placeholder="AC455" maxlength="10" autocapitalize="characters" autocomplete="off" spellcheck="false" style="width:92px">
      <button class="btn pri" id="followGo">Follow</button></span></form>
    <div id="followOn" hidden>
      <div class="row"><span class="lbl"><b id="followTitle"></b><small id="followText" role="status"></small></span>
        <button class="btn" id="followStop">Stop</button></div>
      <div class="pl-actions" style="display:flex"><a class="btn" id="followMap" target="_blank" rel="noopener" hidden>See on map ↗</a></div>
    </div>
  </div>
  <h2>Overhead</h2>
  <div class="card flush"><div class="map" id="liveMap"></div></div>
  <div class="card flush" id="planes"></div>
  <h2>Recently overhead</h2>
  <div class="card">
    <div class="row"><label for="recentMin">Planes that left in the last<small>Shown as they were when closest to the house</small></label>
      <select id="recentMin"><option value="30">30 min</option><option value="60">1 hour</option><option value="120">2 hours</option><option value="180">3 hours</option><option value="360">6 hours</option><option value="720">12 hours</option></select></div>
  </div>
  <div class="card flush" id="recent"></div>
</section>

<!-- ================= FILTERS ================= -->
<section class="tab" id="t-filters">
  <h2>Area</h2>
  <div class="card flush"><div class="map tall" id="areaMap"></div></div>
  <div class="card">
    <div class="slider-row">
      <div class="top"><span>Radius</span><span class="val" id="v-radiusKm"></span></div>
      <input type="range" id="radiusKm" min="1" max="50" step="0.5">
      <span class="hint">Tap the map or drag the pin to move the house.</span>
    </div>
    <div class="row"><span class="lbl">Latitude</span><input type="number" id="lat" step="any" min="-90" max="90"></div>
    <div class="row"><span class="lbl">Longitude</span><input type="number" id="lon" step="any" min="-180" max="180"></div>
  </div>

  <h2>Altitude</h2>
  <div class="card">
    <div class="row"><span class="lbl">Between<small>feet</small></span>
      <div class="pair"><input type="number" id="minAltFt" min="0" max="60000" step="500"><span>–</span><input type="number" id="maxAltFt" min="0" max="60000" step="500"></div></div>
  </div>

  <h2>What to show</h2>
  <div class="card">
    <div class="chipsel" id="kinds">
      <button data-bit="0">Passenger airlines</button><button data-bit="1">Cargo</button>
      <button data-bit="2">Private &amp; business jets</button><button data-bit="4">Light aircraft</button>
      <button data-bit="5">Helicopters</button><button data-bit="3">Military</button>
    </div>
    <small class="hint" style="margin-top:10px">Tap a kind to show or hide it. Anything that fits nowhere else counts as private. A flight you follow always shows.</small>
    <div class="row" style="margin-top:8px"><label for="hideNoRoute">Hide flights with unknown routes<small>Private planes and some charters have no route data</small></label>
      <label class="sw"><input type="checkbox" id="hideNoRoute"><span></span></label></div>
  </div>
</section>

<!-- ================= DISPLAY ================= -->
<section class="tab" id="t-display">
  <h2>Look</h2>
  <div class="card">
    <div class="themes" id="theme">
      <button data-v="0"><div class="sample" style="color:#fff">YOW›YYZ</div>White</button>
      <button data-v="1"><div class="sample" style="color:#ffaa00">YOW›YYZ</div>Amber</button>
      <button data-v="2"><div class="sample"><span style="color:#fff">YOW</span><span style="color:#ffa000">›</span><span style="color:#5ab4ff">YYZ</span></div>Colour</button>
    </div>
  </div>

  <h2>Layout</h2>
  <div class="card">
    <div class="row"><label for="animate">Slide between planes</label><label class="sw"><input type="checkbox" id="animate"><span></span></label></div>
    <div style="padding-top:12px"><span class="lbl">Numbers</span><small class="hint" style="margin-bottom:8px">Up to four, in order: left then right, top line first. A followed flight has its own.</small>
      <div class="metrics" id="metrics"></div></div>
  </div>

  <h2>Cycling</h2>
  <div class="card">
    <div class="slider-row"><div class="top"><span>Planes to cycle through</span><span class="val" id="v-maxPlanes"></span></div>
      <input type="range" id="maxPlanes" min="1" max="5" step="1"></div>
    <div class="slider-row"><div class="top"><span>Seconds on each plane</span><span class="val" id="v-secondsPerPlane"></span></div>
      <input type="range" id="secondsPerPlane" min="3" max="30" step="1"></div>
  </div>

  <h2>Units</h2>
  <div class="card">
    <div class="row"><span class="lbl">Altitude</span><div class="seg" id="altUnit"><button data-v="0">ft</button><button data-v="1">m</button></div></div>
    <div class="row"><span class="lbl">Speed</span><div class="seg" id="speedUnit"><button data-v="0">kt</button><button data-v="1">km/h</button><button data-v="2">mph</button></div></div>
    <div class="row"><span class="lbl">Vertical rate</span><div class="seg" id="vrUnit"><button data-v="0">ft/min</button><button data-v="1">m/s</button></div></div>
    <div class="row"><span class="lbl">Distance</span><div class="seg" id="distUnit"><button data-v="0">km</button><button data-v="1">mi</button></div></div>
  </div>

  <h2>Airline logos</h2>
  <div class="card">
    <div class="btns" style="margin-bottom:12px;align-items:center">
      <button class="btn pri" id="prefetch">Download common airlines</button>
      <span class="hint" id="prefetchStatus"></span>
    </div>
    <details id="logoBox"><summary>Stored logos <span class="hint" id="logoCount" style="display:inline"></span></summary>
      <div class="logos" id="logoGrid" style="margin-top:12px"></div></details>
    <div class="pair" style="margin-top:14px">
      <input type="text" id="pickCode" placeholder="Code (AC)" maxlength="3" style="width:110px;text-transform:uppercase;font-family:var(--mono)">
      <button class="btn" id="pickGo" style="flex:1;justify-content:center">Find logos for this airline</button>
    </div>
    <div class="upl">
      <canvas id="uplPrev" width="32" height="32"></canvas>
      <div style="flex:1;display:flex;flex-direction:column;gap:8px">
        <div class="pair"><input type="text" id="uplCode" placeholder="Code (AC)" maxlength="3" style="width:110px;text-transform:uppercase;font-family:var(--mono)">
          <label class="btn" style="flex:1;justify-content:center">Choose image<input type="file" id="uplFile" accept="image/*" hidden></label></div>
        <button class="btn pri" id="uplGo" disabled>Add logo</button>
      </div>
    </div>
    <small class="hint" style="margin-top:10px">Logos download by themselves the first time an airline shows up; <b>Download common airlines</b> gets ~120 in advance so the display doesn't need the logo sites later. Tap a logo (or a plane's <b>Change logo</b>) to pick a different version, or add your own image. Use the 2-letter IATA code (AC, WS, PD).</small>
    <details style="margin-top:12px"><summary class="hint" style="cursor:pointer">Advanced</summary>
      <div style="margin-top:10px"><span class="hint">Extra logo source, tried before the built-in ones. Leave empty normally. {IATA} or {ICAO} is replaced with the airline code.</span>
        <input type="text" id="logoUrl" spellcheck="false" style="margin-top:6px;font-family:var(--mono);font-size:12.5px"></div>
      <div class="btns" style="margin-top:10px"><button class="btn danger" id="clearLogos">Delete all logos</button></div>
    </details>
  </div>
</section>

<!-- ================= DEVICE ================= -->
<section class="tab" id="t-device">
  <h2>Brightness</h2>
  <div class="card">
    <div class="slider-row"><div class="top"><span>Day</span><span class="val" id="v-brightDayPct"></span></div>
      <input type="range" id="brightDayPct" min="1" max="100" step="1"><span class="warn" id="bwarn" hidden>Above 60% can overload the 6A power supply on bright screens.</span></div>
    <div class="slider-row"><div class="top"><span>Night</span><span class="val" id="v-brightNightPct"></span></div>
      <input type="range" id="brightNightPct" min="1" max="100" step="1"></div>
  </div>

  <h2>On and off</h2>
  <div class="card">
    <div class="row"><label for="screenOn">Display on<small>Off: the screen goes dark and it stops looking for planes. Turn it back on here, or unplug it and plug it back in.</small></label><label class="sw"><input type="checkbox" id="screenOn"><span></span></label></div>
    <div class="row"><span class="lbl">Night starts</span><select id="nightStartHour"></select></div>
    <div class="row"><span class="lbl">Night ends</span><select id="nightEndHour"></select></div>
    <div class="row"><span class="lbl">At night</span><div class="seg" id="nightMode"><button data-v="0">Dim</button><button data-v="1">Screen off</button></div></div>
  </div>

  <h2>FlightAware</h2>
  <div class="card">
    <form class="row" id="faForm"><label for="faKey">AeroAPI key<small id="faText" role="status"></small></label>
      <span class="pair"><input type="password" id="faKey" maxlength="64" autocomplete="off" spellcheck="false" style="width:110px">
      <button class="btn pri">Save</button></span></form>
    <div class="btns" style="margin-top:10px"><button class="btn danger" id="faRemove" hidden>Remove key</button></div>
    <small class="hint" style="margin-top:10px">Optional. Times and progress for a followed flight that no receiver hears, such as over an ocean. Get a key from the Personal tier of <a href="https://www.flightaware.com/commercial/aeroapi/" target="_blank" rel="noopener" style="color:inherit">AeroAPI</a>.</small>
  </div>

  <h2>Clock</h2>
  <div class="card">
    <div class="row"><span class="lbl">Time zone</span><select id="tz"></select></div>
    <div class="row"><label for="clock24h">24-hour clock</label><label class="sw"><input type="checkbox" id="clock24h"><span></span></label></div>
  </div>

  <h2>Device</h2>
  <div class="card"><dl class="info" id="info"></dl></div>
  <div class="btns">
    <button class="btn" id="update">Check for updates</button>
    <button class="btn" id="restart">Restart</button>
    <button class="btn danger" id="resetwifi">Change Wi-Fi</button>
  </div>
  <p class="hint" id="updMsg" role="status" style="margin:14px 4px" hidden></p>
  <p class="hint" style="margin:14px 4px">Flight data: <a href="https://adsb.fi" target="_blank" rel="noopener" style="color:inherit">adsb.fi</a>, adsb.lol · Routes: adsbdb.com · Maps: © OpenStreetMap · Cities: GeoNames</p>
</section>
</main>

<nav><div>
  <button data-tab="live" class="on"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M21 16v-2l-8-5V3.5a1.5 1.5 0 0 0-3 0V9l-8 5v2l8-2.5V19l-2 1.5V22l3.5-1 3.5 1v-1.5L13 19v-5.5z" stroke-linejoin="round"/></svg>Live</button>
  <button data-tab="filters"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><circle cx="12" cy="12" r="8.5"/><circle cx="12" cy="12" r="4.5"/><circle cx="12" cy="12" r="1" fill="currentColor"/></svg>Area</button>
  <button data-tab="display"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><rect x="2.5" y="6" width="19" height="12" rx="2"/><path d="M6 10h5M6 14h8M15 10h3"/></svg>Display</button>
  <button data-tab="device"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><circle cx="12" cy="12" r="3"/><path d="M12 2.5v3M12 18.5v3M2.5 12h3M18.5 12h3M5.3 5.3l2.1 2.1M16.6 16.6l2.1 2.1M5.3 18.7l2.1-2.1M16.6 7.4l2.1-2.1"/></svg>Settings</button>
</div></nav>
<div class="sheet-bg" id="picker"><div class="sheet">
  <h3 id="pickTitle"></h3>
  <div class="hint" id="pickHint"></div>
  <div class="cands" id="pickCands"></div>
  <div class="btns"><button class="btn danger" id="pickDelete">Delete logo</button><button class="btn" id="pickClose" style="margin-left:auto">Close</button></div>
</div></div>
<div class="toast" id="toast"></div>

<script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js" crossorigin=""></script>
<script>
"use strict";
const $ = (s, el = document) => el.querySelector(s);
const $$ = (s, el = document) => [...el.querySelectorAll(s)];
const esc = s => String(s ?? "").replace(/[&<>"]/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));

let S = null;          // settings, as last saved on the device
let state = null;      // last /api/state
let tab = "live";
let openHex = "";      // expanded plane card
const logoCache = {};  // code -> ImageData (or null = none)

// ---------------------------------------------------------------- toast
let toastT;
function toast(msg, err) {
  const t = $("#toast");
  t.textContent = msg; t.className = "toast show" + (err ? " err" : "");
  clearTimeout(toastT); toastT = setTimeout(() => t.className = "toast", 1800);
}

// ---------------------------------------------------------------- API
async function api(path, body) {
  const opt = body === undefined ? {} : {method: "POST", headers: {"Content-Type": "application/json"}, body: JSON.stringify(body)};
  const r = await fetch(path, opt);
  if (!r.ok) throw new Error((await r.json().catch(() => ({}))).error || r.statusText);
  return r.json();
}

// Settings changes are batched and saved half a second after the last one.
let pending = {}, saveT;
function set(key, value) {
  S[key] = value; pending[key] = value;
  clearTimeout(saveT); saveT = setTimeout(flush, 450);
}
async function flush() {
  const body = pending; pending = {};
  if (!Object.keys(body).length) return;
  try {
    const r = await api("/api/settings", body);
    S = Object.assign(S, r.settings, pending);
    toast("Saved");
    if ("recentMin" in body || "kindMask" in body) loadRecent();
    setTimeout(refresh, 900);
  } catch (e) { toast("Couldn't save: " + e.message, true); }
}

// ---------------------------------------------------------------- tabs
$$("nav button").forEach(b => b.onclick = () => {
  tab = b.dataset.tab;
  $$("nav button").forEach(x => x.classList.toggle("on", x === b));
  $$(".tab").forEach(x => x.classList.toggle("on", x.id === "t-" + tab));
  scrollTo(0, 0);
  if (tab === "filters") setTimeout(initAreaMap, 30);
  if (tab === "live" && liveMap) setTimeout(() => { liveMap.invalidateSize(); liveFitted = false; renderLiveMap(); }, 30);
  if (tab === "display") loadLogos();
  if (tab === "device") renderInfo();
});

// ---------------------------------------------------------------- LED preview
const fc = $("#frame"), fctx = fc.getContext("2d");
function drawFrame(px) {
  const W = 128, H = 64, c = fc.width / W, r = c * 0.36;
  fctx.fillStyle = "#050607"; fctx.fillRect(0, 0, fc.width, fc.height);
  fctx.fillStyle = "#121417";
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) if (!px[y * W + x]) {
    fctx.beginPath(); fctx.arc(x * c + c / 2, y * c + c / 2, r * .8, 0, 6.283); fctx.fill();
  }
  fctx.shadowBlur = c * 1.4;
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const v = px[y * W + x]; if (!v) continue;
    const col = `rgb(${(v >> 11 & 31) * 255 / 31 | 0},${(v >> 5 & 63) * 255 / 63 | 0},${(v & 31) * 255 / 31 | 0})`;
    fctx.fillStyle = col; fctx.shadowColor = col;
    fctx.beginPath(); fctx.arc(x * c + c / 2, y * c + c / 2, r, 0, 6.283); fctx.fill();
  }
  fctx.shadowBlur = 0;
}
async function pollFrame() {
  if (tab === "live" && !document.hidden) {
    try {
      const b = await (await fetch("/api/frame", {cache: "no-store"})).arrayBuffer();
      if (b.byteLength === 128 * 64 * 2) drawFrame(new Uint16Array(b));
    } catch (e) {}
  }
  setTimeout(pollFrame, 1500);
}

// ---------------------------------------------------------------- logos
function rgb565ToImageData(u16, w, h) {
  const img = new ImageData(w, h);
  for (let i = 0; i < w * h; i++) {
    const v = u16[i];
    img.data[i * 4] = (v >> 11 & 31) * 255 / 31; img.data[i * 4 + 1] = (v >> 5 & 63) * 255 / 63;
    img.data[i * 4 + 2] = (v & 31) * 255 / 31; img.data[i * 4 + 3] = 255;
  }
  return img;
}
// Cached as promises, so several cards for the same airline share one fetch.
function getLogo(code) {
  if (!(code in logoCache)) logoCache[code] = (async () => {
    try {
      const r = await fetch("/api/logo?code=" + encodeURIComponent(code));
      if (r.ok) {
        const b = await r.arrayBuffer();
        if (b.byteLength === 2048) return rgb565ToImageData(new Uint16Array(b), 32, 32);
      }
    } catch (e) {}
    return null;
  })();
  return logoCache[code];
}
function paintLogo(canvas, img) { canvas.getContext("2d").putImageData(img, 0, 0); }
const badgeCols = ["#b41e28","#1450aa","#00785a","#8c3ca0","#c86400","#006e8c","#5a5a64","#a0285a"];
function badgeColour(code) { let h = 0; for (const ch of code) h = (h * 31 + ch.charCodeAt(0)) >>> 0; return badgeCols[h % 8]; }

// ---------------------------------------------------------------- formatting
const fmt = {
  alt: ft => S.altUnit == 1 ? Math.round(ft * .3048).toLocaleString() + " m" : ft.toLocaleString() + " ft",
  spd: kt => [kt + " kt", Math.round(kt * 1.852) + " km/h", Math.round(kt * 1.15078) + " mph"][S.speedUnit],
  vr: f => { if (Math.abs(f) < 64) return "level";
    return S.vrUnit == 1 ? (f > 0 ? "+" : "") + (f * .00508).toFixed(1) + " m/s" : (f > 0 ? "+" : "") + Math.round(f / 10) * 10 + " fpm"; },
  dist: (km, dir) => (S.distUnit == 1 ? (km * .621371).toFixed(1) + " mi " : (+km).toFixed(1) + " km ") + dir,
};

// ---------------------------------------------------------------- plane list
function planeTitle(p) {
  const r = p.route;
  const fn = (r && r.known && r.fn) || p.cs || p.reg || p.hex.toUpperCase();
  return {fn, air: (r && r.known && r.airline) || (p.reg && p.reg !== fn ? p.reg : "")};
}
function renderPlanes() {
  const box = $("#planes");
  const planes = state.planes;
  if (!planes.length) {
    const f = state.filteredOut;
    box.innerHTML = `<div class="empty"><svg width="40" height="40" viewBox="0 0 24 24" fill="currentColor"><path d="M21 16v-2l-8-5V3.5a1.5 1.5 0 0 0-3 0V9l-8 5v2l8-2.5V19l-2 1.5V22l3.5-1 3.5 1v-1.5L13 19v-5.5z"/></svg>
      <div>${S.screenOn ? `No planes within ${(+S.radiusKm).toFixed(S.radiusKm % 1 ? 1 : 0)} km right now.` : "The display is off. Turn it on in Settings."}</div>
      ${f && S.screenOn ? `<div class="hint">${f} more nearby are hidden by your filters.</div>` : ""}</div>`;
    return;
  }
  box.innerHTML = planes.map(planeCard).join("");
  paintLogos(box);
}
// Planes that have left have agoS: no "Show on display", and their closest distance.
function planeCard(p) {
    const gone = p.agoS !== undefined, r = p.route, t = planeTitle(p);
    const on = !gone && p.hex === state.showing, pinned = !gone && p.hex === state.pinned;
    const code = (r && r.known && (r.iata || r.icao)) || "";
    const routeHtml = r && r.known
      ? `<div class="route"><span>${esc(r.from)}</span><span class="arr"></span><span>${esc(r.to)}</span>
         <span class="city">${esc(r.fromCity)}</span><span class="city">${esc(r.toCity)}</span></div>`
      : `<div class="hint" style="margin-top:4px">${r ? "Route unknown" : gone ? "Route not looked up" : "Looking up route…"}</div>`;
    return `<div class="plane${on ? " on" : ""}${openHex === p.hex ? " open" : ""}" data-hex="${esc(p.hex)}">
      <div class="logo" data-code="${esc(p.logo || "")}" data-badge="${esc(code)}" style="${code && !p.logo ? "background:" + badgeColour(code) : ""}">
        ${p.logo ? '<canvas width="32" height="32"></canvas>' : code ? esc(code) : '<svg width="22" height="22" viewBox="0 0 24 24" fill="#8b919b"><path d="M21 16v-2l-8-5V3.5a1.5 1.5 0 0 0-3 0V9l-8 5v2l8-2.5V19l-2 1.5V22l3.5-1 3.5 1v-1.5L13 19v-5.5z"/></svg>'}</div>
      <div style="min-width:0">
        <div class="pl-top"><span class="pl-fn">${esc(t.fn)}</span><span class="pl-air">${esc(t.air)}</span>
          ${pinned ? '<span class="badge pin">PINNED</span>' : on ? '<span class="badge">ON SCREEN</span>' : ""}
          ${gone ? `<span class="hint" style="margin:0">${p.agoS < 60 ? "just left" : mins(p.agoS / 60 | 0) + " ago"}</span>` : ""}</div>
        ${routeHtml}
        <div class="chips">
          <span class="chip">${esc(p.typeName || p.type || p.cls)}</span>
          <span class="chip"><b>alt</b>${fmt.alt(p.alt)}</span>
          <span class="chip"><b>spd</b>${fmt.spd(p.spd)}</span>
          <span class="chip">${fmt.vr(p.vr)}</span>
          <span class="chip"><b>${gone ? "closest" : "away"}</b>${fmt.dist(p.dist, p.dir)}</span>
        </div>
        <div class="pl-actions">
          ${gone ? "" : pinned ? `<button class="btn" data-act="unpin">Back to cycling</button>`
                   : `<button class="btn pri" data-act="pin">Show on display</button>`}
          ${code ? `<button class="btn" data-act="logo" data-code="${esc(code)}">Change logo</button>` : ""}
          <a class="btn" target="_blank" rel="noopener" href="https://globe.adsb.lol/?icao=${encodeURIComponent(p.hex)}">${gone ? "Where is it now?" : "Track"} ↗</a>
        </div>
      </div></div>`;
}
function paintLogos(box) {
  $$(".logo[data-code]", box).forEach(async el => {
    const code = el.dataset.code; if (!code) return;
    const img = await getLogo(code), cv = $("canvas", el);
    if (img && cv) paintLogo(cv, img);
  });
}
// ---------------------------------------------------------------- recently overhead
let recent = [], recentAll = false, recentAt = 0;
const RECENT_FIRST = 10;
async function loadRecent() {
  try { recent = await api("/api/recent"); recentAt = Date.now(); renderRecent(); } catch (e) { console.error(e); }
}
function renderRecent() {
  const box = $("#recent"), list = recentAll ? recent : recent.slice(0, RECENT_FIRST);
  box.innerHTML = list.map(planeCard).join("") || '<div class="empty"><div>No planes have left yet in that time.</div></div>';
  if (recent.length > list.length) box.insertAdjacentHTML("beforeend",
    `<div style="padding:12px 14px"><button class="btn" id="recentMore">Show all ${recent.length}</button></div>`);
  const more = $("#recentMore"); if (more) more.onclick = () => { recentAll = true; renderRecent(); };
  paintLogos(box);
}
async function onPlaneClick(e) {
  const card = e.target.closest(".plane"); if (!card) return;
  const act = e.target.closest("[data-act]");
  if (act && act.dataset.act === "logo") { e.stopPropagation(); openPicker(act.dataset.code); return; }
  if (act) {
    e.stopPropagation();
    const hex = act.dataset.act === "pin" ? card.dataset.hex : "";
    try { await api("/api/pin", {hex, secs: 60}); toast(hex ? "On the display for a minute" : "Back to cycling"); setTimeout(refresh, 400); }
    catch (err) { toast(err.message, true); }
    return;
  }
  if (e.target.closest("a")) return;
  openHex = openHex === card.dataset.hex ? "" : card.dataset.hex;
  $$(".plane").forEach(c => c.classList.toggle("open", c.dataset.hex === openHex));
}
$("#planes").addEventListener("click", onPlaneClick);
$("#recent").addEventListener("click", onPlaneClick);

// ---------------------------------------------------------------- follow a flight
const mins = m => m < 60 ? m + " min" : `${m / 60 | 0} h ${m % 60} min`;
function renderFollow() {
  const f = state.follow || {}, p = f.plane, r = p && p.route;
  $("#followForm").hidden = !!f.flight; $("#followOn").hidden = !f.flight;
  if (!f.flight) return;
  $("#followTitle").textContent = f.flight + (r && r.known ? ` · ${r.fromCity || r.from} to ${r.toCity || r.to}` : f.fromCity && f.toCity ? ` · ${f.fromCity} to ${f.toCity}` : "");
  const leaves = f.departs ? new Date(f.departs * 1e3).toLocaleString([], {weekday: "short", hour: "numeric", minute: "2-digit"}) : "";
  const left = f.etaMin >= 0 ? `Lands in about ${mins(f.etaMin)}, near ${new Date(Date.now() + f.etaMin * 6e4).toLocaleTimeString([], {hour: "numeric", minute: "2-digit"})}.` : "";
  $("#followText").textContent = {
    waiting: f.cancelled ? `FlightAware has cancelled the ${leaves} flight, or stopped tracking it.`
      : leaves ? `Leaves ${leaves}${f.lateMin >= 10 ? `, ${mins(f.lateMin)} late` : ""}. It goes on the display once it takes off.`
      : "Not in the air yet, or out of range of any receiver, which is normal over oceans and the far north. It goes on the display once it's picked up.",
    flying: p && `${left} ${fmt.alt(p.alt)}, ${fmt.spd(p.spd)}.`,
    lost: `No signal for ${mins(f.lostMin || 0)}, which is normal over oceans. ${left}`,
    enroute: `${left} In the air, says FlightAware. No receiver hears it yet, so where it is isn't known.`,
    landed: "Landed. The display goes back to normal within half an hour.",
  }[f.status] || "Looking for it…";
  const a = $("#followMap"); a.hidden = !(p && p.hex);
  if (p) a.href = "https://globe.adsb.lol/?icao=" + encodeURIComponent(p.hex);
}
async function follow(flight) {
  try { await api("/api/settings", {follow: flight}); S.follow = flight; toast(flight ? "Looking for " + flight : "Stopped following");
    $("#followNo").value = ""; setTimeout(refresh, 900); }
  catch (e) { toast(e.message, true); }
}
$("#followForm").onsubmit = e => { e.preventDefault();
  const v = $("#followNo").value.toUpperCase().replace(/[^A-Z0-9]/g, "");
  if (v.length < 3) return toast("Type a flight number like AC455", true);
  follow(v); };
$("#followStop").onclick = () => follow("");

// ---------------------------------------------------------------- FlightAware key
function renderFa() {
  const f = state.flightaware || {};
  $("#faText").textContent = f.hasKey ? `${f.error || "Key saved."} ${f.used} of ${f.limit} checks used this month.` : "No key saved";
  $("#faRemove").hidden = !f.hasKey;
}
async function saveFaKey(faKey) {
  try { await api("/api/settings", {faKey}); $("#faKey").value = ""; toast(faKey ? "Key saved" : "Key removed"); setTimeout(refresh, 900); }
  catch (e) { toast(e.message, true); }
}
$("#faForm").onsubmit = e => { e.preventDefault(); const v = $("#faKey").value.trim(); if (v) saveFaKey(v); };
$("#faRemove").onclick = () => { if (confirm("Remove the FlightAware key from the display?")) saveFaKey(""); };

// ---------------------------------------------------------------- maps
const hasMap = () => typeof L !== "undefined";
const TILES = "https://tile.openstreetmap.org/{z}/{x}/{y}.png";
const ATTR = '© <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a>';
const planeSvg = deg => `<svg width="26" height="26" viewBox="0 0 24 24" fill="currentColor" style="transform:rotate(${deg}deg)"><path d="M21 16v-2l-8-5V3.5a1.5 1.5 0 0 0-3 0V9l-8 5v2l8-2.5V19l-2 1.5V22l3.5-1 3.5 1v-1.5L13 19v-5.5z"/></svg>`;
function homeIcon() { return L.divIcon({className: "", html: '<div class="home-ico"></div>', iconSize: [18, 18], iconAnchor: [9, 9]}); }
function noMap(id) { const el = $(id); if (el && !el.dataset.nomap) { el.dataset.nomap = 1; el.classList.remove("map"); el.innerHTML = '<div class="nomap">Map unavailable (needs internet on this phone).</div>'; } }

let liveMap, liveHome, liveCircle, liveLayer, liveFitted = false;
function renderLiveMap() {
  if (!hasMap()) return noMap("#liveMap");
  const c = [S.lat, S.lon];
  if (!liveMap) {
    liveMap = L.map("liveMap", {zoomControl: false, attributionControl: true}).setView(c, 11);
    L.tileLayer(TILES, {attribution: ATTR, maxZoom: 19}).addTo(liveMap);
    liveCircle = L.circle(c, {radius: S.radiusKm * 1000, color: "#ffb000", weight: 1.5, fillOpacity: .04, dashArray: "4 6"}).addTo(liveMap);
    liveHome = L.marker(c, {icon: homeIcon(), interactive: false}).addTo(liveMap);
    liveLayer = L.layerGroup().addTo(liveMap);
  }
  liveHome.setLatLng(c); liveCircle.setLatLng(c).setRadius(S.radiusKm * 1000);
  if (!liveFitted) { liveMap.fitBounds(liveCircle.getBounds(), {padding: [10, 10], animate: false}); liveFitted = true; }
  liveLayer.clearLayers();
  for (const p of state.planes) {
    const on = p.hex === state.showing;
    const m = L.marker([+p.lat, +p.lon], {icon: L.divIcon({className: "plane-ico" + (on ? " on" : ""),
      html: planeSvg(p.trk < 0 ? 0 : p.trk), iconSize: [26, 26], iconAnchor: [13, 13]}), zIndexOffset: on ? 1000 : 0});
    m.on("click", () => {
      openHex = p.hex; renderPlanes();
      const el = $(`.plane[data-hex="${CSS.escape(p.hex)}"]`); if (el) el.scrollIntoView({behavior: "smooth", block: "center"});
    });
    m.addTo(liveLayer);
  }
}

let areaMap, areaHome, areaCircle;
function initAreaMap() {
  if (!hasMap()) return noMap("#areaMap");
  if (!S) return;
  const c = [S.lat, S.lon];
  if (!areaMap) {
    areaMap = L.map("areaMap", {zoomControl: true}).setView(c, 11);
    L.tileLayer(TILES, {attribution: ATTR, maxZoom: 19}).addTo(areaMap);
    areaCircle = L.circle(c, {radius: S.radiusKm * 1000, color: "#ffb000", weight: 2, fillOpacity: .07}).addTo(areaMap);
    areaHome = L.marker(c, {icon: homeIcon(), draggable: true}).addTo(areaMap);
    const move = ll => { areaHome.setLatLng(ll); areaCircle.setLatLng(ll);
      const lat = +ll.lat.toFixed(5), lon = +ll.lng.toFixed(5);
      $("#lat").value = lat; $("#lon").value = lon; set("lat", lat); set("lon", lon); liveFitted = false; };
    areaHome.on("drag", e => areaCircle.setLatLng(e.target.getLatLng()));
    areaHome.on("dragend", e => move(e.target.getLatLng()));
    areaMap.on("click", e => move(e.latlng));
  } else {
    areaMap.invalidateSize();
    areaHome.setLatLng(c); areaCircle.setLatLng(c).setRadius(S.radiusKm * 1000);
  }
  areaMap.fitBounds(areaCircle.getBounds(), {padding: [20, 20], animate: false});
}

// ---------------------------------------------------------------- controls
const METRICS = [["", "—"], ["alt", "Altitude"], ["spd", "Speed"], ["vr", "Climb"], ["trk", "Track"], ["hdg", "Heading"], ["dist", "Distance"]];
const TZS = [["EST5EDT,M3.2.0,M11.1.0", "Eastern (Ottawa, Toronto)"], ["AST4ADT,M3.2.0,M11.1.0", "Atlantic (Halifax)"],
  ["NST3:30NDT,M3.2.0,M11.1.0", "Newfoundland"], ["CST6CDT,M3.2.0,M11.1.0", "Central (Winnipeg)"], ["CST6", "Saskatchewan"],
  ["MST7MDT,M3.2.0,M11.1.0", "Mountain (Calgary)"], ["PST8PDT,M3.2.0,M11.1.0", "Pacific (Vancouver)"], ["UTC0", "UTC"]];
const hourLabel = h => { const d = new Date(2000, 0, 1, h); return d.toLocaleTimeString([], {hour: "numeric"}); };

function buildStatic() {
  // metric slots
  $("#metrics").innerHTML = [0, 1, 2, 3].map(i => `<select data-slot="${i}">${METRICS.map(([v, l]) => `<option value="${v}">${l}</option>`).join("")}</select>`).join("");
  $$("#metrics select").forEach(sel => sel.onchange = () => set("metrics", $$("#metrics select").map(s => s.value).filter(Boolean).join(",")));
  for (const id of ["nightStartHour", "nightEndHour"])
    $("#" + id).innerHTML = Array.from({length: 24}, (_, h) => `<option value="${h}">${hourLabel(h)}</option>`).join("");

  // number inputs
  for (const id of ["lat", "lon", "minAltFt", "maxAltFt"])
    $("#" + id).onchange = e => { const v = parseFloat(e.target.value); if (!isNaN(v)) { set(id, v); if (id === "lat" || id === "lon") { liveFitted = false; initAreaMap(); } } };
  $("#logoUrl").onchange = e => set("logoUrl", e.target.value.trim());

  // sliders: show value while dragging, save on release
  const sliderFmt = {radiusKm: v => v + " km", maxPlanes: v => v, secondsPerPlane: v => v + " s", brightDayPct: v => v + "%", brightNightPct: v => v + "%"};
  for (const [id, f] of Object.entries(sliderFmt)) {
    const el = $("#" + id);
    el.oninput = () => { $("#v-" + id).textContent = f(el.value);
      if (id === "radiusKm" && areaCircle) areaCircle.setRadius(el.value * 1000);
      if (id === "brightDayPct") $("#bwarn").hidden = el.value <= 60; };
    el.onchange = () => { set(id, +el.value); if (id === "radiusKm") liveFitted = false; };
  }

  // switches
  for (const id of ["hideNoRoute", "animate", "clock24h", "screenOn"])
    $("#" + id).onchange = e => set(id, e.target.checked);

  // segmented + theme buttons
  for (const id of ["altUnit", "speedUnit", "vrUnit", "distUnit", "nightMode", "theme"])
    $$("#" + id + " button").forEach(b => b.onclick = () => {
      $$("#" + id + " button").forEach(x => x.classList.toggle("on", x === b));
      set(id, b.dataset.v === "true" ? true : b.dataset.v === "false" ? false : +b.dataset.v);
    });

  // kinds of flights
  $$("#kinds button").forEach(b => b.onclick = () => {
    const bit = 1 << +b.dataset.bit, m = S.kindMask ^ bit;
    if (!m) return toast("Keep at least one", true);
    b.classList.toggle("on", !!(m & bit)); set("kindMask", m);
  });
  $("#recentMin").onchange = e => { set("recentMin", +e.target.value); recentAll = false; };

  $("#nightStartHour").onchange = e => set("nightStartHour", +e.target.value);
  $("#nightEndHour").onchange = e => set("nightEndHour", +e.target.value);
  $("#tz").onchange = e => set("tz", e.target.value);

  $("#update").onclick = async e => {
    const b = e.target; b.disabled = true; updMsg("Checking…");
    try {
      const u = await api("/api/update");
      if (!u.available) updMsg("You have the latest version.");
      else if (!confirm(`Install version ${u.latest}? It takes a minute or two. Don't unplug the display.`)) updMsg("");
      else { await api("/api/update", {}); updTarget = u.latest;
        updMsg(`Installing ${u.latest}. Don't unplug the display; it restarts by itself.`); }
    } catch (err) { updMsg(err.message); }
    b.disabled = false;
  };
  $("#restart").onclick = async () => { if (!confirm("Restart the display?")) return;
    try { await api("/api/restart", {}); } catch (e) {} toast("Restarting… back in ~20 s"); };
  $("#resetwifi").onclick = async () => {
    if (!confirm("Forget this Wi-Fi? The display will open its 'FlightDisplay-Setup' network so you can pick a new one.")) return;
    try { await api("/api/resetwifi", {}); } catch (e) {} toast("Join FlightDisplay-Setup to set up Wi-Fi");
  };
  $("#clearLogos").onclick = async () => { if (!confirm("Delete all stored logos? They'll download again as airlines show up.")) return;
    await api("/api/logos/clear", {}); for (const k in logoCache) delete logoCache[k]; loadLogos(); toast("Logos deleted"); };
}

function fillControls() {
  for (const id of ["lat", "lon", "minAltFt", "maxAltFt", "logoUrl"])
    if (document.activeElement !== $("#" + id)) $("#" + id).value = S[id];
  for (const id of ["radiusKm", "maxPlanes", "secondsPerPlane", "brightDayPct", "brightNightPct"]) {
    const el = $("#" + id); if (document.activeElement !== el) { el.value = S[id]; el.oninput(); }
  }
  for (const id of ["hideNoRoute", "animate", "clock24h", "screenOn"]) $("#" + id).checked = !!S[id];
  for (const id of ["altUnit", "speedUnit", "vrUnit", "distUnit", "nightMode", "theme"])
    $$("#" + id + " button").forEach(b => b.classList.toggle("on", String(S[id]) === b.dataset.v));
  $$("#kinds button").forEach(b => b.classList.toggle("on", !!(S.kindMask & (1 << +b.dataset.bit))));
  $("#recentMin").value = S.recentMin;
  const m = String(S.metrics || "").split(",").filter(Boolean);
  $$("#metrics select").forEach((sel, i) => sel.value = m[i] || "");
  $("#nightStartHour").value = S.nightStartHour; $("#nightEndHour").value = S.nightEndHour;
  const tzs = TZS.some(([v]) => v === S.tz) ? TZS : TZS.concat([[S.tz, "Custom: " + S.tz]]);
  $("#tz").innerHTML = tzs.map(([v, l]) => `<option value="${esc(v)}">${esc(l)}</option>`).join("");
  $("#tz").value = S.tz;
}

// ---------------------------------------------------------------- logo manager
$("#logoBox").ontoggle = () => loadLogos();
async function loadLogos() {
  let codes = [];
  try { codes = await api("/api/logos"); } catch (e) {}
  $("#logoCount").textContent = `(${codes.length})`;
  const g = $("#logoGrid");
  if (!$("#logoBox").open) { g.innerHTML = ""; return; }  // the pictures load when it's opened
  g.innerHTML = codes.length ? codes.sort().map(c => `<div class="lg" data-code="${esc(c)}"><canvas width="32" height="32"></canvas>${esc(c)}<button title="Delete">×</button></div>`).join("")
                             : '<span class="hint">No logos yet.</span>';
  $$(".lg", g).forEach(async el => {
    const img = await getLogo(el.dataset.code); if (img) paintLogo($("canvas", el), img);
    $("button", el).onclick = async ev => {
      ev.stopPropagation();
      await api("/api/logo/delete", {code: el.dataset.code}); delete logoCache[el.dataset.code]; loadLogos(); toast("Deleted");
    };
    el.onclick = () => openPicker(el.dataset.code);
  });
}
// ---------------------------------------------------------------- logo picker
const SOURCE_LABEL = {custom: "Your source", square: "Square", kiwi: "Kiwi", wide: "Wide, cropped"};
let pickingCode = "";
function hexToRgb565(hex) { const b = new Uint8Array(hex.length / 2); for (let i = 0; i < b.length; i++) b[i] = parseInt(hex.substr(i * 2, 2), 16); return new Uint16Array(b.buffer); }
async function openPicker(code) {
  code = String(code || "").trim().toUpperCase();
  if (!code) return toast("Enter an airline code", true);
  pickingCode = code;
  $("#pickTitle").textContent = "Logo for " + code;
  $("#pickHint").textContent = "Checking each logo source… (a few seconds)";
  const box = $("#pickCands"); box.innerHTML = "";
  $("#picker").classList.add("on");
  // current logo first
  const cur = await getLogo(code);
  if (cur) { const c = document.createElement("div"); c.className = "cand cur"; c.innerHTML = '<canvas width="32" height="32"></canvas>On the display'; paintLogo($("canvas", c), cur); box.appendChild(c); }
  let res;
  try { res = await api("/api/logo/candidates?code=" + encodeURIComponent(code)); }
  catch (e) { $("#pickHint").textContent = "Couldn't check the sources: " + e.message; return; }
  if (pickingCode !== code) return;
  if (!res.sources.length) { $("#pickHint").textContent = cur ? "No other versions found. You can still upload your own image below." : "No logo found for " + code + ". It will show as a badge; you can upload your own image below."; return; }
  $("#pickHint").textContent = "Tap the one you want on the display.";
  for (const s of res.sources) {
    const b = document.createElement("button"); b.className = "cand";
    b.innerHTML = `<canvas width="32" height="32"></canvas>${esc(SOURCE_LABEL[s.name] || s.name)}${s.badge ? "<small>words only: badge</small>" : ""}`;
    paintLogo($("canvas", b), rgb565ToImageData(hexToRgb565(s.data), 32, 32));
    b.onclick = async () => {
      try { await api("/api/logo", {code, data: s.data}); delete logoCache[code]; toast("Logo set for " + code);
        $("#picker").classList.remove("on"); loadLogos(); refresh(); }
      catch (e) { toast(e.message, true); }
    };
    box.appendChild(b);
  }
}
$("#pickClose").onclick = () => { pickingCode = ""; $("#picker").classList.remove("on"); };
$("#picker").onclick = e => { if (e.target.id === "picker") $("#pickClose").onclick(); };
$("#pickDelete").onclick = async () => {
  const code = pickingCode; if (!code) return;
  await api("/api/logo/delete", {code}); delete logoCache[code];
  toast("Deleted; it will download again next time"); $("#pickClose").onclick(); loadLogos();
};
$("#pickGo").onclick = () => openPicker($("#pickCode").value);
$("#pickCode").onkeydown = e => { if (e.key === "Enter") openPicker($("#pickCode").value); };

// ---------------------------------------------------------------- bulk download
let prefetchWasRunning = false;
$("#prefetch").onclick = async () => {
  try { await api("/api/logos/prefetch", {}); toast("Downloading logos in the background"); setTimeout(refresh, 800); }
  catch (e) { toast(e.message, true); }
};
function renderPrefetch() {
  const q = state && state.logoDownload; if (!q) return;
  $("#prefetch").disabled = q.running;
  $("#prefetchStatus").textContent = q.running ? `Downloading… ${q.done} / ${q.total} (${q.got} new)` : "";
  if (prefetchWasRunning && !q.running) { toast("Logos downloaded"); loadLogos(); }
  prefetchWasRunning = q.running;
}

let uplData = null;
// The display's logo clean-up (src/logos.cpp), so uploads look the same as
// downloaded logos: black/grey logos lit up, white background removed,
// cropped to what lights up, the symbol kept when there's one beside the
// words, dim colours brightened. Works on RGB565 like the board.
const LG = (() => {
  const unpack = c => [(c >> 11) & 31, (c >> 5) & 63, c & 31];
  const rgb = c => { const [r, g, b] = unpack(c); return [r * 255 / 31, g * 255 / 63, b * 255 / 31]; };
  const L = c => { const [r, g, b] = unpack(c); return r * 2 + g + b * 2; };
  const nearWhite = c => { const [r, g, b] = unpack(c); return r >= 27 && g >= 55 && b >= 27; };
  const tooDark = c => L(c) < 22, solid = c => L(c) >= 44;
  const neutralDim = c => { const o = rgb(c); return L(c) < 60 && Math.max(...o) - Math.min(...o) < 40; };
  const dist = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
  function shrink(src, stride, x0, y0, w, h) {
    const out = new Uint16Array(1024), s = 32 / Math.max(w, h);
    const dw = Math.max(1, Math.round(w * s)), dh = Math.max(1, Math.round(h * s)), ox = (32 - dw) >> 1, oy = (32 - dh) >> 1;
    for (let y = 0; y < dh; y++) { const sy0 = Math.floor(y * h / dh), sy1 = Math.max(sy0 + 1, Math.floor((y + 1) * h / dh));
      for (let x = 0; x < dw; x++) { const sx0 = Math.floor(x * w / dw), sx1 = Math.max(sx0 + 1, Math.floor((x + 1) * w / dw));
        let rs = 0, gs = 0, bs = 0, n = 0;
        for (let sy = sy0; sy < sy1; sy++) for (let sx = sx0; sx < sx1; sx++) { const [r, g, b] = unpack(src[(y0 + sy) * stride + x0 + sx]); rs += r; gs += g; bs += b; n++; }
        out[(oy + y) * 32 + ox + x] = (Math.floor(rs / n) << 11) | (Math.floor(gs / n) << 5) | Math.floor(bs / n); } }
    return out;
  }
  function brighten(px) {
    let peak = 0; for (const v of px) { const [r, g, b] = unpack(v); peak = Math.max(peak, r / 31, g / 63, b / 31); }
    if (peak <= .05 || peak >= .9) return px; const k = Math.min(3, .95 / peak);
    return px.map(v => { const [r, g, b] = unpack(v); return (Math.min(31, Math.round(r * k)) << 11) | (Math.min(63, Math.round(g * k)) << 5) | Math.min(31, Math.round(b * k)); });
  }
  function lightenDark(px, alpha) {
    let opaque = 0, lit = 0; const n = px.length;
    for (let i = 0; i < n; i++) { if (alpha[i] < 128) continue; opaque++; if (!neutralDim(px[i])) lit++; }
    if (!opaque || (n - opaque) * 20 < n || lit * 10 >= opaque) return;
    for (let i = 0; i < n; i++) if (neutralDim(px[i])) { const v = alpha[i] * 230 / 255 | 0; px[i] = ((v >> 3) << 11) | ((v >> 2) << 5) | (v >> 3); }
  }
  function litBox(px, w, x0, x1, y0, y1) {
    let a = x1 + 1, b = -1, c = y1 + 1, d = -1;
    for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) if (!tooDark(px[y * w + x])) { a = Math.min(a, x); b = Math.max(b, x); c = Math.min(c, y); d = Math.max(d, y); }
    return b < 0 ? null : [a, b, c, d];
  }
  function bySymbolColour(px, w, minX, maxX, minY, maxY, right) {
    const bw = maxX - minX + 1;
    const avg = (x0, x1) => { const s = [0, 0, 0]; let n = 0; for (let y = minY; y <= maxY; y++) for (let x = x0; x <= x1; x++) { const v = px[y * w + x]; if (!solid(v)) continue; const c = rgb(v); s[0] += c[0]; s[1] += c[1]; s[2] += c[2]; n++; } return n ? s.map(t => t / n) : null; };
    const near = right ? avg(maxX - (bw * 15 / 100 | 0), maxX) : avg(minX, minX + (bw * 15 / 100 | 0));
    const far = right ? avg(minX, minX + (bw / 4 | 0)) : avg(maxX - (bw / 4 | 0), maxX);
    if (!near || !far || dist(near, far) < 90) return null;
    const hx0 = right ? minX + (bw / 2 | 0) : minX, hx1 = right ? maxX : minX + (bw / 2 | 0);
    let a = hx1 + 1, b = -1, c = maxY + 1, d = -1;
    for (let y = minY; y <= maxY; y++) for (let x = hx0; x <= hx1; x++) { const v = px[y * w + x]; if (!solid(v)) continue; const o = rgb(v);
      if (dist(o, near) < dist(o, far)) { a = Math.min(a, x); b = Math.max(b, x); c = Math.min(c, y); d = Math.max(d, y); } }
    if (b < 0) return null; const sw = b - a + 1, sh = d - c + 1;
    if (sw * 2 < sh || sw * 20 > sh * 29) return null;  // roughly square
    for (let x = a; x <= b; x++) {  // in one piece across (letters have gaps)
      let any = false;
      for (let y = c; y <= d && !any; y++) { const v = px[y * w + x]; if (!solid(v)) continue; const o = rgb(v); any = dist(o, near) < dist(o, far); }
      if (!any) return null;
    }
    for (let y = c; y <= d; y++) for (let x = a; x <= b; x++) { const v = px[y * w + x]; if (tooDark(v)) continue; const o = rgb(v); if (dist(o, far) <= dist(o, near)) px[y * w + x] = 0; }
    return litBox(px, w, a, b, c, d);
  }
  function byShapes(px, w, minX, maxX, minY, maxY) {
    const bw = maxX - minX + 1, bh = maxY - minY + 1, n = bw * bh, lab = new Uint16Array(n), blobs = [];
    const lit = i => solid(px[(minY + (i / bw | 0)) * w + minX + i % bw]);
    for (let i = 0; i < n && blobs.length < 4000; i++) {
      if (lab[i] || !lit(i)) continue;
      const id = blobs.length + 1, bl = {x0: bw, y0: bh, x1: -1, y1: -1, n: 0}, q = [i]; lab[i] = id;
      while (q.length) { const j = q.pop(), x = j % bw, y = j / bw | 0;
        bl.x0 = Math.min(bl.x0, x); bl.x1 = Math.max(bl.x1, x); bl.y0 = Math.min(bl.y0, y); bl.y1 = Math.max(bl.y1, y); bl.n++;
        for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) { const nx = x + dx, ny = y + dy; if (nx < 0 || ny < 0 || nx >= bw || ny >= bh) continue; const k = ny * bw + nx; if (!lab[k] && lit(k)) { lab[k] = id; q.push(k); } } }
      blobs.push(bl);
    }
    const minArea = Math.max(4, n / 2000 | 0); let t = -1, h1 = 0, h2 = 0;
    blobs.forEach((bl, i) => { if (bl.n < minArea) return; const hh = bl.y1 - bl.y0 + 1; if (hh > h1) { h2 = h1; h1 = hh; t = i; } else if (hh > h2) h2 = hh; });
    if (t < 0 || h2 <= 0) return null;
    const s = blobs[t], tw = s.x1 - s.x0 + 1, th = s.y1 - s.y0 + 1, atEnd = s.x0 <= bw / 10 || bw - 1 - s.x1 <= bw / 10;
    if (!(th * 5 >= h2 * 7 && atEnd && tw * 2 < bw && tw * 2 >= th && tw <= th * 2)) return null;
    for (let y = s.y0; y <= s.y1; y++) for (let x = s.x0; x <= s.x1; x++) { const id = lab[y * bw + x]; if (!id || id === t + 1) continue; const o = blobs[id - 1];
      if (o.x0 >= s.x0 && o.x1 <= s.x1 && o.y0 >= s.y0 && o.y1 <= s.y1) continue;
      for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) { const X = x + dx, Y = y + dy; if (X < 0 || Y < 0 || X >= bw || Y >= bh || lab[Y * bw + X] === t + 1) continue; px[(minY + Y) * w + minX + X] = 0; } }
    return litBox(px, w, minX + s.x0, minX + s.x1, minY + s.y0, minY + s.y1);
  }
  function byGap(px, w, minX, maxX, minY, maxY, right) {
    const colLit = x => { for (let y = minY; y <= maxY; y++) if (!tooDark(px[y * w + x])) return true; return false; };
    const step = right ? -1 : 1, start = right ? maxX : minX, stop = right ? minX : maxX; let edge = -1, gap = 0;
    for (let x = start; x !== stop + step; x += step) { if (colLit(x)) { if (gap >= 2) break; edge = x; gap = 0; } else if (edge >= 0) gap++; }
    if (edge < 0 || edge === stop) return null;
    const a = Math.min(start, edge), b = Math.max(start, edge), sw = b - a + 1; if (sw * 2 >= maxX - minX + 1) return null;
    const rest = right ? litBox(px, w, minX, a - 1, minY, maxY) : litBox(px, w, b + 1, maxX, minY, maxY), sym = litBox(px, w, a, b, minY, maxY);
    if (!rest || !sym) return null; const sh = sym[3] - sym[2] + 1, rh = rest[3] - rest[2] + 1;
    if (sw * 10 < sh * 6 || sw * 10 > sh * 17 || sh * 4 < rh * 5) return null;
    return [a, b, sym[2], sym[3]];
  }
  // img: an <img>/ImageBitmap. Returns 32x32 RGB565.
  return function process(img) {
    const s = Math.min(1, 400 / img.width, 400 / img.height);
    const w = Math.max(1, Math.round(img.width * s)), h = Math.max(1, Math.round(img.height * s));
    const x = new OffscreenCanvas(w, h).getContext("2d"); x.drawImage(img, 0, 0, w, h);
    const raw = x.getImageData(0, 0, w, h).data, px = new Uint16Array(w * h), alpha = new Uint8Array(w * h);
    for (let i = 0; i < w * h; i++) { const a = raw[i * 4 + 3] / 255; alpha[i] = raw[i * 4 + 3];
      px[i] = (((raw[i * 4] * a) >> 3) << 11) | (((raw[i * 4 + 1] * a) >> 2) << 5) | ((raw[i * 4 + 2] * a) >> 3); }
    lightenDark(px, alpha);
    if (nearWhite(px[0]) + nearWhite(px[w - 1]) + nearWhite(px[(h - 1) * w]) + nearWhite(px[h * w - 1]) >= 3) {
      const q = [], push = i => { if (nearWhite(px[i])) { px[i] = 0; q.push(i); } };
      for (let i = 0; i < w; i++) { push(i); push((h - 1) * w + i); } for (let j = 0; j < h; j++) { push(j * w); push(j * w + w - 1); }
      while (q.length) { const i = q.pop(), px_ = i % w, py = i / w | 0; if (px_ > 0) push(i - 1); if (px_ < w - 1) push(i + 1); if (py > 0) push(i - w); if (py < h - 1) push(i + w); }
    }
    const bb = litBox(px, w, 0, w - 1, 0, h - 1); if (!bb) return shrink(px, w, 0, 0, w, h);
    let [minX, maxX, minY, maxY] = bb, bw = maxX - minX + 1, bh = maxY - minY + 1;
    if (bw > bh * 2) {
      const sym = bySymbolColour(px, w, minX, maxX, minY, maxY, false) || bySymbolColour(px, w, minX, maxX, minY, maxY, true) ||
        byShapes(px, w, minX, maxX, minY, maxY) || byGap(px, w, minX, maxX, minY, maxY, false) || byGap(px, w, minX, maxX, minY, maxY, true);
      if (sym) { minX = sym[0]; minY = sym[2]; bw = sym[1] - sym[0] + 1; bh = sym[3] - sym[2] + 1; }
      // (A wordmark you upload is kept as is; the display only swaps downloaded wordmarks for badges.)
    }
    return brighten(shrink(px, w, minX, minY, bw, bh));
  };
})();
$("#uplFile").onchange = e => {
  const f = e.target.files[0]; if (!f) return;
  const img = new Image();
  img.onload = () => {
    const out = LG(img);
    const cv = $("#uplPrev"); cv.getContext("2d").putImageData(rgb565ToImageData(out, 32, 32), 0, 0);
    let hex = "";
    for (const v of out) hex += (v & 255).toString(16).padStart(2, "0") + (v >> 8).toString(16).padStart(2, "0");  // little-endian
    uplData = hex; $("#uplGo").disabled = !$("#uplCode").value.trim();
    URL.revokeObjectURL(img.src);
  };
  img.src = URL.createObjectURL(f);
};
$("#uplCode").oninput = () => $("#uplGo").disabled = !(uplData && $("#uplCode").value.trim());
$("#uplGo").onclick = async () => {
  const code = $("#uplCode").value.trim().toUpperCase();
  try { await api("/api/logo", {code, data: uplData}); delete logoCache[code]; toast("Logo added for " + code);
    $("#uplCode").value = ""; uplData = null; $("#uplGo").disabled = true; loadLogos(); }
  catch (e) { toast(e.message, true); }
};

// ---------------------------------------------------------------- device info
function ago(s) { if (s < 0) return "never"; if (s < 90) return s + " s ago"; if (s < 5400) return Math.round(s / 60) + " min ago"; return Math.round(s / 3600) + " h ago"; }
function up(s) { const d = s / 86400 | 0, h = s % 86400 / 3600 | 0, m = s % 3600 / 60 | 0; return (d ? d + "d " : "") + (d || h ? h + "h " : "") + m + "m"; }
function bars(rssi) { return rssi >= -55 ? "▂▄▆█" : rssi >= -67 ? "▂▄▆_" : rssi >= -75 ? "▂▄__" : "▂___"; }
let updTarget = "";  // version being installed
function updMsg(text) { const p = $("#updMsg"); p.textContent = text; p.hidden = !text; }
function renderInfo() {
  if (!state) return;
  const d = state.device;
  if (updTarget && d.version === updTarget) { updMsg(`Updated to ${updTarget}.`); updTarget = ""; }
  else if (updTarget && d.updateError) { updMsg(`Update failed: ${d.updateError}. Still on ${d.version}.`); updTarget = ""; }
  const rows = [["Address", `${d.name}.local`], ["IP", d.ip], ["Wi-Fi", `${d.ssid} ${bars(d.rssi)} ${d.rssi} dBm`],
    ["Time", d.localTime || "syncing…"], ["Last update", ago(d.lastFetchSAgo) + (d.fetchFails ? ` (${d.fetchFails} failed)` : "")],
    ["Up for", up(d.uptimeS)], ["Memory free", `${(d.freeHeap / 1024 | 0)} KB · PSRAM ${(d.freePsram / 1048576).toFixed(1)} MB`],
    ["Logo storage", `${d.fsUsedKb} / ${d.fsTotalKb} KB`], ["Firmware", d.version]];
  $("#info").innerHTML = rows.map(([k, v]) => `<dt>${k}</dt><dd>${esc(v)}</dd>`).join("");
}

// ---------------------------------------------------------------- status + refresh
function setStatus(kind, text) { const p = $("#status"); p.className = "pill " + kind; $("span", p).textContent = text; }
let firstLoad = true;
async function refresh() {
  try {
    state = await api("/api/state");
    if (!Object.keys(pending).length) S = state.settings;
    if (firstLoad) { fillControls(); firstLoad = false; }
    const n = state.planes.length;
    if (!S.screenOn) setStatus("sleep", "Off");
    else if (state.sleeping) setStatus("sleep", "Sleeping");
    else if (state.device.fetchFails >= 3) setStatus("bad", "Offline");
    else setStatus("ok", n ? `${n} overhead` : "Quiet skies");
    $("#led").classList.toggle("dim", state.sleeping);
    $("#ledcap").textContent = !S.screenOn ? "turned off in Settings" : state.sleeping ? "screen off (night)" : "live";
    renderFollow(); renderFa(); renderPlanes(); renderLiveMap(); renderPrefetch();
    if (tab === "live" && Date.now() - recentAt > 15000) loadRecent();
    if (tab === "device") renderInfo();
  } catch (e) { console.error(e); setStatus("bad", "Can't reach display"); }
}
let refreshT;
function loop() { clearTimeout(refreshT); if (!document.hidden) refresh(); refreshT = setTimeout(loop, 5000); }
document.addEventListener("visibilitychange", () => { if (document.hidden) return; liveFitted = false; if (tab === "filters") initAreaMap(); loop(); });

buildStatic();
loop();
pollFrame();
</script>
</body>
</html>
)WEBAPP";
