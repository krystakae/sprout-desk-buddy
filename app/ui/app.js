/* Sprout Desk Buddy: Live Canvas Mini Preview & App Controller */

const PALETTES = {
  classic: {
    capMain: "#e05c56", capDark: "#b23c3a", capHi: "#f5867e", capSpot: "#fcf3e0",
    stem: "#fcf1dc", stemSh: "#e0ceb2", blush: "#f59298", eye: "#2e2220",
    hillB: "#4a7048", hillF: "#5e8a52", mossL: "#7eac62", mossD: "#42663a",
    clockTop: "#1e2622", clockBot: "#161c19", accent: "#e87266", heart: "#f87284",
    scarfA: "#74a66e", scarfB: "#f6e4ba",
  },
  sakura: {
    capMain: "#f292ae", capDark: "#cc6888", capHi: "#fcbace", capSpot: "#fff6f8",
    stem: "#fff6ec", stemSh: "#ead8ce", blush: "#f8849e", eye: "#402a32",
    hillB: "#5c7e5e", hillF: "#749a70", mossL: "#92b884", mossD: "#527250",
    clockTop: "#2a2028", clockBot: "#1c161c", accent: "#f69eb8", heart: "#ff86a8",
    scarfA: "#f4b0c6", scarfB: "#fff4ec",
  },
  sage: {
    capMain: "#7eae7a", capDark: "#588658", capHi: "#a6d09a", capSpot: "#f6f2da",
    stem: "#f8f2e0", stemSh: "#d8d2bc", blush: "#ee9e92", eye: "#283026",
    hillB: "#406646", hillF: "#527e54", mossL: "#84b672", mossD: "#385c3a",
    clockTop: "#18241e", clockBot: "#121a16", accent: "#94c68a", heart: "#f48e8a",
    scarfA: "#d49a68", scarfB: "#f8f0d8",
  },
  autumn: {
    capMain: "#e48a42", capDark: "#b86028", capHi: "#f8b268", capSpot: "#fef2d6",
    stem: "#fcecd6", stemSh: "#e0c8a8", blush: "#ee8670", eye: "#362218",
    hillB: "#70623c", hillF: "#8a7644", mossL: "#a88e4a", mossD: "#605230",
    clockTop: "#281e18", clockBot: "#1c1410", accent: "#f09c52", heart: "#f47c60",
    scarfA: "#b84a3e", scarfB: "#f8da94",
  },
  lavender: {
    capMain: "#ac8ade", capDark: "#8462ba", capHi: "#d0b6f6", capSpot: "#faf4ff",
    stem: "#fcf6f0", stemSh: "#ded6dc", blush: "#f298bc", eye: "#302640",
    hillB: "#506c5e", hillF: "#628470", mossL: "#88ae92", mossD: "#446054",
    clockTop: "#201c2e", clockBot: "#161222", accent: "#bc9cee", heart: "#f490c2",
    scarfA: "#9276cc", scarfB: "#f4ecff",
  },
};

let state = {
  connection: { transport: "disconnected", connected: false },
  device: {
    name: "Sprout", mode: "pet", theme: "classic", mood: "auto",
    time_preview: "auto", accessory: "seasonal", active_accessory: "beanie",
    sleeping: false, auto_sleep: true, wake_min: 450, sleep_min: 1350,
    brightness: 80, night_dim: 22, rotation: 0, use_24h: false,
    use_celsius: false, pats: 0, weather_valid: false, temp_c: 20,
    wind_kmh: 0, alert: "none", alert_title: "",
    weather_code: 0, weather_label: "Cozy", bubble_active: false, bubble_text: "",
    timer_running: false, timer_paused: false, timer_rem: 0, timer_total: 1500, timer_label: "Focus",
    confetti: false, media_playing: false, media_title: "", media_artist: "",
  },
  settings: {
    ui_theme: "dark", minimize_to_tray: true, win_notifications: true, now_playing_enabled: true,
    manual_ip: "", city: "", nudge_enabled: false, nudge_interval_min: 60, nudge_kind: "alternate",
    reminders: [],
  },
  forecast: [],
  now_playing: { playing: false, title: "", artist: "" },
  release: { current_version: "1.0.0", latest_version: "1.0.0", update_available: false },
  usb_ports: [],
  app_version: "1.0.0",
  ota_bin_exists: true,
  start_with_windows: false,
};
let updateBannerDismissed = false;

let localHearts = [];
let localHappyUntil = 0;
let toastTimer = null;
let brightDebounce = null;

function showToast(msg) {
  const el = document.getElementById("toast");
  el.textContent = msg;
  el.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove("show"), 2400);
}

function spawnPreviewHearts(count = 5) {
  const sleeping = state.device.sleeping || state.device.mood === "sleepy";
  const ox = state.device.mode === "clock" ? 120 : (sleeping ? 178 : 78);
  const oy = state.device.mode === "clock" ? 185 : (sleeping ? 150 : 132);
  for (let i = 0; i < count; i++) {
    localHearts.push({
      x: ox + (Math.random() - 0.5) * 44,
      y: oy + (Math.random() - 0.5) * 14,
      vx: (Math.random() - 0.5) * 0.5,
      vy: -0.75 - Math.random() * 0.45,
      born: performance.now(),
      life: 1700 + Math.random() * 600,
    });
  }
  localHappyUntil = performance.now() + 3000;
}

function minsToTimeInput(m) {
  const hh = String(Math.floor(m / 60) % 24).padStart(2, "0");
  const mm = String(m % 60).padStart(2, "0");
  return `${hh}:${mm}`;
}

function timeInputToMins(str) {
  const [h, m] = (str || "07:30").split(":").map(Number);
  return (h || 0) * 60 + (m || 0);
}

function applyState(next) {
  if (!next) return;
  if (next.recent_event === "touch_tap") {
    spawnPreviewHearts(5);
    showToast("♥ You petted Sprout on the cube!");
  }
  state = {
    connection: next.connection || state.connection,
    device: { ...state.device, ...(next.device || {}) },
    settings: { ...state.settings, ...(next.settings || {}) },
    forecast: next.forecast ?? state.forecast,
    now_playing: next.now_playing ?? state.now_playing,
    release: next.release ?? state.release,
    usb_ports: next.usb_ports ?? state.usb_ports,
    app_version: next.app_version ?? state.app_version,
    ota_bin_exists: next.ota_bin_exists ?? state.ota_bin_exists,
    start_with_windows: next.start_with_windows ?? state.start_with_windows,
  };
  renderControls();
}

window.onSproutState = applyState;

function renderControls() {
  const { connection: c, device: d, settings: s } = state;

  // UI Light / Dark Theme
  document.documentElement.setAttribute("data-theme", s.ui_theme || "dark");
  document.getElementById("btnUiTheme").textContent = (s.ui_theme === "light") ? "🌙" : "☀";

  // Connection Badge
  const badge = document.getElementById("connBadge");
  const lbl = document.getElementById("connLabel");
  badge.className = "conn-badge " + (c.transport || "disconnected");
  if (c.transport === "usb") {
    lbl.textContent = `USB · ${c.usb_port || "Connected"}`;
  } else if (c.transport === "wifi") {
    lbl.textContent = `Wi-Fi · ${c.wifi_host || "sprout.local"}`;
  } else {
    lbl.textContent = "Disconnected · Searching...";
  }

  // Quick controls & stats
  document.getElementById("patCounter").textContent = `♥ ${d.pats || 0} pats`;
  document.getElementById("btnToggleMode").textContent = d.mode === "clock" ? "🍄 Sprout View" : "🕒 Clock View";
  document.getElementById("btnToggleSleep").textContent = d.sleeping ? "☀ Wake Up" : "🌙 Tuck In";

  // Theme chips
  document.querySelectorAll("#themeGrid .theme-chip").forEach((btn) => {
    btn.classList.toggle("active", btn.dataset.theme === (d.theme || "classic"));
  });

  // Mood, Time-of-Day, and Accessory pills
  document.querySelectorAll("#moodGrid .pill-btn").forEach((btn) => {
    btn.classList.toggle("active", btn.dataset.mood === (d.mood || "auto"));
  });
  document.querySelectorAll("#timeGrid .pill-btn").forEach((btn) => {
    btn.classList.toggle("active", btn.dataset.time === (d.time_preview || "auto"));
  });
  document.querySelectorAll("#accGrid .pill-btn").forEach((btn) => {
    btn.classList.toggle("active", btn.dataset.acc === (d.accessory || "seasonal"));
  });

  // Focus Timer UI
  const tClock = document.getElementById("timerClock");
  const tPill = document.getElementById("timerStatusPill");
  const tSub = document.getElementById("timerSub");
  if (d.timer_running) {
    const rm = Math.floor((d.timer_rem || 0) / 60);
    const rs = (d.timer_rem || 0) % 60;
    tClock.textContent = `${String(rm).padStart(2, "0")}:${String(rs).padStart(2, "0")}`;
    tPill.textContent = d.timer_paused ? "Paused" : (d.timer_label || "Focusing");
    tSub.textContent = d.timer_paused ? "Timer paused. Click Pause to resume." : "Sprout is wearing reading glasses & focusing with you!";
  } else {
    const cm = Number(document.getElementById("inpCustomMins").value || 25);
    tClock.textContent = `${String(cm).padStart(2, "0")}:00`;
    tPill.textContent = "Idle";
    tSub.textContent = "Pick a focus length to begin";
  }

  // Now Playing UI
  document.getElementById("chkNowPlaying").checked = s.now_playing_enabled !== false;
  const np = state.now_playing || {};
  if (np.playing && np.title) {
    document.getElementById("npTitle").textContent = np.title;
    document.getElementById("npArtist").textContent = np.artist || "Playing on Windows";
  } else {
    document.getElementById("npTitle").textContent = "Nothing playing right now";
    document.getElementById("npArtist").textContent = "Play music in Spotify, YouTube, or any Windows app";
  }

  // Scheduled Daily Reminders list
  const remList = document.getElementById("reminderList");
  const rems = s.reminders || [];
  if (rems.length === 0) {
    remList.innerHTML = `<div class="helper" style="margin:6px 0 0;">No daily reminders yet. Add one above!</div>`;
  } else {
    remList.innerHTML = rems.map((r) => `
      <div class="reminder-item">
        <div class="reminder-left">
          <input type="checkbox" class="rem-chk" data-id="${r.id}" ${r.enabled ? "checked" : ""} />
          <span class="reminder-time">${r.time}</span>
          <span class="reminder-text">${r.text.replace(/</g, "&lt;")}</span>
        </div>
        <button class="reminder-del" data-id="${r.id}" title="Delete reminder">✕</button>
      </div>
    `).join("");
    remList.querySelectorAll(".rem-chk").forEach((el) => {
      el.addEventListener("change", () => apiCall("toggle_reminder", el.dataset.id, el.checked));
    });
    remList.querySelectorAll(".reminder-del").forEach((el) => {
      el.addEventListener("click", () => apiCall("delete_reminder", el.dataset.id));
    });
  }

  // 3-Day Forecast strip
  const fcEl = document.getElementById("forecastStrip");
  const fc = state.forecast || [];
  if (fc.length === 0) {
    fcEl.innerHTML = "";
  } else {
    fcEl.innerHTML = fc.map((day) => {
      const hi = d.use_celsius ? Math.round(day.high_c) : Math.round((day.high_c * 9) / 5 + 32);
      const lo = d.use_celsius ? Math.round(day.low_c) : Math.round((day.low_c * 9) / 5 + 32);
      const u = d.use_celsius ? "°C" : "°F";
      return `<div class="forecast-day"><div>${day.day}</div><div class="fc-icon">${day.icon}</div><div class="fc-temps">${hi}${u} / ${lo}${u}</div></div>`;
    }).join("");
  }

  // Sliders (only update if not actively dragging)
  const rngBright = document.getElementById("rngBright");
  if (document.activeElement !== rngBright) {
    rngBright.value = d.brightness ?? 80;
    document.getElementById("lblBright").textContent = `${rngBright.value}%`;
  }
  const rngNight = document.getElementById("rngNightDim");
  if (document.activeElement !== rngNight) {
    rngNight.value = d.night_dim ?? 22;
    document.getElementById("lblNightDim").textContent = `${rngNight.value}%`;
  }

  // Schedule
  document.getElementById("chkAutoSleep").checked = d.auto_sleep !== false;
  const wakeEl = document.getElementById("inpWakeTime");
  const sleepEl = document.getElementById("inpSleepTime");
  if (document.activeElement !== wakeEl) wakeEl.value = minsToTimeInput(d.wake_min ?? 450);
  if (document.activeElement !== sleepEl) sleepEl.value = minsToTimeInput(d.sleep_min ?? 1350);

  // Rotation & Units
  document.querySelectorAll("#rotGroup button").forEach((b) => {
    b.classList.toggle("active", Number(b.dataset.rot) === Number(d.rotation || 0));
  });
  document.querySelectorAll("#clockFmtGroup button").forEach((b) => {
    b.classList.toggle("active", (b.dataset["24h"] === "true") === Boolean(d.use_24h));
  });
  document.querySelectorAll("#tempUnitGroup button").forEach((b) => {
    b.classList.toggle("active", (b.dataset.cel === "true") === Boolean(d.use_celsius));
  });

  // Weather & Wi-Fi info
  const wBadge = document.getElementById("weatherBadge");
  if (d.alert && d.alert !== "none") {
    wBadge.textContent = `⚠ ${d.alert_title || d.alert.toUpperCase()}`;
  } else if (d.weather_valid) {
    const temp = d.use_celsius ? Math.round(d.temp_c) : Math.round((d.temp_c * 9) / 5 + 32);
    const windStr = d.wind_kmh ? ` · ${Math.round(d.use_celsius ? d.wind_kmh : d.wind_kmh * 0.621)} ${d.use_celsius ? "km/h" : "mph"}` : "";
    wBadge.textContent = `${temp}°${d.use_celsius ? "C" : "F"} · ${d.weather_label || "Live"}${windStr}`;
  } else {
    wBadge.textContent = s.city ? s.city : "Not set";
  }

  const cityEl = document.getElementById("inpCity");
  if (document.activeElement !== cityEl && !cityEl.value && (s.city || d.city)) {
    cityEl.value = s.city || d.city || "";
  }

  const wifiBadge = document.getElementById("wifiIpBadge");
  wifiBadge.textContent = d.wifi && d.ip ? `${d.ip} · sprout.local` : "USB Only";
  const ssidEl = document.getElementById("inpSsid");
  if (document.activeElement !== ssidEl && !ssidEl.value && d.ssid) {
    ssidEl.value = d.ssid;
  }
  const ipEl = document.getElementById("inpManualIp");
  if (document.activeElement !== ipEl && !ipEl.value && s.manual_ip) {
    ipEl.value = s.manual_ip;
  }

  // Nudges & Desktop Prefs
  document.getElementById("chkNudgeEnabled").checked = Boolean(s.nudge_enabled);
  document.getElementById("selNudgeInterval").value = String(s.nudge_interval_min || 60);
  document.getElementById("selNudgeKind").value = s.nudge_kind || "alternate";
  document.getElementById("chkWinNotify").checked = s.win_notifications !== false;
  document.getElementById("chkMinTray").checked = s.minimize_to_tray !== false;
  document.getElementById("chkAutoStart").checked = Boolean(state.start_with_windows);
  document.getElementById("appVersionPill").textContent = `v${state.app_version || "1.0.0"}`;

  // GitHub Update Banner
  const rel = state.release || {};
  const banner = document.getElementById("updateBanner");
  if (rel.update_available && !updateBannerDismissed) {
    document.getElementById("updateBannerText").textContent = `✨ Sprout v${rel.latest_version} is available on GitHub!`;
    banner.classList.remove("hidden");
  } else {
    banner.classList.add("hidden");
  }

  // First-Time USB Flasher COM port list
  const portSel = document.getElementById("selUsbPort");
  if (document.activeElement !== portSel) {
    const prev = portSel.value;
    const ports = state.usb_ports || [];
    if (ports.length === 0) {
      portSel.innerHTML = `<option value="">No USB COM ports detected</option>`;
    } else {
      portSel.innerHTML = ports.map((p) =>
        `<option value="${p.port}">${p.port} - ${p.description}${p.recommended ? " ★" : ""}</option>`
      ).join("");
      if (prev && ports.some((p) => p.port === prev)) {
        portSel.value = prev;
      }
    }
  }
}

/* ========================================================
   Live 240x240 HTML5 Canvas Renderer (Mirrors ESP32 Cube!)
   ======================================================== */
const canvas = document.getElementById("sproutCanvas");
const ctx = canvas.getContext("2d");

function drawHeart2D(x, y, s, col) {
  ctx.fillStyle = col;
  ctx.beginPath();
  ctx.arc(x - s * 0.55, y - s * 0.2, s * 0.6, 0, Math.PI * 2);
  ctx.arc(x + s * 0.55, y - s * 0.2, s * 0.6, 0, Math.PI * 2);
  ctx.moveTo(x - s * 1.15, y);
  ctx.lineTo(x + s * 1.15, y);
  ctx.lineTo(x, y + s * 1.3);
  ctx.fill();
}

let liveMirrorActive = false;
let lastLiveFrameMs = 0;
let otaBusy = false;
const liveImgData = ctx.createImageData(240, 240);

function drawPreviewLoop(nowMs) {
  if (liveMirrorActive && (nowMs - lastLiveFrameMs < 2500)) {
    requestAnimationFrame(drawPreviewLoop);
    return;
  }
  if (liveMirrorActive) {
    liveMirrorActive = false;
    const hint = document.querySelector(".cube-touch-hint");
    if (hint) hint.textContent = "Top Touch Sensor · Click preview to pet";
  }

  const t = nowMs * 0.001;
  const d = state.device;
  const pal = PALETTES[d.theme] || PALETTES.classic;
  const nowDate = new Date();
  const hr = d.time_valid ? d.hour : nowDate.getHours();
  const mn = d.time_valid ? d.minute : nowDate.getMinutes();

  const isSleeping = Boolean(d.sleeping) || d.mood === "sleepy";
  const isHappy = Boolean(d.happy) || d.mood === "happy" || nowMs < localHappyUntil;
  const tp = d.time_preview || "auto";
  let isNight, isDusk, isMorning;
  if (tp === "morning") { isNight = false; isMorning = true; isDusk = false; }
  else if (tp === "day") { isNight = false; isMorning = false; isDusk = false; }
  else if (tp === "sunset") { isNight = false; isMorning = false; isDusk = true; }
  else if (tp === "night") { isNight = true; isMorning = false; isDusk = false; }
  else {
    isNight = isSleeping || hr >= 20 || hr < 6;
    isDusk = !isNight && hr >= 17 && hr < 20;
    isMorning = !isNight && hr >= 6 && hr < 11;
  }
  if (d.mood === "sunny" && tp === "auto") { isNight = false; isDusk = false; isMorning = false; }
  if (d.mood === "windy" && tp === "auto") { isNight = false; isDusk = false; }

  const wCode = d.weather_code ?? 0;
  const alertKind = d.alert || "none";
  const isTornado = d.mood === "tornado" || (d.mood === "auto" && alertKind === "tornado");
  const isStormy = !isTornado && (d.mood === "stormy" || (d.mood === "auto" && ((d.weather_valid && wCode >= 95) || alertKind === "storm")));
  const isRainy = d.mood === "rainy" || isStormy || (d.mood === "auto" && d.weather_valid && ((wCode >= 51 && wCode <= 67) || (wCode >= 80 && wCode <= 82)));
  const isWindy = !isTornado && !isStormy && (d.mood === "windy" || (d.mood === "auto" && ((d.wind_kmh || 0) >= 32 || alertKind === "windy")));
  const isSnowy = !isTornado && !isStormy && (d.mood === "snowy" || (d.mood === "auto" && d.weather_valid && ((wCode >= 71 && wCode <= 77) || (wCode >= 85 && wCode <= 86))));
  const isChilly = !isTornado && !isStormy && (d.mood === "chilly" || isSnowy || (d.mood === "auto" && d.weather_valid && d.temp_c <= 7.5));
  const isSunnyWarm = d.mood === "sunny" || (!isNight && !isRainy && !isSnowy && !isTornado && !isWindy && d.mood === "auto" && d.weather_valid && wCode <= 1 && d.temp_c >= 24);
  const lPhase = nowMs % 3200;
  const lightning = isStormy && ((lPhase > 2500 && lPhase < 2630) || (lPhase > 2700 && lPhase < 2840));
  const isDancing = Boolean(d.media_playing) && !isSleeping && !isTornado && !isWindy;
  const danceSway = isDancing ? Math.sin(t * 6.5) * 5 : 0;
  const isBlinking = (nowMs % 3800) > 3620;
  const bob = isHappy && !isSleeping
    ? -Math.abs(Math.sin(t * 9.5)) * 10
    : (isDancing ? -Math.abs(Math.sin(t * 6.5)) * 7 : Math.sin(t * 2.6) * 2.5);

  ctx.clearRect(0, 0, 240, 240);

  if (d.mode === "clock") {
    const g = ctx.createLinearGradient(0, 0, 0, 240);
    g.addColorStop(0, pal.clockTop);
    g.addColorStop(1, pal.clockBot);
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, 240, 240);

    // Time
    let hDisp = hr;
    const isPm = hr >= 12;
    if (!d.use_24h) { hDisp = hr % 12 || 12; }
    const tStr = d.use_24h ? `${String(hDisp).padStart(2, "0")}:${String(mn).padStart(2, "0")}` : `${hDisp}:${String(mn).padStart(2, "0")}`;
    ctx.fillStyle = "#b8c7b2";
    ctx.font = "600 13px 'Segoe UI', sans-serif";
    ctx.textAlign = "center";
    ctx.fillText(d.name || "Sprout", 120, 26);

    ctx.fillStyle = "#fcf4e4";
    ctx.font = "700 44px 'Segoe UI', sans-serif";
    ctx.fillText(tStr, d.use_24h ? 120 : 102, 86);

    if (!d.use_24h) {
      ctx.fillStyle = pal.accent;
      ctx.beginPath();
      ctx.roundRect(178, 56, 36, 22, 8);
      ctx.fill();
      ctx.fillStyle = "#fffaf4";
      ctx.font = "700 12px 'Segoe UI', sans-serif";
      ctx.fillText(isPm ? "PM" : "AM", 196, 71);
    }

    const days = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"];
    const mos = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];
    ctx.fillStyle = "#b8c7b2";
    ctx.font = "600 16px 'Segoe UI', sans-serif";
    ctx.fillText(`${days[nowDate.getDay()]}, ${mos[nowDate.getMonth()]} ${nowDate.getDate()}`, 120, 120);

    // Cozy Clock Now Playing pill!
    if (d.media_playing && d.media_title) {
      ctx.fillStyle = "rgba(46,66,54,0.85)";
      ctx.strokeStyle = pal.accent;
      ctx.lineWidth = 1.5;
      ctx.beginPath(); ctx.roundRect(18, 138, 204, 24, 12); ctx.fill(); ctx.stroke();
      ctx.fillStyle = "#fcf4e4";
      ctx.font = "600 11.5px 'Segoe UI', sans-serif";
      const npTxt = `♪ ${d.media_title}${d.media_artist ? " - " + d.media_artist : ""}`;
      ctx.fillText(npTxt.slice(0, 28), 120, 154);
    }

    // Meadow + mini Sprout
    ctx.fillStyle = pal.hillB;
    ctx.beginPath(); ctx.ellipse(120, 234, 150, 34, 0, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = pal.hillF;
    ctx.beginPath(); ctx.ellipse(120, 240, 155, 28, 0, 0, Math.PI * 2); ctx.fill();

    // Mini Sprout
    const mx = 120 + danceSway, my = 206 + bob * 0.7;
    ctx.fillStyle = pal.stem;
    ctx.beginPath(); ctx.roundRect(mx - 11, my - 8, 22, 20, 8); ctx.fill();
    const mCapX = mx + (isDancing ? danceSway * 0.5 : 0);
    ctx.fillStyle = pal.capMain;
    ctx.beginPath(); ctx.ellipse(mCapX, my - 15, 21, 13, 0, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = pal.capSpot;
    ctx.beginPath(); ctx.arc(mCapX - 8, my - 17, 3, 0, Math.PI * 2); ctx.arc(mCapX + 8, my - 18, 3, 0, Math.PI * 2); ctx.fill();
    if (isDancing) {
      const nCols = ["#feda76", "#f886a8"];
      for (let i = 0; i < 2; i++) {
        const p = (t * 0.85 + i * 0.5) % 1;
        ctx.fillStyle = nCols[i];
        ctx.font = "700 13px 'Segoe UI', sans-serif";
        ctx.fillText("♪", 120 + (i === 0 ? -28 : 26) + Math.sin(t * 4 + i * 2) * 4, 194 - p * 22);
      }
    }
    ctx.fillStyle = pal.eye;
    ctx.beginPath(); ctx.arc(mx - 5, my - 1, 2, 0, Math.PI * 2); ctx.arc(mx + 5, my - 1, 2, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = pal.blush;
    ctx.beginPath(); ctx.ellipse(mx - 8, my + 2, 2.5, 1.5, 0, 0, Math.PI * 2); ctx.ellipse(mx + 8, my + 2, 2.5, 1.5, 0, 0, Math.PI * 2); ctx.fill();
  } else {
    // PET LOG-HOME SCENE
    const g = ctx.createLinearGradient(0, 0, 0, 175);
    if (isTornado) { g.addColorStop(0, "#223430"); g.addColorStop(1, "#4a6052"); }
    else if (isStormy) {
      g.addColorStop(0, lightning ? "#8894ae" : "#222a40");
      g.addColorStop(1, lightning ? "#b8c2d4" : "#4e5a70");
    }
    else if (isNight) { g.addColorStop(0, "#141a30"); g.addColorStop(1, "#242e4a"); }
    else if (isRainy) { g.addColorStop(0, "#526476"); g.addColorStop(1, "#8a9ca8"); }
    else if (isSnowy) { g.addColorStop(0, "#7e94ae"); g.addColorStop(1, "#ccdae8"); }
    else if (isDusk) { g.addColorStop(0, "#604c7e"); g.addColorStop(1, "#ea9874"); }
    else if (isMorning) { g.addColorStop(0, "#80b2d8"); g.addColorStop(1, "#f8d2b2"); }
    else { g.addColorStop(0, "#70b0da"); g.addColorStop(1, "#cae8e0"); }
    ctx.fillStyle = g;
    ctx.fillRect(0, 0, 240, 180);

    // Storm clouds + lightning OR Moon/Sun
    if (isTornado || isStormy) {
      ctx.fillStyle = lightning ? "#c8d4e8" : "#3a4654";
      for (const [cx, cy, cr] of [[30,32,20],[70,28,24],[120,30,26],[172,32,22],[214,34,18]]) {
        ctx.beginPath(); ctx.arc(cx, cy, cr, 0, Math.PI * 2); ctx.fill();
      }
      if (lightning) {
        ctx.strokeStyle = "#fff6a8"; ctx.lineWidth = 4;
        ctx.beginPath(); ctx.moveTo(118,44); ctx.lineTo(106,72); ctx.lineTo(122,78); ctx.lineTo(102,118); ctx.lineTo(116,122); ctx.lineTo(98,158); ctx.stroke();
        ctx.strokeStyle = "#ffffff"; ctx.lineWidth = 1.8; ctx.stroke();
      }
    } else if (isNight) {
      ctx.fillStyle = "#fef2b8";
      ctx.beginPath(); ctx.arc(42, 42, 13, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = "#1c243d";
      ctx.beginPath(); ctx.arc(49, 38, 11, 0, Math.PI * 2); ctx.fill();
    } else if (!isRainy && !isSnowy) {
      ctx.fillStyle = "#ffe070";
      ctx.beginPath(); ctx.arc(46, 44, 13, 0, Math.PI * 2); ctx.fill();
    }

    // Hills
    ctx.fillStyle = (isNight || isStormy || isTornado) ? "#2a4134" : pal.hillB;
    ctx.beginPath(); ctx.ellipse(70, 190, 115, 48, 0, 0, Math.PI * 2); ctx.fill();

    // Swirling Tornado Funnel in background!
    if (isTornado) {
      const bx = 114 + Math.sin(t * 1.6) * 14;
      for (let i = 0; i < 11; i++) {
        const frac = i / 10;
        const y = 50 + i * 10;
        const wob = Math.sin(t * 7.5 - i * 0.65) * (3 + frac * 7);
        const rx = 32 * (1 - frac * 0.8);
        ctx.fillStyle = (i % 2 === 0) ? "#404e4c" : "#667672";
        ctx.beginPath(); ctx.ellipse(bx + wob, y, rx, 5, 0, 0, Math.PI * 2); ctx.fill();
      }
      for (let i = 0; i < 6; i++) {
        const ang = t * 5.2 + i * 1.15;
        ctx.fillStyle = (i % 2 === 0) ? "#5e9c54" : "#846c52";
        ctx.beginPath(); ctx.ellipse(bx + Math.cos(ang) * 20, 74 + (i % 3) * 26, 3, 2, 0, 0, Math.PI * 2); ctx.fill();
      }
    }

    ctx.fillStyle = (isNight || isStormy || isTornado) ? "#344e3c" : pal.hillF;
    ctx.fillRect(0, 178, 240, 62);

    // Mossy Log Home
    ctx.fillStyle = "#8e7262";
    ctx.beginPath(); ctx.roundRect(148, 92, 18, 28, 3); ctx.fill();
    ctx.fillStyle = "#8a6042";
    ctx.beginPath(); ctx.roundRect(130, 114, 100, 78, 24); ctx.fill();
    ctx.fillStyle = "#cca67a";
    ctx.beginPath(); ctx.ellipse(178, 156, 36, 34, 0, 0, Math.PI * 2); ctx.fill();
    // Doorway
    ctx.fillStyle = isSleeping ? "#f2b658" : "#38261e";
    ctx.beginPath();
    ctx.arc(178, 161, 18, Math.PI, 0);
    ctx.lineTo(196, 189);
    ctx.lineTo(160, 189);
    ctx.closePath();
    ctx.fill();
    // Window
    ctx.fillStyle = "#62402a";
    ctx.beginPath(); ctx.arc(216, 152, 11, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = (isNight || isDusk || isSleeping) ? "#fed672" : "#acd2e2";
    ctx.beginPath(); ctx.arc(216, 152, 8, 0, Math.PI * 2); ctx.fill();
    // Moss roof
    ctx.fillStyle = pal.mossL;
    for (const [mx, my, mr] of [[138,118,10],[154,114,12],[172,112,13],[192,114,12],[210,117,11],[223,121,8]]) {
      ctx.beginPath(); ctx.arc(mx, my, mr, 0, Math.PI * 2); ctx.fill();
    }

    if (isSleeping) {
      // Sprout tucked inside doorway!
      const sx = 178, sy = 174 + Math.sin(t * 1.4) * 1.5;
      ctx.fillStyle = pal.stem;
      ctx.beginPath(); ctx.roundRect(sx - 12, sy - 4, 24, 18, 8); ctx.fill();
      ctx.fillStyle = pal.capMain;
      ctx.beginPath(); ctx.ellipse(sx, sy - 11, 18, 11, 0, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = pal.capSpot;
      ctx.beginPath(); ctx.arc(sx - 6, sy - 13, 3, 0, Math.PI * 2); ctx.arc(sx + 6, sy - 14, 3, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = pal.mossL;
      ctx.beginPath(); ctx.roundRect(sx - 17, sy + 5, 34, 11, 5); ctx.fill();
      ctx.fillStyle = "#f2ecce";
      ctx.font = "700 13px 'Segoe UI', sans-serif";
      const zp = (t * 0.45) % 1;
      ctx.fillText("Z", sx + 14 + zp * 12, sy - 18 - zp * 24);
    } else {
      // Awake Sprout (including silly Windy fly-away & waddle-run-back animation!)
      let sx = 78 + danceSway, sy = 172 + bob, sc = 1.0, panicked = false;
      if (isWindy && !isHappy) {
        const wp = t % 6.4;
        if (wp < 1.5) { sx = 78 + wp * 4 + (Math.floor(nowMs / 45) % 2 ? -2 : 2); }
        else if (wp < 3.2) {
          const u = (wp - 1.5) / 1.7;
          sx = 84 + u * 92; sy = 170 - Math.sin(u * 2.4) * 68 - u * 24; sc = 1.0 - u * 0.56; panicked = true;
        } else if (wp < 5.5) {
          const u = (wp - 3.2) / 2.3;
          sx = 166 - u * 88; sy = 142 + u * 30 - Math.abs(Math.sin(t * 22)) * (4 + u * 5); sc = 0.44 + u * 0.56;
        }
      }
      ctx.save();
      ctx.translate(sx, sy);
      ctx.scale(sc, sc);
      if (!panicked) {
        ctx.fillStyle = pal.mossD;
        ctx.beginPath(); ctx.ellipse(0, 34, 26, 6, 0, 0, Math.PI * 2); ctx.fill();
      }
      // Stem
      ctx.fillStyle = pal.stem;
      ctx.beginPath(); ctx.roundRect(-22, -14, 44, 40, 17); ctx.fill();
      // Arms
      const wave = isDancing ? Math.sin(t * 6.5) * 8 : 0;
      const armYL = isTornado ? -10 : (isHappy ? 2 : (isDancing ? 6 - wave : 12));
      const armYR = isTornado ? -10 : (isHappy ? 2 : (isDancing ? 6 + wave : 12));
      ctx.beginPath();
      ctx.arc(-24, armYL, 5.5, 0, Math.PI * 2);
      ctx.arc(24, armYR, 5.5, 0, Math.PI * 2);
      ctx.fill();
      // Scarf if chilly
      if (isChilly) {
        ctx.fillStyle = pal.scarfA;
        ctx.beginPath(); ctx.roundRect(-23, 14, 46, 8, 4); ctx.fill();
        ctx.beginPath(); ctx.roundRect(8, 18, 9, 13, 3); ctx.fill();
      }
      // Cap (lifted cleanly above Sprout's eyes)
      ctx.fillStyle = pal.capDark;
      ctx.beginPath(); ctx.ellipse(0, -27, 45, 25, 0, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = pal.capMain;
      ctx.beginPath(); ctx.ellipse(0, -31, 45, 25, 0, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = pal.capSpot;
      ctx.beginPath(); ctx.ellipse(-22, -33, 8, 6, 0, 0, Math.PI * 2); ctx.fill();
      ctx.beginPath(); ctx.ellipse(20, -35, 9, 7, 0, 0, Math.PI * 2); ctx.fill();
      ctx.beginPath(); ctx.ellipse(-2, -45, 10, 6, 0, 0, Math.PI * 2); ctx.fill();

      // Cute Hat / Seasonal Accessory!
      const acc = d.active_accessory || "none";
      if (!isRainy && acc !== "none") {
        if (acc === "leaf") {
          const wig = Math.sin(t * 3.5) * 2;
          ctx.strokeStyle = "#529448"; ctx.lineWidth = 2.5;
          ctx.beginPath(); ctx.moveTo(0, -52); ctx.lineTo(wig, -66); ctx.stroke();
          ctx.fillStyle = "#7ac660";
          ctx.beginPath(); ctx.ellipse(-7 + wig, -65, 7, 4, -0.3, 0, Math.PI * 2); ctx.fill();
          ctx.beginPath(); ctx.ellipse(8 + wig, -67, 8, 4, 0.3, 0, Math.PI * 2); ctx.fill();
        } else if (acc === "flower") {
          ctx.strokeStyle = "#5e9e56"; ctx.lineWidth = 2.5;
          ctx.beginPath(); ctx.moveTo(-22, -42); ctx.lineTo(22, -42); ctx.stroke();
          const fCols = ["#fec0d2", "#fee886", "#d4bafa", "#fff6e8"];
          [-17, -6, 6, 17].forEach((fx, i) => {
            ctx.fillStyle = fCols[i];
            ctx.beginPath(); ctx.arc(fx, -44 + (i === 0 || i === 3 ? 2 : 0), 4.5, 0, Math.PI * 2); ctx.fill();
            ctx.fillStyle = "#f8c44c";
            ctx.beginPath(); ctx.arc(fx, -44 + (i === 0 || i === 3 ? 2 : 0), 2, 0, Math.PI * 2); ctx.fill();
          });
        } else if (acc === "bow") {
          ctx.fillStyle = "#fce084";
          ctx.beginPath(); ctx.ellipse(12, -49, 7, 4.5, -0.2, 0, Math.PI * 2); ctx.fill();
          ctx.beginPath(); ctx.ellipse(28, -46, 7, 4.5, 0.2, 0, Math.PI * 2); ctx.fill();
          ctx.fillStyle = "#deb24c";
          ctx.beginPath(); ctx.arc(20, -47, 3.5, 0, Math.PI * 2); ctx.fill();
        } else if (acc === "witch") {
          ctx.fillStyle = "#382a4a";
          ctx.beginPath(); ctx.ellipse(0, -46, 33, 7, 0, 0, Math.PI * 2); ctx.fill();
          ctx.fillStyle = "#4e3a66";
          ctx.beginPath(); ctx.moveTo(-20, -47); ctx.lineTo(20, -47); ctx.lineTo(4, -78); ctx.closePath(); ctx.fill();
          ctx.fillStyle = "#eec252";
          ctx.fillRect(-15, -52, 30, 4);
        } else if (acc === "beanie") {
          ctx.fillStyle = "#c6383e";
          ctx.beginPath(); ctx.arc(0, -54, 17, Math.PI, 0); ctx.lineTo(20, -48); ctx.lineTo(-20, -48); ctx.closePath(); ctx.fill();
          ctx.fillStyle = "#fef8ee";
          ctx.beginPath(); ctx.roundRect(-24, -51, 48, 9, 5); ctx.fill();
          ctx.beginPath(); ctx.arc(15, -68, 6, 0, Math.PI * 2); ctx.fill();
        }
      }

      // Face
      const fy = 4;
      ctx.fillStyle = pal.blush;
      ctx.beginPath(); ctx.ellipse(-15, fy + 6, 5, 3, 0, 0, Math.PI * 2); ctx.fill();
      ctx.beginPath(); ctx.ellipse(15, fy + 6, 5, 3, 0, 0, Math.PI * 2); ctx.fill();

      if (panicked) {
        ctx.strokeStyle = pal.eye; ctx.lineWidth = 2.2;
        ctx.beginPath(); ctx.moveTo(-12, fy - 3); ctx.lineTo(-7, fy); ctx.lineTo(-12, fy + 3); ctx.stroke();
        ctx.beginPath(); ctx.moveTo(12, fy - 3); ctx.lineTo(7, fy); ctx.lineTo(12, fy + 3); ctx.stroke();
      } else if (isTornado || lightning) {
        ctx.fillStyle = "#ffffff"; ctx.strokeStyle = pal.eye; ctx.lineWidth = 1.6;
        ctx.beginPath(); ctx.arc(-9, fy, 6, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.beginPath(); ctx.arc(9, fy, 6, 0, Math.PI * 2); ctx.fill(); ctx.stroke();
        ctx.fillStyle = pal.eye;
        ctx.beginPath(); ctx.arc(-8, fy, 2.8, 0, Math.PI * 2); ctx.arc(10, fy, 2.8, 0, Math.PI * 2); ctx.fill();
      } else if (isHappy) {
        ctx.strokeStyle = pal.eye; ctx.lineWidth = 2.2;
        ctx.beginPath(); ctx.moveTo(-13, fy + 2); ctx.lineTo(-9, fy - 3); ctx.lineTo(-5, fy + 2); ctx.stroke();
        ctx.beginPath(); ctx.moveTo(5, fy + 2); ctx.lineTo(9, fy - 3); ctx.lineTo(13, fy + 2); ctx.stroke();
      } else if (isSunnyWarm) {
        ctx.fillStyle = "#fad660";
        ctx.beginPath(); ctx.arc(-9, fy, 7, 0, Math.PI * 2); ctx.arc(9, fy, 7, 0, Math.PI * 2); ctx.fill();
        ctx.fillStyle = "#24242c";
        ctx.beginPath(); ctx.arc(-9, fy, 5, 0, Math.PI * 2); ctx.arc(9, fy, 5, 0, Math.PI * 2); ctx.fill();
      } else if (isBlinking) {
        ctx.fillStyle = pal.eye;
        ctx.fillRect(-13, fy, 8, 2);
        ctx.fillRect(5, fy, 8, 2);
      } else {
        ctx.fillStyle = pal.eye;
        ctx.beginPath(); ctx.arc(-9, fy, 4.6, 0, Math.PI * 2); ctx.arc(9, fy, 4.6, 0, Math.PI * 2); ctx.fill();
        ctx.fillStyle = "#ffffff";
        ctx.beginPath(); ctx.arc(-10.5, fy - 1.8, 1.5, 0, Math.PI * 2); ctx.arc(7.5, fy - 1.8, 1.5, 0, Math.PI * 2); ctx.fill();
        // Tiny wire reading glasses when Focus timer is active!
        if (d.timer_running) {
          ctx.strokeStyle = "#deb256"; ctx.lineWidth = 1.5;
          ctx.beginPath(); ctx.arc(-9, fy, 7, 0, Math.PI * 2); ctx.stroke();
          ctx.beginPath(); ctx.arc(9, fy, 7, 0, Math.PI * 2); ctx.stroke();
          ctx.beginPath(); ctx.moveTo(-2, fy); ctx.lineTo(2, fy); ctx.stroke();
        }
      }

      // Leaf Umbrella in rain/storm
      if (isRainy) {
        ctx.strokeStyle = "#7e5634"; ctx.lineWidth = 2.5;
        ctx.beginPath(); ctx.moveTo(-24, 10); ctx.lineTo(-16, -60); ctx.stroke();
        ctx.fillStyle = "#62b260";
        ctx.beginPath(); ctx.ellipse(-6, -64, 33, 10, 0, 0, Math.PI * 2); ctx.fill();
      }
      ctx.restore();

      if (isDancing) {
        const nCols = ["#feda70", "#f886a8", "#84e0f6"];
        const nOffX = [-36, 40, 8];
        for (let i = 0; i < 3; i++) {
          const p = (t * 0.72 + i * 0.33) % 1;
          ctx.fillStyle = nCols[i];
          ctx.font = "700 16px 'Segoe UI', sans-serif";
          ctx.fillText("♪", 78 + nOffX[i] + Math.sin(t * 3.8 + i * 2.1) * 6, 122 - p * 44);
        }
      }
    }

    // Wind streaks / Rain / Snow / Fireflies
    if (isWindy) {
      ctx.strokeStyle = "rgba(245,250,248,0.85)"; ctx.lineWidth = 2;
      for (let i = 0; i < 6; i++) {
        const gx = ((nowMs * 0.25) + i * 67) % 300 - 50;
        const gy = 54 + i * 28 + Math.sin(t * 4 + i) * 6;
        ctx.beginPath(); ctx.moveTo(gx, gy); ctx.lineTo(gx + 34, gy); ctx.stroke();
      }
      for (let i = 0; i < 6; i++) {
        const lx = ((nowMs * 0.2) + i * 51) % 260 - 15;
        const ly = 72 + i * 22 + Math.sin(t * 7 + i * 1.4) * 12;
        ctx.fillStyle = (i % 2 === 0) ? pal.mossL : "#fce27e";
        ctx.beginPath(); ctx.ellipse(lx, ly, 4, 2, 0.3, 0, Math.PI * 2); ctx.fill();
      }
    } else if (isRainy || isTornado) {
      ctx.strokeStyle = lightning ? "#f4faff" : "#b2daf6"; ctx.lineWidth = 1.4;
      for (let i = 0; i < (isStormy ? 24 : 16); i++) {
        const rx = (i * 37 + nowMs * 0.08) % 240;
        const ry = (i * 53 + nowMs * (isStormy ? 0.2 : 0.14)) % 240;
        ctx.beginPath(); ctx.moveTo(rx, ry); ctx.lineTo(rx - 4, ry + 9); ctx.stroke();
      }
    } else if (isSnowy) {
      ctx.fillStyle = "#ffffff";
      for (let i = 0; i < 16; i++) {
        const rx = (i * 41 + Math.sin(t + i) * 14 + 240) % 240;
        const ry = (i * 29 + nowMs * 0.04) % 240;
        ctx.beginPath(); ctx.arc(rx, ry, 2, 0, Math.PI * 2); ctx.fill();
      }
    } else if (isNight || isDusk) {
      for (let i = 0; i < 6; i++) {
        const fx = 26 + i * 36 + Math.sin(t + i * 1.7) * 12;
        const fy = 115 + (i % 3) * 32 + Math.cos(t * 1.3 + i) * 8;
        if (Math.sin(t * 3 + i * 2) > -0.2) {
          ctx.fillStyle = "rgba(255,242,138,0.85)";
          ctx.beginPath(); ctx.arc(fx, fy, 2.2, 0, Math.PI * 2); ctx.fill();
        }
      }
    }
  }

  // Speech bubble OR Focus timer top pill preview
  if (d.bubble_active && d.bubble_text) {
    ctx.fillStyle = "#fef8ec";
    ctx.strokeStyle = "#846a54";
    ctx.lineWidth = 2;
    ctx.beginPath(); ctx.roundRect(10, 8, 220, 44, 12); ctx.fill(); ctx.stroke();
    ctx.fillStyle = "#342822";
    ctx.font = "600 12.5px 'Segoe UI', sans-serif";
    ctx.textAlign = "center";
    ctx.fillText(d.bubble_text.slice(0, 32), 120, 34);
  } else if (d.timer_running && d.mode !== "clock") {
    const rm = Math.floor((d.timer_rem || 0) / 60);
    const rs = (d.timer_rem || 0) % 60;
    ctx.fillStyle = "#222e28";
    ctx.strokeStyle = pal.accent;
    ctx.lineWidth = 1.5;
    ctx.beginPath(); ctx.roundRect(44, 8, 152, 26, 12); ctx.fill(); ctx.stroke();
    ctx.fillStyle = "#fef6e8";
    ctx.font = "700 12.5px 'Segoe UI', sans-serif";
    ctx.textAlign = "center";
    ctx.fillText(`${d.timer_label || "Focus"} ${String(rm).padStart(2, "0")}:${String(rs).padStart(2, "0")}`, 120, 25);
  }

  // Celebration confetti when focus completes!
  if (d.confetti) {
    const cCols = ["#f87284", "#fee072", "#84ce7a", "#7ecaf8", "#d6a8f8"];
    for (let i = 0; i < 16; i++) {
      ctx.fillStyle = cCols[i % 5];
      const cx = (i * 43 + Math.sin(t * 3 + i) * 14 + 240) % 240;
      const cy = (i * 31 + nowMs * 0.08) % 240;
      ctx.fillRect(cx, cy, 4, 3);
    }
  }

  // Floating Hearts
  localHearts = localHearts.filter((h) => nowMs - h.born < h.life);
  for (const h of localHearts) {
    h.x += h.vx + Math.sin(t * 6) * 0.25;
    h.y += h.vy;
    drawHeart2D(h.x, h.y, 4.5, pal.heart);
  }

  requestAnimationFrame(drawPreviewLoop);
}

/* ========================================================
   Event Wiring (Connect UI controls to Python pywebview API)
   ======================================================== */
async function apiCall(method, ...args) {
  if (!window.pywebview || !window.pywebview.api) return null;
  const res = await window.pywebview.api[method](...args);
  if (res && (res.connection || res.device || res.settings)) {
    applyState(res);
  }
  return res;
}

function wireEvents() {
  // Tabs
  document.querySelectorAll(".tab-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      document.querySelectorAll(".tab-btn").forEach((b) => b.classList.remove("active"));
      document.querySelectorAll(".tab-panel").forEach((p) => p.classList.remove("active"));
      btn.classList.add("active");
      document.getElementById("tab-" + btn.dataset.tab).classList.add("active");
    });
  });

  // Top bar
  document.getElementById("btnReconnect").addEventListener("click", async () => {
    showToast("Searching for Sprout...");
    await apiCall("reconnect");
  });

  document.getElementById("btnUiTheme").addEventListener("click", async () => {
    const next = (state.settings.ui_theme === "light") ? "dark" : "light";
    await apiCall("set_ui_theme", next);
  });

  // Quick actions & clickable preview
  const doPet = async () => {
    spawnPreviewHearts(5);
    await apiCall("pet_sprout");
  };
  document.getElementById("btnPet").addEventListener("click", doPet);
  document.querySelector(".cube-frame").addEventListener("click", doPet);

  document.getElementById("btnToggleMode").addEventListener("click", async () => {
    const next = state.device.mode === "clock" ? "pet" : "clock";
    await apiCall("set_mode", next);
  });

  document.getElementById("btnToggleSleep").addEventListener("click", async () => {
    await apiCall("set_sleep", !state.device.sleeping);
  });

  // Themes & moods
  document.querySelectorAll("#themeGrid .theme-chip").forEach((btn) => {
    btn.addEventListener("click", async () => {
      await apiCall("set_theme", btn.dataset.theme);
      showToast(`Theme: ${btn.textContent.trim()}`);
    });
  });

  document.querySelectorAll("#moodGrid .pill-btn").forEach((btn) => {
    btn.addEventListener("click", async () => {
      await apiCall("set_mood", btn.dataset.mood);
    });
  });

  document.querySelectorAll("#timeGrid .pill-btn").forEach((btn) => {
    btn.addEventListener("click", async () => {
      await apiCall("set_time_preview", btn.dataset.time);
    });
  });

  document.querySelectorAll("#accGrid .pill-btn").forEach((btn) => {
    btn.addEventListener("click", async () => {
      await apiCall("set_accessory", btn.dataset.acc);
      showToast(`Accessory: ${btn.textContent.trim()}`);
    });
  });

  // Scheduled Daily Reminders
  document.getElementById("btnAddReminder").addEventListener("click", async () => {
    const tVal = document.getElementById("inpRemTime").value;
    const txtVal = document.getElementById("inpRemText").value.trim();
    if (!tVal || !txtVal) return;
    document.getElementById("inpRemText").value = "";
    await apiCall("add_reminder", tVal, txtVal);
    showToast(`Daily reminder set for ${tVal}!`);
  });

  // Cozy Focus / Pomodoro Timer
  document.querySelectorAll(".timer-preset").forEach((btn) => {
    btn.addEventListener("click", async () => {
      const m = Number(btn.dataset.mins);
      document.getElementById("inpCustomMins").value = m;
      await apiCall("start_timer", m, btn.dataset.label || "Focus");
      showToast(`Started ${m} min ${btn.dataset.label || "Focus"}!`);
    });
  });

  document.getElementById("btnStartTimer").addEventListener("click", async () => {
    const m = Math.max(1, Math.min(120, Number(document.getElementById("inpCustomMins").value || 25)));
    await apiCall("start_timer", m, "Focus");
    showToast(`Started ${m} min Focus timer!`);
  });
  document.getElementById("btnPauseTimer").addEventListener("click", () => apiCall("pause_timer"));
  document.getElementById("btnStopTimer").addEventListener("click", async () => {
    await apiCall("stop_timer");
    showToast("Focus timer stopped");
  });

  document.getElementById("chkNowPlaying").addEventListener("change", (e) => {
    apiCall("set_now_playing_enabled", e.target.checked);
  });

  // One-Click Wireless Firmware Update (OTA) & GitHub App Auto-Updater
  document.getElementById("btnOtaUpdate").addEventListener("click", async () => {
    const fb = document.getElementById("wifiFeedback");
    fb.textContent = "Beaming latest firmware to Sprout over Wi-Fi (~15s)...";
    otaBusy = true;
    try {
      const res = await apiCall("ota_update_firmware");
      if (res && res.ok) {
        fb.textContent = res.ota_message || "Sprout updated wirelessly!";
        showToast("Wireless OTA update complete!");
      } else {
        fb.textContent = (res && res.error) || "Wireless OTA failed.";
      }
    } finally {
      otaBusy = false;
    }
  });

  document.getElementById("btnCheckUpdates").addEventListener("click", async () => {
    const fb = document.getElementById("wifiFeedback");
    fb.textContent = "Checking GitHub Releases...";
    updateBannerDismissed = false;
    const res = await apiCall("check_updates");
    const chk = res && res.update_check;
    if (chk && chk.ok) {
      if (chk.update_available) {
        fb.textContent = `New release v${chk.latest_version} available! Click Update & Restart above.`;
        showToast(`Sprout v${chk.latest_version} available!`);
      } else {
        fb.textContent = `You're up to date (v${chk.current_version})!`;
        showToast("Sprout is up to date!");
      }
    } else {
      fb.textContent = (chk && chk.error) || "Could not reach GitHub Releases.";
    }
  });

  document.getElementById("btnInstallUpdate").addEventListener("click", async () => {
    showToast("Downloading update from GitHub...");
    const res = await apiCall("install_app_update");
    if (res && !res.ok) {
      showToast(res.error || "Update failed");
    }
  });

  document.getElementById("btnDismissUpdate").addEventListener("click", () => {
    updateBannerDismissed = true;
    document.getElementById("updateBanner").classList.add("hidden");
  });

  // First-Time USB Cube Flasher
  document.getElementById("btnRefreshPorts").addEventListener("click", async () => {
    await apiCall("refresh_usb_ports");
    showToast("Refreshed USB COM ports");
  });

  document.getElementById("btnUsbFlash").addEventListener("click", async () => {
    const port = document.getElementById("selUsbPort").value;
    const fb = document.getElementById("flashFeedback");
    if (!port) { fb.textContent = "Connect your NM-TV-1.54 cube via USB-C and refresh ports first."; return; }
    fb.textContent = `Flashing Sprout onto ${port} (keep cable connected, ~20s)...`;
    otaBusy = true;
    try {
      const res = await apiCall("flash_cube_first_time", port, true);
      if (res && res.ok) {
        fb.textContent = res.message || "Flashed cleanly! Cube is rebooting now.";
        showToast("Sprout flashed onto cube!");
      } else {
        fb.textContent = (res && res.error) || "USB flashing failed.";
      }
    } finally {
      otaBusy = false;
    }
  });

  // Speech bubble notes
  document.querySelectorAll(".mini-chip").forEach((btn) => {
    btn.addEventListener("click", async () => {
      document.getElementById("noteInput").value = btn.dataset.note;
      const secs = Number(document.getElementById("noteDuration").value);
      await apiCall("send_note", btn.dataset.note, secs, btn.dataset.kind || "note");
      showToast("Sent to Sprout!");
    });
  });

  document.getElementById("btnSendNote").addEventListener("click", async () => {
    const txt = document.getElementById("noteInput").value.trim();
    if (!txt) return;
    const secs = Number(document.getElementById("noteDuration").value);
    await apiCall("send_note", txt, secs, "note");
    showToast("Speech bubble sent!");
  });

  document.getElementById("btnClearNote").addEventListener("click", async () => {
    document.getElementById("noteInput").value = "";
    await apiCall("clear_note");
  });

  // Nudges
  const saveNudge = async () => {
    await apiCall(
      "save_nudge_settings",
      document.getElementById("chkNudgeEnabled").checked,
      Number(document.getElementById("selNudgeInterval").value),
      document.getElementById("selNudgeKind").value
    );
    showToast("Nudge schedule saved");
  };
  document.getElementById("chkNudgeEnabled").addEventListener("change", saveNudge);
  document.getElementById("selNudgeInterval").addEventListener("change", saveNudge);
  document.getElementById("selNudgeKind").addEventListener("change", saveNudge);
  document.getElementById("btnTestHydrate").addEventListener("click", () => apiCall("test_nudge", "hydrate"));
  document.getElementById("btnTestStretch").addEventListener("click", () => apiCall("test_nudge", "stretch"));

  // Brightness sliders
  const sendBright = () => {
    const b = Number(document.getElementById("rngBright").value);
    const n = Number(document.getElementById("rngNightDim").value);
    document.getElementById("lblBright").textContent = `${b}%`;
    document.getElementById("lblNightDim").textContent = `${n}%`;
    clearTimeout(brightDebounce);
    brightDebounce = setTimeout(() => apiCall("set_brightness", b, n), 120);
  };
  document.getElementById("rngBright").addEventListener("input", sendBright);
  document.getElementById("rngNightDim").addEventListener("input", sendBright);

  // Schedule
  document.getElementById("btnSaveSchedule").addEventListener("click", async () => {
    await apiCall(
      "set_schedule",
      timeInputToMins(document.getElementById("inpWakeTime").value),
      timeInputToMins(document.getElementById("inpSleepTime").value),
      document.getElementById("chkAutoSleep").checked
    );
    showToast("Wake & bedtime schedule saved!");
  });

  document.getElementById("chkAutoSleep").addEventListener("change", async () => {
    await apiCall(
      "set_schedule",
      timeInputToMins(document.getElementById("inpWakeTime").value),
      timeInputToMins(document.getElementById("inpSleepTime").value),
      document.getElementById("chkAutoSleep").checked
    );
  });

  // Rotation & Units
  document.querySelectorAll("#rotGroup button").forEach((btn) => {
    btn.addEventListener("click", () => apiCall("set_rotation", Number(btn.dataset.rot)));
  });
  document.querySelectorAll("#clockFmtGroup button").forEach((btn) => {
    btn.addEventListener("click", () => apiCall("set_units", btn.dataset["24h"] === "true", Boolean(state.device.use_celsius)));
  });
  document.querySelectorAll("#tempUnitGroup button").forEach((btn) => {
    btn.addEventListener("click", () => apiCall("set_units", Boolean(state.device.use_24h), btn.dataset.cel === "true"));
  });

  // Weather city
  document.getElementById("btnSetCity").addEventListener("click", async () => {
    const q = document.getElementById("inpCity").value.trim();
    const fb = document.getElementById("weatherFeedback");
    fb.textContent = "Looking up location & live weather...";
    const res = await apiCall("lookup_and_set_location", q);
    if (res && res.ok) {
      fb.textContent = `Synced live weather for ${res.resolved_city}!`;
      showToast("Weather synced to Sprout!");
    } else {
      fb.textContent = (res && res.error) || "Could not find location.";
    }
  });

  document.getElementById("btnRefreshWeather").addEventListener("click", async () => {
    await apiCall("refresh_weather");
    showToast("Weather refreshed!");
  });

  // Wi-Fi setup
  document.getElementById("btnSaveWifi").addEventListener("click", async () => {
    const ssid = document.getElementById("inpSsid").value.trim();
    const pass = document.getElementById("inpWifiPass").value;
    const fb = document.getElementById("wifiFeedback");
    if (!ssid) { fb.textContent = "Please enter your Wi-Fi network name."; return; }
    fb.textContent = "Sending credentials & connecting cube (up to 12s)...";
    const res = await apiCall("setup_wifi", ssid, pass);
    const wr = res && res.wifi_setup_result;
    if (wr && wr.connected) {
      fb.textContent = `Connected! Cube IP: ${wr.ip} (sprout.local)`;
      showToast("Sprout connected to Wi-Fi!");
    } else {
      fb.textContent = "Could not connect. Check your 2.4 GHz SSID & password.";
    }
  });

  document.getElementById("btnSaveManualIp").addEventListener("click", async () => {
    const ip = document.getElementById("inpManualIp").value.trim();
    await apiCall("set_manual_ip", ip);
    showToast(ip ? `Trying ${ip}...` : "Manual IP cleared");
  });

  // Desktop preferences
  document.getElementById("chkWinNotify").addEventListener("change", (e) => apiCall("set_windows_notifications", e.target.checked));
  document.getElementById("chkMinTray").addEventListener("change", (e) => apiCall("set_minimize_to_tray", e.target.checked));
  document.getElementById("chkAutoStart").addEventListener("change", async (e) => {
    await apiCall("set_start_with_windows", e.target.checked);
    showToast(e.target.checked ? "Will start with Windows" : "Removed from Windows startup");
  });
}

function sleepMs(ms) {
  return new Promise((resolve) => setTimeout(resolve, ms));
}

async function pollLiveFrameLoop() {
  const hint = document.querySelector(".cube-touch-hint");
  while (true) {
    const hasHost = Boolean(
      (state.device && state.device.ip) ||
      (state.connection && state.connection.wifi_host) ||
      (state.settings && state.settings.manual_ip)
    );
    if (otaBusy || !hasHost || !window.pywebview || !window.pywebview.api) {
      await sleepMs(450);
      continue;
    }
    try {
      const res = await window.pywebview.api.get_live_frame();
      if (res && res.ok && res.rgb565_b64) {
        const bin = atob(res.rgb565_b64);
        if (bin.length === 240 * 240 * 2) {
          const out = liveImgData.data;
          let oi = 0;
          for (let p = 0; p < bin.length; p += 2) {
            const hi = bin.charCodeAt(p);
            const lo = bin.charCodeAt(p + 1);
            const v = (hi << 8) | lo;
            out[oi++] = ((v >> 8) & 0xF8) | ((v >> 13) & 0x07);
            out[oi++] = ((v >> 3) & 0xFC) | ((v >> 9) & 0x03);
            out[oi++] = ((v << 3) & 0xF8) | ((v >> 2) & 0x07);
            out[oi++] = 255;
          }
          ctx.putImageData(liveImgData, 0, 0);
          liveMirrorActive = true;
          lastLiveFrameMs = performance.now();
          if (hint) hint.textContent = "Live Pixel Mirror · Click preview to pet";
          await sleepMs(140);
          continue;
        }
      }
    } catch (_err) {
      // Ignore transient frame poll errors and fall back cleanly
    }
    await sleepMs(700);
  }
}

window.addEventListener("DOMContentLoaded", () => {
  wireEvents();
  requestAnimationFrame(drawPreviewLoop);
});

window.addEventListener("pywebviewready", async () => {
  await apiCall("get_state");
  pollLiveFrameLoop();
});
