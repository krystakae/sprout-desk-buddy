/* Sprout Desk Buddy: Exact 1-to-1 Local Canvas Preview & App Controller */

const SCREEN_W = 240;
const SCREEN_H = 240;

const PALETTES = {
  classic: {
    capMain: [224, 92, 86],
    capDark: [178, 60, 58],
    capHighlight: [245, 134, 126],
    capSpot: [252, 243, 224],
    capUnder: [232, 212, 184],
    stemMain: [252, 241, 220],
    stemShadow: [224, 206, 178],
    blush: [245, 146, 152],
    eyeDark: [46, 34, 32],
    hillBack: [74, 112, 72],
    hillFront: [94, 138, 82],
    mossLight: [126, 172, 98],
    mossDark: [66, 102, 58],
    flowerA: [252, 226, 126],
    flowerB: [252, 244, 232],
    clockBgTop: [30, 38, 34],
    clockBgBot: [22, 28, 25],
    clockAccent: [232, 114, 102],
    clockText: [252, 244, 228],
    clockSubtext: [178, 194, 172],
    heartColor: [248, 114, 132],
    scarfA: [116, 166, 110],
    scarfB: [246, 228, 186],
  },
  sakura: {
    capMain: [242, 146, 174],
    capDark: [204, 104, 136],
    capHighlight: [252, 186, 206],
    capSpot: [255, 246, 248],
    capUnder: [242, 220, 216],
    stemMain: [255, 246, 236],
    stemShadow: [234, 216, 206],
    blush: [248, 132, 158],
    eyeDark: [64, 42, 50],
    hillBack: [92, 126, 94],
    hillFront: [116, 154, 112],
    mossLight: [146, 184, 132],
    mossDark: [82, 114, 80],
    flowerA: [255, 198, 216],
    flowerB: [255, 248, 242],
    clockBgTop: [42, 32, 40],
    clockBgBot: [28, 22, 28],
    clockAccent: [246, 158, 184],
    clockText: [255, 244, 246],
    clockSubtext: [208, 184, 196],
    heartColor: [255, 134, 168],
    scarfA: [244, 176, 198],
    scarfB: [255, 244, 236],
  },
  sage: {
    capMain: [126, 174, 122],
    capDark: [88, 134, 88],
    capHighlight: [166, 208, 154],
    capSpot: [246, 242, 218],
    capUnder: [222, 218, 192],
    stemMain: [248, 242, 224],
    stemShadow: [216, 210, 188],
    blush: [238, 158, 146],
    eyeDark: [40, 48, 38],
    hillBack: [64, 102, 70],
    hillFront: [82, 126, 84],
    mossLight: [132, 182, 114],
    mossDark: [56, 92, 58],
    flowerA: [248, 236, 158],
    flowerB: [214, 240, 212],
    clockBgTop: [24, 36, 30],
    clockBgBot: [18, 26, 22],
    clockAccent: [148, 198, 138],
    clockText: [244, 246, 234],
    clockSubtext: [166, 194, 168],
    heartColor: [244, 142, 138],
    scarfA: [212, 154, 104],
    scarfB: [248, 240, 216],
  },
  autumn: {
    capMain: [228, 138, 66],
    capDark: [184, 96, 40],
    capHighlight: [248, 178, 104],
    capSpot: [254, 242, 214],
    capUnder: [234, 206, 170],
    stemMain: [252, 238, 214],
    stemShadow: [224, 200, 168],
    blush: [238, 134, 112],
    eyeDark: [54, 34, 24],
    hillBack: [112, 98, 60],
    hillFront: [138, 118, 68],
    mossLight: [168, 142, 74],
    mossDark: [96, 82, 48],
    flowerA: [246, 162, 76],
    flowerB: [244, 214, 128],
    clockBgTop: [40, 30, 24],
    clockBgBot: [28, 20, 16],
    clockAccent: [240, 156, 82],
    clockText: [254, 244, 224],
    clockSubtext: [204, 184, 158],
    heartColor: [244, 124, 96],
    scarfA: [184, 74, 62],
    scarfB: [248, 218, 148],
  },
  lavender: {
    capMain: [172, 138, 222],
    capDark: [132, 98, 186],
    capHighlight: [208, 182, 246],
    capSpot: [250, 244, 255],
    capUnder: [228, 218, 238],
    stemMain: [252, 246, 240],
    stemShadow: [222, 214, 220],
    blush: [242, 152, 188],
    eyeDark: [48, 38, 64],
    hillBack: [80, 108, 94],
    hillFront: [98, 132, 112],
    mossLight: [136, 174, 146],
    mossDark: [68, 96, 84],
    flowerA: [218, 192, 252],
    flowerB: [252, 242, 186],
    clockBgTop: [32, 28, 46],
    clockBgBot: [22, 18, 34],
    clockAccent: [188, 156, 238],
    clockText: [248, 244, 255],
    clockSubtext: [188, 180, 212],
    heartColor: [244, 144, 194],
    scarfA: [146, 118, 204],
    scarfB: [244, 236, 255],
  },
  blueberry: {
    capMain: [112, 156, 226],
    capDark: [74, 114, 184],
    capHighlight: [156, 194, 248],
    capSpot: [248, 250, 255],
    capUnder: [216, 224, 240],
    stemMain: [250, 248, 242],
    stemShadow: [216, 220, 232],
    blush: [244, 152, 178],
    eyeDark: [36, 44, 66],
    hillBack: [72, 108, 104],
    hillFront: [90, 134, 120],
    mossLight: [126, 178, 154],
    mossDark: [58, 92, 88],
    flowerA: [156, 198, 252],
    flowerB: [248, 248, 255],
    clockBgTop: [24, 32, 48],
    clockBgBot: [16, 22, 34],
    clockAccent: [132, 178, 244],
    clockText: [244, 248, 255],
    clockSubtext: [176, 196, 224],
    heartColor: [248, 132, 168],
    scarfA: [98, 146, 214],
    scarfB: [242, 246, 255],
  },
};

const BUNNY_COATS = {
  classic:   { furMain: [248, 240, 224], furShadow: [218, 204, 184], belly: [255, 250, 242], accentDark: [132, 108, 92],  earInner: [244, 174, 182] },
  sakura:    { furMain: [252, 236, 238], furShadow: [228, 200, 208], belly: [255, 248, 250], accentDark: [146, 104, 118], earInner: [248, 162, 188] },
  sage:      { furMain: [238, 232, 214], furShadow: [204, 198, 174], belly: [250, 246, 234], accentDark: [112, 114, 94],  earInner: [236, 178, 170] },
  autumn:    { furMain: [224, 188, 154], furShadow: [186, 146, 112], belly: [248, 234, 214], accentDark: [116, 76, 52],   earInner: [238, 164, 152] },
  lavender:  { furMain: [242, 236, 248], furShadow: [208, 198, 224], belly: [252, 248, 255], accentDark: [118, 102, 144], earInner: [234, 168, 210] },
  blueberry: { furMain: [240, 244, 252], furShadow: [198, 210, 232], belly: [252, 254, 255], accentDark: [96, 112, 146],  earInner: [236, 168, 196] },
};

const RACCOON_COATS = {
  classic:   { furMain: [166, 168, 176], furShadow: [126, 128, 138], belly: [234, 230, 222], accentDark: [64, 62, 70],    earInner: [216, 176, 174] },
  sakura:    { furMain: [182, 166, 176], furShadow: [142, 124, 138], belly: [244, 234, 236], accentDark: [82, 62, 76],    earInner: [238, 174, 190] },
  sage:      { furMain: [156, 166, 156], furShadow: [118, 128, 118], belly: [232, 234, 220], accentDark: [56, 66, 58],    earInner: [214, 182, 170] },
  autumn:    { furMain: [168, 138, 116], furShadow: [132, 104, 84],  belly: [240, 224, 202], accentDark: [74, 52, 40],    earInner: [222, 166, 148] },
  lavender:  { furMain: [160, 156, 184], furShadow: [122, 116, 148], belly: [236, 232, 246], accentDark: [62, 54, 84],    earInner: [224, 170, 206] },
  blueberry: { furMain: [152, 168, 194], furShadow: [112, 128, 158], belly: [234, 240, 248], accentDark: [48, 58, 84],    earInner: [224, 174, 196] },
};

const DOG_COATS = {
  classic:   { furMain: [220, 168, 104], furShadow: [180, 126, 70],  belly: [250, 236, 210], accentDark: [78, 56, 44],    earInner: [236, 162, 154] },
  sakura:    { furMain: [236, 188, 166], furShadow: [198, 148, 128], belly: [254, 240, 230], accentDark: [88, 58, 66],    earInner: [246, 164, 186] },
  sage:      { furMain: [202, 174, 122], furShadow: [162, 136, 88],  belly: [246, 238, 206], accentDark: [64, 62, 48],    earInner: [228, 174, 158] },
  autumn:    { furMain: [222, 144, 82],  furShadow: [178, 104, 52],  belly: [252, 226, 188], accentDark: [74, 46, 34],    earInner: [236, 158, 138] },
  lavender:  { furMain: [202, 190, 218], furShadow: [162, 148, 182], belly: [246, 242, 254], accentDark: [66, 56, 86],    earInner: [232, 170, 208] },
  blueberry: { furMain: [194, 208, 228], furShadow: [150, 168, 196], belly: [244, 248, 255], accentDark: [52, 64, 88],    earInner: [232, 170, 188] },
};

const KITTY_COATS = {
  classic:   { furMain: [248, 232, 208], furShadow: [216, 192, 162], belly: [255, 248, 238], accentDark: [216, 128, 66],  earInner: [246, 168, 178] },
  sakura:    { furMain: [252, 234, 238], furShadow: [222, 192, 202], belly: [255, 248, 250], accentDark: [224, 126, 156], earInner: [248, 158, 184] },
  sage:      { furMain: [238, 234, 214], furShadow: [198, 196, 170], belly: [252, 250, 236], accentDark: [124, 138, 98],  earInner: [236, 174, 164] },
  autumn:    { furMain: [244, 174, 96],  furShadow: [208, 134, 62],  belly: [254, 240, 216], accentDark: [178, 86, 40],   earInner: [246, 164, 150] },
  lavender:  { furMain: [238, 230, 250], furShadow: [196, 184, 218], belly: [252, 248, 255], accentDark: [138, 112, 188], earInner: [242, 168, 208] },
  blueberry: { furMain: [234, 242, 252], furShadow: [188, 202, 224], belly: [250, 252, 255], accentDark: [102, 136, 194], earInner: [242, 170, 192] },
};

const CHAR_EMOJI = { sprout: "🍄", bunny: "🐰", raccoon: "🦝", dog: "🐶", shepherd: "🐶", kitty: "🐱" };
const CHAR_LABEL = { sprout: "Sprout", bunny: "Bunny", raccoon: "Raccoon", dog: "Dog", shepherd: "Dog", kitty: "Kitty" };
const THEME_LABEL = { classic: "Classic Red", sakura: "Sakura Pink", sage: "Sage Moss", autumn: "Autumn Amber", lavender: "Lavender Mist", blueberry: "Blueberry Mist" };
const ACC_LABEL = { seasonal: "Seasonal", daily: "Daily Surprise", none: "No Hat", flower: "Flower Crown", witch: "Witch Hat", bow: "Bow", beanie: "Beanie", leaf: "Tiny Leaf", frog: "Frog Friend", beret: "Beret", halo: "Halo", cowboy: "Cowboy Hat", crown: "Crown" };

function normalizeChar(ch) {
  const s = String(ch || "sprout").toLowerCase();
  return s === "shepherd" ? "dog" : s;
}

function rgbCss(c) {
  return `rgb(${c[0]},${c[1]},${c[2]})`;
}

function lerpRgb(c1, c2, t255) {
  const t = Math.max(0, Math.min(255, t255 | 0));
  return [
    c1[0] + Math.trunc(((c2[0] - c1[0]) * t) / 255),
    c1[1] + Math.trunc(((c2[1] - c1[1]) * t) / 255),
    c1[2] + Math.trunc(((c2[2] - c1[2]) * t) / 255),
  ];
}

const WHITE = [255, 255, 255];

// Weather kind constants matching firmware/src/config.h
const WK_UNKNOWN = 0;
const WK_CLEAR = 1;
const WK_PARTLY_CLOUDY = 2;
const WK_CLOUDY = 3;
const WK_RAIN = 4;
const WK_SNOW = 5;
const WK_STORM = 6;

function weatherKindFromWmo(code) {
  if (code < 0) return WK_UNKNOWN;
  if (code === 0 || code === 1) return WK_CLEAR;
  if (code === 2) return WK_PARTLY_CLOUDY;
  if (code === 3 || code === 45 || code === 48) return WK_CLOUDY;
  if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) return WK_RAIN;
  if ((code >= 71 && code <= 77) || (code >= 85 && code <= 86)) return WK_SNOW;
  if (code >= 95) return WK_STORM;
  return WK_PARTLY_CLOUDY;
}

function weatherKindLabel(k) {
  switch (k) {
    case WK_CLEAR: return "Sunny";
    case WK_PARTLY_CLOUDY: return "Partly Cloudy";
    case WK_CLOUDY: return "Cloudy";
    case WK_RAIN: return "Rainy";
    case WK_SNOW: return "Snowy";
    case WK_STORM: return "Stormy";
    default: return "Cozy";
  }
}

function computeEasterDate(year) {
  const a = year % 19;
  const b = Math.floor(year / 100);
  const c = year % 100;
  const d = Math.floor(b / 4);
  const e = b % 4;
  const f = Math.floor((b + 8) / 25);
  const g = Math.floor((b - f + 1) / 3);
  const h = (19 * a + b - d - g + 15) % 30;
  const i = Math.floor(c / 4);
  const k = c % 4;
  const l = (32 + 2 * e + 2 * i - h - k) % 7;
  const m = Math.floor((a + 11 * h + 22 * l) / 451);
  return {
    month: Math.floor((h + l - 7 * m + 114) / 31),
    day: ((h + l - 7 * m + 114) % 31) + 1,
  };
}

function isEasterDay(year, month, day) {
  const e = computeEasterDate(year);
  return month === e.month && day === e.day;
}

function resolveActiveAccessory(pref, year, month, day) {
  if (pref === "seasonal") {
    if (month === 12 || month === 1 || month === 2) return "beanie";
    if (month >= 3 && month <= 5) return "flower";
    if (month >= 6 && month <= 8) return "leaf";
    if (month === 10) return "witch";
    return "bow";
  }
  if (pref === "daily") {
    const pool = ["flower", "witch", "bow", "beanie", "leaf", "frog", "beret", "halo", "cowboy"];
    const seed = (year * 372 + month * 31 + day) >>> 0;
    return pool[seed % 9];
  }
  return pref || "none";
}

function formatShortTime(h, m, use24h) {
  const mm = String(m).padStart(2, "0");
  if (use24h) {
    return `${String(h).padStart(2, "0")}:${mm}`;
  }
  const pm = h >= 12;
  const h12 = h % 12 || 12;
  return `${h12}:${mm}${pm ? "p" : "a"}`;
}

let state = {
  connection: { transport: "disconnected", connected: false, paired: false, paired_device_id: "", auth_lost: false },
  pairing: { paired: false, device_id: "", name: "Sprout", hostname: "", auth_lost: false },
  discovered_cubes: [],
  neighbors: [],
  device: {
    device_id: "", hostname: "", paired: false, paired_host: "", pairing_active: false,
    visits_enabled: true, auto_visits: true, visit_state: "home",
    peer_id: "", peer_name: "", peer_theme: "classic", peer_character: "sprout", peer_acc: "none", visit_rem_sec: 0,
    name: "Sprout", mode: "pet", theme: "classic", character: "sprout", mood: "auto",
    time_preview: "auto", accessory: "seasonal", active_accessory: "beanie",
    sleeping: false, auto_sleep: true, wake_min: 450, sleep_min: 1350,
    brightness: 80, night_dim: 22, rotation: 0, use_24h: false,
    use_celsius: false, pats: 0, weather_valid: false, temp_c: 20,
    wind_kmh: 0, alert: "none", alert_title: "",
    weather_code: 0, weather_label: "Cozy", bubble_active: false, bubble_kind: "note", bubble_text: "",
    weekday: 0, month: 12, day: 22,
    timer_running: false, timer_paused: false, timer_rem: 0, timer_total: 1500, timer_label: "Focus",
    confetti: false, media_playing: false, media_title: "", media_artist: "",
    on_air: false, on_air_app: "",
    friendship_level: 1, bday_month: 0, bday_day: 0,
    double_tap_action: 0, long_press_action: 0,
    cpu_pct: 0, ram_pct: 0, gpu_pct: -1,
    game_quiet: false, game_name: "", event_label: "", event_days: -1,
    treats: 0, treat_active: false, treat_kind: 0,
    fw_variant: "standard", sensors_build: false,
    buzzer_mode: "active", buzzer_style: "cozy", buzzer_quiet: true,
    imu_present: false, imu_enabled: true, imu_shake_react: true,
    imu_flip_sleep: true, imu_auto_rotate: false, imu_invert_tilt: false,
    imu_calibrated: false, imu_tilt_x: 0, imu_tilt_y: 0, imu_upright: 100, imu_shakes: 0, dizzy: false,
  },
  settings: {
    ui_theme: "dark", minimize_to_tray: true, win_notifications: true, now_playing_enabled: true,
    on_air_enabled: true, game_quiet_enabled: true, auto_update_enabled: true,
    firmware_variant: "standard",
    countdown_label: "", countdown_date: "", birthday_mmdd: "", outfits: [],
    manual_ip: "", city: "", nudge_enabled: false, nudge_interval_min: 60, nudge_kind: "alternate",
    reminders: [],
  },
  forecast: [],
  now_playing: { playing: false, title: "", artist: "" },
  on_air: { active: false, app: "", mic: false, cam: false },
  system_stats: { cpu: 0, ram: 0, gpu: -1, fullscreen: false, game_name: "" },
  release: { current_version: "1.4.2", latest_version: "1.4.2", update_available: false },
  usb_ports: [],
  firmware_variant: "standard",
  app_version: "1.4.2",
  target_fw_version: "1.4.2",
  cube_update_available: false,
  ota_bin_exists: true,
  auto_update_enabled: true,
  start_with_windows: false,
};
let updateBannerDismissed = false;
let updateDrawerOpen = false;
let otaInProgress = false;
let pairPickerOpen = false;
let pairBannerDismissed = false;
let activePairTarget = null; // { device_id, name, ip, usb_port }

let _bdayDirty = false;
let _lastBdaySig = "";
let _countdownDirty = false;
let _lastCountdownSig = "";
let _scheduleDirty = false;
let _lastScheduleSig = "";
let _gesturesDirty = false;
let _lastGesturesSig = "";
let _petNameDirty = false;
let _lastPetNameSig = "";
let _lastBrightInputMs = 0;

function maxDaysForMonth(mo) {
  return mo === 2 ? 29 : ([4, 6, 9, 11].includes(mo) ? 30 : 31);
}

function effectiveBirthday(d, s, connected) {
  if (connected && Number(d.bday_month) > 0 && Number(d.bday_day) > 0) {
    return { mo: Number(d.bday_month), dy: Number(d.bday_day) };
  }
  const raw = String((s && s.birthday_mmdd) || "").trim();
  if (raw.includes("-")) {
    const parts = raw.split("-");
    if (parts.length === 2 && /^\d+$/.test(parts[0]) && /^\d+$/.test(parts[1])) {
      const m = Number(parts[0]);
      const dy = Number(parts[1]);
      if (m >= 1 && m <= 12 && dy >= 1 && dy <= maxDaysForMonth(m)) {
        return { mo: m, dy };
      }
    }
  }
  return { mo: 0, dy: 0 };
}

let localHearts = [];
let localHappyUntil = 0;
let localTreatStart = 0;
let localTreatUntil = 0;
let localTreatKind = 0;
let remoteTreatSyncPerfMs = 0;
let remoteTreatSyncBaseMs = 0;
let toastTimer = null;
let brightDebounce = null;

function escapeHtml(str) {
  return String(str ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;")
    .replace(/'/g, "&#39;");
}

function showToast(msg) {
  const el = document.getElementById("toast");
  el.textContent = msg;
  el.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove("show"), 2400);
}

function spawnPreviewHearts(count = 5) {
  const mood = state.device.mood || "auto";
  const sleeping = (mood === "sleepy") || (mood === "auto" && Boolean(state.device.sleeping));
  const ox = (state.device.mode === "clock" || state.device.mode === "potions") ? 120 : (sleeping ? 178 : 78);
  const oy = (state.device.mode === "clock" || state.device.mode === "potions") ? 188 : (sleeping ? 152 : 134);
  const now = performance.now();
  for (let i = 0; i < count; i++) {
    localHearts.push({
      x: ox + Math.floor(Math.random() * 45) - 22,
      y: oy + Math.floor(Math.random() * 16) - 10,
      vx: (Math.floor(Math.random() * 25) - 12) * 0.04,
      vy: -0.65 - (Math.floor(Math.random() * 10) * 0.05),
      size: (i % 2 === 0) ? 5 : 4,
      born: now,
      life: 1700 + Math.random() * 700,
    });
  }
  localHappyUntil = now + 3200;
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
  } else if (next.recent_event === "timer_done") {
    spawnPreviewHearts(7);
    showToast("Focus complete! Great job!");
  } else if (next.recent_event === "auth_lost") {
    pairBannerDismissed = false;
    showToast("Cube pairing was reset. Please pair again.");
  } else if (next.recent_event === "visit_arrived") {
    showToast("A Sprout buddy stopped by to visit!");
  } else if (next.recent_event === "visit_end") {
    showToast("Visit finished!");
  } else if (next.recent_event === "imu_shake") {
    spawnPreviewHearts(4);
    showToast("Wheee! Snowglobe sparkle swirl!");
  } else if (next.recent_event === "imu_knock") {
    spawnPreviewHearts(3);
    showToast("Knock knock! Sprout perked up!");
  } else if (next.recent_event === "imu_tumble") {
    spawnPreviewHearts(3);
    showToast("Whoa! Playful roly-poly tumble!");
  } else if (next.recent_event === "imu_calibrated") {
    showToast("Accelerometer calibrated & saved!");
  }
  if (next.device && next.device.treat_active && Number(next.device.treat_kind) > 0) {
    remoteTreatSyncPerfMs = performance.now();
    remoteTreatSyncBaseMs = Math.max(0, Number(next.device.treat_elapsed_ms || 0));
  } else if (next.device && next.device.treat_active === false) {
    remoteTreatSyncPerfMs = 0;
    remoteTreatSyncBaseMs = 0;
  }
  state = {
    connection: next.connection || state.connection,
    pairing: next.pairing || state.pairing,
    discovered_cubes: next.discovered_cubes ?? state.discovered_cubes,
    neighbors: next.neighbors ?? state.neighbors,
    device: { ...state.device, ...(next.device || {}) },
    settings: { ...state.settings, ...(next.settings || {}) },
    forecast: next.forecast ?? state.forecast,
    now_playing: next.now_playing ?? state.now_playing,
    on_air: next.on_air ?? state.on_air,
    system_stats: next.system_stats ?? state.system_stats,
    release: next.release ?? state.release,
    usb_ports: next.usb_ports ?? state.usb_ports,
    firmware_variant: next.firmware_variant ?? state.firmware_variant,
    app_version: next.app_version ?? state.app_version,
    target_fw_version: next.target_fw_version ?? state.target_fw_version,
    cube_update_available: next.cube_update_available ?? state.cube_update_available,
    ota_bin_exists: next.ota_bin_exists ?? state.ota_bin_exists,
    auto_update_enabled: next.auto_update_enabled ?? state.auto_update_enabled,
    start_with_windows: next.start_with_windows ?? state.start_with_windows,
  };
  renderControls();
}

window.onSproutState = applyState;

let _lastRemindersSig = "";
let _lastForecastSig = "";
let _lastPortsSig = "";
let _lastOutfitsSig = "";
let _lastDiscoveredSig = "";
let _lastNeighborsSig = "";
let _gradCacheKey = "";
let _gradCacheObj = null;
let previewPaused = false;
let rafRunning = false;

function setPreviewPaused(paused) {
  previewPaused = Boolean(paused) || document.hidden;
  if (!previewPaused && !rafRunning) {
    lastHeartUpdateMs = 0;
    rafRunning = true;
    requestAnimationFrame(drawPreviewLoop);
  }
}
window.setPreviewPaused = setPreviewPaused;

function sproutHealthCheck() {
  if (!document.body || !document.getElementById("sproutCanvas") || document.body.childElementCount <= 0) {
    return "empty";
  }
  try {
    _gradCacheKey = "";
    _gradCacheObj = null;
    renderControls();
    if (!document.hidden) {
      previewPaused = false;
      if (!rafRunning) {
        lastHeartUpdateMs = 0;
        rafRunning = true;
        requestAnimationFrame(drawPreviewLoop);
      }
    }
    void document.documentElement.offsetHeight;
    return "ok";
  } catch (_err) {
    return "error";
  }
}
window.__sproutHealthCheck = sproutHealthCheck;

function renderControls() {
  const { connection: c, device: d, settings: s } = state;

  // UI Light / Dark Theme
  document.documentElement.setAttribute("data-theme", s.ui_theme || "dark");
  document.getElementById("btnUiTheme").textContent = (s.ui_theme === "light") ? "🌙" : "☀";

  // Connection Badge
  const badge = document.getElementById("connBadge");
  const lbl = document.getElementById("connLabel");
  const pInfo = state.pairing || {};
  const pairedId = pInfo.device_id || "";
  const pairedName = pInfo.name || d.name || "Sprout";
  badge.className = "conn-badge " + (c.transport || "disconnected");
  if (!pInfo.paired) {
    lbl.textContent = "Unpaired · Pair a Cube";
  } else if (pInfo.auth_lost) {
    lbl.textContent = "Pairing Reset · Pair Again";
  } else if (c.transport === "usb") {
    lbl.textContent = `USB · ${c.usb_port || "Connected"}${pairedId ? ` (${pairedId})` : ""}`;
  } else if (c.transport === "wifi") {
    lbl.textContent = `Wi-Fi · ${pairedName}${pairedId ? ` (${pairedId})` : ""}`;
  } else {
    lbl.textContent = `Searching for ${pairedName}${pairedId ? ` (${pairedId})` : ""}...`;
  }

  // Pairing Banner & Connect-tab Paired Cube Card
  const showPairBanner = pairPickerOpen || ((!pInfo.paired || Boolean(pInfo.auth_lost)) && !pairBannerDismissed);
  document.getElementById("pairingBanner").classList.toggle("hidden", !showPairBanner);
  const pTitle = document.getElementById("pairingBannerTitle");
  const pSub = document.getElementById("pairingBannerSub");
  if (pInfo.auth_lost) {
    pTitle.textContent = "Cube Pairing Was Reset";
    pSub.textContent = "Your cube is no longer paired to this PC. Scan and pair it again with a 6-digit PIN.";
  } else if (pInfo.paired) {
    pTitle.textContent = "Switch or Discover Sprout Cubes";
    pSub.textContent = "Currently paired to " + pairedName + (pairedId ? " (" + pairedId + ")" : "") + ". Unpair first to link a different cube.";
  } else {
    pTitle.textContent = "Pair Your Sprout Cube";
    pSub.textContent = "Each cube links 1-to-1 to one PC with a 6-digit PIN shown on its screen so multiple cubes never conflict.";
  }

  const pStateBadge = document.getElementById("pairedStateBadge");
  const pSummary = document.getElementById("pairedCubeSummary");
  const btnUnpair = document.getElementById("btnUnpairCube");
  if (pInfo.paired) {
    pStateBadge.textContent = pInfo.auth_lost ? "Auth Lost" : ("ID: " + pairedId);
    pSummary.textContent = `Paired with ${pairedName} (${pInfo.hostname || ("sprout-" + pairedId + ".local")}). Other PCs cannot control or OTA this cube.`;
    btnUnpair.classList.remove("hidden");
  } else {
    pStateBadge.textContent = "Unpaired";
    pSummary.textContent = "No cube is paired to this PC yet. Click Scan to discover cubes on Wi-Fi or USB.";
    btnUnpair.classList.add("hidden");
  }

  // Discovered cubes list (memoized)
  const devListEl = document.getElementById("pairingDeviceList");
  const discovered = state.discovered_cubes || [];
  const dSig = JSON.stringify([Boolean(pInfo.paired), pairedId, discovered]);
  if (dSig !== _lastDiscoveredSig) {
    _lastDiscoveredSig = dSig;
    if (discovered.length === 0) {
      devListEl.innerHTML = `<div class="helper" style="margin:2px 0 0;">No Sprout cubes discovered yet. Click "Scan Wi-Fi &amp; USB" above (make sure your cube is powered on).</div>`;
    } else {
      devListEl.innerHTML = discovered.map((cube) => {
        const swatchCol = rgbCss((PALETTES[cube.theme] || PALETTES.classic).capMain);
        const subParts = [];
        if (cube.device_id) subParts.push(`ID: ${cube.device_id}`);
        if (cube.fw) subParts.push(`v${cube.fw}`);
        if (cube.ip) subParts.push(cube.ip);
        if (cube.usb_port) subParts.push(`USB ${cube.usb_port}`);
        const badgeHtml = cube.legacy
          ? `<span class="pill-stat badge-warn">Legacy v1.1.x</span>`
          : (cube.is_paired_to_me
              ? `<span class="pill-stat badge-ok">Paired to this PC</span>`
              : (cube.paired ? `<span class="pill-stat badge-warn">Paired to another PC</span>` : `<span class="pill-stat">Unpaired</span>`));
        let actionsHtml = "";
        if (cube.legacy) {
          if (cube.ip) {
            actionsHtml += `<button class="btn btn-primary btn-legacy-ota" data-ip="${escapeHtml(cube.ip)}">Update to Pair</button>`;
          } else {
            actionsHtml += `<span class="helper" style="margin:0;">Use USB Flasher below</span>`;
          }
        } else if (cube.is_paired_to_me) {
          actionsHtml += `<span class="helper" style="margin:0;">Active</span>`;
        } else if (!cube.paired && !pInfo.paired) {
          actionsHtml += `<button class="btn btn-primary btn-start-pair" data-id="${escapeHtml(cube.device_id)}" data-name="${escapeHtml(cube.name)}" data-ip="${escapeHtml(cube.ip)}" data-usb="${escapeHtml(cube.usb_port)}">Pair</button>`;
        } else if (cube.paired && cube.usb_port) {
          actionsHtml += `<button class="btn btn-secondary btn-usb-reset" data-usb="${escapeHtml(cube.usb_port)}" data-name="${escapeHtml(cube.name)}">Reset Pairing (USB)</button>`;
        }
        return `
          <div class="device-row">
            <div class="device-meta">
              <span class="swatch" style="background:${swatchCol}"></span>
              <div class="device-text">
                <strong>${CHAR_EMOJI[cube.character || "sprout"] || "🍄"} ${escapeHtml(cube.name || "Sprout")}</strong>
                <span class="device-sub">${escapeHtml(subParts.join(" · "))}</span>
              </div>
              ${badgeHtml}
            </div>
            <div class="btn-group">${actionsHtml}</div>
          </div>`;
      }).join("");

      devListEl.querySelectorAll(".btn-start-pair").forEach((b) => {
        b.addEventListener("click", () => startPairFlow({
          device_id: b.dataset.id || "",
          name: b.dataset.name || "Sprout",
          ip: b.dataset.ip || "",
          usb_port: b.dataset.usb || "",
        }));
      });
      devListEl.querySelectorAll(".btn-usb-reset").forEach((b) => {
        b.addEventListener("click", async () => {
          const fb = document.getElementById("pairFeedback");
          showToast(`Resetting pairing on ${b.dataset.usb}...`);
          const res = await apiCall("usb_reset_pairing", b.dataset.usb);
          if (res && res.usb_reset_result && res.usb_reset_result.ok) {
            showToast("Pairing reset! Click Pair to link it.");
          } else {
            const errMsg = (res && res.usb_reset_result && res.usb_reset_result.error) || "USB reset failed.";
            if (fb) fb.textContent = errMsg;
            showToast(errMsg);
          }
        });
      });
      devListEl.querySelectorAll(".btn-legacy-ota").forEach((b) => {
        b.addEventListener("click", async () => {
          b.disabled = true;
          showToast(`Upgrading legacy cube at ${b.dataset.ip}... (~20s)`);
          try {
            const res = await apiCall("ota_update_legacy", b.dataset.ip);
            if (res && res.ok) {
              showToast(res.ota_message || "Legacy cube upgraded! Click Pair.");
            } else {
              showToast((res && res.error) || "Legacy OTA failed.");
            }
          } finally {
            b.disabled = false;
          }
        });
      });
    }
  }

  // Buddy Visits status & controls
  const vState = d.visit_state || "home";
  const vPill = document.getElementById("visitStatusPill");
  const vBox = document.getElementById("visitActiveBox");
  const vTitle = document.getElementById("visitActiveTitle");
  const vSub = document.getElementById("visitActiveSub");
  const btnRecall = document.getElementById("btnRecallVisit");
  const formatBusyReason = (reason) => {
    const map = {
      sleeping: "Sleeping",
      timer: "Focus Timer",
      on_air: "On Air",
      game_quiet: "In Game",
      visiting: "Visiting",
      alert: "Weather Alert",
      pairing: "Pairing",
      calibrating: "Calibrating",
    };
    return map[String(reason || "").toLowerCase()] || "Busy";
  };
  const formatVisitError = (err, peerName) => {
    const code = String(err || "busy").toLowerCase();
    if (code === "visits_disabled") return "Buddy visits are turned off.";
    if (code === "wifi_offline") return "Cube is not connected to Wi-Fi.";
    if (code === "peer_rejected_or_unreachable") return `${peerName || "Buddy"} is busy or unreachable right now.`;
    if (code.startsWith("self_")) return `Your buddy is ${formatBusyReason(code.slice(5)).toLowerCase()} right now.`;
    if (code.startsWith("peer_")) return `${peerName || "Buddy"} is ${formatBusyReason(code.slice(5)).toLowerCase()} right now.`;
    if (code === "cube_busy" || code === "busy") return "One of the cubes is busy right now.";
    return err || "busy";
  };
  const selfBusy = Boolean(d.busy);
  const selfBusyReason = String(d.busy_reason || "");
  if (vState === "away") {
    vPill.textContent = `Visiting ${d.peer_name || "friend"}`;
    vTitle.textContent = `${d.name || "Sprout"} is visiting ${d.peer_name || "a friend"}!`;
    vSub.textContent = d.visit_rem_sec > 0 ? `Returns in ~${d.visit_rem_sec}s (or tap cube / click Call Home)` : "Tap cube or click Call Home to return";
    btnRecall.textContent = "Call Home";
    vBox.classList.remove("hidden");
  } else if (vState === "hosting") {
    vPill.textContent = `Hosting ${d.peer_name || "friend"}`;
    vTitle.textContent = `${d.peer_name || "A friend"} is visiting!`;
    vSub.textContent = d.visit_rem_sec > 0 ? `Pet the cube for shared hearts! (~${d.visit_rem_sec}s left)` : "Pet the cube for shared hearts!";
    btnRecall.textContent = "Send Home";
    vBox.classList.remove("hidden");
  } else {
    vPill.textContent = selfBusy ? `At Home (${formatBusyReason(selfBusyReason)})` : "At Home";
    vBox.classList.add("hidden");
  }
  document.getElementById("chkVisitsEnabled").checked = d.visits_enabled !== false;
  document.getElementById("chkAutoVisits").checked = d.auto_visits !== false;

  // Nearby Sprouts list (memoized)
  const nbListEl = document.getElementById("neighborList");
  const neighbors = (state.neighbors && state.neighbors.length > 0) ? state.neighbors : (d.peers || []);
  const nbSig = JSON.stringify([vState, Boolean(c.connected), selfBusy, selfBusyReason, neighbors]);
  if (nbSig !== _lastNeighborsSig) {
    _lastNeighborsSig = nbSig;
    if (neighbors.length === 0) {
      nbListEl.innerHTML = `<div class="helper" style="margin:2px 0 0;">No other Sprout cubes found on Wi-Fi yet. Power on a second cube on the same Wi-Fi and click Refresh!</div>`;
    } else {
      nbListEl.innerHTML = neighbors.map((nb) => {
        const swatchCol = rgbCss((PALETTES[nb.theme] || PALETTES.classic).capMain);
        const nid = nb.device_id || nb.id || "";
        const nip = nb.ip || "";
        const canVisit = Boolean(c.connected) && vState === "home" && !selfBusy && nb.visits_enabled !== false && !nb.busy;
        const canSocial = Boolean(c.connected) && nb.visits_enabled !== false;
        const stText = nb.visits_enabled === false ? "Visits Off" : (nb.busy ? formatBusyReason(nb.busy_reason) : "Ready");
        const stClass = (nb.visits_enabled !== false && !nb.busy) ? "badge-ok" : "badge-warn";
        const visitTitle = selfBusy
          ? `Your buddy is ${formatBusyReason(selfBusyReason).toLowerCase()}`
          : (nb.busy ? `${nb.name || "Buddy"} is ${formatBusyReason(nb.busy_reason).toLowerCase()}` : "");
        return `
          <div class="buddy-row">
            <div class="device-meta">
              <span class="swatch" style="background:${swatchCol}"></span>
              <div class="device-text">
                <strong>${CHAR_EMOJI[nb.character || "sprout"] || "🍄"} ${escapeHtml(nb.name || "Sprout")}</strong>
                <span class="device-sub">${escapeHtml([nid ? `ID: ${nid}` : "", nip].filter(Boolean).join(" · "))}</span>
              </div>
              <span class="pill-stat ${stClass}">${escapeHtml(stText)}</span>
            </div>
            <div class="btn-group">
              <button class="btn btn-primary btn-visit-send" data-id="${escapeHtml(nid)}" data-ip="${escapeHtml(nip)}" data-name="${escapeHtml(nb.name || "Friend")}" ${visitTitle ? `title="${escapeHtml(visitTitle)}"` : ""} ${canVisit ? "" : "disabled"}>Visit</button>
              <button class="btn btn-secondary btn-visit-treat" data-ip="${escapeHtml(nip)}" data-name="${escapeHtml(nb.name || "Friend")}" ${canSocial ? "" : "disabled"}>🍓 Treat</button>
              <button class="btn btn-secondary btn-visit-hug" data-ip="${escapeHtml(nip)}" data-name="${escapeHtml(nb.name || "Friend")}" ${canSocial ? "" : "disabled"}>🤗 Hug</button>
              <button class="btn btn-secondary btn-visit-sparkles" data-ip="${escapeHtml(nip)}" data-name="${escapeHtml(nb.name || "Friend")}" ${canSocial ? "" : "disabled"}>✨ Sparkles</button>
              <button class="btn btn-secondary btn-visit-boop" data-ip="${escapeHtml(nip)}" data-name="${escapeHtml(nb.name || "Friend")}" ${canSocial ? "" : "disabled"}>👉 Boop</button>
              <button class="btn btn-secondary btn-visit-wave" data-ip="${escapeHtml(nip)}" data-name="${escapeHtml(nb.name || "Friend")}" ${canSocial ? "" : "disabled"}>👋 Wave</button>
            </div>
          </div>`;
      }).join("");

      nbListEl.querySelectorAll(".btn-visit-send").forEach((b) => {
        b.addEventListener("click", async () => {
          const res = await apiCall("send_visit", b.dataset.id, b.dataset.ip, b.dataset.name, 180);
          if (res && res.visit_result && res.visit_result.ok === false) {
            showToast(`Could not visit: ${formatVisitError(res.visit_result.error, b.dataset.name)}`);
          } else {
            showToast(`Sent ${state.device.name || "Sprout"} to visit ${b.dataset.name}!`);
          }
        });
      });
      nbListEl.querySelectorAll(".btn-visit-treat").forEach((b) => {
        b.addEventListener("click", async () => {
          const res = await apiCall("send_buddy_social", b.dataset.ip, "treat", "");
          if (res && res.social_result && res.social_result.ok === false) {
            showToast("Could not send treat right now.");
          } else {
            showToast(`Sent a treat to ${b.dataset.name}!`);
          }
        });
      });
      nbListEl.querySelectorAll(".btn-visit-hug").forEach((b) => {
        b.addEventListener("click", async () => {
          const res = await apiCall("send_buddy_social", b.dataset.ip, "hug", "");
          if (res && res.social_result && res.social_result.ok === false) {
            showToast("Could not send hug right now.");
          } else {
            showToast(`Sent a big hug to ${b.dataset.name}!`);
          }
        });
      });
      nbListEl.querySelectorAll(".btn-visit-sparkles").forEach((b) => {
        b.addEventListener("click", async () => {
          const res = await apiCall("send_buddy_social", b.dataset.ip, "sparkles", "");
          if (res && res.social_result && res.social_result.ok === false) {
            showToast("Could not send sparkles right now.");
          } else {
            showToast(`Sent sparkles to ${b.dataset.name}!`);
          }
        });
      });
      nbListEl.querySelectorAll(".btn-visit-boop").forEach((b) => {
        b.addEventListener("click", async () => {
          const res = await apiCall("send_buddy_social", b.dataset.ip, "boop", "");
          if (res && res.social_result && res.social_result.ok === false) {
            showToast("Could not send boop right now.");
          } else {
            showToast(`Booped ${b.dataset.name}'s nose!`);
          }
        });
      });
      nbListEl.querySelectorAll(".btn-visit-wave").forEach((b) => {
        b.addEventListener("click", async () => {
          const note = (document.getElementById("inpWaveNote").value || "").trim();
          const res = await apiCall("send_buddy_social", b.dataset.ip, "wave", note);
          if (res && res.social_result && res.social_result.ok === false) {
            showToast("Could not send wave right now.");
          } else {
            document.getElementById("inpWaveNote").value = "";
            showToast(`Waved at ${b.dataset.name}!`);
          }
        });
      });
    }
  }

  // Quick controls & stats
  const cubeFwPill = document.getElementById("cubeFwPill");
  const cubeFw = d.fw ? String(d.fw) : "";
  const targetFw = state.target_fw_version || state.app_version || "1.4.2";
  const cubeIsSensors = Boolean(d.sensors_build) || d.fw_variant === "sensors";
  const chosenFwVar = state.firmware_variant || (s && s.firmware_variant) || "standard";
  if (c.connected && cubeFw) {
    const modTag = cubeIsSensors ? " · Mod" : "";
    if (state.cube_update_available) {
      const targetTag = (chosenFwVar === "sensors" ? "Mod" : "Std");
      cubeFwPill.textContent = `Cube v${cubeFw}${modTag} -> v${targetFw} (${targetTag})`;
      cubeFwPill.title = `Cube firmware update/switch ready: v${targetFw} (${chosenFwVar})`;
    } else {
      cubeFwPill.textContent = `Cube v${cubeFw}${modTag}`;
      cubeFwPill.title = cubeIsSensors ? "Cube running Beeper + MPU-6050 Mod firmware" : "Cube running Standard stock firmware";
    }
  } else {
    cubeFwPill.textContent = "Cube offline";
    cubeFwPill.title = "Connect cube over Wi-Fi or USB";
  }
  const pats = Number(d.pats || 0);
  const fLvl = pats >= 500 ? 5 : (pats >= 250 ? 4 : (pats >= 100 ? 3 : (pats >= 25 ? 2 : 1)));
  const patEl = document.getElementById("patCounter");
  patEl.textContent = `Lv.${fLvl} · ♥ ${pats}`;
  patEl.title = pats >= 500 ? "Max Friendship! Rainbow sparkle hearts unlocked!" : (pats >= 100 ? "Golden Crown unlocked! 500 pats unlocks Rainbow Hearts." : `${100 - pats} more pats to unlock Golden Crown`);
  const curMode = d.mode || "pet";
  document.getElementById("btnToggleMode").textContent = curMode === "pet" ? "🕒 Clock View" : (curMode === "clock" ? "🧪 Potions View" : "🍄 Pet View");
  document.querySelectorAll("#viewPills .pill-btn").forEach((b) => {
    b.classList.toggle("active", b.dataset.view === curMode);
  });
  const crownBtn = document.getElementById("btnAccCrown");
  if (crownBtn) {
    crownBtn.classList.toggle("locked", pats < 100);
    crownBtn.title = pats >= 100 ? "Golden Friendship Crown (Unlocked!)" : `Unlocks at 100 pats (${pats}/100)`;
  }
  document.getElementById("btnToggleSleep").textContent = d.sleeping ? "☀ Wake Up" : "🌙 Tuck In";
  document.getElementById("btnTreat").title = `Treats given: ${Number(d.treats || 0)} (5 rotating surprises!)`;

  // Character & Theme chips
  const activeChar = normalizeChar(d.character);
  document.querySelectorAll("#charGrid .pill-btn").forEach((btn) => {
    btn.classList.toggle("active", btn.dataset.char === activeChar);
  });
  document.querySelectorAll("#themeGrid .theme-chip").forEach((btn) => {
    btn.classList.toggle("active", btn.dataset.theme === (d.theme || "classic"));
  });

  // Update compact Customize Buddy launcher summary
  const custSum = document.getElementById("customizeSummary");
  if (custSum) {
    const chLabel = `${CHAR_EMOJI[activeChar] || "🍄"} ${CHAR_LABEL[activeChar] || "Sprout"}`;
    const thLabel = THEME_LABEL[d.theme || "classic"] || "Classic Red";
    const acLabel = ACC_LABEL[d.accessory || "seasonal"] || "Seasonal";
    custSum.textContent = `${chLabel} · ${thLabel} · ${acLabel}`;
  }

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
    tSub.textContent = d.timer_paused ? "Timer paused. Click Pause to resume." : `${d.name || "Sprout"} is wearing reading glasses & focusing with you!`;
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

  // Saved Outfits list (memoized)
  const outfitEl = document.getElementById("outfitList");
  const outfits = s.outfits || [];
  const oSig = JSON.stringify(outfits);
  if (oSig !== _lastOutfitsSig) {
    _lastOutfitsSig = oSig;
    if (outfits.length === 0) {
      outfitEl.innerHTML = `<div class="helper" style="margin:2px 0 0;">Save your favorite cap + hat + view combo!</div>`;
    } else {
      outfitEl.innerHTML = outfits.map((o) => `
        <span class="outfit-chip">
          <button class="outfit-apply" data-id="${escapeHtml(o.id)}">${CHAR_EMOJI[o.character || "sprout"] || "🍄"} ${escapeHtml(o.name)}</button>
          <button class="outfit-del" data-id="${escapeHtml(o.id)}" title="Delete outfit">✕</button>
        </span>
      `).join("");
      outfitEl.querySelectorAll(".outfit-apply").forEach((b) => {
        b.addEventListener("click", () => {
          localTreatUntil = 0;
          localTreatKind = 0;
          apiCall("apply_outfit", b.dataset.id);
        });
      });
      outfitEl.querySelectorAll(".outfit-del").forEach((b) => {
        b.addEventListener("click", () => apiCall("delete_outfit", b.dataset.id));
      });
    }
  }

  // Event Countdown inputs & live status pill (dirty/signature guarded against 2s poll)
  const cdLbl = document.getElementById("inpCountdownLabel");
  const cdDate = document.getElementById("inpCountdownDate");
  const cdSig = `${s.countdown_label || ""}|${s.countdown_date || ""}`;
  if (!_countdownDirty && cdSig !== _lastCountdownSig && document.activeElement !== cdLbl && document.activeElement !== cdDate) {
    cdLbl.value = s.countdown_label || "";
    cdDate.value = s.countdown_date || "";
    _lastCountdownSig = cdSig;
  }
  const cdBadge = document.getElementById("countdownBadge");
  if (s.countdown_label && s.countdown_date) {
    const parts = String(s.countdown_date).split("-").map(Number);
    if (parts.length === 3 && parts.every((n) => Number.isFinite(n) && n > 0)) {
      const nowD = new Date();
      const todayMid = new Date(nowD.getFullYear(), nowD.getMonth(), nowD.getDate());
      const targetMid = new Date(parts[0], parts[1] - 1, parts[2]);
      const diffDays = Math.round((targetMid - todayMid) / 86400000);
      cdBadge.textContent = diffDays === 0 ? "Today!" : (diffDays === 1 ? "1d left" : (diffDays > 1 ? `${diffDays}d left` : "Passed"));
    } else {
      cdBadge.textContent = "Off";
    }
  } else {
    cdBadge.textContent = "Off";
  }

  // Game Auto-Quiet UI
  document.getElementById("chkGameQuiet").checked = s.game_quiet_enabled !== false;
  const sys = state.system_stats || {};
  const gqTitle = document.getElementById("gameQuietTitle");
  const gqSub = document.getElementById("gameQuietSub");
  const gpuStr = (sys.gpu >= 0) ? `${sys.gpu}%` : "--";
  if (sys.fullscreen) {
    gqTitle.textContent = sys.game_name ? `Playing ${sys.game_name} (Quiet Mode)` : "Fullscreen Active (Quiet Mode)";
    gqSub.textContent = `CPU ${sys.cpu || 0}% · RAM ${sys.ram || 0}% · GPU ${gpuStr}`;
  } else {
    gqTitle.textContent = "Not in a fullscreen game";
    gqSub.textContent = `CPU ${sys.cpu || 0}% · RAM ${sys.ram || 0}% · GPU ${gpuStr}`;
  }

  // Pet name, birthday & gesture selects (dirty/signature guarded so 2s poll never clobbers multi-field edits)
  const petNameEl = document.getElementById("inpPetName");
  const pnSig = String(d.name || "Sprout");
  if (!_petNameDirty && pnSig !== _lastPetNameSig && document.activeElement !== petNameEl) {
    petNameEl.value = pnSig;
    _lastPetNameSig = pnSig;
  }

  const bmoEl = document.getElementById("selBdayMonth");
  const bdyEl = document.getElementById("inpBdayDay");
  const effBday = effectiveBirthday(d, s, Boolean(c.connected));
  const bdaySig = `${effBday.mo}-${effBday.dy}`;
  if (!_bdayDirty && bdaySig !== _lastBdaySig && document.activeElement !== bmoEl && document.activeElement !== bdyEl) {
    bmoEl.value = String(effBday.mo);
    if (effBday.mo === 0) {
      bdyEl.disabled = true;
      bdyEl.value = "";
      bdyEl.max = "31";
    } else {
      bdyEl.disabled = false;
      bdyEl.max = String(maxDaysForMonth(effBday.mo));
      bdyEl.value = String(effBday.dy);
    }
    _lastBdaySig = bdaySig;
  }

  const dtEl = document.getElementById("selDoubleTap");
  const lpEl = document.getElementById("selLongPress");
  const gSig = `${d.double_tap_action || 0}|${d.long_press_action || 0}`;
  if (!_gesturesDirty && gSig !== _lastGesturesSig && document.activeElement !== dtEl && document.activeElement !== lpEl) {
    dtEl.value = String(d.double_tap_action || 0);
    lpEl.value = String(d.long_press_action || 0);
    _lastGesturesSig = gSig;
  }
  const dtLabels = [
    "Cycle between Pet, Clock & PC Potions views",
    "Switch between Sprout's Log Home & Cozy Clock",
    "Start or stop a 25-minute Focus timer",
    "Give Sprout an extra head pat",
    "Send Sprout to visit a nearby buddy",
  ];
  const lpLabels = [
    "Tuck Sprout into / wake from the mossy log home",
    "Start or stop a 25-minute Focus timer",
    "Toggle PC Potions stats view",
  ];
  document.getElementById("cheatDoubleTap").textContent = dtLabels[Number(d.double_tap_action || 0)] || dtLabels[0];
  document.getElementById("cheatLongPress").textContent = lpLabels[Number(d.long_press_action || 0)] || lpLabels[0];

  // On Air / Discord & Call UI
  document.getElementById("chkOnAir").checked = s.on_air_enabled !== false;
  const oa = state.on_air || {};
  if (oa.active) {
    document.getElementById("onAirTitle").textContent = `On Air - ${oa.app || "In a Call"}`;
    const parts = [];
    if (oa.mic) parts.push("Mic active");
    if (oa.cam) parts.push("Camera active");
    document.getElementById("onAirSub").textContent = parts.length ? parts.join(" · ") : "Detected active call on Windows";
  } else {
    document.getElementById("onAirTitle").textContent = "Not in a call right now";
    document.getElementById("onAirSub").textContent = "Join Discord, Zoom, Teams, or any call to go On Air";
  }

  // Scheduled Daily Reminders list (memoized to avoid 2s DOM thrashing)
  const remList = document.getElementById("reminderList");
  const rems = s.reminders || [];
  const remSig = JSON.stringify(rems);
  if (remSig !== _lastRemindersSig) {
    _lastRemindersSig = remSig;
    if (rems.length === 0) {
      remList.innerHTML = `<div class="helper" style="margin:6px 0 0;">No daily reminders yet. Add one above!</div>`;
    } else {
      remList.innerHTML = rems.map((r) => `
        <div class="reminder-item">
          <div class="reminder-left">
            <input type="checkbox" class="rem-chk" data-id="${escapeHtml(r.id)}" ${r.enabled ? "checked" : ""} />
            <span class="reminder-time">${escapeHtml(r.time)}</span>
            <span class="reminder-text">${escapeHtml(r.text)}</span>
          </div>
          <button class="reminder-del" data-id="${escapeHtml(r.id)}" title="Delete reminder">✕</button>
        </div>
      `).join("");
      remList.querySelectorAll(".rem-chk").forEach((el) => {
        el.addEventListener("change", () => apiCall("toggle_reminder", el.dataset.id, el.checked));
      });
      remList.querySelectorAll(".reminder-del").forEach((el) => {
        el.addEventListener("click", () => apiCall("delete_reminder", el.dataset.id));
      });
    }
  }

  // 3-Day Forecast strip (memoized)
  const fcEl = document.getElementById("forecastStrip");
  const fc = state.forecast || [];
  const fcSig = JSON.stringify([Boolean(d.use_celsius), fc]);
  if (fcSig !== _lastForecastSig) {
    _lastForecastSig = fcSig;
    if (fc.length === 0) {
      fcEl.innerHTML = "";
    } else {
      fcEl.innerHTML = fc.map((day) => {
        const hi = d.use_celsius ? Math.round(day.high_c) : Math.round((day.high_c * 9) / 5 + 32);
        const lo = d.use_celsius ? Math.round(day.low_c) : Math.round((day.low_c * 9) / 5 + 32);
        const u = d.use_celsius ? "°C" : "°F";
        return `<div class="forecast-day"><div>${escapeHtml(day.day)}</div><div class="fc-icon">${escapeHtml(day.icon)}</div><div class="fc-temps">${hi}${u} / ${lo}${u}</div></div>`;
      }).join("");
    }
  }

  // Sliders (only update if not actively dragging or just adjusted)
  const brightCooldown = (performance.now() - _lastBrightInputMs) < 500;
  const rngBright = document.getElementById("rngBright");
  if (!brightCooldown && document.activeElement !== rngBright) {
    rngBright.value = d.brightness ?? 80;
    document.getElementById("lblBright").textContent = `${rngBright.value}%`;
  }
  const rngNight = document.getElementById("rngNightDim");
  if (!brightCooldown && document.activeElement !== rngNight) {
    rngNight.value = d.night_dim ?? 22;
    document.getElementById("lblNightDim").textContent = `${rngNight.value}%`;
  }

  // Schedule (dirty/signature guarded against 2s poll)
  document.getElementById("chkAutoSleep").checked = d.auto_sleep !== false;
  const wakeEl = document.getElementById("inpWakeTime");
  const sleepEl = document.getElementById("inpSleepTime");
  const schSig = `${d.wake_min ?? 450}|${d.sleep_min ?? 1350}`;
  if (!_scheduleDirty && schSig !== _lastScheduleSig && document.activeElement !== wakeEl && document.activeElement !== sleepEl) {
    wakeEl.value = minsToTimeInput(d.wake_min ?? 450);
    sleepEl.value = minsToTimeInput(d.sleep_min ?? 1350);
    _lastScheduleSig = schSig;
  }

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

  // Firmware Option selector (Standard vs Beeper + MPU-6050 Mod) & Maker Hardware Mod cards
  document.querySelectorAll("#fwVariantGroup button").forEach((b) => {
    b.classList.toggle("active", b.dataset.fwvar === chosenFwVar);
  });
  const fwVarBadge = document.getElementById("activeFwVariantBadge");
  if (fwVarBadge) {
    if (c.connected && cubeFw) {
      fwVarBadge.textContent = cubeIsSensors ? "Cube: Sensors Mod" : "Cube: Standard";
      fwVarBadge.classList.toggle("badge-ok", (cubeIsSensors ? "sensors" : "standard") === chosenFwVar);
      fwVarBadge.classList.toggle("badge-warn", (cubeIsSensors ? "sensors" : "standard") !== chosenFwVar);
    } else {
      fwVarBadge.textContent = chosenFwVar === "sensors" ? "Selected: Sensors Mod" : "Selected: Standard";
      fwVarBadge.classList.remove("badge-ok", "badge-warn");
    }
  }

  const stockNotice = document.getElementById("sensorsStockNotice");
  const sensorsWrap = document.getElementById("sensorsControlsWrap");
  if (stockNotice && sensorsWrap) {
    const showSensorCards = cubeIsSensors || (!c.connected && chosenFwVar === "sensors");
    stockNotice.classList.toggle("hidden", showSensorCards);
    sensorsWrap.classList.toggle("hidden", !showSensorCards);

    const bzMode = d.buzzer_mode || "tone";
    const bzStyle = d.buzzer_style || "cozy";
    const bzMuted = Boolean(d.buzzer_muted) || bzMode === "off";
    const bzStyleLabel = bzStyle === "gentle" ? "Whisper" : (bzStyle === "cheerful" ? "Bright" : "Cozy");
    document.querySelectorAll("#buzzerStyleGroup button").forEach((b) => {
      b.classList.toggle("active", b.dataset.bzstyle === bzStyle);
    });
    document.getElementById("chkBuzzerQuiet").checked = d.buzzer_quiet !== false;
    const chkBzMuted = document.getElementById("chkBuzzerMuted");
    if (chkBzMuted) chkBzMuted.checked = Boolean(d.buzzer_muted);
    const chkBzHourly = document.getElementById("chkBuzzerHourly");
    if (chkBzHourly) chkBzHourly.checked = Boolean(d.buzzer_hourly);
    const bzBadge = document.getElementById("buzzerStateBadge");
    if (bzBadge) {
      bzBadge.textContent = bzMuted ? "Silenced" : bzStyleLabel;
      bzBadge.classList.toggle("badge-warn", bzMuted);
      bzBadge.classList.toggle("badge-ok", !bzMuted);
    }

    // Top-bar quick Silence bell + Quick Actions Sing & Silence buttons
    const btnTopMute = document.getElementById("btnTopMute");
    const quickSoundRow = document.getElementById("quickSoundRow");
    const btnQuickMute = document.getElementById("btnQuickMute");
    if (btnTopMute) {
      btnTopMute.classList.toggle("hidden", !showSensorCards);
      btnTopMute.textContent = bzMuted ? "🔕" : "🔔";
      btnTopMute.classList.toggle("is-muted", bzMuted);
      btnTopMute.title = bzMuted ? "Cube beeper silenced (click to unmute)" : "Cube beeper on (click to silence)";
    }
    if (quickSoundRow) {
      quickSoundRow.classList.toggle("hidden", !showSensorCards);
    }
    if (btnQuickMute) {
      btnQuickMute.textContent = bzMuted ? "🔕 Silenced" : "🔔 Sound On";
      btnQuickMute.classList.toggle("is-muted", bzMuted);
    }

    const imuBadge = document.getElementById("imuStateBadge");
    const imuReadout = document.getElementById("imuLiveReadout");
    if (imuBadge && imuReadout) {
      if (!c.connected) {
        imuBadge.textContent = "Offline";
        imuBadge.classList.remove("badge-ok", "badge-warn");
        imuReadout.textContent = "Connect your modded cube to see live MPU-6050 tilt & shake telemetry.";
      } else if (d.imu_present) {
        const tx = Number(d.imu_tilt_x || 0);
        const ty = Number(d.imu_tilt_y || 0);
        const shakes = Number(d.imu_shakes || 0);
        const knocks = Number(d.imu_knocks || 0);
        imuBadge.textContent = d.imu_calibrated
          ? (d.imu_full_basis ? "3D Calibrated" : "MPU-6050 Calibrated")
          : "MPU-6050 Ready";
        imuBadge.classList.add("badge-ok");
        imuBadge.classList.remove("badge-warn");
        imuReadout.textContent = `Tilt X ${tx >= 0 ? "+" : ""}${tx}% · Pitch Y ${ty >= 0 ? "+" : ""}${ty}% · Shakes: ${shakes} · Taps: ${knocks}`;
      } else {
        imuBadge.textContent = "Not Detected";
        imuBadge.classList.remove("badge-ok");
        imuBadge.classList.add("badge-warn");
        imuReadout.textContent = "No MPU-6050 found on I2C (SDA=GPIO 27, SCL=GPIO 22). Check 3.3V, GND, SDA & SCL.";
      }
    }
    document.getElementById("chkImuEnabled").checked = d.imu_enabled !== false;
    document.getElementById("chkImuRollToy").checked = d.imu_roll_toy !== false;
    document.getElementById("chkImuShake").checked = d.imu_shake_react !== false;
    document.getElementById("chkImuKnock").checked = d.imu_knock_react !== false;
    document.getElementById("chkImuFlipSleep").checked = d.imu_flip_sleep !== false;
    document.getElementById("chkImuAutoRot").checked = Boolean(d.imu_auto_rotate);
    document.getElementById("chkImuInvert").checked = Boolean(d.imu_invert_tilt);
  }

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

  const sigBadge = document.getElementById("wifiSignalBadge");
  if (sigBadge) {
    if (d.wifi && typeof d.wifi_rssi === "number" && d.wifi_rssi !== 0) {
      const rssi = Number(d.wifi_rssi);
      const q = rssi >= -60 ? "Strong" : (rssi >= -72 ? "Good" : (rssi >= -80 ? "Fair" : "Weak"));
      sigBadge.textContent = `📶 ${q} (${rssi} dBm)`;
      sigBadge.classList.remove("hidden");
      sigBadge.classList.toggle("badge-ok", rssi >= -72);
      sigBadge.classList.toggle("badge-warn", rssi < -72);
      sigBadge.title = `Channel ${d.wifi_channel || "?"} · 20 MHz HT20 · Sleep Off · Uptime ${d.uptime_sec || 0}s`;
    } else {
      sigBadge.classList.add("hidden");
      sigBadge.classList.remove("badge-ok", "badge-warn");
      sigBadge.title = "";
    }
  }
  const curTx = d.wifi_tx_power || "max";
  document.querySelectorAll("#wifiTxGroup button").forEach((b) => {
    b.classList.toggle("active", b.dataset.tx === curTx);
  });

  const wifiBadge = document.getElementById("wifiIpBadge");
  if (d.wifi && d.ip) {
    const hn = d.hostname || (d.device_id ? `sprout-${d.device_id}.local` : "sprout.local");
    wifiBadge.textContent = `${d.ip} · ${hn}`;
    wifiBadge.title = (typeof d.wifi_rssi === "number" && d.wifi_rssi !== 0)
      ? `Signal: ${d.wifi_rssi} dBm | Channel: ${d.wifi_channel || "?"} | Uptime: ${d.uptime_sec || 0}s`
      : "Connected over Wi-Fi";
  } else {
    wifiBadge.textContent = "USB Only";
    wifiBadge.title = "";
  }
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
  document.getElementById("chkAutoUpdate").checked = state.auto_update_enabled !== false;
  document.getElementById("chkAutoStart").checked = Boolean(state.start_with_windows);
  document.getElementById("appVersionPill").textContent = `v${state.app_version || "1.4.2"}`;

  // Top-Bar Update Button & GitHub/Cube Update Drawer
  const rel = state.release || {};
  const hasAppUpdate = Boolean(rel.update_available);
  const hasCubeUpdate = Boolean(state.cube_update_available);
  const hasAnyUpdate = hasAppUpdate || hasCubeUpdate;

  const btnTopUpdate = document.getElementById("btnTopUpdate");
  btnTopUpdate.classList.toggle("has-update", hasAnyUpdate);
  btnTopUpdate.textContent = hasAnyUpdate ? "⚡ Update!" : "⬇ Update";

  const banner = document.getElementById("updateBanner");
  const btnInstall = document.getElementById("btnInstallUpdate");
  btnInstall.classList.toggle("hidden", !hasAppUpdate);

  const bannerText = document.getElementById("updateBannerText");
  const appVer = state.app_version || "1.4.2";
  if (hasAppUpdate && hasCubeUpdate) {
    bannerText.textContent = `✨ App v${rel.latest_version} & Cube v${targetFw} updates available!`;
  } else if (hasAppUpdate) {
    bannerText.textContent = `✨ Sprout App v${rel.latest_version} is available on GitHub! (Current: v${appVer})`;
  } else if (hasCubeUpdate) {
    bannerText.textContent = `⚡ Cube update available: v${cubeFw} -> v${targetFw}`;
  } else if (c.connected && cubeFw) {
    bannerText.textContent = `Sprout App v${appVer} · Cube v${cubeFw} (Up to date)`;
  } else {
    bannerText.textContent = `Sprout App v${appVer} · Cube offline (Bundled firmware ready)`;
  }

  if ((hasAnyUpdate && !updateBannerDismissed) || updateDrawerOpen) {
    banner.classList.remove("hidden");
  } else {
    banner.classList.add("hidden");
  }

  // First-Time USB Flasher COM port list (memoized)
  const portSel = document.getElementById("selUsbPort");
  if (document.activeElement !== portSel) {
    const ports = state.usb_ports || [];
    const portsSig = JSON.stringify(ports);
    if (portsSig !== _lastPortsSig) {
      _lastPortsSig = portsSig;
      const prev = portSel.value;
      if (ports.length === 0) {
        portSel.innerHTML = `<option value="">No USB COM ports detected</option>`;
      } else {
        portSel.innerHTML = ports.map((p) =>
          `<option value="${escapeHtml(p.port)}">${escapeHtml(p.port)} - ${escapeHtml(p.description)}${p.recommended ? " ★" : ""}</option>`
        ).join("");
        if (prev && ports.some((p) => p.port === prev)) {
          portSel.value = prev;
        }
      }
    }
  }
}

/* ========================================================
   Exact 1-to-1 240x240 HTML5 Canvas Port of renderer.h
   Runs natively at 60 FPS with zero network streaming!
   ======================================================== */
const canvas = document.getElementById("sproutCanvas");
const ctx = canvas.getContext("2d");

const cDraw = {
  fillRect(x, y, w, h, col) {
    ctx.fillStyle = rgbCss(col);
    ctx.fillRect(x | 0, y | 0, w | 0, h | 0);
  },
  drawRect(x, y, w, h, col) {
    ctx.strokeStyle = rgbCss(col);
    ctx.lineWidth = 1;
    ctx.strokeRect((x | 0) + 0.5, (y | 0) + 0.5, (w | 0) - 1, (h | 0) - 1);
  },
  fillRoundRect(x, y, w, h, r, col) {
    ctx.fillStyle = rgbCss(col);
    ctx.beginPath();
    ctx.roundRect(x | 0, y | 0, w | 0, h | 0, r);
    ctx.fill();
  },
  drawRoundRect(x, y, w, h, r, col) {
    ctx.strokeStyle = rgbCss(col);
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.roundRect((x | 0) + 0.5, (y | 0) + 0.5, (w | 0) - 1, (h | 0) - 1, r);
    ctx.stroke();
  },
  fillCircle(x, y, r, col) {
    ctx.fillStyle = rgbCss(col);
    ctx.beginPath();
    ctx.arc(x | 0, y | 0, Math.max(0.5, r), 0, Math.PI * 2);
    ctx.fill();
  },
  drawCircle(x, y, r, col) {
    ctx.strokeStyle = rgbCss(col);
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.arc(x | 0, y | 0, r, 0, Math.PI * 2);
    ctx.stroke();
  },
  fillEllipse(x, y, rx, ry, col) {
    ctx.fillStyle = rgbCss(col);
    ctx.beginPath();
    ctx.ellipse(x | 0, y | 0, Math.max(0.5, rx), Math.max(0.5, ry), 0, 0, Math.PI * 2);
    ctx.fill();
  },
  drawEllipse(x, y, rx, ry, col) {
    ctx.strokeStyle = rgbCss(col);
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.ellipse(x | 0, y | 0, Math.max(0.5, rx), Math.max(0.5, ry), 0, 0, Math.PI * 2);
    ctx.stroke();
  },
  fillTriangle(x0, y0, x1, y1, x2, y2, col) {
    ctx.fillStyle = rgbCss(col);
    ctx.beginPath();
    ctx.moveTo(x0 | 0, y0 | 0);
    ctx.lineTo(x1 | 0, y1 | 0);
    ctx.lineTo(x2 | 0, y2 | 0);
    ctx.closePath();
    ctx.fill();
  },
  drawLine(x0, y0, x1, y1, col) {
    ctx.strokeStyle = rgbCss(col);
    ctx.lineWidth = 1.1;
    ctx.beginPath();
    ctx.moveTo((x0 | 0) + 0.5, (y0 | 0) + 0.5);
    ctx.lineTo((x1 | 0) + 0.5, (y1 | 0) + 0.5);
    ctx.stroke();
  },
  drawFastHLine(x, y, w, col) {
    ctx.fillStyle = rgbCss(col);
    ctx.fillRect(x | 0, y | 0, w | 0, 1);
  },
  drawFastVLine(x, y, h, col) {
    ctx.fillStyle = rgbCss(col);
    ctx.fillRect(x | 0, y | 0, 1, h | 0);
  },
  drawPixel(x, y, col) {
    ctx.fillStyle = rgbCss(col);
    ctx.fillRect(x | 0, y | 0, 1, 1);
  },
  drawText(txt, x, y, col, fontPx, weight = "600", align = "center", baseline = "middle") {
    ctx.fillStyle = rgbCss(col);
    const fontStr = `${weight} ${fontPx}px 'Segoe UI', system-ui, sans-serif`;
    if (this._lastFontStr !== fontStr) {
      this._lastFontStr = fontStr;
      ctx.font = fontStr;
    }
    ctx.textAlign = align;
    ctx.textBaseline = baseline;
    ctx.fillText(String(txt), x | 0, y | 0);
  },
};

let lastHeartUpdateMs = 0;

function computeAnim(d, nowMs, nowDate) {
  const tSec = nowMs * 0.001;
  const mood = d.mood || "auto";
  const tp = d.time_preview || "auto";

  const isSleeping = (mood === "sleepy") || (mood === "auto" && Boolean(d.sleeping));
  const isHappy = Boolean(d.happy) || mood === "happy" || (nowMs < localHappyUntil);
  const isFocusing = Boolean(d.timer_running);
  const isConfetti = Boolean(d.confetti);
  const hasBubble = Boolean(d.bubble_active && d.bubble_text);

  let activeAcc = d.active_accessory || "";
  if (!activeAcc || activeAcc === "seasonal" || activeAcc === "daily") {
    activeAcc = resolveActiveAccessory(
      d.accessory || "seasonal",
      nowDate.getFullYear(),
      d.month || (nowDate.getMonth() + 1),
      d.day || nowDate.getDate()
    );
  }

  const h = d.time_valid ? d.hour : nowDate.getHours();
  let isNight = false;
  let isMorning = false;
  let isDusk = false;

  if (tp === "morning") {
    isNight = false; isMorning = true; isDusk = false;
  } else if (tp === "day") {
    isNight = false; isMorning = false; isDusk = false;
  } else if (tp === "sunset") {
    isNight = false; isMorning = false; isDusk = true;
  } else if (tp === "night") {
    isNight = true; isMorning = false; isDusk = false;
  } else {
    isNight = isSleeping || (h >= 20 || h < 6);
    isMorning = !isNight && (h >= 6 && h < 11);
    isDusk = !isNight && (h >= 17 && h < 20);
  }

  let wk = d.weather_valid ? weatherKindFromWmo(d.weather_code ?? -1) : WK_CLEAR;
  let tempC = d.weather_valid ? Number(d.temp_c ?? 20) : 20.0;
  let windKmh = d.weather_valid ? Number(d.wind_kmh ?? 0) : 0.0;
  let alertKind = d.alert || "none";

  if (mood === "rainy") {
    wk = WK_RAIN; alertKind = "none";
  } else if (mood === "stormy") {
    wk = WK_STORM; alertKind = "storm";
  } else if (mood === "tornado") {
    wk = WK_STORM; alertKind = "tornado";
  } else if (mood === "windy") {
    wk = WK_PARTLY_CLOUDY; windKmh = 48.0; alertKind = "windy";
    if (tp === "auto") {
      isNight = false; isDusk = false;
    }
  } else if (mood === "snowy") {
    wk = WK_SNOW; tempC = -1.0; alertKind = "none";
  } else if (mood === "sunny") {
    wk = WK_CLEAR; tempC = 27.0; alertKind = "none";
    if (tp === "auto") {
      isNight = false; isDusk = false; isMorning = false;
    }
  } else if (mood === "chilly") {
    wk = WK_PARTLY_CLOUDY; tempC = 3.0; alertKind = "none";
  } else if (mood === "cozy") {
    wk = WK_PARTLY_CLOUDY; tempC = 20.0; windKmh = 0.0; alertKind = "none";
  }

  const isTornado = (alertKind === "tornado");
  const isStormy = !isTornado && ((wk === WK_STORM) || (alertKind === "storm"));
  const isRainy = (wk === WK_RAIN || isStormy);
  const isWindy = !isTornado && !isStormy && ((windKmh >= 32.0) || (alertKind === "windy"));
  const isSnowy = !isTornado && !isStormy && (wk === WK_SNOW);
  const isCloudy = (wk === WK_CLOUDY || wk === WK_PARTLY_CLOUDY || isRainy || isTornado);
  const isChilly = !isTornado && !isStormy && ((tempC <= 7.5) || isSnowy);
  const isSunnyWarm = (!isNight && !isRainy && !isSnowy && !isTornado && !isWindy && wk === WK_CLEAR && tempC >= 24.0);

  const lPhase = nowMs % 3200;
  const lightningActive = isStormy && ((lPhase > 2500 && lPhase < 2630) || (lPhase > 2700 && lPhase < 2840));

  let skyTop, skyBot;
  if (isTornado) {
    skyTop = [34, 52, 48];
    skyBot = [74, 96, 82];
  } else if (isStormy) {
    if (lightningActive) {
      skyTop = [136, 148, 174];
      skyBot = [184, 194, 212];
    } else {
      skyTop = [34, 42, 64];
      skyBot = [78, 90, 112];
    }
  } else if (isNight) {
    skyTop = [20, 26, 48];
    skyBot = [36, 46, 74];
  } else if (isRainy) {
    skyTop = [82, 100, 118];
    skyBot = [138, 156, 168];
  } else if (isSnowy) {
    skyTop = [126, 148, 174];
    skyBot = [204, 218, 232];
  } else if (isDusk) {
    skyTop = [96, 76, 126];
    skyBot = [234, 152, 116];
  } else if (isMorning) {
    skyTop = [128, 178, 216];
    skyBot = [248, 210, 178];
  } else {
    skyTop = [112, 176, 218];
    skyBot = [202, 232, 224];
  }

  const blinkPhase = nowMs % 3800;
  const isBlinking = (blinkPhase > 3620 && blinkPhase < 3770);

  const isDizzy = !isSleeping && Boolean(d.dizzy);
  const isSnowglobe = !isSleeping && Boolean(d.snowglobe);
  const isTumbling = !isSleeping && Boolean(d.tumbling);
  const tumbleDir = Number(d.tumble_dir || 1);
  const isCurious = Boolean(d.curious);
  const imuTiltX = (d.imu_present && d.imu_enabled !== false)
    ? Math.max(-1, Math.min(1, Number(d.imu_tilt_x || 0) / 100.0))
    : 0.0;
  const isBalancing = !isSleeping && !isTumbling && !isDizzy && Math.abs(imuTiltX) >= 0.50;
  const toyActive = !isSleeping && !isTumbling && !isDizzy && Boolean(d.toy_active);
  const toyX = Number(d.toy_x || 120);
  const tiltShiftX = Math.round(imuTiltX * (isBalancing ? 26.0 : 18.0));

  const glanceSlot = Math.floor(nowMs / 4500) % 5;
  let glanceX = (glanceSlot === 1) ? -2 : (glanceSlot === 3 ? 2 : 0);
  if (Math.abs(imuTiltX) > 0.14) {
    glanceX = Math.max(-3, Math.min(3, Math.round(imuTiltX * 3.0)));
  } else if (isDizzy) {
    glanceX = Math.trunc(Math.sin(tSec * 14.0) * 3.0);
  }

  const isOnAir = (Boolean(d.on_air) || mood === "on_air") && !isSleeping;
  const isDancing = (Boolean(d.media_playing) || mood === "dancing") && !isSleeping && !isTornado && !isWindy;
  const danceSwayX = isDancing ? Math.trunc(Math.sin(tSec * 6.5) * 5.0) : 0;

  const curYear = Number(d.year || nowDate.getFullYear());
  const curMonth = d.month || (nowDate.getMonth() + 1);
  const curDay = d.day || nowDate.getDate();
  const effBday = effectiveBirthday(d, state.settings, Boolean(state.connection && state.connection.connected));
  const isBirthday = Boolean(effBday.mo > 0 && effBday.mo === curMonth && effBday.dy === curDay);
  const isEaster = isEasterDay(curYear, curMonth, curDay);
  const isDecember = (curMonth === 12);
  const isSpringSakura = (curMonth === 3 || curMonth === 4);
  const isAutumnLeaves = (curMonth === 10);
  const isNewYears = (curMonth === 12 && curDay === 31) || (curMonth === 1 && curDay === 1);
  let treatKind = 0;
  let treatElapsedSec = 0;
  let treatMunching = false;
  if (!isSleeping && nowMs < localTreatUntil) {
    treatKind = localTreatKind;
    treatElapsedSec = Math.max(0, (nowMs - localTreatStart) / 1000.0);
    treatMunching = (treatKind !== 5) && ((nowMs - localTreatStart) < 2000);
  } else if (!isSleeping && d.treat_active && Number(d.treat_kind) > 0) {
    treatKind = Number(d.treat_kind);
    const liveMs = remoteTreatSyncPerfMs > 0
      ? remoteTreatSyncBaseMs + Math.max(0, nowMs - remoteTreatSyncPerfMs)
      : Math.max(0, Number(d.treat_elapsed_ms || 0));
    treatElapsedSec = liveMs / 1000.0;
    treatMunching = (treatKind !== 5) && (treatElapsedSec < 2.0);
  }
  const rainbowHearts = (Number(d.pats || 0) >= 500) || treatKind > 0;

  const calmIdle = !isSleeping && !isHappy && !isDancing && !isOnAir &&
    !isFocusing && !isTornado && !isStormy && !isWindy && !isRainy;
  const actSlot = Math.floor(nowMs / 14000) % 6;
  let idleActivity = 0;
  if (calmIdle) {
    if (actSlot === 1) idleActivity = 1;
    else if (actSlot === 3) idleActivity = 2;
    else if (actSlot === 5) idleActivity = 3;
  }

  const visSlot = Math.floor(nowMs / 16000) % 8;
  let visitorKind = 0;
  if (!isTornado && !isStormy && !isWindy) {
    if (isNight && visSlot === 2) visitorKind = 4;
    else if (!isNight && visSlot === 1) visitorKind = 1;
    else if (!isSleeping && visSlot === 4) visitorKind = 2;
    else if (visSlot === 6) visitorKind = 3;
  }

  let bobY = 0;
  let squashX = 0;
  if (isHappy && !isSleeping) {
    const hop = Math.abs(Math.sin(tSec * 9.5));
    bobY = -Math.trunc(hop * 10.0);
    squashX = (hop < 0.25) ? 3 : -1;
  } else if (isDancing) {
    const beat = Math.abs(Math.sin(tSec * 6.5));
    bobY = -Math.trunc(beat * 7.0);
    squashX = (beat < 0.25) ? 2 : -1;
  } else if (isSleeping) {
    bobY = Math.trunc(Math.sin(tSec * 1.4) * 1.5);
    squashX = 0;
  } else {
    const breath = Math.sin(tSec * 2.6);
    bobY = Math.trunc(breath * 2.5);
    squashX = (breath > 0.5) ? 1 : 0;
  }

  let shiverX = (isChilly && !isSleeping && !isHappy && (Math.floor(nowMs / 120) % 14 < 3))
    ? ((Math.floor(nowMs / 40) % 2 === 0) ? -1 : 1)
    : 0;
  if (isBalancing) {
    shiverX = Math.trunc(Math.sin(tSec * 14.0) * 3.0);
  }
  if (isDizzy) {
    shiverX = Math.trunc(Math.sin(tSec * 18.0) * 4.0);
  }

  return {
    isNight, isDusk, isMorning, isSleeping, isHappy,
    isRainy, isStormy, isTornado, isWindy, lightningActive,
    isSnowy, isSunnyWarm, isChilly, isCloudy,
    isBlinking, hasBubble, isFocusing, isConfetti, isDizzy, isSnowglobe, isTumbling, tumbleDir, isBalancing, isCurious, toyActive, toyX, isDancing, isOnAir,
    isBirthday, isEaster, isDecember, isSpringSakura, isAutumnLeaves, isNewYears, rainbowHearts,
    treatKind, treatMunching, treatElapsedSec,
    idleActivity, visitorKind,
    activeAcc, alertKind,
    glanceX, tiltShiftX, imuTiltX, bobY, squashX, shiverX, danceSwayX,
    tSec, skyTop, skyBot,
  };
}

function drawGradientBg(topCol, botCol, maxY) {
  const key = `${topCol[0]},${topCol[1]},${topCol[2]}|${botCol[0]},${botCol[1]},${botCol[2]}|${maxY}`;
  if (key !== _gradCacheKey) {
    _gradCacheKey = key;
    const g = ctx.createLinearGradient(0, 0, 0, maxY);
    g.addColorStop(0, rgbCss(topCol));
    g.addColorStop(1, rgbCss(botCol));
    _gradCacheObj = g;
  }
  ctx.fillStyle = _gradCacheObj;
  ctx.fillRect(0, 0, SCREEN_W, maxY);
}

function drawHeart(cx, cy, r, col) {
  const off = Math.max(2, r - 1);
  cDraw.fillCircle(cx - off + 1, cy - 1, r - 1, col);
  cDraw.fillCircle(cx + off - 1, cy - 1, r - 1, col);
  cDraw.fillTriangle(cx - (r * 2 - 2), cy, cx + (r * 2 - 2), cy, cx, cy + r * 2, col);
  cDraw.drawPixel(cx - off, cy - 2, [255, 240, 244]);
}

function drawCloud(x, y, scale, col) {
  const S = (v) => Math.trunc((v * scale) / 10);
  cDraw.fillCircle(x, y, S(10), col);
  cDraw.fillCircle(x + S(11), y - S(4), S(12), col);
  cDraw.fillCircle(x + S(23), y, S(9), col);
  cDraw.fillRoundRect(x - S(8), y - S(2), S(38), S(12), 5, col);
}

function drawMiniWeatherIcon(cx, cy, wk, isNight) {
  if (wk === WK_CLEAR || wk === WK_UNKNOWN) {
    if (isNight) {
      cDraw.fillCircle(cx, cy, 5, [252, 238, 168]);
      cDraw.fillCircle(cx + 3, cy - 2, 4, [24, 32, 44]);
    } else {
      cDraw.fillCircle(cx, cy, 4, [254, 214, 96]);
      cDraw.drawPixel(cx - 7, cy, [254, 214, 96]);
      cDraw.drawPixel(cx + 7, cy, [254, 214, 96]);
      cDraw.drawPixel(cx, cy - 7, [254, 214, 96]);
      cDraw.drawPixel(cx, cy + 7, [254, 214, 96]);
    }
  } else if (wk === WK_RAIN || wk === WK_STORM) {
    cDraw.fillCircle(cx - 3, cy - 1, 4, [186, 206, 224]);
    cDraw.fillCircle(cx + 2, cy - 2, 5, [202, 218, 234]);
    cDraw.fillRect(cx - 5, cy, 10, 3, [186, 206, 224]);
    cDraw.drawLine(cx - 3, cy + 5, cx - 4, cy + 8, [120, 198, 250]);
    cDraw.drawLine(cx + 2, cy + 5, cx + 1, cy + 8, [120, 198, 250]);
  } else if (wk === WK_SNOW) {
    cDraw.fillCircle(cx - 2, cy - 1, 4, [228, 238, 248]);
    cDraw.fillCircle(cx + 3, cy - 1, 4, [240, 246, 252]);
    cDraw.drawPixel(cx - 3, cy + 6, WHITE);
    cDraw.drawPixel(cx + 1, cy + 7, WHITE);
    cDraw.drawPixel(cx + 4, cy + 5, WHITE);
  } else {
    if (wk === WK_PARTLY_CLOUDY && !isNight) {
      cDraw.fillCircle(cx - 4, cy - 3, 4, [254, 214, 96]);
    }
    cDraw.fillCircle(cx - 2, cy, 4, [232, 240, 246]);
    cDraw.fillCircle(cx + 3, cy - 1, 5, [244, 248, 252]);
    cDraw.fillRect(cx - 4, cy + 1, 10, 3, [232, 240, 246]);
  }
}

function drawMusicNote(cx, cy, col) {
  cDraw.fillEllipse(cx, cy + 4, 3, 2, col);
  cDraw.drawFastVLine(cx + 2, cy - 5, 9, col);
  cDraw.drawFastVLine(cx + 3, cy - 5, 9, col);
  cDraw.drawLine(cx + 3, cy - 5, cx + 7, cy - 3, col);
  cDraw.drawLine(cx + 3, cy - 4, cx + 7, cy - 2, col);
}

function drawTreatBerry(bx, by) {
  const berry = [236, 72, 92];
  const berryHi = [252, 134, 146];
  const leaf = [94, 186, 88];
  cDraw.fillCircle(bx, by, 5, berry);
  cDraw.fillTriangle(bx - 5, by + 1, bx + 5, by + 1, bx, by + 8, berry);
  cDraw.fillEllipse(bx - 2, by - 4, 3, 2, leaf);
  cDraw.fillEllipse(bx + 2, by - 4, 3, 2, leaf);
  cDraw.drawPixel(bx - 2, by - 1, berryHi);
  cDraw.drawPixel(bx - 2, by + 2, [254, 244, 210]);
  cDraw.drawPixel(bx + 2, by + 1, [254, 244, 210]);
  cDraw.drawPixel(bx, by + 4, [254, 244, 210]);
}

function drawHeadphones(x, capX, capY, faceY, mini) {
  const bandCol = [46, 48, 58];
  const cupOuter = [40, 42, 52];
  const cupPad = [82, 86, 98];
  const accent = [228, 72, 78];

  if (mini) {
    let prevX = capX - 22;
    let prevY = capY + 2;
    for (let i = 1; i <= 14; i++) {
      const a = Math.PI + (Math.PI * i) / 14.0;
      const px = capX + Math.round(Math.cos(a) * 22.0);
      const py = capY + 2 + Math.round(Math.sin(a) * 12.0);
      cDraw.drawLine(prevX, prevY, px, py, bandCol);
      cDraw.drawLine(prevX, prevY - 1, px, py - 1, bandCol);
      prevX = px;
      prevY = py;
    }
    cDraw.fillRoundRect(capX - 25, capY - 3, 5, 9, 2, cupOuter);
    cDraw.fillRoundRect(capX + 20, capY - 3, 5, 9, 2, cupOuter);
    cDraw.fillRect(capX - 24, capY - 1, 2, 5, accent);
    cDraw.fillRect(capX + 22, capY - 1, 2, 5, accent);
    cDraw.drawLine(capX - 22, capY + 5, x - 5, faceY + 3, bandCol);
    cDraw.fillCircle(x - 4, faceY + 3, 1, accent);
    return;
  }

  const cy = capY + 2;
  for (let t = 0; t < 4; t++) {
    let prevX = capX - (46 + (t === 3 ? 1 : 0));
    let prevY = cy;
    for (let i = 1; i <= 18; i++) {
      const a = Math.PI + (Math.PI * i) / 18.0;
      const px = capX + Math.round(Math.cos(a) * (46.0 + (t === 3 ? 1.0 : 0.0)));
      const py = cy + Math.round(Math.sin(a) * (23.0 + t * 0.8));
      cDraw.drawLine(prevX, prevY, px, py, (t === 2) ? cupPad : bandCol);
      prevX = px;
      prevY = py;
    }
  }
  cDraw.fillRoundRect(capX - 14, capY - 24, 28, 5, 2, cupOuter);
  cDraw.fillRoundRect(capX - 11, capY - 23, 22, 2, 1, cupPad);

  cDraw.fillRoundRect(capX - 51, capY - 6, 10, 19, 4, cupOuter);
  cDraw.fillRoundRect(capX - 44, capY - 4, 4, 15, 2, cupPad);
  cDraw.fillRoundRect(capX - 49, capY - 1, 3, 9, 1, accent);

  cDraw.fillRoundRect(capX + 41, capY - 6, 10, 19, 4, cupOuter);
  cDraw.fillRoundRect(capX + 40, capY - 4, 4, 15, 2, cupPad);
  cDraw.fillRoundRect(capX + 46, capY - 1, 3, 9, 1, accent);

  cDraw.drawLine(capX - 46, capY + 10, capX - 34, faceY + 8, bandCol);
  cDraw.drawLine(capX - 45, capY + 10, capX - 33, faceY + 8, bandCol);
  cDraw.drawLine(capX - 34, faceY + 8, x - 11, faceY + 10, bandCol);
  cDraw.drawLine(capX - 34, faceY + 9, x - 11, faceY + 11, bandCol);
  cDraw.fillCircle(x - 9, faceY + 10, 2, accent);
}

function drawSleepingSproutInDoor(cx, cy, pal, anim) {
  const by = cy + anim.bobY;
  // Cozy stem/face peeking up
  cDraw.fillRoundRect(cx - 12, by - 4, 24, 18, 8, pal.stemMain);

  // Sprout's cozy mushroom cap sitting snugly with slim underside gills
  cDraw.fillEllipse(cx, by - 6, 17, 3, pal.capUnder);
  cDraw.fillEllipse(cx, by - 11, 20, 9, pal.capDark);
  cDraw.fillEllipse(cx, by - 12, 19, 8, pal.capMain);
  cDraw.fillCircle(cx - 8, by - 13, 3, pal.capSpot);
  cDraw.fillCircle(cx + 7, by - 14, 3, pal.capSpot);
  cDraw.fillCircle(cx, by - 17, 2, pal.capSpot);

  // Peaceful closed sleeping eyes (u  u)
  cDraw.drawLine(cx - 7, by + 1, cx - 3, by + 1, pal.eyeDark);
  cDraw.drawLine(cx - 6, by + 2, cx - 4, by + 2, pal.eyeDark);
  cDraw.drawLine(cx + 3, by + 1, cx + 7, by + 1, pal.eyeDark);
  cDraw.drawLine(cx + 4, by + 2, cx + 6, by + 2, pal.eyeDark);

  // Rosy cheeks
  cDraw.fillEllipse(cx - 9, by + 4, 3, 2, pal.blush);
  cDraw.fillEllipse(cx + 9, by + 4, 3, 2, pal.blush);

  // Cute little leaf blanket tucked over Sprout
  cDraw.fillRoundRect(cx - 17, by + 6, 34, 12, 6, pal.mossLight);
  cDraw.drawLine(cx - 12, by + 11, cx + 12, by + 11, pal.mossDark);

  // Floating animated "z  Z" bubbles
  for (let i = 0; i < 2; i++) {
    const p = (anim.tSec * 0.45 + i * 0.5) % 1.0;
    const zx = cx + 10 + Math.trunc(p * 14.0) + Math.trunc(Math.sin(p * 6.0) * 3.0);
    const zy = by - 22 - Math.trunc(p * 28.0);
    cDraw.drawText(i === 0 ? "z" : "Z", zx, zy, [242, 236, 206], 13, "600", "center", "middle");
  }
}

function drawLogHome(pal, anim, nowMs) {
  // Cozy shadow under the log
  cDraw.fillEllipse(184, 194, 52, 10, pal.mossDark);

  // Chimney on back-left of log home
  const chimCol = [142, 114, 98];
  const chimDark = [106, 84, 72];
  cDraw.fillRoundRect(148, 92, 18, 28, 3, chimCol);
  cDraw.fillRoundRect(145, 90, 24, 6, 2, chimDark);

  // Gentle cozy chimney smoke puffs when chilly, rainy, or sleeping
  if (anim.isSleeping || anim.isChilly || anim.isRainy || anim.isNight) {
    for (let i = 0; i < 3; i++) {
      const phase = (anim.tSec * 0.45 + i * 0.33) % 1.0;
      const sx = 157 + Math.trunc(Math.sin(phase * 5.0 + i) * 5.0) + Math.trunc(phase * 8.0);
      const sy = 86 - Math.trunc(phase * 36.0);
      const sr = 3 + Math.trunc(phase * 4.0);
      const smokeCol = anim.isNight ? [120, 132, 152] : [236, 234, 228];
      cDraw.fillCircle(sx, sy, sr, smokeCol);
    }
  }

  // Main hollow-log body
  const barkMain = [138, 96, 66];
  const barkDark = [102, 68, 46];
  const barkLight = [168, 122, 86];
  const woodCut = [204, 166, 122];

  // Outer rounded log roof/body
  cDraw.fillRoundRect(128, 112, 104, 82, 26, barkDark);
  cDraw.fillRoundRect(130, 114, 100, 78, 24, barkMain);

  // Wood-grain highlight streaks on the bark
  cDraw.drawFastHLine(142, 128, 34, barkLight);
  cDraw.drawFastHLine(196, 134, 22, barkLight);
  cDraw.drawFastHLine(136, 158, 18, barkDark);
  cDraw.drawFastHLine(198, 174, 24, barkDark);

  // Lighter cut-wood front face around doorway
  cDraw.fillEllipse(178, 156, 38, 36, woodCut);
  cDraw.drawEllipse(178, 156, 38, 36, barkDark);
  cDraw.drawEllipse(178, 156, 33, 31, barkLight);

  // Arched wooden doorway
  const doorX = 178;
  const doorTopY = 148;
  const doorFrame = [98, 64, 42];
  const doorInside = anim.isSleeping ? [242, 182, 88] : [56, 38, 30];
  cDraw.fillCircle(doorX, doorTopY + 12, 21, doorFrame);
  cDraw.fillRect(doorX - 21, doorTopY + 12, 42, 30, doorFrame);
  cDraw.fillCircle(doorX, doorTopY + 13, 18, doorInside);
  cDraw.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);

  // Warm lantern glow halo when asleep
  if (anim.isSleeping) {
    cDraw.fillCircle(doorX, doorTopY + 18, 14, [254, 214, 124]);
  }

  // Round cottage window on the right side of the log
  const winX = 216;
  const winY = 152;
  const warmLight = anim.isNight || anim.isDusk || anim.isSleeping;
  const winGlow = warmLight ? [254, 214, 114] : [172, 210, 226];
  cDraw.fillCircle(winX, winY, 11, doorFrame);
  cDraw.fillCircle(winX, winY, 8, winGlow);
  cDraw.drawFastVLine(winX, winY - 8, 16, doorFrame);
  cDraw.drawFastHLine(winX - 8, winY, 16, doorFrame);

  // Lush scalloped green moss draped across top of log home
  cDraw.fillRoundRect(130, 108, 100, 16, 8, pal.mossDark);
  cDraw.fillCircle(138, 118, 10, pal.mossLight);
  cDraw.fillCircle(154, 114, 12, pal.mossLight);
  cDraw.fillCircle(172, 112, 13, pal.mossLight);
  cDraw.fillCircle(192, 114, 12, pal.mossLight);
  cDraw.fillCircle(210, 117, 11, pal.mossLight);
  cDraw.fillCircle(223, 121, 8, pal.mossLight);
  // Hanging moss scallops
  cDraw.fillCircle(146, 124, 6, pal.mossLight);
  cDraw.fillCircle(182, 121, 6, pal.mossLight);
  cDraw.fillCircle(206, 124, 5, pal.mossLight);

  // Two tiny decorative mushrooms on the mossy roof
  cDraw.fillRect(195, 101, 4, 8, pal.stemMain);
  cDraw.fillEllipse(197, 101, 7, 5, pal.capMain);
  cDraw.drawPixel(195, 100, pal.capSpot);
  cDraw.drawPixel(199, 101, pal.capSpot);

  cDraw.fillRect(208, 105, 3, 6, pal.stemMain);
  cDraw.fillEllipse(209, 105, 5, 4, pal.capHighlight);
  cDraw.drawPixel(209, 104, pal.capSpot);

  // Twinkling December fairy lights strung across the mossy log home
  if (anim.isDecember) {
    const kFairyCols = [[255, 224, 118], [244, 92, 92], [118, 224, 134], [126, 206, 255]];
    cDraw.drawLine(132, 124, 156, 130, [56, 62, 54]);
    cDraw.drawLine(156, 130, 182, 125, [56, 62, 54]);
    cDraw.drawLine(182, 125, 206, 131, [56, 62, 54]);
    cDraw.drawLine(206, 131, 226, 125, [56, 62, 54]);
    const lxs = [136, 150, 165, 180, 195, 210, 223];
    const lys = [126, 130, 129, 126, 129, 131, 127];
    for (let i = 0; i < 7; i++) {
      const twinkle = ((Math.floor(nowMs / 420) + i) % 3) !== 0;
      cDraw.fillCircle(lxs[i], lys[i], twinkle ? 2 : 1, twinkle ? kFairyCols[i % 4] : [110, 106, 94]);
    }
  }

  // Sleeping Sprout tucked inside doorway
  if (anim.isSleeping) {
    drawSleepingSproutInDoor(doorX, doorTopY + 26, pal, anim);
  }

  // Little wooden doorstep
  cDraw.fillRoundRect(doorX - 18, 189, 36, 5, 2, [168, 132, 96]);
}

function drawTornadoFunnel(anim) {
  const baseX = 114 + Math.trunc(Math.sin(anim.tSec * 1.6) * 14.0);
  const funDark = [64, 78, 76];
  const funMid = [102, 118, 114];
  const funHi = [146, 162, 156];

  for (let i = 0; i < 11; i++) {
    const frac = i / 10.0;
    const y = 50 + i * 10;
    const wobble = Math.trunc(Math.sin(anim.tSec * 7.5 - i * 0.65) * (3.0 + frac * 7.0));
    const rx = Math.trunc(32.0 * (1.0 - frac * 0.80));
    const cx = baseX + wobble;
    cDraw.fillEllipse(cx, y, rx, 5, (i % 2 === 0) ? funDark : funMid);
    if (rx > 8) {
      const sw = Math.trunc(Math.sin(anim.tSec * 11.0 + i) * (rx * 0.45));
      cDraw.drawFastHLine(cx + sw - Math.trunc(rx / 3), y, Math.trunc(rx / 2), funHi);
    }
  }
  const dustX = baseX + Math.trunc(Math.sin(anim.tSec * 7.5 - 6.5) * 9.0);
  cDraw.fillEllipse(dustX - 10, 154, 14, 6, funMid);
  cDraw.fillEllipse(dustX + 10, 155, 13, 5, funDark);
  cDraw.fillEllipse(dustX, 152, 12, 5, funHi);

  for (let i = 0; i < 6; i++) {
    const ang = anim.tSec * 5.2 + i * 1.15;
    const hFrac = (i % 3) * 0.3 + 0.2;
    const orbitR = Math.trunc(26.0 - hFrac * 10.0);
    const lx = baseX + Math.trunc(Math.cos(ang) * orbitR);
    const ly = 68 + Math.trunc(hFrac * 78.0) + Math.trunc(Math.sin(ang) * 4.0);
    cDraw.fillEllipse(lx, ly, 3, 2, (i % 2 === 0) ? [94, 156, 84] : [132, 108, 82]);
  }
}

function drawLightningBolt(topX, topY) {
  const glow = [255, 240, 150];
  const core = [255, 255, 236];
  const pts = [
    [topX, topY],
    [topX - 12, topY + 28],
    [topX + 4, topY + 34],
    [topX - 16, topY + 72],
    [topX - 2, topY + 76],
    [topX - 20, topY + 112],
  ];
  for (let i = 0; i < 5; i++) {
    for (let dx = -2; dx <= 2; dx++) {
      cDraw.drawLine(pts[i][0] + dx, pts[i][1], pts[i + 1][0] + dx, pts[i + 1][1], glow);
    }
    cDraw.drawLine(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], core);
    cDraw.drawLine(pts[i][0] + 1, pts[i][1], pts[i + 1][0] + 1, pts[i + 1][1], core);
  }
  cDraw.drawLine(pts[2][0], pts[2][1], pts[2][0] + 14, pts[2][1] + 24, glow);
  cDraw.drawLine(pts[2][0] + 1, pts[2][1], pts[2][0] + 15, pts[2][1] + 24, core);
}

function drawSproutArm(shX, shY, hx, hy, r, pal) {
  const steps = 5;
  for (let i = 0; i <= steps; i++) {
    const px = shX + Math.trunc(((hx - shX) * i) / steps);
    const py = shY + Math.trunc(((hy - shY) * i) / steps);
    cDraw.fillCircle(px, py + 1, r + 1, pal.stemShadow);
  }
  for (let i = 0; i <= steps; i++) {
    const px = shX + Math.trunc(((hx - shX) * i) / steps);
    const py = shY + Math.trunc(((hy - shY) * i) / steps);
    cDraw.fillCircle(px, py, r, pal.stemMain);
  }
}

function drawSproutScaled(cx, cy, sc, pal, panicked, running, tSec) {
  const S = (v) => Math.max(1, Math.round(v * sc));
  const x = cx | 0;
  const y = cy | 0;

  if (!panicked) {
    cDraw.fillEllipse(x, y + S(32), S(24), S(6), pal.mossDark);
  }

  const kick = Math.trunc(Math.sin(tSec * (running ? 26.0 : 20.0)) * S(5));
  cDraw.fillEllipse(x - S(10), y + S(29) + kick, S(6), S(4), pal.stemShadow);
  cDraw.fillEllipse(x + S(10), y + S(29) - kick, S(6), S(4), pal.stemShadow);

  const sw = S(42);
  const sh = S(38);
  cDraw.fillRoundRect(x - Math.trunc(sw / 2), y - S(14), sw, sh, S(15), pal.stemMain);

  const armY = panicked ? (y - S(6) + kick) : (y + S(8) - Math.trunc(kick / 2));
  const armY2 = panicked ? (y - S(6) - kick) : (y + S(8) + Math.trunc(kick / 2));
  const shOff = Math.trunc(sw / 2) - S(5);
  const handOff = Math.trunc(sw / 2) + S(3);
  const shY = y + S(10);
  const ar = Math.max(2, S(4));
  for (let i = 0; i <= 4; i++) {
    cDraw.fillCircle((x - shOff) + Math.trunc((-(handOff - shOff) * i) / 4), shY + Math.trunc(((armY - shY) * i) / 4), ar, pal.stemMain);
    cDraw.fillCircle((x + shOff) + Math.trunc(((handOff - shOff) * i) / 4), shY + Math.trunc(((armY2 - shY) * i) / 4), ar, pal.stemMain);
  }

  const capTilt = panicked ? S(4) : (running ? -S(3) : 0);
  const capY = y - S(27);
  cDraw.fillEllipse(x + capTilt, y - S(8), S(36), S(5), pal.capUnder);
  cDraw.fillEllipse(x + capTilt, capY + S(2), S(45), S(20), pal.capDark);
  cDraw.fillEllipse(x + capTilt, capY, S(43), S(19), pal.capMain);
  cDraw.fillEllipse(x + capTilt - S(19), capY - S(2), S(7), S(5), pal.capSpot);
  cDraw.fillEllipse(x + capTilt + S(18), capY - S(3), S(8), S(6), pal.capSpot);
  cDraw.fillEllipse(x + capTilt, capY - S(11), S(8), S(5), pal.capSpot);

  const fy = y + S(7);
  const ex = S(8);
  cDraw.fillEllipse(x - S(14), fy + S(5), S(4), S(2), pal.blush);
  cDraw.fillEllipse(x + S(14), fy + S(5), S(4), S(2), pal.blush);

  if (panicked) {
    cDraw.drawLine(x - ex - S(3), fy - S(3), x - ex + S(2), fy, pal.eyeDark);
    cDraw.drawLine(x - ex + S(2), fy, x - ex - S(3), fy + S(3), pal.eyeDark);
    cDraw.drawLine(x + ex + S(3), fy - S(3), x + ex - S(2), fy, pal.eyeDark);
    cDraw.drawLine(x + ex - S(2), fy, x + ex + S(3), fy + S(3), pal.eyeDark);
    cDraw.drawCircle(x, fy + S(7), Math.max(2, S(3)), pal.eyeDark);
  } else {
    const er = Math.max(2, S(4));
    cDraw.fillCircle(x - ex, fy, er, pal.eyeDark);
    cDraw.fillCircle(x + ex, fy, er, pal.eyeDark);
    cDraw.drawPixel(x - ex - 1, fy - 1, WHITE);
    cDraw.drawPixel(x + ex - 1, fy - 1, WHITE);
    cDraw.drawFastHLine(x - S(3), fy + S(7), S(6), pal.eyeDark);
  }
}

function drawAccessory(x, capY, acc, pal, tSec) {
  if (!acc || acc === "none") return;

  if (acc === "leaf") {
    const wiggle = Math.trunc(Math.sin(tSec * 3.5) * 2.0);
    const topY = capY - 24;
    cDraw.drawLine(x, topY + 3, x + wiggle, topY - 12, [82, 148, 72]);
    cDraw.drawLine(x + 1, topY + 3, x + 1 + wiggle, topY - 12, [82, 148, 72]);
    cDraw.fillEllipse(x - 7 + wiggle, topY - 11, 7, 4, [122, 198, 96]);
    cDraw.fillEllipse(x + 8 + wiggle, topY - 13, 8, 4, [142, 214, 108]);
  } else if (acc === "flower") {
    const fy = capY - 16;
    cDraw.drawLine(x - 24, fy + 5, x + 24, fy + 5, [94, 158, 86]);
    cDraw.drawLine(x - 24, fy + 6, x + 24, fy + 6, [74, 128, 68]);
    const fxs = [-18, -6, 6, 18];
    const fys = [4, 1, 1, 4];
    const cols = [
      [254, 192, 210],
      [254, 232, 134],
      [212, 186, 250],
      [255, 246, 232],
    ];
    for (let i = 0; i < 4; i++) {
      const px = x + fxs[i];
      const py = fy + fys[i];
      cDraw.fillCircle(px - 3, py, 3, cols[i]);
      cDraw.fillCircle(px + 3, py, 3, cols[i]);
      cDraw.fillCircle(px, py - 3, 3, cols[i]);
      cDraw.fillCircle(px, py + 3, 3, cols[i]);
      cDraw.fillCircle(px, py, 2, [248, 196, 76]);
    }
  } else if (acc === "bow") {
    const bx = x + 20;
    const by = capY - 17;
    const bowCol = [252, 224, 132];
    const bowDark = [222, 178, 76];
    cDraw.fillEllipse(bx - 8, by - 1, 8, 5, bowDark);
    cDraw.fillEllipse(bx + 8, by + 2, 8, 5, bowDark);
    cDraw.fillEllipse(bx - 8, by - 2, 7, 4, bowCol);
    cDraw.fillEllipse(bx + 8, by + 1, 7, 4, bowCol);
    cDraw.fillCircle(bx, by, 4, bowDark);
    cDraw.fillCircle(bx, by, 3, [255, 242, 184]);
  } else if (acc === "witch") {
    const wy = capY - 17;
    const hatDark = [56, 42, 74];
    const hatMid = [78, 58, 102];
    cDraw.fillEllipse(x, wy + 2, 34, 7, hatDark);
    cDraw.fillTriangle(x - 20, wy + 1, x + 20, wy + 1, x + 4, wy - 30, hatMid);
    cDraw.fillTriangle(x + 4, wy - 30, x + 15, wy - 24, x + 8, wy - 16, hatDark);
    cDraw.fillRect(x - 16, wy - 4, 32, 4, [238, 194, 82]);
    cDraw.drawRect(x - 4, wy - 5, 8, 6, [255, 236, 152]);
  } else if (acc === "beanie") {
    const by = capY - 17;
    const knit = [198, 56, 62];
    const knitHi = [228, 86, 92];
    const fluff = [254, 248, 238];
    cDraw.fillTriangle(x - 22, by, x + 20, by, x + 6, by - 25, knit);
    cDraw.fillCircle(x, by - 8, 16, knit);
    cDraw.fillCircle(x - 4, by - 12, 9, knitHi);
    cDraw.fillRoundRect(x - 25, by - 3, 50, 9, 5, fluff);
    const pomX = x + 16 + Math.trunc(Math.sin(tSec * 2.6) * 1.5);
    cDraw.fillCircle(pomX, by - 21, 6, fluff);
  } else if (acc === "crown") {
    const cy = capY - 21;
    const gold = [250, 206, 78];
    const goldDark = [204, 154, 44];
    cDraw.fillRect(x - 16, cy - 2, 32, 9, goldDark);
    cDraw.fillRect(x - 15, cy - 1, 30, 7, gold);
    cDraw.fillTriangle(x - 16, cy - 2, x - 6, cy - 2, x - 14, cy - 15, gold);
    cDraw.fillTriangle(x - 6, cy - 2, x + 6, cy - 2, x, cy - 18, gold);
    cDraw.fillTriangle(x + 6, cy - 2, x + 16, cy - 2, x + 14, cy - 15, gold);
    cDraw.fillCircle(x, cy + 2, 2, [244, 88, 108]);
    cDraw.fillCircle(x - 9, cy + 2, 1.2, [104, 212, 248]);
    cDraw.fillCircle(x + 9, cy + 2, 1.2, [132, 224, 146]);
    cDraw.fillCircle(x, cy - 18, 2, [255, 242, 174]);
  } else if (acc === "frog") {
    const bob = Math.trunc(Math.sin(tSec * 2.8) * 1.2);
    const fy = capY - 22 + bob;
    const frogMain = [108, 186, 94];
    const frogDark = [72, 134, 64];
    const frogHi = [146, 214, 122];
    cDraw.fillCircle(x - 7, fy - 7, 5, frogDark);
    cDraw.fillCircle(x + 7, fy - 7, 5, frogDark);
    cDraw.fillCircle(x - 7, fy - 7, 4, frogMain);
    cDraw.fillCircle(x + 7, fy - 7, 4, frogMain);
    cDraw.fillEllipse(x, fy + 1, 13, 8, frogDark);
    cDraw.fillEllipse(x, fy, 12, 7, frogMain);
    cDraw.fillEllipse(x, fy - 3, 7, 3, frogHi);
    if (Math.sin(tSec * 1.7) > 0.94) {
      cDraw.drawFastHLine(x - 9, fy - 7, 4, WHITE);
      cDraw.drawFastHLine(x + 5, fy - 7, 4, WHITE);
    } else {
      cDraw.fillCircle(x - 7, fy - 7, 2, WHITE);
      cDraw.fillCircle(x + 7, fy - 7, 2, WHITE);
      cDraw.drawPixel(x - 7, fy - 7, pal.eyeDark);
      cDraw.drawPixel(x + 7, fy - 7, pal.eyeDark);
    }
    cDraw.fillEllipse(x - 7, fy + 1, 2, 1, [248, 152, 174]);
    cDraw.fillEllipse(x + 7, fy + 1, 2, 1, [248, 152, 174]);
    cDraw.drawFastHLine(x - 2, fy + 2, 5, frogDark);
  } else if (acc === "beret") {
    const by = capY - 19;
    const beretDark = [168, 84, 96];
    const beretMain = [222, 124, 134];
    const beretHi = [246, 168, 176];
    cDraw.fillRoundRect(x - 17, by, 34, 6, 3, beretDark);
    cDraw.fillEllipse(x - 2, by - 4, 22, 9, beretDark);
    cDraw.fillEllipse(x - 2, by - 5, 21, 8, beretMain);
    cDraw.fillEllipse(x - 7, by - 8, 9, 3, beretHi);
    cDraw.drawLine(x - 2, by - 12, x + 2, by - 18, beretDark);
    cDraw.drawLine(x - 1, by - 12, x + 3, by - 18, beretDark);
  } else if (acc === "halo") {
    const hy = capY - 30 + Math.trunc(Math.sin(tSec * 3.0) * 2.0);
    const glow = [254, 236, 152];
    const core = [255, 214, 72];
    cDraw.drawEllipse(x, hy, 18, 6, glow);
    cDraw.drawEllipse(x, hy, 17, 5, core);
    cDraw.drawEllipse(x, hy + 1, 16, 4, glow);
    if ((Math.floor(tSec * 4.0) % 2) === 0) {
      cDraw.drawPixel(x - 20, hy - 2, WHITE);
      cDraw.drawPixel(x + 20, hy + 1, WHITE);
    } else {
      cDraw.drawPixel(x - 16, hy + 5, WHITE);
      cDraw.drawPixel(x + 17, hy - 4, WHITE);
    }
  } else if (acc === "cowboy") {
    const cy = capY - 17;
    const hatDark = [122, 76, 44];
    const hatBrim = [162, 108, 66];
    const hatCrown = [188, 132, 82];
    const band = [242, 198, 86];
    cDraw.fillEllipse(x, cy + 1, 31, 6, hatDark);
    cDraw.fillEllipse(x, cy, 29, 5, hatBrim);
    cDraw.fillEllipse(x - 24, cy - 3, 6, 4, hatBrim);
    cDraw.fillEllipse(x + 24, cy - 3, 6, 4, hatBrim);
    cDraw.fillRoundRect(x - 15, cy - 17, 30, 18, 6, hatDark);
    cDraw.fillRoundRect(x - 14, cy - 16, 28, 17, 5, hatCrown);
    cDraw.fillEllipse(x, cy - 16, 7, 3, hatDark);
    cDraw.fillRect(x - 14, cy - 4, 28, 4, band);
    cDraw.fillCircle(x, cy - 2, 2, WHITE);
  }
}

function drawSproutAwake(cx, baseY, pal, anim, d, mini) {
  if (mini) {
    const x = cx + anim.shiverX + anim.danceSwayX;
    const y = baseY + anim.bobY;
    cDraw.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
    // Stem with subtle shadow
    cDraw.fillRoundRect(x - 12, y - 5, 24, 19, 7, pal.stemShadow);
    cDraw.fillRoundRect(x - 11, y - 6, 22, 19, 7, pal.stemMain);
    // Feet
    const beatSide = Math.sin(anim.tSec * 6.5) > 0.0;
    const mLiftL = anim.isDancing ? (beatSide ? -2 : 0) : 0;
    const mLiftR = anim.isDancing ? (beatSide ? 0 : -2) : 0;
    cDraw.fillCircle(x - 6, y + 12 + mLiftL, 3, pal.stemShadow);
    cDraw.fillCircle(x + 6, y + 12 + mLiftR, 3, pal.stemShadow);
    // Slim tucked-in underside gills separating cap and face
    const mCapX = x + (anim.isDancing ? Math.trunc(anim.danceSwayX / 2) : 0);
    const mCapY = y - 15;
    cDraw.fillEllipse(mCapX, y - 6, 18, 3, pal.capUnder);
    // Smooth plump mini mushroom cap dome
    cDraw.fillEllipse(mCapX, mCapY + 1, 23, 11, pal.capDark);
    cDraw.fillEllipse(mCapX, mCapY, 22, 10, pal.capMain);
    cDraw.fillCircle(mCapX - 10, mCapY - 2, 3, pal.capSpot);
    cDraw.fillCircle(mCapX + 9, mCapY - 2, 3, pal.capSpot);
    cDraw.fillCircle(mCapX, mCapY - 6, 2, pal.capSpot);
    if (anim.isDancing) {
      const nCols = [[254, 216, 118], [248, 134, 168]];
      for (let i = 0; i < 2; i++) {
        const p = (anim.tSec * 0.85 + i * 0.5) % 1.0;
        const nx = cx + (i === 0 ? -28 : 24) + Math.trunc(Math.sin(anim.tSec * 4.0 + i * 2.0) * 4.0);
        const ny = baseY - 12 - Math.trunc(p * 22.0);
        drawMusicNote(nx, ny, nCols[i]);
      }
    }
    // Face cleanly centered below gills and above base
    const mFaceY = y + 3;
    if (anim.isSleeping) {
      cDraw.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
      cDraw.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
      cDraw.drawText("z", x + 18, mCapY - 9 - Math.trunc((anim.tSec * 8.0) % 10.0), pal.clockSubtext, 13, "600", "center", "middle");
    } else if (anim.isHappy) {
      cDraw.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, pal.eyeDark);
      cDraw.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, pal.eyeDark);
      cDraw.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, pal.eyeDark);
      cDraw.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, pal.eyeDark);
    } else if (anim.isBlinking) {
      cDraw.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
      cDraw.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
    } else {
      cDraw.fillCircle(x - 5, mFaceY, 2, pal.eyeDark);
      cDraw.fillCircle(x + 5, mFaceY, 2, pal.eyeDark);
      cDraw.drawPixel(x - 6, mFaceY - 1, WHITE);
      cDraw.drawPixel(x + 4, mFaceY - 1, WHITE);
    }
    cDraw.fillEllipse(x - 8, mFaceY + 3, 2, 1, pal.blush);
    cDraw.fillEllipse(x + 8, mFaceY + 3, 2, 1, pal.blush);
    cDraw.drawFastHLine(x - 1, mFaceY + 4, 3, pal.eyeDark);
    if (anim.isOnAir) {
      drawHeadphones(x, mCapX, mCapY, mFaceY, true);
    }
    return;
  }

  // Full-size kawaii Sprout
  const x = cx + anim.shiverX + anim.danceSwayX;
  const y = baseY + anim.bobY;
  const sx = anim.squashX;

  // Ground shadow on meadow
  cDraw.fillEllipse(cx, baseY + 34, 28 - Math.trunc(Math.abs(anim.bobY) / 2), 7, pal.mossDark);

  // Tiny stubby feet
  let footLiftL = anim.isHappy ? -3 : 0;
  let footLiftR = anim.isHappy ? -2 : 0;
  if (anim.isDancing) {
    const beatSide = Math.sin(anim.tSec * 6.5) > 0.0;
    footLiftL = beatSide ? -4 : 0;
    footLiftR = beatSide ? 0 : -4;
  }
  cDraw.fillEllipse(x - 11, y + 30 + footLiftL, 7, 5, pal.stemShadow);
  cDraw.fillEllipse(x + 11, y + 30 + footLiftR, 7, 5, pal.stemShadow);

  // Plump sculpted kawaii cream stem body
  cDraw.fillRoundRect(x - 22 - sx, y - 12, 44 + sx * 2, 41, 16, pal.stemShadow);
  cDraw.fillRoundRect(x - 20 - sx, y - 13, 40 + sx * 2, 38, 15, pal.stemMain);

  // Connected stubby kawaii arms anchored inside Sprout's stem body
  const shL = x - 15 - sx;
  const shR = x + 15 + sx;
  const shY = y + 11;
  if (anim.isTornado) {
    drawSproutArm(shL, shY - 3, x - 26 - sx, y - 9, 5, pal);
    drawSproutArm(shR, shY - 3, x + 26 + sx, y - 9, 5, pal);
  } else if (anim.isHappy) {
    drawSproutArm(shL, shY - 2, x - 28 - sx, y + 1, 5, pal);
    drawSproutArm(shR, shY - 2, x + 28 + sx, y + 1, 5, pal);
  } else if (anim.hasBubble && (d.bubble_kind === "hydrate")) {
    drawSproutArm(shL, shY, x - 25 - sx, y + 14, 5, pal);
    drawSproutArm(shR, shY - 1, x + 29 + sx, y + 5, 5, pal);
    const dx = x + 34;
    const dy = y - 2;
    cDraw.fillCircle(dx, dy + 3, 6, [92, 194, 248]);
    cDraw.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, [92, 194, 248]);
    cDraw.fillCircle(dx - 2, dy + 2, 2, [214, 244, 255]);
  } else if (anim.isDancing) {
    const wave = Math.trunc(Math.sin(anim.tSec * 6.5) * 8.0);
    drawSproutArm(shL, shY - 1, x - 28 - sx, y + 7 - wave, 5, pal);
    drawSproutArm(shR, shY - 1, x + 28 + sx, y + 7 + wave, 5, pal);
  } else {
    drawSproutArm(shL, shY, x - 25 - sx, y + 15, 5, pal);
    drawSproutArm(shR, shY, x + 25 + sx, y + 15, 5, pal);
  }

  // Cozy knit scarf when chilly or snowy (sits cleanly below smile and above feet)
  if (anim.isChilly) {
    cDraw.fillRoundRect(x - 22 - sx, y + 19, 44 + sx * 2, 7, 3, pal.scarfA);
    for (let rx = x - 15; rx <= x + 15; rx += 8) {
      cDraw.fillRect(rx, y + 19, 3, 7, pal.scarfB);
    }
    cDraw.fillRoundRect(x + 8, y + 22, 9, 11, 3, pal.scarfA);
    cDraw.fillRect(x + 8, y + 27, 9, 3, pal.scarfB);
  }

  // Slim tucked-in underside gills with subtle rib ticks
  const capX = x + (anim.isDancing ? Math.trunc(anim.danceSwayX / 2) : 0);
  cDraw.fillEllipse(capX, y - 8, 38 + sx, 6, pal.capUnder);
  for (let gi = -24; gi <= 24; gi += 12) {
    cDraw.drawLine(capX + gi, y - 6, capX + Math.trunc((gi * 4) / 5), y - 11, pal.stemShadow);
  }

  // Smooth plump single-curve mushroom cap dome (sits snugly above eyes)
  const capY = y - 27;
  cDraw.fillEllipse(capX, capY + 2, 47 + sx, 22, pal.capDark);
  cDraw.fillEllipse(capX, capY, 45 + sx, 21, pal.capMain);
  // Top soft highlight
  cDraw.fillEllipse(capX - 7, capY - 10, 22, 8, pal.capHighlight);

  // Cute cream toadstool spots
  cDraw.fillEllipse(capX - 24, capY - 2, 8, 6, pal.capSpot);
  cDraw.fillEllipse(capX + 22, capY - 3, 9, 6, pal.capSpot);
  cDraw.fillEllipse(capX - 1, capY - 12, 9, 6, pal.capSpot);
  cDraw.fillCircle(capX + 34, capY + 5, 4, pal.capSpot);
  cDraw.fillCircle(capX - 35, capY + 5, 4, pal.capSpot);

  // Seasonal / Custom Accessory perched atop Sprout's cap
  if (!anim.isRainy) {
    if (anim.isBirthday) {
      const py = capY - 19;
      cDraw.fillTriangle(capX - 13, py, capX + 13, py, capX, py - 24, [248, 134, 172]);
      cDraw.drawLine(capX - 9, py - 7, capX + 8, py - 7, [254, 232, 126]);
      cDraw.drawLine(capX - 5, py - 14, capX + 4, py - 14, [138, 222, 248]);
      cDraw.fillCircle(capX, py - 25, 3, [255, 238, 134]);
    } else {
      drawAccessory(capX, capY, anim.activeAcc, pal, anim.tSec);
    }
  }

  // Expressive Kawaii Face (cleanly below mushroom cap gills and above base)
  const faceY = y + 7;
  const gx = anim.glanceX;

  // Rosy blush cheeks
  cDraw.fillEllipse(x - 15, faceY + 6, 5, 3, pal.blush);
  cDraw.fillEllipse(x + 15, faceY + 6, 5, 3, pal.blush);

  if (anim.isTornado || anim.lightningActive) {
    // Startled wide O_O eyes
    cDraw.fillCircle(x - 9, faceY, 6, WHITE);
    cDraw.fillCircle(x + 9, faceY, 6, WHITE);
    cDraw.drawCircle(x - 9, faceY, 6, pal.eyeDark);
    cDraw.drawCircle(x + 9, faceY, 6, pal.eyeDark);
    cDraw.fillCircle(x - 8, faceY, 3, pal.eyeDark);
    cDraw.fillCircle(x + 10, faceY, 3, pal.eyeDark);
    cDraw.drawPixel(x - 10, faceY - 2, WHITE);
    cDraw.drawPixel(x + 8, faceY - 2, WHITE);
    cDraw.drawCircle(x, faceY + 9, 3, pal.eyeDark);
  } else if (anim.isHappy) {
    // Joyful ^  ^ eyes
    for (let ti = 0; ti < 2; ti++) {
      cDraw.drawLine(x - 14, faceY + 2 + ti, x - 9, faceY - 4 + ti, pal.eyeDark);
      cDraw.drawLine(x - 9, faceY - 4 + ti, x - 4, faceY + 2 + ti, pal.eyeDark);
      cDraw.drawLine(x + 4, faceY + 2 + ti, x + 9, faceY - 4 + ti, pal.eyeDark);
      cDraw.drawLine(x + 9, faceY - 4 + ti, x + 14, faceY + 2 + ti, pal.eyeDark);
    }
    // Big happy open smile
    cDraw.fillCircle(x, faceY + 8, 4, pal.blush);
    cDraw.drawCircle(x, faceY + 8, 4, pal.eyeDark);
    cDraw.fillRect(x - 5, faceY + 3, 11, 5, pal.stemMain);
    cDraw.drawFastHLine(x - 4, faceY + 7, 9, pal.eyeDark);
  } else if (anim.isSunnyWarm) {
    // Cool kawaii round sunglasses
    const lens = [36, 36, 44];
    const frame = [250, 214, 96];
    cDraw.fillCircle(x - 9, faceY, 7, frame);
    cDraw.fillCircle(x + 9, faceY, 7, frame);
    cDraw.fillCircle(x - 9, faceY, 5, lens);
    cDraw.fillCircle(x + 9, faceY, 5, lens);
    cDraw.drawFastHLine(x - 3, faceY - 1, 7, frame);
    cDraw.drawFastHLine(x - 3, faceY, 7, frame);
    cDraw.drawLine(x - 12, faceY - 2, x - 9, faceY - 4, WHITE);
    cDraw.drawLine(x + 6, faceY - 2, x + 9, faceY - 4, WHITE);
    cDraw.drawLine(x - 4, faceY + 9, x, faceY + 11, pal.eyeDark);
    cDraw.drawLine(x, faceY + 11, x + 4, faceY + 9, pal.eyeDark);
  } else {
    // Classic big glossy kawaii eyes
    if (anim.isBlinking) {
      cDraw.drawFastHLine(x - 14, faceY, 9, pal.eyeDark);
      cDraw.drawFastHLine(x - 13, faceY + 1, 7, pal.eyeDark);
      cDraw.drawFastHLine(x + 5, faceY, 9, pal.eyeDark);
      cDraw.drawFastHLine(x + 6, faceY + 1, 7, pal.eyeDark);
    } else {
      cDraw.fillCircle(x - 9 + gx, faceY, 5, pal.eyeDark);
      cDraw.fillCircle(x + 9 + gx, faceY, 5, pal.eyeDark);
      cDraw.fillCircle(x - 11 + gx, faceY - 2, 1.3, WHITE);
      cDraw.fillCircle(x + 7 + gx, faceY - 2, 1.3, WHITE);
      cDraw.drawPixel(x - 7 + gx, faceY + 2, WHITE);
      cDraw.drawPixel(x + 11 + gx, faceY + 2, WHITE);
    }
    // Sweet tiny "w" smile
    cDraw.drawPixel(x - 3, faceY + 8, pal.eyeDark);
    cDraw.drawPixel(x - 2, faceY + 9, pal.eyeDark);
    cDraw.drawPixel(x - 1, faceY + 9, pal.eyeDark);
    cDraw.drawPixel(x, faceY + 8, pal.eyeDark);
    cDraw.drawPixel(x + 1, faceY + 9, pal.eyeDark);
    cDraw.drawPixel(x + 2, faceY + 9, pal.eyeDark);
    cDraw.drawPixel(x + 3, faceY + 8, pal.eyeDark);

    // Cute tiny wire-rimmed reading glasses during Focus Timer
    if (anim.isFocusing) {
      const rim = [222, 178, 86];
      cDraw.drawCircle(x - 9, faceY, 7, rim);
      cDraw.drawCircle(x + 9, faceY, 7, rim);
      cDraw.drawFastHLine(x - 2, faceY, 5, rim);
    }
  }

  // Cozy headset & boom mic during "On Air" / Discord & Call Mode
  if (anim.isOnAir) {
    drawHeadphones(x, capX, capY, faceY, false);
  }

  // Wild strawberry treat held while munching
  if (anim.treatMunching) {
    drawTreatBerry(x + 28, y + 2 + Math.trunc(Math.sin(anim.tSec * 14.0) * 2.0));
  }

  // Idle Mini-Activities (tea, tiny book, watering wildflowers)
  if (anim.idleActivity === 1) {
    const mx = x + 28, my = y + 6;
    cDraw.fillRoundRect(mx, my, 12, 12, 2, [246, 236, 214]);
    cDraw.drawRoundRect(mx + 10, my + 2, 5, 7, 2, [246, 236, 214]);
    cDraw.fillRect(mx + 2, my + 1, 8, 3, [168, 114, 72]);
    for (let i = 0; i < 2; i++) {
      const p = (anim.tSec * 0.65 + i * 0.5) % 1.0;
      const sx2 = mx + 4 + i * 4 + Math.trunc(Math.sin(p * 6.0 + i) * 2.0);
      const sy2 = my - 2 - Math.trunc(p * 12.0);
      cDraw.fillCircle(sx2, sy2, 1.3, [244, 244, 240]);
    }
  } else if (anim.idleActivity === 2) {
    const bx = x - 14, by = y + 16;
    cDraw.fillRoundRect(bx - 1, by - 1, 30, 14, 2, [138, 86, 62]);
    cDraw.fillRect(bx + 1, by + 1, 12, 10, [254, 248, 232]);
    cDraw.fillRect(bx + 15, by + 1, 12, 10, [250, 242, 224]);
    cDraw.drawFastVLine(bx + 14, by + 1, 10, [164, 134, 108]);
    cDraw.drawFastHLine(bx + 3, by + 4, 8, [142, 128, 112]);
    cDraw.drawFastHLine(bx + 3, by + 7, 7, [142, 128, 112]);
    cDraw.drawFastHLine(bx + 17, by + 4, 8, [142, 128, 112]);
  } else if (anim.idleActivity === 3) {
    const wx = x + 28, wy = y + 9;
    cDraw.fillRoundRect(wx, wy, 12, 10, 2, [136, 178, 168]);
    cDraw.drawLine(wx + 11, wy + 5, wx + 18, wy + 1, [136, 178, 168]);
    cDraw.drawLine(wx + 11, wy + 6, wx + 18, wy + 2, [136, 178, 168]);
    cDraw.drawLine(wx + 18, wy + 1, wx + 20, wy + 4, [104, 148, 138]);
    const dOff = Math.trunc(((anim.tSec * 2.5) % 1.0) * 14.0);
    cDraw.fillCircle(wx + 20, wy + 6 + dOff, 1.3, [120, 206, 250]);
    cDraw.fillCircle(wx + 23, wy + 9 + Math.trunc(dOff / 2), 1.3, [120, 206, 250]);
  }

  // Cute green forest leaf umbrella when rainy
  if (anim.isRainy) {
    const ux = x - 26;
    const uy = y - 64;
    cDraw.drawLine(x - 24, y + 10, ux + 10, uy + 4, [126, 86, 52]);
    cDraw.drawLine(x - 23, y + 10, ux + 11, uy + 4, [126, 86, 52]);
    cDraw.fillEllipse(x - 6, uy + 2, 34, 12, [64, 136, 72]);
    cDraw.fillEllipse(x - 6, uy, 32, 10, [98, 178, 96]);
    cDraw.drawLine(x - 34, uy + 1, x + 22, uy - 1, [146, 212, 134]);
  }
}

function drawSpeechBubble(d, pal) {
  const bg = [254, 248, 236];
  const border = [132, 106, 84];
  const txtCol = [52, 40, 34];

  cDraw.fillRoundRect(10, 8, 220, 48, 12, bg);
  cDraw.drawRoundRect(10, 8, 220, 48, 12, border);
  cDraw.drawRoundRect(11, 9, 218, 46, 11, border);
  // Speech tail pointing down toward Sprout
  cDraw.fillTriangle(72, 55, 86, 55, 78, 65, bg);
  cDraw.drawLine(72, 56, 78, 65, border);
  cDraw.drawLine(86, 56, 78, 65, border);

  let textStartX = 20;
  const kind = d.bubble_kind || "note";
  if (kind === "hydrate") {
    cDraw.fillCircle(26, 34, 6, [88, 190, 248]);
    cDraw.fillTriangle(21, 32, 31, 32, 26, 22, [88, 190, 248]);
    cDraw.fillCircle(24, 33, 2, [222, 246, 255]);
    textStartX = 40;
  } else if (kind === "stretch") {
    cDraw.fillCircle(26, 32, 6, pal.mossLight);
    cDraw.fillCircle(26, 32, 3, [254, 236, 146]);
    textStartX = 40;
  } else if (kind === "love") {
    drawHeart(26, 30, 4, pal.heartColor);
    textStartX = 40;
  }

  // Clean 2-line word wrap matching renderer.h
  const full = String(d.bubble_text || "");
  const maxChars = (textStartX > 30) ? 23 : 27;
  let line1 = full;
  let line2 = "";
  if (full.length > maxChars) {
    let split = full.lastIndexOf(" ", maxChars);
    if (split <= 0) split = maxChars;
    line1 = full.slice(0, split);
    line2 = full.slice(split).trim();
    if (line2.length > maxChars) {
      line2 = line2.slice(0, maxChars - 2) + "..";
    }
  }

  if (line2.length === 0) {
    cDraw.drawText(line1, textStartX, 32, txtCol, 13, "600", "left", "middle");
  } else {
    cDraw.drawText(line1, textStartX, 23, txtCol, 13, "600", "left", "middle");
    cDraw.drawText(line2, textStartX, 41, txtCol, 13, "600", "left", "middle");
  }
}

function formatHostingHeader(myName, peerName) {
  const a = String(myName || "").trim() || "Sprout";
  const b = String(peerName || "").trim() || "Friend";
  if (a.length + b.length + 3 <= 28) {
    return `${a} & ${b}`;
  }
  return `${a.slice(0, 12)} & ${b.slice(0, 12)}`;
}

function drawVisitorNamePill(cx, cy, name, vPal) {
  const nm = (String(name || "").trim() || "Friend").slice(0, 18);
  const w = Math.max(46, Math.min(152, nm.length * 7 + 16));
  const x = Math.max(6, Math.min(SCREEN_W - w - 6, Math.trunc(cx - w / 2)));
  const y = cy - 9;
  cDraw.fillRoundRect(x, y, w, 18, 9, [30, 42, 36]);
  cDraw.drawRoundRect(x, y, w, 18, 9, vPal.capHighlight);
  cDraw.drawText(nm, x + Math.trunc(w / 2), cy, [254, 248, 232], 11.5, "600", "center", "middle");
}

function drawVisitSignpost(cx, baseY, pal, d, anim, mini) {
  if (mini) {
    const label = `Visiting ${d.peer_name || "friend"}`;
    const w = Math.max(120, Math.min(218, label.length * 7 + 20));
    cDraw.fillRoundRect(cx - Math.trunc(w / 2), baseY - 12, w, 24, 10, [98, 66, 44]);
    cDraw.drawRoundRect(cx - Math.trunc(w / 2), baseY - 12, w, 24, 10, [204, 166, 122]);
    cDraw.drawText(label, cx, baseY, [254, 244, 222], 11.5, "600", "center", "middle");
    return;
  }
  cDraw.fillEllipse(cx, baseY + 34, 18, 5, pal.mossDark);
  cDraw.fillRoundRect(cx - 4, baseY - 12, 8, 46, 2, [126, 86, 56]);
  cDraw.drawFastVLine(cx - 2, baseY - 10, 42, [156, 114, 78]);
  const bx = cx - 54;
  const bw = 104;
  cDraw.fillRoundRect(bx, baseY - 22, bw, 34, 6, [96, 64, 42]);
  cDraw.fillRoundRect(bx + 2, baseY - 20, bw - 4, 30, 5, [168, 122, 82]);
  cDraw.fillTriangle(bx + bw - 4, baseY - 18, bx + bw + 8, baseY - 5, bx + bw - 4, baseY + 8, [96, 64, 42]);
  cDraw.fillTriangle(bx + bw - 5, baseY - 16, bx + bw + 4, baseY - 5, bx + bw - 5, baseY + 6, [168, 122, 82]);
  cDraw.drawFastHLine(bx + 8, baseY - 18, bw - 20, [214, 178, 136]);
  cDraw.drawText("Visiting", bx + Math.trunc(bw / 2), baseY - 11, [254, 246, 226], 11, "600", "center", "middle");
  const rawNm = String(d.peer_name || "friend");
  const shownNm = rawNm.length > 16 ? rawNm.slice(0, 14) + ".." : rawNm;
  cDraw.drawText(shownNm, bx + Math.trunc(bw / 2), baseY + 2, [254, 226, 142], 11.5, "700", "center", "middle");
  const hy = baseY - 34 + Math.trunc(Math.sin(anim.tSec * 3.0) * 3.0);
  drawHeart(cx, hy, 4, pal.heartColor);
}

function drawTintedArm(shX, shY, hx, hy, r, col) {
  for (let i = 0; i <= 5; i++) {
    const px = shX + Math.trunc(((hx - shX) * i) / 5);
    const py = shY + Math.trunc(((hy - shY) * i) / 5);
    cDraw.fillCircle(px, py, r, col);
  }
}

function drawTreatProp(ch, bx, by) {
  if (ch === "bunny") {
    cDraw.fillTriangle(bx - 5, by - 3, bx + 5, by - 3, bx, by + 9, [244, 142, 54]);
    cDraw.fillEllipse(bx, by - 3, 5, 3, [244, 142, 54]);
    cDraw.drawFastHLine(bx - 3, by, 4, [204, 106, 36]);
    cDraw.drawFastHLine(bx - 1, by + 4, 3, [204, 106, 36]);
    cDraw.fillEllipse(bx - 2, by - 7, 2, 4, [96, 186, 86]);
    cDraw.fillEllipse(bx + 2, by - 7, 2, 4, [124, 210, 106]);
  } else if (ch === "raccoon") {
    cDraw.fillCircle(bx, by + 1, 6, [214, 162, 98]);
    cDraw.fillCircle(bx, by, 6, [236, 186, 118]);
    cDraw.drawPixel(bx - 2, by - 2, [92, 54, 32]);
    cDraw.drawPixel(bx + 2, by - 1, [92, 54, 32]);
    cDraw.drawPixel(bx - 1, by + 2, [92, 54, 32]);
    cDraw.drawPixel(bx + 3, by + 3, [92, 54, 32]);
    cDraw.drawPixel(bx, by - 3, [254, 224, 168]);
  } else if (ch === "dog" || ch === "shepherd") {
    const boneDark = [214, 198, 168];
    const boneMain = [252, 246, 232];
    cDraw.fillCircle(bx - 6, by - 2, 3, boneDark);
    cDraw.fillCircle(bx - 6, by + 3, 3, boneDark);
    cDraw.fillCircle(bx + 6, by - 2, 3, boneDark);
    cDraw.fillCircle(bx + 6, by + 3, 3, boneDark);
    cDraw.fillRect(bx - 6, by - 2, 12, 6, boneDark);
    cDraw.fillCircle(bx - 6, by - 3, 3, boneMain);
    cDraw.fillCircle(bx - 6, by + 2, 3, boneMain);
    cDraw.fillCircle(bx + 6, by - 3, 3, boneMain);
    cDraw.fillCircle(bx + 6, by + 2, 3, boneMain);
    cDraw.fillRect(bx - 6, by - 3, 12, 5, boneMain);
  } else if (ch === "kitty") {
    const fishMain = [244, 164, 88];
    const fishDark = [198, 118, 52];
    cDraw.fillTriangle(bx + 4, by, bx + 11, by - 5, bx + 11, by + 5, fishDark);
    cDraw.fillEllipse(bx - 1, by + 1, 7, 4, fishDark);
    cDraw.fillEllipse(bx - 1, by, 7, 4, fishMain);
    cDraw.drawPixel(bx - 4, by - 1, [58, 38, 28]);
    cDraw.drawFastVLine(bx + 1, by - 2, 4, fishDark);
  } else {
    drawTreatBerry(bx, by);
  }
}

function drawCritterHeadphones(x, headY, faceY, mini) {
  const bandCol = [46, 48, 58];
  const cupOuter = [40, 42, 52];
  const cupPad = [82, 86, 98];
  const accent = [228, 72, 78];
  if (mini) {
    let prevX = x - 14, prevY = headY + 3;
    for (let i = 1; i <= 10; i++) {
      const a = Math.PI + (Math.PI * i) / 10.0;
      const px = x + Math.round(Math.cos(a) * 14.0);
      const py = headY + 3 + Math.round(Math.sin(a) * 12.0);
      cDraw.drawLine(prevX, prevY, px, py, bandCol);
      prevX = px; prevY = py;
    }
    cDraw.fillRoundRect(x - 16, faceY - 3, 4, 8, 2, cupOuter);
    cDraw.fillRoundRect(x + 12, faceY - 3, 4, 8, 2, cupOuter);
    cDraw.fillRect(x - 15, faceY - 1, 2, 4, accent);
    cDraw.fillRect(x + 13, faceY - 1, 2, 4, accent);
    cDraw.drawLine(x - 13, faceY + 4, x - 4, faceY + 4, bandCol);
    cDraw.fillCircle(x - 3, faceY + 4, 1, accent);
    return;
  }
  let prevX = x - 29, prevY = faceY - 2;
  for (let i = 1; i <= 16; i++) {
    const a = Math.PI + (Math.PI * i) / 16.0;
    const px = x + Math.round(Math.cos(a) * 29.0);
    const py = faceY - 2 + Math.round(Math.sin(a) * 28.0);
    cDraw.drawLine(prevX, prevY, px, py, bandCol);
    cDraw.drawLine(prevX, prevY - 1, px, py - 1, bandCol);
    prevX = px; prevY = py;
  }
  cDraw.fillRoundRect(x - 33, faceY - 8, 8, 16, 3, cupOuter);
  cDraw.fillRoundRect(x - 27, faceY - 6, 3, 12, 1, cupPad);
  cDraw.fillRoundRect(x - 31, faceY - 3, 2, 6, 1, accent);
  cDraw.fillRoundRect(x + 25, faceY - 8, 8, 16, 3, cupOuter);
  cDraw.fillRoundRect(x + 24, faceY - 6, 3, 12, 1, cupPad);
  cDraw.fillRoundRect(x + 29, faceY - 3, 2, 6, 1, accent);
  cDraw.drawLine(x - 28, faceY + 6, x - 10, faceY + 9, bandCol);
  cDraw.drawLine(x - 28, faceY + 7, x - 10, faceY + 10, bandCol);
  cDraw.fillCircle(x - 8, faceY + 9, 2, accent);
}

function drawFairyLightsArc(nowMs, yOff) {
  const kFairyCols = [[255, 224, 118], [244, 92, 92], [118, 224, 134], [126, 206, 255]];
  cDraw.drawLine(132, 124 + yOff, 156, 130 + yOff, [56, 62, 54]);
  cDraw.drawLine(156, 130 + yOff, 182, 125 + yOff, [56, 62, 54]);
  cDraw.drawLine(182, 125 + yOff, 206, 131 + yOff, [56, 62, 54]);
  cDraw.drawLine(206, 131 + yOff, 226, 125 + yOff, [56, 62, 54]);
  const lxs = [136, 150, 165, 180, 195, 210, 223];
  const lys = [126, 130, 129, 126, 129, 131, 127];
  for (let i = 0; i < 7; i++) {
    const twinkle = ((Math.floor(nowMs / 420) + i) % 3) !== 0;
    cDraw.fillCircle(lxs[i], lys[i] + yOff, twinkle ? 2 : 1, twinkle ? kFairyCols[i % 4] : [110, 106, 94]);
  }
}

function drawSleepingCharacterInDoor(ch, themeKey, cx, cy, pal, anim) {
  const nc = normalizeChar(ch);
  if (nc !== "bunny" && nc !== "raccoon" && nc !== "dog" && nc !== "kitty") {
    drawSleepingSproutInDoor(cx, cy, pal, anim);
    return;
  }
  const by = cy + anim.bobY;
  if (nc === "bunny") {
    const coat = BUNNY_COATS[themeKey] || BUNNY_COATS.classic;
    cDraw.fillEllipse(cx - 7, by - 21, 4, 10, coat.furShadow);
    cDraw.fillEllipse(cx - 7, by - 21, 3, 9, coat.furMain);
    cDraw.fillEllipse(cx - 7, by - 20, 2, 6, coat.earInner);
    cDraw.fillEllipse(cx + 7, by - 21, 4, 10, coat.furShadow);
    cDraw.fillEllipse(cx + 7, by - 21, 3, 9, coat.furMain);
    cDraw.fillEllipse(cx + 7, by - 20, 2, 6, coat.earInner);
    cDraw.fillEllipse(cx, by - 3, 14, 12, coat.furShadow);
    cDraw.fillEllipse(cx, by - 4, 13, 11, coat.furMain);
    cDraw.drawLine(cx - 7, by - 2, cx - 3, by - 2, pal.eyeDark);
    cDraw.drawLine(cx + 3, by - 2, cx + 7, by - 2, pal.eyeDark);
    cDraw.fillEllipse(cx - 8, by + 2, 3, 2, pal.blush);
    cDraw.fillEllipse(cx + 8, by + 2, 3, 2, pal.blush);
    cDraw.fillCircle(cx, by + 1, 1, coat.earInner);
  } else if (nc === "raccoon") {
    const coat = RACCOON_COATS[themeKey] || RACCOON_COATS.classic;
    cDraw.fillCircle(cx - 10, by - 13, 5, coat.accentDark);
    cDraw.fillCircle(cx - 10, by - 13, 3, coat.earInner);
    cDraw.fillCircle(cx + 10, by - 13, 5, coat.accentDark);
    cDraw.fillCircle(cx + 10, by - 13, 3, coat.earInner);
    cDraw.fillEllipse(cx, by - 3, 14, 11, coat.furShadow);
    cDraw.fillEllipse(cx, by - 4, 13, 10, coat.furMain);
    cDraw.fillEllipse(cx - 6, by - 3, 5, 3, coat.accentDark);
    cDraw.fillEllipse(cx + 6, by - 3, 5, 3, coat.accentDark);
    cDraw.fillEllipse(cx, by + 1, 6, 4, coat.belly);
    cDraw.drawLine(cx - 8, by - 3, cx - 4, by - 3, coat.belly);
    cDraw.drawLine(cx + 4, by - 3, cx + 8, by - 3, coat.belly);
    cDraw.fillCircle(cx, by, 1, coat.accentDark);
  } else if (nc === "kitty") {
    const coat = KITTY_COATS[themeKey] || KITTY_COATS.classic;
    cDraw.fillTriangle(cx - 12, by - 8, cx - 3, by - 12, cx - 11, by - 22, coat.furShadow);
    cDraw.fillTriangle(cx - 11, by - 9, cx - 4, by - 12, cx - 10, by - 20, coat.furMain);
    cDraw.fillTriangle(cx - 10, by - 10, cx - 6, by - 12, cx - 10, by - 17, coat.earInner);
    cDraw.fillTriangle(cx + 12, by - 8, cx + 3, by - 12, cx + 11, by - 22, coat.accentDark);
    cDraw.fillTriangle(cx + 10, by - 10, cx + 6, by - 12, cx + 10, by - 17, coat.earInner);
    cDraw.fillEllipse(cx, by - 3, 14, 11, coat.furShadow);
    cDraw.fillEllipse(cx, by - 4, 13, 10, coat.furMain);
    cDraw.fillEllipse(cx + 6, by - 9, 5, 4, coat.accentDark);
    cDraw.drawLine(cx - 7, by - 3, cx - 3, by - 3, pal.eyeDark);
    cDraw.drawLine(cx + 3, by - 3, cx + 7, by - 3, pal.eyeDark);
    cDraw.fillCircle(cx, by, 1, coat.earInner);
    cDraw.drawLine(cx - 14, by - 1, cx - 10, by, coat.furShadow);
    cDraw.drawLine(cx + 10, by, cx + 14, by - 1, coat.furShadow);
  } else {
    const coat = DOG_COATS[themeKey] || DOG_COATS.classic;
    cDraw.fillTriangle(cx - 13, by - 7, cx - 3, by - 12, cx - 11, by - 24, coat.accentDark);
    cDraw.fillTriangle(cx - 11, by - 9, cx - 5, by - 12, cx - 10, by - 20, coat.earInner);
    cDraw.fillTriangle(cx + 13, by - 7, cx + 3, by - 12, cx + 11, by - 24, coat.accentDark);
    cDraw.fillTriangle(cx + 11, by - 9, cx + 5, by - 12, cx + 10, by - 20, coat.earInner);
    cDraw.fillEllipse(cx, by - 3, 14, 11, coat.furShadow);
    cDraw.fillEllipse(cx, by - 4, 13, 10, coat.furMain);
    cDraw.fillTriangle(cx - 6, by - 13, cx + 6, by - 13, cx, by - 8, coat.accentDark);
    cDraw.fillEllipse(cx, by + 1, 6, 4, coat.belly);
    cDraw.fillCircle(cx, by, 2, [46, 34, 32]);
    cDraw.drawLine(cx - 7, by - 3, cx - 3, by - 3, pal.eyeDark);
    cDraw.drawLine(cx + 3, by - 3, cx + 7, by - 3, pal.eyeDark);
    cDraw.fillEllipse(cx - 8, by + 1, 2, 1, pal.blush);
    cDraw.fillEllipse(cx + 8, by + 1, 2, 1, pal.blush);
  }
  cDraw.fillRoundRect(cx - 17, by + 6, 34, 12, 6, pal.mossLight);
  cDraw.drawLine(cx - 12, by + 11, cx + 12, by + 11, pal.mossDark);
  for (let i = 0; i < 2; i++) {
    const p = (anim.tSec * 0.45 + i * 0.5) % 1.0;
    const zx = cx + 10 + Math.trunc(p * 14.0) + Math.trunc(Math.sin(p * 6.0) * 3.0);
    const zy = by - 22 - Math.trunc(p * 28.0);
    cDraw.drawText(i === 0 ? "z" : "Z", zx, zy, [242, 236, 206], 13, "600", "center", "middle");
  }
}

function drawBunnyBurrow(themeKey, pal, anim, nowMs) {
  cDraw.fillEllipse(182, 194, 54, 10, pal.mossDark);
  cDraw.fillRoundRect(150, 92, 16, 26, 3, [146, 138, 126]);
  cDraw.fillRoundRect(147, 90, 22, 6, 2, [112, 104, 96]);
  if (anim.isSleeping || anim.isChilly || anim.isRainy || anim.isNight) {
    for (let i = 0; i < 3; i++) {
      const phase = (anim.tSec * 0.45 + i * 0.33) % 1.0;
      const sx = 158 + Math.trunc(Math.sin(phase * 5.0 + i) * 5.0) + Math.trunc(phase * 8.0);
      const sy = 86 - Math.trunc(phase * 36.0);
      const sr = 3 + Math.trunc(phase * 4.0);
      cDraw.fillCircle(sx, sy, sr, anim.isNight ? [120, 132, 152] : [236, 234, 228]);
    }
  }
  cDraw.fillEllipse(180, 166, 56, 52, pal.mossDark);
  cDraw.fillEllipse(180, 164, 54, 49, pal.mossLight);
  cDraw.fillRect(126, 164, 108, 30, pal.mossDark);
  cDraw.fillEllipse(180, 168, 48, 34, pal.hillFront);
  cDraw.fillEllipse(178, 168, 38, 30, [154, 118, 86]);
  cDraw.drawEllipse(178, 168, 38, 30, [122, 92, 66]);
  const doorX = 178, doorTopY = 148;
  const doorFrame = [108, 72, 46];
  const doorInside = anim.isSleeping ? [242, 182, 88] : [58, 40, 30];
  cDraw.fillCircle(doorX, doorTopY + 12, 21, doorFrame);
  cDraw.fillRect(doorX - 21, doorTopY + 12, 42, 30, doorFrame);
  cDraw.fillCircle(doorX, doorTopY + 13, 18, doorInside);
  cDraw.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);
  if (anim.isSleeping) cDraw.fillCircle(doorX, doorTopY + 18, 14, [254, 214, 124]);
  const winX = 214, winY = 154;
  const warmLight = anim.isNight || anim.isDusk || anim.isSleeping;
  cDraw.fillCircle(winX, winY, 10, doorFrame);
  cDraw.fillCircle(winX, winY, 7, warmLight ? [254, 214, 114] : [172, 210, 226]);
  cDraw.drawFastVLine(winX, winY - 7, 14, doorFrame);
  cDraw.drawFastHLine(winX - 7, winY, 14, doorFrame);
  cDraw.fillCircle(146, 124, 4, pal.flowerA);
  cDraw.fillCircle(146, 124, 1, [252, 182, 74]);
  cDraw.fillCircle(176, 117, 5, pal.flowerB);
  cDraw.fillCircle(176, 117, 2, [250, 198, 86]);
  cDraw.fillCircle(198, 120, 4, [248, 152, 178]);
  cDraw.fillCircle(198, 120, 1, [254, 236, 146]);
  cDraw.fillCircle(214, 130, 3, pal.flowerA);
  cDraw.fillEllipse(142, 190, 4, 3, [242, 138, 52]);
  cDraw.drawLine(142, 188, 139, 181, pal.mossLight);
  cDraw.drawLine(142, 188, 145, 181, pal.mossLight);
  if (anim.isDecember) drawFairyLightsArc(nowMs, 2);
  if (anim.isSleeping) drawSleepingCharacterInDoor("bunny", themeKey, doorX, doorTopY + 26, pal, anim);
  cDraw.fillRoundRect(doorX - 18, 189, 36, 5, 2, [178, 156, 128]);
}

function drawRaccoonDen(themeKey, pal, anim, nowMs) {
  cDraw.fillEllipse(180, 195, 56, 10, pal.mossDark);
  const barkDark = [82, 58, 44];
  const barkMain = [118, 84, 62];
  const barkLight = [152, 114, 84];
  const cutWood = [198, 162, 122];
  cDraw.fillRoundRect(146, 86, 14, 24, 2, [108, 104, 108]);
  cDraw.fillRoundRect(143, 84, 20, 5, 2, [74, 72, 78]);
  if (anim.isSleeping || anim.isChilly || anim.isRainy || anim.isNight) {
    for (let i = 0; i < 3; i++) {
      const phase = (anim.tSec * 0.45 + i * 0.33) % 1.0;
      const sx = 153 + Math.trunc(Math.sin(phase * 5.0 + i) * 5.0) + Math.trunc(phase * 8.0);
      const sy = 80 - Math.trunc(phase * 34.0);
      const sr = 3 + Math.trunc(phase * 4.0);
      cDraw.fillCircle(sx, sy, sr, anim.isNight ? [120, 132, 152] : [236, 234, 228]);
    }
  }
  cDraw.fillTriangle(120, 194, 142, 154, 148, 194, barkDark);
  cDraw.fillTriangle(210, 194, 218, 154, 238, 194, barkDark);
  cDraw.fillRoundRect(130, 106, 98, 88, 18, barkDark);
  cDraw.fillRoundRect(132, 108, 94, 84, 16, barkMain);
  cDraw.drawFastVLine(142, 122, 58, barkDark);
  cDraw.drawFastVLine(144, 124, 48, barkLight);
  cDraw.drawFastVLine(206, 126, 54, barkDark);
  cDraw.drawFastVLine(216, 134, 44, barkLight);
  cDraw.fillEllipse(179, 109, 50, 11, barkDark);
  cDraw.fillEllipse(179, 108, 47, 9, cutWood);
  cDraw.drawEllipse(179, 108, 34, 6, barkLight);
  cDraw.drawEllipse(179, 108, 19, 3, barkMain);
  cDraw.fillCircle(138, 112, 9, pal.mossDark);
  cDraw.fillCircle(142, 110, 8, pal.mossLight);
  cDraw.fillCircle(155, 114, 7, pal.mossLight);
  cDraw.fillEllipse(223, 134, 8, 4, [222, 194, 154]);
  cDraw.fillEllipse(225, 142, 6, 3, [204, 174, 134]);
  const doorX = 178, doorTopY = 148;
  const doorInside = anim.isSleeping ? [242, 182, 88] : [46, 32, 26];
  cDraw.fillCircle(doorX, doorTopY + 12, 21, barkDark);
  cDraw.fillRect(doorX - 21, doorTopY + 12, 42, 30, barkDark);
  cDraw.fillCircle(doorX, doorTopY + 13, 18, doorInside);
  cDraw.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);
  if (anim.isSleeping) cDraw.fillCircle(doorX, doorTopY + 18, 14, [254, 214, 124]);
  const winX = 212, winY = 152;
  const warmLight = anim.isNight || anim.isDusk || anim.isSleeping;
  cDraw.fillCircle(winX, winY, 9, barkDark);
  cDraw.fillCircle(winX, winY, 6, warmLight ? [254, 214, 114] : [172, 210, 226]);
  cDraw.fillCircle(141, 190, 3, [186, 134, 78]);
  cDraw.fillEllipse(141, 188, 4, 2, barkDark);
  cDraw.fillCircle(149, 192, 3, [172, 118, 66]);
  cDraw.fillEllipse(149, 190, 4, 2, barkDark);
  if (anim.isDecember) drawFairyLightsArc(nowMs, 0);
  if (anim.isSleeping) drawSleepingCharacterInDoor("raccoon", themeKey, doorX, doorTopY + 26, pal, anim);
  cDraw.fillRoundRect(doorX - 18, 189, 36, 5, 2, [152, 114, 82]);
}

function drawDoghouseHome(themeKey, pal, anim, nowMs) {
  cDraw.fillEllipse(180, 195, 55, 10, pal.mossDark);
  const wallDark = [126, 86, 56];
  const wallMain = [178, 128, 86];
  const wallHi = [208, 160, 114];
  const roofDark = [84, 58, 44];
  const roofMain = [118, 82, 60];
  cDraw.fillRoundRect(198, 92, 16, 26, 3, [146, 98, 84]);
  cDraw.fillRoundRect(195, 90, 22, 6, 2, [112, 72, 62]);
  if (anim.isSleeping || anim.isChilly || anim.isRainy || anim.isNight) {
    for (let i = 0; i < 3; i++) {
      const phase = (anim.tSec * 0.45 + i * 0.33) % 1.0;
      const sx = 206 + Math.trunc(Math.sin(phase * 5.0 + i) * 5.0) + Math.trunc(phase * 7.0);
      const sy = 86 - Math.trunc(phase * 34.0);
      const sr = 3 + Math.trunc(phase * 4.0);
      cDraw.fillCircle(sx, sy, sr, anim.isNight ? [120, 132, 152] : [236, 234, 228]);
    }
  }
  cDraw.fillRoundRect(132, 126, 94, 68, 6, wallDark);
  cDraw.fillRect(135, 129, 88, 62, wallMain);
  for (let px = 148; px <= 212; px += 14) {
    cDraw.drawFastVLine(px, 129, 62, wallDark);
    cDraw.drawFastVLine(px + 1, 129, 62, wallHi);
  }
  cDraw.fillTriangle(120, 130, 238, 130, 179, 84, roofDark);
  cDraw.fillTriangle(126, 128, 232, 128, 179, 88, roofMain);
  cDraw.fillRect(126, 126, 106, 5, roofDark);
  cDraw.fillCircle(142, 122, 8, pal.mossDark);
  cDraw.fillCircle(146, 120, 7, pal.mossLight);
  cDraw.fillCircle(164, 108, 7, pal.mossLight);
  cDraw.fillCircle(179, 92, 7, pal.mossLight);
  cDraw.fillCircle(198, 110, 6, pal.mossLight);
  cDraw.fillCircle(216, 122, 7, pal.mossDark);
  cDraw.fillCircle(218, 120, 6, pal.mossLight);
  const bx = 179, by = 135;
  const boneMain = [252, 246, 230];
  cDraw.fillCircle(bx - 9, by - 2, 3, boneMain);
  cDraw.fillCircle(bx - 9, by + 2, 3, boneMain);
  cDraw.fillCircle(bx + 9, by - 2, 3, boneMain);
  cDraw.fillCircle(bx + 9, by + 2, 3, boneMain);
  cDraw.fillRect(bx - 9, by - 2, 18, 5, boneMain);
  cDraw.drawFastHLine(bx - 6, by, 12, wallDark);
  const doorX = 178, doorTopY = 148;
  const doorInside = anim.isSleeping ? [242, 182, 88] : [50, 34, 28];
  cDraw.fillCircle(doorX, doorTopY + 12, 21, wallDark);
  cDraw.fillRect(doorX - 21, doorTopY + 12, 42, 30, wallDark);
  cDraw.fillCircle(doorX, doorTopY + 13, 18, doorInside);
  cDraw.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);
  if (anim.isSleeping) cDraw.fillCircle(doorX, doorTopY + 18, 14, [254, 214, 124]);
  const warmLight = anim.isNight || anim.isDusk || anim.isSleeping;
  cDraw.drawFastVLine(218, 131, 9, [64, 54, 48]);
  cDraw.fillRoundRect(214, 140, 8, 10, 2, warmLight ? [255, 224, 118] : [176, 208, 222]);
  cDraw.drawRoundRect(214, 140, 8, 10, 2, [64, 54, 48]);
  if (anim.isDecember) drawFairyLightsArc(nowMs, 4);
  if (anim.isSleeping) drawSleepingCharacterInDoor("dog", themeKey, doorX, doorTopY + 26, pal, anim);
  cDraw.fillRoundRect(doorX - 19, 189, 38, 5, 2, [168, 132, 96]);
}

function drawKittyCottageHome(themeKey, pal, anim, nowMs) {
  const wickerMain = anim.isNight ? [124, 96, 72] : [204, 166, 122];
  const wickerDark = anim.isNight ? [84, 62, 46]  : [156, 118, 82];
  const wickerHi   = anim.isNight ? [146, 116, 88] : [232, 198, 152];
  const roofMain   = anim.isNight ? lerpRgb(pal.capMain, [24, 28, 42], 110) : pal.capMain;
  const roofDark   = anim.isNight ? lerpRgb(pal.capDark, [18, 22, 34], 110) : pal.capDark;
  cDraw.fillEllipse(180, 194, 46, 10, pal.mossDark);
  cDraw.fillRoundRect(142, 136, 76, 56, 16, wickerDark);
  cDraw.fillRoundRect(145, 138, 70, 52, 14, wickerMain);
  for (let wy = 148; wy <= 182; wy += 9) {
    cDraw.drawFastHLine(148, wy, 64, wickerDark);
    cDraw.drawFastHLine(148, wy + 1, 64, wickerHi);
  }
  cDraw.fillTriangle(146, 140, 164, 134, 150, 108, roofDark);
  cDraw.fillTriangle(149, 138, 162, 134, 152, 114, roofMain);
  cDraw.fillTriangle(214, 140, 196, 134, 210, 108, roofDark);
  cDraw.fillTriangle(211, 138, 198, 134, 208, 114, roofMain);
  cDraw.fillEllipse(180, 137, 42, 15, roofDark);
  cDraw.fillEllipse(180, 135, 40, 14, roofMain);
  const doorX = 180, doorTopY = 148;
  const doorInside = anim.isSleeping ? [242, 182, 88] : [50, 36, 34];
  cDraw.fillCircle(doorX, doorTopY + 12, 21, wickerDark);
  cDraw.fillRect(doorX - 21, doorTopY + 12, 42, 30, wickerDark);
  cDraw.fillCircle(doorX, doorTopY + 13, 18, doorInside);
  cDraw.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);
  if (anim.isSleeping) cDraw.fillCircle(doorX, doorTopY + 18, 14, [254, 214, 124]);
  cDraw.fillCircle(142, 191, 6, [238, 116, 148]);
  cDraw.drawLine(138, 189, 146, 193, [254, 178, 198]);
  cDraw.drawLine(140, 195, 145, 187, [198, 82, 114]);
  cDraw.drawLine(136, 194, 129, 196, [238, 116, 148]);
  if (anim.isDecember) drawFairyLightsArc(nowMs, 2);
  if (anim.isSleeping) drawSleepingCharacterInDoor("kitty", themeKey, doorX, doorTopY + 26, pal, anim);
  cDraw.fillRoundRect(doorX - 20, 188, 40, 6, 3, [246, 172, 184]);
}

function drawCharacterHome(ch, themeKey, pal, anim, nowMs) {
  const nc = normalizeChar(ch);
  if (nc === "bunny") drawBunnyBurrow(themeKey, pal, anim, nowMs);
  else if (nc === "raccoon") drawRaccoonDen(themeKey, pal, anim, nowMs);
  else if (nc === "dog") drawDoghouseHome(themeKey, pal, anim, nowMs);
  else if (nc === "kitty") drawKittyCottageHome(themeKey, pal, anim, nowMs);
  else drawLogHome(pal, anim, nowMs);
}

function drawCritterFaceExpr(x, faceY, pal, anim, maskBg, noseCol, isRaccoon) {
  const gx = anim.glanceX;
  cDraw.fillEllipse(x - 15, faceY + 6, 4, 2, pal.blush);
  cDraw.fillEllipse(x + 15, faceY + 6, 4, 2, pal.blush);
  if (anim.isTornado || anim.lightningActive) {
    cDraw.fillCircle(x - 9, faceY, 5, WHITE);
    cDraw.fillCircle(x + 9, faceY, 5, WHITE);
    cDraw.drawCircle(x - 9, faceY, 5, pal.eyeDark);
    cDraw.drawCircle(x + 9, faceY, 5, pal.eyeDark);
    cDraw.fillCircle(x - 8, faceY, 2, pal.eyeDark);
    cDraw.fillCircle(x + 10, faceY, 2, pal.eyeDark);
    cDraw.drawCircle(x, faceY + 9, 3, pal.eyeDark);
  } else if (anim.isHappy) {
    const ec = isRaccoon ? WHITE : pal.eyeDark;
    for (let t = 0; t < 2; t++) {
      cDraw.drawLine(x - 13, faceY + 2 + t, x - 9, faceY - 3 + t, ec);
      cDraw.drawLine(x - 9, faceY - 3 + t, x - 5, faceY + 2 + t, ec);
      cDraw.drawLine(x + 5, faceY + 2 + t, x + 9, faceY - 3 + t, ec);
      cDraw.drawLine(x + 9, faceY - 3 + t, x + 13, faceY + 2 + t, ec);
    }
    cDraw.fillCircle(x, faceY + 8, 3, pal.blush);
    cDraw.drawCircle(x, faceY + 8, 3, pal.eyeDark);
    cDraw.fillRect(x - 4, faceY + 4, 9, 4, maskBg);
    cDraw.drawFastHLine(x - 3, faceY + 7, 7, pal.eyeDark);
  } else if (anim.isSunnyWarm) {
    const lens = [36, 36, 44], frame = [250, 214, 96];
    cDraw.fillCircle(x - 9, faceY, 6, frame);
    cDraw.fillCircle(x + 9, faceY, 6, frame);
    cDraw.fillCircle(x - 9, faceY, 4, lens);
    cDraw.fillCircle(x + 9, faceY, 4, lens);
    cDraw.drawFastHLine(x - 3, faceY - 1, 7, frame);
    cDraw.drawLine(x - 11, faceY - 2, x - 9, faceY - 3, WHITE);
    cDraw.drawLine(x + 7, faceY - 2, x + 9, faceY - 3, WHITE);
    cDraw.drawLine(x - 3, faceY + 9, x, faceY + 11, pal.eyeDark);
    cDraw.drawLine(x, faceY + 11, x + 3, faceY + 9, pal.eyeDark);
  } else {
    if (anim.isBlinking) {
      const bc = isRaccoon ? WHITE : pal.eyeDark;
      cDraw.drawFastHLine(x - 13, faceY, 8, bc);
      cDraw.drawFastHLine(x + 5, faceY, 8, bc);
    } else if (isRaccoon) {
      cDraw.fillCircle(x - 9 + gx, faceY, 5, WHITE);
      cDraw.fillCircle(x + 9 + gx, faceY, 5, WHITE);
      cDraw.fillCircle(x - 9 + gx, faceY, 3, pal.eyeDark);
      cDraw.fillCircle(x + 9 + gx, faceY, 3, pal.eyeDark);
      cDraw.drawPixel(x - 10 + gx, faceY - 1, WHITE);
      cDraw.drawPixel(x + 8 + gx, faceY - 1, WHITE);
    } else {
      cDraw.fillCircle(x - 9 + gx, faceY, 4, pal.eyeDark);
      cDraw.fillCircle(x + 9 + gx, faceY, 4, pal.eyeDark);
      cDraw.fillCircle(x - 10 + gx, faceY - 2, 1, WHITE);
      cDraw.fillCircle(x + 8 + gx, faceY - 2, 1, WHITE);
      cDraw.drawPixel(x - 7 + gx, faceY + 2, WHITE);
      cDraw.drawPixel(x + 11 + gx, faceY + 2, WHITE);
    }
    cDraw.fillEllipse(x, faceY + 5, 2, 1, noseCol);
    cDraw.drawPixel(x - 3, faceY + 8, pal.eyeDark);
    cDraw.drawPixel(x - 2, faceY + 9, pal.eyeDark);
    cDraw.drawPixel(x - 1, faceY + 9, pal.eyeDark);
    cDraw.drawPixel(x, faceY + 7, pal.eyeDark);
    cDraw.drawPixel(x + 1, faceY + 9, pal.eyeDark);
    cDraw.drawPixel(x + 2, faceY + 9, pal.eyeDark);
    cDraw.drawPixel(x + 3, faceY + 8, pal.eyeDark);
    if (anim.isFocusing) {
      const rim = [222, 178, 86];
      cDraw.drawCircle(x - 9, faceY, 6, rim);
      cDraw.drawCircle(x + 9, faceY, 6, rim);
      cDraw.drawFastHLine(x - 3, faceY, 6, rim);
    }
  }
}

function drawCritterProps(ch, x, y, headY, faceY, anim) {
  if (anim.isOnAir) drawCritterHeadphones(x, headY, faceY, false);
  if (anim.treatMunching) drawTreatProp(ch, x + 28, y + 2 + Math.trunc(Math.sin(anim.tSec * 14.0) * 2.0));
  if (anim.idleActivity === 1) {
    const mx = x + 28, my = y + 6;
    cDraw.fillRoundRect(mx, my, 12, 12, 2, [246, 236, 214]);
    cDraw.drawRoundRect(mx + 10, my + 2, 5, 7, 2, [246, 236, 214]);
    cDraw.fillRect(mx + 2, my + 1, 8, 3, [168, 114, 72]);
    for (let i = 0; i < 2; i++) {
      const p = (anim.tSec * 0.65 + i * 0.5) % 1.0;
      cDraw.fillCircle(mx + 4 + i * 4 + Math.trunc(Math.sin(p * 6.0 + i) * 2.0), my - 2 - Math.trunc(p * 12.0), 1, [244, 244, 240]);
    }
  } else if (anim.idleActivity === 2) {
    const bx = x - 14, by = y + 16;
    cDraw.fillRoundRect(bx - 1, by - 1, 30, 14, 2, [138, 86, 62]);
    cDraw.fillRect(bx + 1, by + 1, 12, 10, [254, 248, 232]);
    cDraw.fillRect(bx + 15, by + 1, 12, 10, [250, 242, 224]);
    cDraw.drawFastVLine(bx + 14, by + 1, 10, [164, 134, 108]);
    cDraw.drawFastHLine(bx + 3, by + 4, 8, [142, 128, 112]);
    cDraw.drawFastHLine(bx + 3, by + 7, 7, [142, 128, 112]);
    cDraw.drawFastHLine(bx + 17, by + 4, 8, [142, 128, 112]);
  } else if (anim.idleActivity === 3) {
    const wx = x + 28, wy = y + 9;
    cDraw.fillRoundRect(wx, wy, 12, 10, 2, [136, 178, 168]);
    cDraw.drawLine(wx + 11, wy + 5, wx + 18, wy + 1, [136, 178, 168]);
    cDraw.drawLine(wx + 11, wy + 6, wx + 18, wy + 2, [136, 178, 168]);
    cDraw.drawLine(wx + 18, wy + 1, wx + 20, wy + 4, [104, 148, 138]);
    const dOff = Math.trunc(((anim.tSec * 2.5) % 1.0) * 14.0);
    cDraw.fillCircle(wx + 20, wy + 6 + dOff, 1, [120, 206, 250]);
    cDraw.fillCircle(wx + 23, wy + 9 + Math.trunc(dOff / 2), 1, [120, 206, 250]);
  }
  if (anim.isRainy) {
    const ux = x - 26, uy = y - 64;
    cDraw.drawLine(x - 24, y + 10, ux + 10, uy + 4, [126, 86, 52]);
    cDraw.drawLine(x - 23, y + 10, ux + 11, uy + 4, [126, 86, 52]);
    cDraw.fillEllipse(x - 6, uy + 2, 34, 12, [64, 136, 72]);
    cDraw.fillEllipse(x - 6, uy, 32, 10, [98, 178, 96]);
    cDraw.drawLine(x - 34, uy + 1, x + 22, uy - 1, [146, 212, 134]);
  }
}

function drawEasterBasket(bx, by) {
  const wickerDark = [138, 92, 50];
  const wickerMain = [188, 134, 78];
  const wickerHi = [222, 174, 114];
  let prevX = bx - 10, prevY = by;
  for (let i = 1; i <= 10; i++) {
    const ang = Math.PI + (Math.PI * i) / 10.0;
    const px = bx + Math.round(Math.cos(ang) * 10.0);
    const py = by + Math.round(Math.sin(ang) * 11.0);
    cDraw.drawLine(prevX, prevY, px, py, wickerDark);
    cDraw.drawLine(prevX, prevY - 1, px, py - 1, wickerMain);
    prevX = px; prevY = py;
  }
  cDraw.fillEllipse(bx - 7, by - 3, 4, 5, [248, 152, 188]);
  cDraw.drawFastHLine(bx - 10, by - 3, 7, WHITE);
  cDraw.fillEllipse(bx - 2, by - 5, 4, 5, [254, 228, 124]);
  cDraw.drawFastHLine(bx - 5, by - 5, 7, [244, 138, 168]);
  cDraw.fillEllipse(bx + 3, by - 4, 4, 5, [146, 226, 178]);
  cDraw.drawPixel(bx + 2, by - 5, WHITE);
  cDraw.fillEllipse(bx + 7, by - 2, 4, 5, [198, 168, 246]);
  cDraw.fillRect(bx - 12, by - 1, 24, 3, [112, 188, 92]);
  cDraw.fillRoundRect(bx - 13, by + 1, 26, 13, 5, wickerDark);
  cDraw.fillRoundRect(bx - 12, by + 1, 24, 11, 4, wickerMain);
  cDraw.fillRoundRect(bx - 13, by, 26, 4, 2, wickerHi);
  for (let wx = bx - 8; wx <= bx + 8; wx += 5) {
    cDraw.drawFastVLine(wx, by + 4, 8, wickerDark);
  }
  cDraw.drawFastHLine(bx - 11, by + 7, 22, wickerDark);
}

function drawMiniCarrot(cx, cy, tilt) {
  const org = [244, 142, 54];
  const orgDark = [204, 104, 34];
  const leaf = [96, 188, 86];
  const leafHi = [136, 214, 112];
  const topX = cx + tilt * 3, topY = cy - 6;
  const tipX = cx - tilt * 4, tipY = cy + 9;
  cDraw.fillTriangle(topX - 4, topY, topX + 4, topY, tipX, tipY, org);
  cDraw.fillEllipse(topX, topY, 4, 3, org);
  cDraw.drawLine(topX - 2, topY + 4, topX + 2, topY + 4, orgDark);
  cDraw.fillEllipse(topX + tilt, topY - 4, 2, 4, leaf);
  cDraw.fillEllipse(topX + tilt + 3, topY - 3, 2, 3, leafHi);
  cDraw.fillEllipse(topX + tilt - 3, topY - 3, 2, 3, leaf);
}

function drawAngledCarrot(x0, y0, x1, y1, halfW) {
  const org = [244, 142, 54];
  const orgDark = [198, 96, 30];
  const orgHi = [254, 178, 92];
  const leaf = [88, 178, 78];
  const leafHi = [132, 214, 108];
  const dx = x1 - x0;
  const dy = y1 - y0;
  const len = Math.max(1.0, Math.sqrt(dx * dx + dy * dy));
  const ux = dx / len, uy = dy / len;
  const nx = -uy, ny = dx / len;
  const lx = x0 - Math.round(ux * 9.0);
  const ly = y0 - Math.round(uy * 9.0);
  cDraw.fillEllipse(lx, ly, 4, 4, leaf);
  cDraw.drawLine(x0, y0, lx - Math.round(nx * 5.0), ly - Math.round(ny * 5.0), leafHi);
  cDraw.fillCircle(lx - Math.round(nx * 4.0), ly - Math.round(ny * 4.0), 2, leafHi);
  cDraw.drawLine(x0, y0, lx + Math.round(nx * 5.0), ly + Math.round(ny * 5.0), leaf);
  cDraw.fillCircle(lx + Math.round(nx * 4.0), ly + Math.round(ny * 4.0), 2, leaf);
  const bx0 = x0 + Math.round(nx * halfW);
  const by0 = y0 + Math.round(ny * halfW);
  const bx1 = x0 - Math.round(nx * halfW);
  const by1 = y0 - Math.round(ny * halfW);
  cDraw.fillTriangle(bx0, by0, bx1, by1, x1, y1, org);
  cDraw.fillCircle(x0, y0, halfW, org);
  cDraw.drawLine(x0 + Math.round(nx * (halfW * 0.4)), y0 + Math.round(ny * (halfW * 0.4)), x1, y1, orgHi);
  const r1x = x0 + Math.round(dx * 0.32), r1y = y0 + Math.round(dy * 0.32);
  const r1w = Math.max(2, Math.round(halfW * 0.65));
  cDraw.drawLine(r1x - Math.round(nx * r1w), r1y - Math.round(ny * r1w), r1x + Math.round(nx * r1w), r1y + Math.round(ny * r1w), orgDark);
  const r2x = x0 + Math.round(dx * 0.62), r2y = y0 + Math.round(dy * 0.62);
  const r2w = Math.max(1, Math.round(halfW * 0.38));
  cDraw.drawLine(r2x - Math.round(nx * r2w), r2y - Math.round(ny * r2w), r2x + Math.round(nx * r2w), r2y + Math.round(ny * r2w), orgDark);
}

function drawCarrotMountainTiers(cx, baseY, maxTier, wob, withSummit) {
  if (maxTier <= 0) return;
  const deep = [178, 86, 24];
  const mid = [214, 112, 38];
  let topY = baseY + 12, halfBase = 34;
  if (maxTier === 2) { topY = baseY - 2; halfBase = 38; }
  else if (maxTier === 3) { topY = baseY - 14; halfBase = 41; }
  else if (maxTier >= 4) { topY = baseY - 24; halfBase = 43; }
  cDraw.fillTriangle(cx - halfBase + wob, baseY + 33, cx + halfBase + wob, baseY + 33, cx + wob, topY, deep);
  cDraw.fillTriangle(cx - halfBase + 5 + wob, baseY + 32, cx + halfBase - 5 + wob, baseY + 32, cx + wob, topY + 6, mid);
  drawAngledCarrot(cx - 32 + wob, baseY + 26, cx - 10 + wob, baseY + 32, 5);
  drawAngledCarrot(cx + 32 + wob, baseY + 26, cx + 10 + wob, baseY + 32, 5);
  drawAngledCarrot(cx - 16 + wob, baseY + 21, cx + 6 + wob, baseY + 31, 5);
  drawAngledCarrot(cx + 18 + wob, baseY + 22, cx - 4 + wob, baseY + 32, 5);
  drawAngledCarrot(cx - 2 + wob, baseY + 16, cx + 2 + wob, baseY + 34, 5);
  if (maxTier >= 2) {
    drawAngledCarrot(cx - 28 + wob, baseY + 10, cx - 4 + wob, baseY + 22, 5);
    drawAngledCarrot(cx + 28 + wob, baseY + 10, cx + 4 + wob, baseY + 22, 5);
    drawAngledCarrot(cx - 12 + wob, baseY + 6, cx + 12 + wob, baseY + 18, 5);
    drawAngledCarrot(cx + 12 + wob, baseY + 8, cx - 10 + wob, baseY + 20, 5);
  }
  if (maxTier >= 3) {
    drawAngledCarrot(cx - 21 + wob, baseY - 4, cx + 3 + wob, baseY + 10, 5);
    drawAngledCarrot(cx + 21 + wob, baseY - 4, cx - 3 + wob, baseY + 10, 5);
    drawAngledCarrot(cx + wob, baseY - 10, cx + wob, baseY + 12, 5);
  }
  if (maxTier >= 4 && withSummit) {
    drawAngledCarrot(cx - 11 + wob, baseY - 17, cx + 8 + wob, baseY - 2, 4);
    drawAngledCarrot(cx + 11 + wob, baseY - 17, cx - 8 + wob, baseY - 2, 4);
  }
}

function drawBunnyCarrotAvalanche(cx, baseY, pal, themeKey, anim, d) {
  const te = anim.treatElapsedSec || 0;
  const coat = BUNNY_COATS[themeKey] || BUNNY_COATS.classic;
  const kDropX = [-30, 22, -6, 30, -18, 10, -24, 16, -2, 26, -12, 4];
  const kDropDelay = [0, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 17];
  const kDropTilt = [-1, 1, 0, 1, -1, 0, 1, -1, 0, 1, -1, 1];

  if (te < 2.5) {
    drawBunnyAwake(cx, baseY, pal, themeKey, { ...anim, isHappy: true, treatMunching: false, isRainy: false }, d, false);
    let curTier = 0;
    if (te > 1.85) curTier = 4;
    else if (te > 1.35) curTier = 3;
    else if (te > 0.90) curTier = 2;
    else if (te > 0.45) curTier = 1;
    if (curTier > 0) {
      cDraw.fillEllipse(cx, baseY + 34, 34 + curTier * 3, 8, pal.mossDark);
      drawCarrotMountainTiers(cx, baseY, curTier, 0, true);
    }
    for (let i = 0; i < 12; i++) {
      const u = te - kDropDelay[i] * 0.1;
      if (u >= 0.0 && u < 0.95) {
        drawMiniCarrot(cx + kDropX[i], -16 + Math.trunc(u * 210.0), kDropTilt[i]);
      }
    }
  } else if (te < 3.9) {
    const wob = Math.trunc(Math.sin(te * 20.0) * 2.0);
    cDraw.fillEllipse(cx, baseY + 34, 46, 9, pal.mossDark);
    if (te > 3.3) {
      const peek = Math.trunc((te - 3.3) * 20.0);
      cDraw.fillEllipse(cx - 11 + wob, baseY - 14 - peek, 6, 12, coat.furShadow);
      cDraw.fillEllipse(cx - 11 + wob, baseY - 14 - peek, 5, 11, coat.furMain);
      cDraw.fillEllipse(cx + 11 + wob, baseY - 14 - peek, 6, 12, coat.furShadow);
      cDraw.fillEllipse(cx + 11 + wob, baseY - 14 - peek, 5, 11, coat.furMain);
    }
    drawCarrotMountainTiers(cx, baseY, 4, wob, true);
  } else {
    const pop = Math.min(1.0, (te - 3.9) / 0.45);
    const popY = baseY + 4 - Math.trunc(pop * 26.0);
    const earWig = Math.trunc(Math.sin(anim.tSec * 8.0) * 3.0);
    const ew = Math.trunc(earWig / 2);
    cDraw.fillEllipse(cx, baseY + 34, 46, 9, pal.mossDark);
    cDraw.fillTriangle(cx - 42, baseY + 33, cx + 42, baseY + 33, cx, baseY - 18, [178, 86, 24]);
    const earY = popY - 28;
    cDraw.fillEllipse(cx - 13 - ew, earY + 1, 8, 20, coat.furShadow);
    cDraw.fillEllipse(cx - 13 - ew, earY, 7, 19, coat.furMain);
    cDraw.fillEllipse(cx - 13 - ew, earY + 2, 4, 12, coat.earInner);
    cDraw.fillEllipse(cx + 13 + ew, earY + 1, 8, 20, coat.furShadow);
    cDraw.fillEllipse(cx + 13 + ew, earY, 7, 19, coat.furMain);
    cDraw.fillEllipse(cx + 13 + ew, earY + 2, 4, 12, coat.earInner);
    cDraw.fillEllipse(cx, popY + 1, 25, 20, coat.furShadow);
    cDraw.fillEllipse(cx, popY, 23, 19, coat.furMain);
    for (let t = 0; t < 2; t++) {
      cDraw.drawLine(cx - 12, popY + 1 + t, cx - 8, popY - 4 + t, pal.eyeDark);
      cDraw.drawLine(cx - 8, popY - 4 + t, cx - 4, popY + 1 + t, pal.eyeDark);
      cDraw.drawLine(cx + 4, popY + 1 + t, cx + 8, popY - 4 + t, pal.eyeDark);
      cDraw.drawLine(cx + 8, popY - 4 + t, cx + 12, popY + 1 + t, pal.eyeDark);
    }
    cDraw.fillEllipse(cx - 14, popY + 5, 4, 2, pal.blush);
    cDraw.fillEllipse(cx + 14, popY + 5, 4, 2, pal.blush);
    cDraw.fillEllipse(cx, popY + 5, 2, 1, coat.earInner);
    drawCarrotMountainTiers(cx, baseY, 3, 0, false);
    drawAngledCarrot(cx - 18, baseY - 2, cx - 2, baseY + 6, 4);
    drawAngledCarrot(cx + 18, baseY - 2, cx + 2, baseY + 6, 4);
    const hCols = [pal.heartColor, [255, 168, 206]];
    for (let i = 0; i < 5; i++) {
      const p = ((te - 3.9) * 0.65 + i * 0.2) % 1.0;
      const hx = cx + Math.trunc(Math.sin(i * 1.4 + anim.tSec * 2.2) * 30.0);
      const hy = popY - 12 - Math.trunc(p * 34.0);
      drawHeart(hx, hy, (i % 2 === 0) ? 4 : 3, hCols[i % 2]);
    }
  }
}

function drawTrashcan(canX, canBaseY, shakeX) {
  const x = canX + shakeX;
  const metDark = [78, 86, 94];
  const metMid = [128, 136, 146];
  const metHi = [178, 188, 198];
  cDraw.fillEllipse(canX, canBaseY + 2, 26, 6, [48, 72, 46]);
  cDraw.fillEllipse(canX - 30, canBaseY - 1, 14, 5, metDark);
  cDraw.fillEllipse(canX - 30, canBaseY - 3, 13, 4, metMid);
  cDraw.drawRoundRect(canX - 34, canBaseY - 7, 8, 4, 1, metHi);
  cDraw.fillRoundRect(x - 21, canBaseY - 46, 42, 46, 4, metDark);
  cDraw.fillRect(x - 19, canBaseY - 44, 38, 42, metMid);
  for (let fx = x - 13; fx <= x + 13; fx += 6) {
    cDraw.drawFastVLine(fx, canBaseY - 40, 34, metDark);
    cDraw.drawFastVLine(fx + 1, canBaseY - 40, 34, metHi);
  }
  cDraw.fillRoundRect(x - 24, canBaseY - 50, 48, 7, 3, metDark);
  cDraw.fillRoundRect(x - 23, canBaseY - 49, 46, 4, 2, metHi);
}

function drawAppleCore(ax, ay) {
  const red = [228, 68, 72];
  const redHi = [252, 132, 136];
  const cream = [252, 240, 206];
  const stem = [112, 74, 42];
  cDraw.drawLine(ax, ay - 9, ax + 1, ay - 14, stem);
  cDraw.fillEllipse(ax + 4, ay - 13, 3, 2, [98, 186, 86]);
  cDraw.fillRect(ax - 2, ay - 5, 5, 10, cream);
  cDraw.drawPixel(ax - 1, ay - 1, [64, 42, 30]);
  cDraw.drawPixel(ax + 1, ay + 1, [64, 42, 30]);
  cDraw.fillEllipse(ax, ay - 7, 6, 4, red);
  cDraw.drawPixel(ax - 3, ay - 8, redHi);
  cDraw.fillEllipse(ax, ay + 6, 6, 3, red);
}

function drawRaccoonTrashcanDive(canX, canBaseY, pal, themeKey, anim, d) {
  const te = anim.treatElapsedSec || 0;
  const coat = RACCOON_COATS[themeKey] || RACCOON_COATS.classic;
  const rimY = canBaseY - 48;

  if (te < 4.2) {
    const shakeX = (Math.trunc(te * 14.0) % 2 === 0) ? -1 : 1;
    const kick = Math.trunc(Math.sin(te * 14.0) * 6.0);
    const rx = canX + shakeX;
    const tailWig = Math.trunc(Math.sin(te * 9.0) * 5.0);
    cDraw.fillEllipse(rx - 14, rimY - 12 + Math.trunc(tailWig / 3), 9, 6, coat.furMain);
    cDraw.fillEllipse(rx - 22, rimY - 20 + Math.trunc(tailWig / 2), 9, 6, coat.accentDark);
    cDraw.fillEllipse(rx - 28, rimY - 28 + tailWig, 8, 6, coat.furMain);
    cDraw.fillEllipse(rx - 32, rimY - 35 + tailWig, 6, 5, coat.accentDark);
    cDraw.fillEllipse(rx, rimY - 4, 18, 15, coat.furShadow);
    cDraw.fillEllipse(rx, rimY - 6, 16, 13, coat.furMain);
    cDraw.fillRoundRect(rx - 12, rimY - 28 - Math.trunc(kick / 2), 8, 18, 4, coat.furMain);
    cDraw.fillEllipse(rx - 8, rimY - 30 - Math.trunc(kick / 2), 6, 4, coat.accentDark);
    cDraw.fillRoundRect(rx + 4, rimY - 28 + Math.trunc(kick / 2), 8, 18, 4, coat.furMain);
    cDraw.fillEllipse(rx + 8, rimY - 30 + Math.trunc(kick / 2), 6, 4, coat.accentDark);
    drawTrashcan(canX, canBaseY, shakeX);
    const puffOff = Math.trunc(((te * 2.0) % 1.0) * 14.0);
    cDraw.fillCircle(canX + 26 + Math.trunc(puffOff / 2), rimY - 6 - puffOff, 3, [228, 224, 212]);
    cDraw.fillCircle(canX - 26, rimY - 14 - Math.trunc(puffOff / 2), 2, [214, 210, 198]);
  } else if (te < 5.2) {
    drawTrashcan(canX, canBaseY, 0);
    const u = te - 4.2;
    const hx = canX + Math.trunc(u * 48.0);
    const hy = (rimY + 4) + Math.trunc(u * 16.0) - Math.trunc(Math.sin(u * Math.PI) * 34.0);
    drawRaccoonAwake(hx, hy, pal, themeKey, { ...anim, isHappy: true, treatMunching: false, isRainy: false, bobY: 0 }, d, false);
  } else {
    drawTrashcan(canX, canBaseY, 0);
    const rx = 108, ry = 172;
    const proudAnim = { ...anim, isHappy: true, treatMunching: false, isRainy: false };
    drawRaccoonAwake(rx, ry, pal, themeKey, proudAnim, d, false);
    drawAppleCore(rx + 29 + proudAnim.danceSwayX, ry - 8 + proudAnim.bobY);
    const hCols = [pal.heartColor, [254, 216, 118]];
    for (let i = 0; i < 5; i++) {
      const p = ((te - 5.2) * 0.65 + i * 0.2) % 1.0;
      const hx = rx + Math.trunc(Math.sin(i * 1.4 + anim.tSec * 2.2) * 28.0);
      const hy = ry - 36 - Math.trunc(p * 32.0);
      drawHeart(hx, hy, (i % 2 === 0) ? 4 : 3, hCols[i % 2]);
    }
  }
}

function drawBunnyAwake(cx, baseY, pal, themeKey, anim, d, mini) {
  const coat = BUNNY_COATS[themeKey] || BUNNY_COATS.classic;
  const earWig = Math.trunc(Math.sin(anim.tSec * (anim.isHappy || anim.isDancing ? 7.5 : 2.2)) * (anim.isHappy || anim.isDancing ? 4.0 : 1.5));
  if (mini) {
    const x = cx + anim.shiverX + anim.danceSwayX;
    const y = baseY + anim.bobY;
    cDraw.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
    cDraw.fillCircle(x + 12, y + 7, 4, coat.belly);
    const ew = Math.trunc(earWig / 2);
    cDraw.fillEllipse(x - 7, y - 20 + ew, 4, 10, coat.furShadow);
    cDraw.fillEllipse(x - 7, y - 20 + ew, 3, 9, coat.furMain);
    cDraw.fillEllipse(x - 7, y - 19 + ew, 2, 6, coat.earInner);
    cDraw.fillEllipse(x + 7, y - 20 - ew, 4, 10, coat.furShadow);
    cDraw.fillEllipse(x + 7, y - 20 - ew, 3, 9, coat.furMain);
    cDraw.fillEllipse(x + 7, y - 19 - ew, 2, 6, coat.earInner);
    cDraw.fillRoundRect(x - 12, y - 10, 24, 24, 10, coat.furShadow);
    cDraw.fillRoundRect(x - 11, y - 11, 22, 23, 9, coat.furMain);
    cDraw.fillEllipse(x, y + 8, 7, 5, coat.belly);
    const mFaceY = y - 1;
    if (anim.isSleeping || anim.isBlinking) {
      cDraw.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
      cDraw.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
    } else if (anim.isHappy) {
      cDraw.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, pal.eyeDark);
      cDraw.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, pal.eyeDark);
      cDraw.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, pal.eyeDark);
      cDraw.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, pal.eyeDark);
    } else {
      cDraw.fillCircle(x - 5, mFaceY, 2, pal.eyeDark);
      cDraw.fillCircle(x + 5, mFaceY, 2, pal.eyeDark);
      cDraw.drawPixel(x - 6, mFaceY - 1, WHITE);
      cDraw.drawPixel(x + 4, mFaceY - 1, WHITE);
    }
    cDraw.fillEllipse(x - 8, mFaceY + 3, 2, 1, pal.blush);
    cDraw.fillEllipse(x + 8, mFaceY + 3, 2, 1, pal.blush);
    cDraw.drawPixel(x, mFaceY + 3, coat.earInner);
    if (anim.isDancing) {
      const nCols = [[254, 216, 118], [248, 134, 168]];
      for (let i = 0; i < 2; i++) {
        const p = (anim.tSec * 0.85 + i * 0.5) % 1.0;
        drawMusicNote(cx + (i === 0 ? -28 : 24), baseY - 12 - Math.trunc(p * 22.0), nCols[i]);
      }
    }
    if (anim.isEaster) {
      cDraw.fillEllipse(x + 15, y + 9, 4, 5, [248, 152, 188]);
      cDraw.drawFastHLine(x + 12, y + 9, 7, WHITE);
    }
    if (anim.isOnAir) drawCritterHeadphones(x, y - 4, mFaceY, true);
    return;
  }
  const x = cx + anim.shiverX + anim.danceSwayX;
  const y = baseY + anim.bobY;
  const sx = anim.squashX;
  cDraw.fillEllipse(cx, baseY + 34, 28 - Math.trunc(Math.abs(anim.bobY) / 2), 7, pal.mossDark);
  cDraw.fillCircle(x + 22 + sx, y + 18, 9, coat.furShadow);
  cDraw.fillCircle(x + 22 + sx, y + 17, 8, coat.belly);
  let footLiftL = anim.isHappy ? -3 : 0, footLiftR = anim.isHappy ? -2 : 0;
  if (anim.isDancing) {
    const beatSide = Math.sin(anim.tSec * 6.5) > 0.0;
    footLiftL = beatSide ? -4 : 0; footLiftR = beatSide ? 0 : -4;
  }
  cDraw.fillEllipse(x - 11, y + 30 + footLiftL, 8, 5, coat.furShadow);
  cDraw.fillEllipse(x + 11, y + 30 + footLiftR, 8, 5, coat.furShadow);
  cDraw.fillRoundRect(x - 21 - sx, y - 10, 42 + sx * 2, 39, 17, coat.furShadow);
  cDraw.fillRoundRect(x - 19 - sx, y - 11, 38 + sx * 2, 36, 16, coat.furMain);
  cDraw.fillEllipse(x, y + 17, 13, 10, coat.belly);
  const shL = x - 15 - sx, shR = x + 15 + sx, shY = y + 11;
  if (anim.isTornado) {
    drawTintedArm(shL, shY - 3, x - 26 - sx, y - 9, 5, coat.furMain);
    drawTintedArm(shR, shY - 3, x + 26 + sx, y - 9, 5, coat.furMain);
  } else if (anim.isHappy) {
    drawTintedArm(shL, shY - 2, x - 28 - sx, y + 1, 5, coat.furMain);
    drawTintedArm(shR, shY - 2, x + 28 + sx, y + 1, 5, coat.furMain);
  } else if (anim.hasBubble && d && d.bubble_kind === "hydrate") {
    drawTintedArm(shL, shY, x - 24 - sx, y + 15, 5, coat.furMain);
    drawTintedArm(shR, shY - 1, x + 28 + sx, y + 5, 5, coat.furMain);
    const dx = x + 34, dy = y - 2;
    cDraw.fillCircle(dx, dy + 3, 6, [92, 194, 248]);
    cDraw.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, [92, 194, 248]);
    cDraw.fillCircle(dx - 2, dy + 2, 2, [214, 244, 255]);
  } else if (anim.isDancing) {
    const wave = Math.trunc(Math.sin(anim.tSec * 6.5) * 8.0);
    drawTintedArm(shL, shY - 1, x - 28 - sx, y + 7 - wave, 5, coat.furMain);
    drawTintedArm(shR, shY - 1, x + 28 + sx, y + 7 + wave, 5, coat.furMain);
  } else {
    drawTintedArm(shL, shY, x - 24 - sx, y + 15, 5, coat.furMain);
    drawTintedArm(shR, shY, x + 24 + sx, y + 15, 5, coat.furMain);
  }
  if (anim.isChilly) {
    cDraw.fillRoundRect(x - 21 - sx, y + 15, 42 + sx * 2, 7, 3, pal.scarfA);
    for (let rx = x - 14; rx <= x + 14; rx += 8) cDraw.fillRect(rx, y + 15, 3, 7, pal.scarfB);
    cDraw.fillRoundRect(x + 8, y + 19, 9, 10, 3, pal.scarfA);
    cDraw.fillRect(x + 8, y + 24, 9, 3, pal.scarfB);
  }
  const earY = y - 42, ew = Math.trunc(earWig / 2);
  cDraw.fillEllipse(x - 14 - ew, earY + 1, 9, 22, coat.furShadow);
  cDraw.fillEllipse(x - 14 - ew, earY, 8, 21, coat.furMain);
  cDraw.fillEllipse(x - 14 - ew, earY + 2, 4, 14, coat.earInner);
  cDraw.fillEllipse(x + 14 + ew, earY + 1, 9, 22, coat.furShadow);
  cDraw.fillEllipse(x + 14 + ew, earY, 8, 21, coat.furMain);
  cDraw.fillEllipse(x + 14 + ew, earY + 2, 4, 14, coat.earInner);
  const headY = y - 10;
  cDraw.fillEllipse(x, headY + 1, 28 + sx, 22, coat.furShadow);
  cDraw.fillEllipse(x, headY, 26 + sx, 21, coat.furMain);
  if (!anim.isRainy) {
    if (anim.isBirthday) {
      const py = headY - 19;
      cDraw.fillTriangle(x - 12, py, x + 12, py, x, py - 22, [248, 134, 172]);
      cDraw.drawLine(x - 8, py - 7, x + 7, py - 7, [254, 232, 126]);
      cDraw.fillCircle(x, py - 23, 3, [255, 238, 134]);
    } else {
      drawAccessory(x, headY + 1, anim.activeAcc, pal, anim.tSec);
    }
  }
  const faceY = headY + 2;
  drawCritterFaceExpr(x, faceY, pal, anim, coat.furMain, coat.earInner, false);
  if (anim.isEaster) {
    const bx = x - 14 - ew, by = headY - 20;
    cDraw.fillEllipse(bx - 5, by, 4, 3, [248, 152, 188]);
    cDraw.fillEllipse(bx + 5, by, 4, 3, [248, 152, 188]);
    cDraw.fillCircle(bx, by, 2, [254, 232, 134]);
    drawEasterBasket(x - 26, y + 14);
  }
  drawCritterProps("bunny", x, y, headY - 4, faceY, anim);
}

function drawRaccoonAwake(cx, baseY, pal, themeKey, anim, d, mini) {
  const coat = RACCOON_COATS[themeKey] || RACCOON_COATS.classic;
  const swish = Math.trunc(Math.sin(anim.tSec * (anim.isHappy || anim.isDancing ? 6.5 : 2.6)) * 4.0);
  if (mini) {
    const x = cx + anim.shiverX + anim.danceSwayX;
    const y = baseY + anim.bobY;
    cDraw.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
    cDraw.fillEllipse(x - 15, y + 6 + Math.trunc(swish / 2), 7, 4, coat.accentDark);
    cDraw.fillEllipse(x - 11, y + 8 + Math.trunc(swish / 3), 5, 4, coat.furMain);
    cDraw.fillCircle(x - 10, y - 13, 5, coat.accentDark);
    cDraw.fillCircle(x - 10, y - 13, 3, coat.earInner);
    cDraw.fillCircle(x + 10, y - 13, 5, coat.accentDark);
    cDraw.fillCircle(x + 10, y - 13, 3, coat.earInner);
    cDraw.fillRoundRect(x - 12, y - 10, 24, 24, 10, coat.furShadow);
    cDraw.fillRoundRect(x - 11, y - 11, 22, 23, 9, coat.furMain);
    cDraw.fillEllipse(x, y + 8, 7, 5, coat.belly);
    const mFaceY = y - 1;
    cDraw.fillEllipse(x - 5, mFaceY, 5, 3, coat.accentDark);
    cDraw.fillEllipse(x + 5, mFaceY, 5, 3, coat.accentDark);
    cDraw.fillEllipse(x, mFaceY + 4, 6, 4, coat.belly);
    if (anim.isSleeping || anim.isBlinking) {
      cDraw.drawFastHLine(x - 7, mFaceY, 4, WHITE);
      cDraw.drawFastHLine(x + 3, mFaceY, 4, WHITE);
    } else if (anim.isHappy) {
      cDraw.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, WHITE);
      cDraw.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, WHITE);
      cDraw.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, WHITE);
      cDraw.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, WHITE);
    } else {
      cDraw.fillCircle(x - 5, mFaceY, 2, WHITE);
      cDraw.fillCircle(x + 5, mFaceY, 2, WHITE);
      cDraw.fillCircle(x - 5, mFaceY, 1, pal.eyeDark);
      cDraw.fillCircle(x + 5, mFaceY, 1, pal.eyeDark);
    }
    cDraw.drawPixel(x, mFaceY + 3, coat.accentDark);
    if (anim.isDancing) {
      const nCols = [[254, 216, 118], [248, 134, 168]];
      for (let i = 0; i < 2; i++) {
        const p = (anim.tSec * 0.85 + i * 0.5) % 1.0;
        drawMusicNote(cx + (i === 0 ? -28 : 24), baseY - 12 - Math.trunc(p * 22.0), nCols[i]);
      }
    }
    if (anim.isOnAir) drawCritterHeadphones(x, y - 4, mFaceY, true);
    return;
  }
  const x = cx + anim.shiverX + anim.danceSwayX;
  const y = baseY + anim.bobY;
  const sx = anim.squashX;
  cDraw.fillEllipse(cx, baseY + 34, 28 - Math.trunc(Math.abs(anim.bobY) / 2), 7, pal.mossDark);
  cDraw.fillEllipse(x - 23, y + 18 + Math.trunc(swish / 3), 10, 7, coat.furMain);
  cDraw.fillEllipse(x - 30, y + 14 + Math.trunc(swish / 2), 10, 7, coat.accentDark);
  cDraw.fillEllipse(x - 36, y + 10 + swish, 9, 7, coat.furMain);
  cDraw.fillEllipse(x - 41, y + 6 + swish, 8, 6, coat.accentDark);
  let footLiftL = anim.isHappy ? -3 : 0, footLiftR = anim.isHappy ? -2 : 0;
  if (anim.isDancing) {
    const beatSide = Math.sin(anim.tSec * 6.5) > 0.0;
    footLiftL = beatSide ? -4 : 0; footLiftR = beatSide ? 0 : -4;
  }
  cDraw.fillEllipse(x - 11, y + 30 + footLiftL, 8, 5, coat.accentDark);
  cDraw.fillEllipse(x + 11, y + 30 + footLiftR, 8, 5, coat.accentDark);
  cDraw.fillRoundRect(x - 21 - sx, y - 10, 42 + sx * 2, 39, 17, coat.furShadow);
  cDraw.fillRoundRect(x - 19 - sx, y - 11, 38 + sx * 2, 36, 16, coat.furMain);
  cDraw.fillEllipse(x, y + 17, 13, 10, coat.belly);
  const shL = x - 15 - sx, shR = x + 15 + sx, shY = y + 11;
  if (anim.isTornado) {
    drawTintedArm(shL, shY - 3, x - 26 - sx, y - 9, 5, coat.accentDark);
    drawTintedArm(shR, shY - 3, x + 26 + sx, y - 9, 5, coat.accentDark);
  } else if (anim.isHappy) {
    drawTintedArm(shL, shY - 2, x - 28 - sx, y + 1, 5, coat.accentDark);
    drawTintedArm(shR, shY - 2, x + 28 + sx, y + 1, 5, coat.accentDark);
  } else if (anim.hasBubble && d && d.bubble_kind === "hydrate") {
    drawTintedArm(shL, shY, x - 24 - sx, y + 15, 5, coat.accentDark);
    drawTintedArm(shR, shY - 1, x + 28 + sx, y + 5, 5, coat.accentDark);
    const dx = x + 34, dy = y - 2;
    cDraw.fillCircle(dx, dy + 3, 6, [92, 194, 248]);
    cDraw.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, [92, 194, 248]);
    cDraw.fillCircle(dx - 2, dy + 2, 2, [214, 244, 255]);
  } else if (anim.isDancing) {
    const wave = Math.trunc(Math.sin(anim.tSec * 6.5) * 8.0);
    drawTintedArm(shL, shY - 1, x - 28 - sx, y + 7 - wave, 5, coat.accentDark);
    drawTintedArm(shR, shY - 1, x + 28 + sx, y + 7 + wave, 5, coat.accentDark);
  } else {
    drawTintedArm(shL, shY, x - 24 - sx, y + 15, 5, coat.accentDark);
    drawTintedArm(shR, shY, x + 24 + sx, y + 15, 5, coat.accentDark);
  }
  if (anim.isChilly) {
    cDraw.fillRoundRect(x - 21 - sx, y + 15, 42 + sx * 2, 7, 3, pal.scarfA);
    for (let rx = x - 14; rx <= x + 14; rx += 8) cDraw.fillRect(rx, y + 15, 3, 7, pal.scarfB);
    cDraw.fillRoundRect(x + 8, y + 19, 9, 10, 3, pal.scarfA);
    cDraw.fillRect(x + 8, y + 24, 9, 3, pal.scarfB);
  }
  const headY = y - 10;
  cDraw.fillCircle(x - 19, headY - 18, 9, coat.accentDark);
  cDraw.fillCircle(x - 19, headY - 18, 6, coat.earInner);
  cDraw.fillCircle(x + 19, headY - 18, 9, coat.accentDark);
  cDraw.fillCircle(x + 19, headY - 18, 6, coat.earInner);
  cDraw.fillEllipse(x, headY + 1, 29 + sx, 22, coat.furShadow);
  cDraw.fillEllipse(x, headY, 27 + sx, 21, coat.furMain);
  cDraw.fillEllipse(x - 22, headY + 6, 8, 6, coat.belly);
  cDraw.fillEllipse(x + 22, headY + 6, 8, 6, coat.belly);
  const faceY = headY + 2;
  cDraw.fillEllipse(x - 10, faceY, 11, 8, coat.accentDark);
  cDraw.fillEllipse(x + 10, faceY, 11, 8, coat.accentDark);
  cDraw.fillRect(x - 6, faceY - 4, 12, 7, coat.accentDark);
  cDraw.fillEllipse(x, faceY + 8, 10, 6, coat.belly);
  if (!anim.isRainy) {
    if (anim.isBirthday) {
      const py = headY - 19;
      cDraw.fillTriangle(x - 12, py, x + 12, py, x, py - 22, [248, 134, 172]);
      cDraw.drawLine(x - 8, py - 7, x + 7, py - 7, [254, 232, 126]);
      cDraw.fillCircle(x, py - 23, 3, [255, 238, 134]);
    } else {
      drawAccessory(x, headY + 1, anim.activeAcc, pal, anim.tSec);
    }
  }
  drawCritterFaceExpr(x, faceY, pal, anim, coat.belly, coat.accentDark, true);
  drawCritterProps("raccoon", x, y, headY - 4, faceY, anim);
}

function drawSproutFairyRing(cx, baseY, pal, anim, d) {
  const kCapCols = [
    [252, 168, 204], [152, 228, 194], [254, 224, 128],
    [156, 206, 252], [216, 174, 252], [252, 192, 146],
  ];
  const kBackX = [-40, 0, 42];
  const kBackY = [16, 8, 16];
  const kFrontX = [-32, 4, 34];
  const kFrontY = [34, 40, 34];
  const pulse = (Math.floor(anim.tSec * 4.0) % 2) === 0;
  const auraCol = pulse ? [254, 246, 196] : [218, 248, 224];
  for (let i = 0; i < 3; i++) {
    const mx = cx + kBackX[i], my = baseY + kBackY[i];
    cDraw.fillCircle(mx, my - 2, 10, auraCol);
    cDraw.fillRect(mx - 2, my, 4, 8, [252, 244, 228]);
    cDraw.fillEllipse(mx, my, 8, 5, kCapCols[i]);
    cDraw.drawPixel(mx - 3, my - 1, WHITE);
    cDraw.drawPixel(mx + 2, my - 2, WHITE);
  }
  const fAnim = { ...anim, isHappy: true, treatMunching: false, isRainy: false };
  drawSproutAwake(cx, baseY, pal, fAnim, d, false);
  for (let i = 0; i < 3; i++) {
    const mx = cx + kFrontX[i], my = baseY + kFrontY[i];
    cDraw.fillCircle(mx, my - 2, 11, auraCol);
    cDraw.fillRect(mx - 2, my, 5, 8, [252, 244, 228]);
    cDraw.fillEllipse(mx, my, 9, 5, kCapCols[i + 3]);
    cDraw.drawPixel(mx - 3, my - 1, WHITE);
    cDraw.drawPixel(mx + 3, my - 2, WHITE);
  }
  for (let i = 0; i < 10; i++) {
    const p = (anim.tSec * (0.45 + (i % 3) * 0.14) + i * 0.11) % 1.0;
    const sx = cx + Math.trunc(Math.sin(anim.tSec * 2.2 + i * 1.1) * 44.0);
    const sy = (baseY + 34) - Math.trunc(p * 86.0);
    cDraw.fillCircle(sx, sy, (i % 3 === 0) ? 2 : 1, (i % 2 === 0) ? [255, 244, 152] : [255, 198, 226]);
  }
}

function drawTennisBall(bx, by) {
  cDraw.fillCircle(bx, by, 6, [132, 178, 42]);
  cDraw.fillCircle(bx, by, 5, [198, 246, 78]);
  cDraw.drawLine(bx - 4, by - 2, bx + 4, by + 2, WHITE);
  cDraw.drawPixel(bx - 2, by - 2, [238, 255, 176]);
}

function drawDogAwake(cx, baseY, pal, themeKey, anim, d, mini) {
  const coat = DOG_COATS[themeKey] || DOG_COATS.classic;
  const collarCol = [222, 76, 70];
  const goldTag = [254, 216, 98];
  const tongueCol = [246, 124, 142];
  const wag = Math.trunc(Math.sin(anim.tSec * (anim.isHappy || anim.isDancing ? 11.0 : 4.0)) * (anim.isHappy || anim.isDancing ? 6.0 : 2.5));
  if (mini) {
    const x = cx + anim.shiverX + anim.danceSwayX;
    const y = baseY + anim.bobY;
    cDraw.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
    cDraw.fillEllipse(x - 14, y + 6 + Math.trunc(wag / 2), 6, 3, coat.accentDark);
    cDraw.fillEllipse(x - 16, y + 2 + Math.trunc(wag / 2), 4, 3, coat.furMain);
    cDraw.fillTriangle(x - 12, y - 8, x - 3, y - 11, x - 10, y - 24, coat.accentDark);
    cDraw.fillTriangle(x - 10, y - 9, x - 5, y - 11, x - 9, y - 19, coat.earInner);
    cDraw.fillTriangle(x + 12, y - 8, x + 3, y - 11, x + 10, y - 24, coat.accentDark);
    cDraw.fillTriangle(x + 10, y - 9, x + 5, y - 11, x + 9, y - 19, coat.earInner);
    cDraw.fillEllipse(x - 10, y + 9, 6, 5, coat.accentDark);
    cDraw.fillEllipse(x + 10, y + 9, 6, 5, coat.accentDark);
    cDraw.fillRoundRect(x - 12, y - 10, 24, 24, 10, coat.furShadow);
    cDraw.fillRoundRect(x - 11, y - 11, 22, 23, 9, coat.furMain);
    cDraw.fillEllipse(x, y + 8, 7, 5, coat.belly);
    cDraw.drawFastHLine(x - 9, y + 3, 18, collarCol);
    cDraw.drawFastHLine(x - 9, y + 4, 18, collarCol);
    cDraw.fillCircle(x, y + 6, 2, goldTag);
    const mFaceY = y - 2;
    cDraw.fillTriangle(x - 5, y - 11, x + 5, y - 11, x, y - 7, coat.accentDark);
    cDraw.fillEllipse(x, mFaceY + 4, 6, 4, coat.belly);
    if (anim.isSleeping || anim.isBlinking) {
      cDraw.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
      cDraw.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
    } else if (anim.isHappy) {
      cDraw.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, pal.eyeDark);
      cDraw.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, pal.eyeDark);
      cDraw.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, pal.eyeDark);
      cDraw.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, pal.eyeDark);
    } else {
      cDraw.fillCircle(x - 5, mFaceY, 2, pal.eyeDark);
      cDraw.fillCircle(x + 5, mFaceY, 2, pal.eyeDark);
      cDraw.drawPixel(x - 6, mFaceY - 1, WHITE);
      cDraw.drawPixel(x + 4, mFaceY - 1, WHITE);
    }
    cDraw.fillCircle(x, mFaceY + 3, 1, [46, 34, 32]);
    cDraw.drawPixel(x, mFaceY + 5, tongueCol);
    if (anim.isDancing) {
      const nCols = [[254, 216, 118], [248, 134, 168]];
      for (let i = 0; i < 2; i++) {
        const p = (anim.tSec * 0.85 + i * 0.5) % 1.0;
        drawMusicNote(cx + (i === 0 ? -28 : 24), baseY - 12 - Math.trunc(p * 22.0), nCols[i]);
      }
    }
    if (anim.isOnAir) drawCritterHeadphones(x, y - 4, mFaceY, true);
    return;
  }
  const x = cx + anim.shiverX + anim.danceSwayX;
  const y = baseY + anim.bobY;
  const sx = anim.squashX;
  cDraw.fillEllipse(cx, baseY + 32, 31 - Math.trunc(Math.abs(anim.bobY) / 2), 7, pal.mossDark);
  cDraw.fillEllipse(x - 25, y + 20 + Math.trunc(wag / 3), 10, 6, coat.accentDark);
  cDraw.fillEllipse(x - 32, y + 12 + Math.trunc(wag / 2), 9, 6, coat.accentDark);
  cDraw.fillEllipse(x - 34, y + 6 + wag, 6, 4, coat.furMain);
  cDraw.fillEllipse(x - 17 - sx, y + 19, 12, 11, coat.accentDark);
  cDraw.fillEllipse(x + 17 + sx, y + 19, 12, 11, coat.accentDark);
  cDraw.fillEllipse(x - 19 - sx, y + 27, 7, 4, coat.furMain);
  cDraw.fillEllipse(x + 19 + sx, y + 27, 7, 4, coat.furMain);
  cDraw.fillEllipse(x, y + 11, 19 + sx, 18, coat.furShadow);
  cDraw.fillEllipse(x, y + 10, 17 + sx, 17, coat.furMain);
  cDraw.fillEllipse(x, y + 10, 12, 11, coat.belly);
  let pawLiftL = anim.isHappy ? -4 : 0, pawLiftR = anim.isHappy ? -2 : 0;
  if (anim.isDancing) {
    const beatSide = Math.sin(anim.tSec * 6.5) > 0.0;
    pawLiftL = beatSide ? -5 : 0; pawLiftR = beatSide ? 0 : -5;
  }
  if (anim.isTornado) {
    drawTintedArm(x - 12, y + 8, x - 26 - sx, y - 8, 4, coat.furMain);
    drawTintedArm(x + 12, y + 8, x + 26 + sx, y - 8, 4, coat.furMain);
  } else if (anim.hasBubble && d && d.bubble_kind === "hydrate") {
    cDraw.fillRoundRect(x - 11, y + 12, 8, 18, 4, coat.furMain);
    cDraw.fillEllipse(x - 7, y + 29, 5, 4, coat.belly);
    drawTintedArm(x + 11, y + 10, x + 26 + sx, y + 3, 4, coat.furMain);
    const dx = x + 33, dy = y - 4;
    cDraw.fillCircle(dx, dy + 3, 6, [92, 194, 248]);
    cDraw.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, [92, 194, 248]);
    cDraw.fillCircle(dx - 2, dy + 2, 2, [214, 244, 255]);
  } else {
    cDraw.fillRoundRect(x - 11, y + 12 + pawLiftL, 8, 18, 4, coat.furMain);
    cDraw.fillRoundRect(x + 3, y + 12 + pawLiftR, 8, 18, 4, coat.furMain);
    cDraw.fillEllipse(x - 7, y + 29 + pawLiftL, 5, 4, coat.belly);
    cDraw.fillEllipse(x + 7, y + 29 + pawLiftR, 5, 4, coat.belly);
  }
  if (anim.isChilly) {
    cDraw.fillRoundRect(x - 19 - sx, y - 4, 38 + sx * 2, 7, 3, pal.scarfA);
    for (let rx = x - 12; rx <= x + 12; rx += 8) cDraw.fillRect(rx, y - 4, 3, 7, pal.scarfB);
    cDraw.fillRoundRect(x + 7, y + 1, 8, 10, 3, pal.scarfA);
    cDraw.fillRect(x + 7, y + 6, 8, 3, pal.scarfB);
  } else {
    cDraw.fillRoundRect(x - 15, y - 3, 30, 6, 3, collarCol);
    cDraw.fillCircle(x, y + 4, 4, goldTag);
    cDraw.drawPixel(x - 1, y + 3, WHITE);
  }
  const headY = y - 18;
  const ew = Math.trunc(Math.sin(anim.tSec * (anim.isHappy ? 7.5 : 2.2)) * 2.0);
  cDraw.fillTriangle(x - 21, headY - 4, x - 5, headY - 15, x - 18 - Math.trunc(ew / 2), headY - 42, coat.accentDark);
  cDraw.fillTriangle(x - 18, headY - 8, x - 8, headY - 14, x - 17 - Math.trunc(ew / 2), headY - 33, coat.earInner);
  cDraw.fillTriangle(x + 21, headY - 4, x + 5, headY - 15, x + 18 + Math.trunc(ew / 2), headY - 42, coat.accentDark);
  cDraw.fillTriangle(x + 18, headY - 8, x + 8, headY - 14, x + 17 + Math.trunc(ew / 2), headY - 33, coat.earInner);
  cDraw.fillEllipse(x, headY + 1, 26 + sx, 21, coat.furShadow);
  cDraw.fillEllipse(x, headY, 25 + sx, 20, coat.furMain);
  cDraw.fillEllipse(x - 20, headY + 6, 7, 6, coat.furMain);
  cDraw.fillEllipse(x + 20, headY + 6, 7, 6, coat.furMain);
  cDraw.fillTriangle(x - 11, headY - 18, x + 11, headY - 18, x, headY - 9, coat.accentDark);
  cDraw.fillEllipse(x, headY - 17, 11, 4, coat.accentDark);
  cDraw.fillEllipse(x - 10, headY - 8, 2, 1, coat.accentDark);
  cDraw.fillEllipse(x + 10, headY - 8, 2, 1, coat.accentDark);
  const faceY = headY + 1;
  cDraw.fillEllipse(x, faceY + 7, 12, 8, coat.belly);
  if (!anim.isRainy) {
    if (anim.isBirthday) {
      const py = headY - 19;
      cDraw.fillTriangle(x - 12, py, x + 12, py, x, py - 22, [248, 134, 172]);
      cDraw.drawLine(x - 8, py - 7, x + 7, py - 7, [254, 232, 126]);
      cDraw.fillCircle(x, py - 23, 3, [255, 238, 134]);
    } else {
      drawAccessory(x, headY + 1, anim.activeAcc, pal, anim.tSec);
    }
  }
  drawCritterFaceExpr(x, faceY, pal, anim, coat.belly, [46, 34, 32], false);
  if (!anim.isTornado && !anim.lightningActive && !anim.isSleeping) {
    cDraw.fillEllipse(x, faceY + 12, 3, 3, tongueCol);
  }
  drawCritterProps("dog", x, y, headY - 4, faceY, anim);
}

function drawKittyAwake(cx, baseY, pal, themeKey, anim, d, mini) {
  const coat = KITTY_COATS[themeKey] || KITTY_COATS.classic;
  const collarCol = [238, 114, 152];
  const goldBell = [254, 218, 96];
  const swish = Math.trunc(Math.sin(anim.tSec * (anim.isHappy || anim.isDancing ? 7.0 : 2.6)) * (anim.isHappy ? 5.0 : 3.0));
  if (mini) {
    const x = cx + anim.shiverX + anim.danceSwayX;
    const y = baseY + anim.bobY;
    cDraw.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
    cDraw.fillEllipse(x - 14, y + 6 + Math.trunc(swish / 2), 5, 3, coat.furShadow);
    cDraw.fillCircle(x - 17, y + 1 + Math.trunc(swish / 2), 3, coat.accentDark);
    cDraw.fillTriangle(x - 11, y - 8, x - 3, y - 11, x - 10, y - 21, coat.furShadow);
    cDraw.fillTriangle(x - 10, y - 9, x - 4, y - 11, x - 9, y - 19, coat.furMain);
    cDraw.fillTriangle(x - 9, y - 10, x - 5, y - 11, x - 9, y - 16, coat.earInner);
    cDraw.fillTriangle(x + 11, y - 8, x + 3, y - 11, x + 10, y - 21, coat.accentDark);
    cDraw.fillTriangle(x + 9, y - 10, x + 5, y - 11, x + 9, y - 16, coat.earInner);
    cDraw.fillRoundRect(x - 12, y - 10, 24, 24, 10, coat.furShadow);
    cDraw.fillRoundRect(x - 11, y - 11, 22, 23, 9, coat.furMain);
    cDraw.fillEllipse(x + 5, y - 8, 5, 4, coat.accentDark);
    cDraw.fillEllipse(x, y + 8, 7, 5, coat.belly);
    cDraw.drawFastHLine(x - 8, y + 3, 16, collarCol);
    cDraw.drawFastHLine(x - 8, y + 4, 16, collarCol);
    cDraw.fillCircle(x, y + 6, 2, goldBell);
    const mFaceY = y - 2;
    if (anim.isSleeping || anim.isBlinking) {
      cDraw.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
      cDraw.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
    } else if (anim.isHappy) {
      cDraw.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, pal.eyeDark);
      cDraw.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, pal.eyeDark);
      cDraw.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, pal.eyeDark);
      cDraw.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, pal.eyeDark);
    } else {
      cDraw.fillCircle(x - 5, mFaceY, 2, pal.eyeDark);
      cDraw.fillCircle(x + 5, mFaceY, 2, pal.eyeDark);
      cDraw.drawPixel(x - 6, mFaceY - 1, WHITE);
      cDraw.drawPixel(x + 4, mFaceY - 1, WHITE);
    }
    cDraw.drawPixel(x, mFaceY + 3, coat.earInner);
    cDraw.drawFastHLine(x - 13, mFaceY + 2, 4, coat.furShadow);
    cDraw.drawFastHLine(x + 9, mFaceY + 2, 4, coat.furShadow);
    if (anim.isDancing) {
      const nCols = [[254, 216, 118], [248, 134, 168]];
      for (let i = 0; i < 2; i++) {
        const p = (anim.tSec * 0.85 + i * 0.5) % 1.0;
        drawMusicNote(cx + (i === 0 ? -28 : 24), baseY - 12 - Math.trunc(p * 22.0), nCols[i]);
      }
    }
    if (anim.isOnAir) drawCritterHeadphones(x, y - 4, mFaceY, true);
    return;
  }
  const x = cx + anim.shiverX + anim.danceSwayX;
  const y = baseY + anim.bobY;
  const sx = anim.squashX;
  cDraw.fillEllipse(cx, baseY + 32, 30 - Math.trunc(Math.abs(anim.bobY) / 2), 7, pal.mossDark);
  cDraw.fillEllipse(x - 24, y + 20 + Math.trunc(swish / 4), 8, 5, coat.furShadow);
  cDraw.fillEllipse(x - 31, y + 12 + Math.trunc(swish / 2), 6, 7, coat.furMain);
  cDraw.fillCircle(x - 30 + Math.trunc(swish / 2), y + 3 + Math.trunc(swish / 2), 5, coat.accentDark);
  cDraw.fillEllipse(x - 16 - sx, y + 19, 11, 10, coat.accentDark);
  cDraw.fillEllipse(x + 16 + sx, y + 19, 11, 10, coat.furShadow);
  cDraw.fillEllipse(x - 18 - sx, y + 27, 6, 4, coat.belly);
  cDraw.fillEllipse(x + 18 + sx, y + 27, 6, 4, coat.belly);
  cDraw.fillEllipse(x, y + 11, 18 + sx, 17, coat.furShadow);
  cDraw.fillEllipse(x, y + 10, 16 + sx, 16, coat.furMain);
  cDraw.fillEllipse(x, y + 11, 11, 11, coat.belly);
  let pawLiftL = anim.isHappy ? -4 : 0, pawLiftR = anim.isHappy ? -2 : 0;
  if (anim.isDancing) {
    const beatSide = Math.sin(anim.tSec * 6.5) > 0.0;
    pawLiftL = beatSide ? -5 : 0; pawLiftR = beatSide ? 0 : -5;
  }
  if (anim.isTornado) {
    drawTintedArm(x - 11, y + 8, x - 25 - sx, y - 8, 4, coat.furMain);
    drawTintedArm(x + 11, y + 8, x + 25 + sx, y - 8, 4, coat.furMain);
  } else if (anim.hasBubble && d && d.bubble_kind === "hydrate") {
    cDraw.fillRoundRect(x - 10, y + 12, 7, 17, 3, coat.furMain);
    cDraw.fillEllipse(x - 6, y + 29, 5, 3, coat.belly);
    drawTintedArm(x + 10, y + 10, x + 25 + sx, y + 3, 4, coat.furMain);
    const dx = x + 32, dy = y - 4;
    cDraw.fillCircle(dx, dy + 3, 6, [92, 194, 248]);
    cDraw.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, [92, 194, 248]);
    cDraw.fillCircle(dx - 2, dy + 2, 2, [214, 244, 255]);
  } else {
    cDraw.fillRoundRect(x - 10, y + 12 + pawLiftL, 7, 17, 3, coat.furMain);
    cDraw.fillRoundRect(x + 3, y + 12 + pawLiftR, 7, 17, 3, coat.furMain);
    cDraw.fillEllipse(x - 6, y + 29 + pawLiftL, 5, 3, coat.belly);
    cDraw.fillEllipse(x + 6, y + 29 + pawLiftR, 5, 3, coat.belly);
  }
  if (anim.isChilly) {
    cDraw.fillRoundRect(x - 18 - sx, y - 4, 36 + sx * 2, 7, 3, pal.scarfA);
    for (let rx = x - 12; rx <= x + 12; rx += 8) cDraw.fillRect(rx, y - 4, 3, 7, pal.scarfB);
    cDraw.fillRoundRect(x + 7, y + 1, 8, 10, 3, pal.scarfA);
    cDraw.fillRect(x + 7, y + 6, 8, 3, pal.scarfB);
  } else {
    cDraw.fillRoundRect(x - 14, y - 3, 28, 5, 2, collarCol);
    cDraw.fillCircle(x, y + 4, 4, goldBell);
    cDraw.drawFastHLine(x - 2, y + 5, 4, [178, 134, 42]);
    cDraw.drawPixel(x - 1, y + 2, WHITE);
  }
  const headY = y - 18;
  const tw = Math.trunc(Math.sin(anim.tSec * (anim.isHappy ? 6.5 : 1.8)) * 1.5);
  cDraw.fillTriangle(x - 22, headY - 3, x - 5, headY - 14, x - 20 - Math.trunc(tw / 2), headY - 36, coat.furShadow);
  cDraw.fillTriangle(x - 20, headY - 5, x - 7, headY - 14, x - 19 - Math.trunc(tw / 2), headY - 33, coat.furMain);
  cDraw.fillTriangle(x - 18, headY - 7, x - 9, headY - 13, x - 17 - Math.trunc(tw / 2), headY - 26, coat.earInner);
  cDraw.fillTriangle(x + 22, headY - 3, x + 5, headY - 14, x + 20 + Math.trunc(tw / 2), headY - 36, coat.accentDark);
  cDraw.fillTriangle(x + 18, headY - 7, x + 9, headY - 13, x + 17 + Math.trunc(tw / 2), headY - 26, coat.earInner);
  cDraw.fillEllipse(x, headY + 1, 26 + sx, 21, coat.furShadow);
  cDraw.fillEllipse(x, headY, 25 + sx, 20, coat.furMain);
  cDraw.fillEllipse(x + 12, headY - 11, 10, 8, coat.accentDark);
  cDraw.drawFastVLine(x - 3, headY - 18, 5, coat.furShadow);
  cDraw.drawFastVLine(x, headY - 19, 6, coat.furShadow);
  cDraw.drawFastVLine(x + 3, headY - 18, 5, coat.furShadow);
  const faceY = headY + 2;
  cDraw.drawLine(x - 27, faceY + 2, x - 18, faceY + 4, coat.furShadow);
  cDraw.drawLine(x - 28, faceY + 7, x - 18, faceY + 7, coat.furShadow);
  cDraw.drawLine(x + 18, faceY + 4, x + 27, faceY + 2, coat.furShadow);
  cDraw.drawLine(x + 18, faceY + 7, x + 28, faceY + 7, coat.furShadow);
  if (!anim.isRainy) {
    if (anim.isBirthday) {
      const py = headY - 19;
      cDraw.fillTriangle(x - 12, py, x + 12, py, x, py - 22, [248, 134, 172]);
      cDraw.drawLine(x - 8, py - 7, x + 7, py - 7, [254, 232, 126]);
      cDraw.fillCircle(x, py - 23, 3, [255, 238, 134]);
    } else {
      drawAccessory(x, headY + 1, anim.activeAcc, pal, anim.tSec);
    }
  }
  drawCritterFaceExpr(x, faceY, pal, anim, coat.furMain, coat.earInner, false);
  drawCritterProps("kitty", x, y, headY - 4, faceY, anim);
}

function drawYarnBall(bx, by) {
  cDraw.fillCircle(bx, by, 7, [238, 108, 146]);
  cDraw.drawCircle(bx, by, 7, [184, 68, 104]);
  cDraw.drawLine(bx - 5, by - 2, bx + 5, by + 2, [255, 176, 198]);
  cDraw.drawLine(bx - 4, by + 4, bx + 4, by - 4, [255, 176, 198]);
  cDraw.drawLine(bx - 2, by - 5, bx + 2, by + 5, [184, 68, 104]);
}

function drawKittyYarnChase(cx, baseY, pal, themeKey, anim, d) {
  const te = anim.treatElapsedSec || 0;
  if (te < 7.2) {
    const bx = Math.trunc(80.0 + Math.sin(te * 2.4) * 54.0);
    const by = 196 - Math.trunc(Math.abs(Math.sin(te * 5.2)) * 28.0);
    const catX = Math.trunc(80.0 + Math.sin(Math.max(0, te - 0.28) * 2.4) * 44.0);
    let prevX = 142, prevY = 192;
    for (let i = 1; i <= 5; i++) {
      const u = i / 5.0;
      const tx = prevX + Math.trunc((bx - prevX) * u);
      const ty = 196 - Math.trunc(Math.sin(u * Math.PI + te * 3.0) * 8.0);
      cDraw.drawLine(prevX, prevY, tx, ty, [238, 108, 146]);
      prevX = tx; prevY = ty;
    }
    const chaseAnim = { ...anim, isHappy: true, treatMunching: false, isRainy: false, bobY: -Math.trunc(Math.abs(Math.sin(te * 10.5)) * 12.0), glanceX: bx > catX ? 2 : -2 };
    drawKittyAwake(catX, baseY, pal, themeKey, chaseAnim, d, false);
    cDraw.fillEllipse(bx, 206, 6, 2, pal.mossDark);
    drawYarnBall(bx, by);
  } else {
    const winAnim = { ...anim, isHappy: true, treatMunching: false, isRainy: false };
    drawKittyAwake(cx, baseY, pal, themeKey, winAnim, d, false);
    drawYarnBall(cx + 28 + winAnim.danceSwayX, baseY + 14 + winAnim.bobY);
    for (let i = 0; i < 6; i++) {
      const p = ((te - 7.2) * 0.8 + i * 0.18) % 1.0;
      const hx = cx + Math.trunc(Math.sin(i * 1.4 + anim.tSec * 2.8) * 32.0);
      const hy = baseY - 36 - Math.trunc(p * 30.0);
      drawHeart(hx, hy, (i % 2 === 0) ? 4 : 3, (i % 2 === 0) ? pal.heartColor : [248, 146, 186]);
    }
  }
}

function drawDogTennisFetch(cx, baseY, pal, themeKey, anim, d) {
  const te = anim.treatElapsedSec || 0;
  if (te < 7.2) {
    const bx = Math.trunc(78.0 + Math.sin(te * 2.5) * 52.0);
    const by = 198 - Math.trunc(Math.abs(Math.sin(te * 5.0)) * 46.0);
    const pupX = Math.trunc(78.0 + Math.sin(te * 2.5 - 0.55) * 46.0);
    const hop = Math.trunc(Math.abs(Math.sin(te * 9.5)) * 12.0);
    cDraw.fillCircle(pupX - 18, 204, 4, [232, 228, 212]);
    cDraw.fillCircle(pupX - 28, 202, 2, [218, 214, 198]);
    const chaseAnim = { ...anim, isHappy: true, treatMunching: false, isRainy: false, bobY: -hop };
    drawDogAwake(pupX, baseY, pal, themeKey, chaseAnim, d, false);
    cDraw.fillEllipse(bx, 206, 6, 2, pal.mossDark);
    drawTennisBall(bx, by);
  } else {
    const winAnim = { ...anim, isHappy: true, treatMunching: false, isRainy: false };
    drawDogAwake(cx, baseY, pal, themeKey, winAnim, d, false);
    drawTennisBall(cx + 28 + winAnim.danceSwayX, baseY + 12 + winAnim.bobY);
    for (let i = 0; i < 6; i++) {
      const p = ((te - 7.2) * 0.8 + i * 0.18) % 1.0;
      const hx = cx + Math.trunc(Math.sin(i * 1.4 + anim.tSec * 2.8) * 32.0);
      const hy = baseY - 36 - Math.trunc(p * 30.0);
      drawHeart(hx, hy, (i % 2 === 0) ? 4 : 3, (i % 2 === 0) ? pal.heartColor : [198, 246, 78]);
    }
  }
}

function drawCharacterAwake(ch, themeKey, cx, baseY, pal, anim, d, mini) {
  const nc = normalizeChar(ch);
  if (nc === "bunny") drawBunnyAwake(cx, baseY, pal, themeKey, anim, d, mini);
  else if (nc === "raccoon") drawRaccoonAwake(cx, baseY, pal, themeKey, anim, d, mini);
  else if (nc === "dog") drawDogAwake(cx, baseY, pal, themeKey, anim, d, mini);
  else if (nc === "kitty") drawKittyAwake(cx, baseY, pal, themeKey, anim, d, mini);
  else drawSproutAwake(cx, baseY, pal, anim, d, mini);
}

function drawCharacterScaled(ch, themeKey, cx, cy, sc, pal, panicked, running, tSec) {
  const nc = normalizeChar(ch);
  if (nc !== "bunny" && nc !== "raccoon" && nc !== "dog" && nc !== "kitty") {
    drawSproutScaled(cx, cy, sc, pal, panicked, running, tSec);
    return;
  }
  const S = (v) => Math.max(1, Math.round(v * sc));
  const coat = nc === "bunny" ? (BUNNY_COATS[themeKey] || BUNNY_COATS.classic)
    : (nc === "dog" ? (DOG_COATS[themeKey] || DOG_COATS.classic)
    : (nc === "kitty" ? (KITTY_COATS[themeKey] || KITTY_COATS.classic) : (RACCOON_COATS[themeKey] || RACCOON_COATS.classic)));
  const x = cx, y = cy;
  if (!panicked) cDraw.fillEllipse(x, y + S(32), S(24), S(6), pal.mossDark);
  const kick = Math.trunc(Math.sin(tSec * (running ? 26.0 : 20.0)) * S(5));
  if (nc === "raccoon") {
    cDraw.fillEllipse(x - S(26), y + S(12) + Math.trunc(kick / 2), S(12), S(6), coat.accentDark);
    cDraw.fillEllipse(x - S(20), y + S(15), S(8), S(5), coat.furMain);
  } else if (nc === "dog" || nc === "kitty") {
    cDraw.fillEllipse(x - S(26), y + S(10) + Math.trunc(kick / 2), S(10), S(5), coat.accentDark);
    cDraw.fillEllipse(x - S(20), y + S(14), S(7), S(4), coat.furMain);
  } else {
    cDraw.fillCircle(x + S(20), y + S(16), S(7), coat.belly);
  }
  cDraw.fillEllipse(x - S(10), y + S(29) + kick, S(7), S(4), nc === "raccoon" ? coat.accentDark : coat.furShadow);
  cDraw.fillEllipse(x + S(10), y + S(29) - kick, S(7), S(4), nc === "raccoon" ? coat.accentDark : coat.furShadow);
  cDraw.fillRoundRect(x - S(20), y - S(10), S(40), S(36), S(14), coat.furMain);
  if (nc === "dog") {
    cDraw.fillEllipse(x - S(11), y + S(10), S(8), S(9), coat.accentDark);
    cDraw.fillEllipse(x + S(11), y + S(10), S(8), S(9), coat.accentDark);
  }
  cDraw.fillEllipse(x, y + S(15), S(11), S(9), coat.belly);
  const headY = y - S(10);
  if (nc === "bunny") {
    cDraw.fillEllipse(x - S(13), headY - S(28), S(7), S(18), coat.furMain);
    cDraw.fillEllipse(x - S(13), headY - S(26), S(3), S(11), coat.earInner);
    cDraw.fillEllipse(x + S(13), headY - S(28), S(7), S(18), coat.furMain);
    cDraw.fillEllipse(x + S(13), headY - S(26), S(3), S(11), coat.earInner);
  } else if (nc === "dog") {
    cDraw.fillTriangle(x - S(21), headY - S(5), x - S(6), headY - S(15), x - S(18), headY - S(40), coat.accentDark);
    cDraw.fillTriangle(x - S(18), headY - S(8), x - S(9), headY - S(14), x - S(17), headY - S(32), coat.earInner);
    cDraw.fillTriangle(x + S(21), headY - S(5), x + S(6), headY - S(15), x + S(18), headY - S(40), coat.accentDark);
    cDraw.fillTriangle(x + S(18), headY - S(8), x + S(9), headY - S(14), x + S(17), headY - S(32), coat.earInner);
  } else if (nc === "kitty") {
    cDraw.fillTriangle(x - S(20), headY - S(4), x - S(6), headY - S(14), x - S(18), headY - S(34), coat.furShadow);
    cDraw.fillTriangle(x - S(17), headY - S(7), x - S(9), headY - S(13), x - S(16), headY - S(26), coat.earInner);
    cDraw.fillTriangle(x + S(20), headY - S(4), x + S(6), headY - S(14), x + S(18), headY - S(34), coat.accentDark);
    cDraw.fillTriangle(x + S(17), headY - S(7), x + S(9), headY - S(13), x + S(16), headY - S(26), coat.earInner);
  } else {
    cDraw.fillCircle(x - S(18), headY - S(16), S(8), coat.accentDark);
    cDraw.fillCircle(x - S(18), headY - S(16), S(5), coat.earInner);
    cDraw.fillCircle(x + S(18), headY - S(16), S(8), coat.accentDark);
    cDraw.fillCircle(x + S(18), headY - S(16), S(5), coat.earInner);
  }
  cDraw.fillEllipse(x, headY, S(25), S(20), coat.furMain);
  const fy = headY + S(2);
  if (nc === "raccoon") {
    cDraw.fillEllipse(x - S(9), fy, S(9), S(6), coat.accentDark);
    cDraw.fillEllipse(x + S(9), fy, S(9), S(6), coat.accentDark);
  } else if (nc === "dog") {
    cDraw.fillEllipse(x, fy + S(7), S(9), S(6), coat.belly);
  }
  if (panicked) {
    const ec = nc === "raccoon" ? WHITE : pal.eyeDark;
    cDraw.drawLine(x - S(11), fy - S(3), x - S(6), fy, ec);
    cDraw.drawLine(x - S(6), fy, x - S(11), fy + S(3), ec);
    cDraw.drawLine(x + S(11), fy - S(3), x + S(6), fy, ec);
    cDraw.drawLine(x + S(6), fy, x + S(11), fy + S(3), ec);
    cDraw.drawCircle(x, fy + S(7), Math.max(2, S(3)), pal.eyeDark);
  } else {
    const er = Math.max(2, S(4));
    if (nc === "raccoon") {
      cDraw.fillCircle(x - S(8), fy, er, WHITE);
      cDraw.fillCircle(x + S(8), fy, er, WHITE);
      cDraw.fillCircle(x - S(8), fy, Math.max(1, Math.trunc(er / 2)), pal.eyeDark);
      cDraw.fillCircle(x + S(8), fy, Math.max(1, Math.trunc(er / 2)), pal.eyeDark);
    } else {
      cDraw.fillCircle(x - S(8), fy, er, pal.eyeDark);
      cDraw.fillCircle(x + S(8), fy, er, pal.eyeDark);
      cDraw.drawPixel(x - S(9), fy - 1, WHITE);
      cDraw.drawPixel(x + S(7), fy - 1, WHITE);
    }
  }
}

function drawCharacterVisitor(ch, vTheme, cx, baseY, vPal, vAcc, anim, mini) {
  const nc = normalizeChar(ch);
  if (nc !== "bunny" && nc !== "raccoon" && nc !== "dog" && nc !== "kitty") {
    drawSproutVisitor(cx, baseY, vPal, vAcc, anim, mini);
    return;
  }
  if (mini) {
    const vAnim = {
      ...anim,
      activeAcc: "none",
      shiverX: 0,
      danceSwayX: 0,
      bobY: Math.trunc(Math.sin(anim.tSec * 3.1 + 1.4) * 1.5),
      isRainy: false,
      isOnAir: false,
      treatMunching: false,
      idleActivity: 0,
      isBirthday: false,
      isEaster: false,
    };
    if (nc === "bunny") drawBunnyAwake(cx, baseY, vPal, vTheme, vAnim, null, true);
    else if (nc === "dog") drawDogAwake(cx, baseY, vPal, vTheme, vAnim, null, true);
    else if (nc === "kitty") drawKittyAwake(cx, baseY, vPal, vTheme, vAnim, null, true);
    else drawRaccoonAwake(cx, baseY, vPal, vTheme, vAnim, null, true);
    return;
  }
  const coat = nc === "bunny" ? (BUNNY_COATS[vTheme] || BUNNY_COATS.classic)
    : (nc === "dog" ? (DOG_COATS[vTheme] || DOG_COATS.classic)
    : (nc === "kitty" ? (KITTY_COATS[vTheme] || KITTY_COATS.classic) : (RACCOON_COATS[vTheme] || RACCOON_COATS.classic)));
  const x = cx;
  const hop = Math.trunc(Math.abs(Math.sin(anim.tSec * 3.6 + 1.2)) * 4.0);
  const y = baseY - hop;
  cDraw.fillEllipse(cx, baseY + 26, 22, 6, vPal.mossDark);
  if (nc === "raccoon") {
    const sw = Math.trunc(Math.sin(anim.tSec * 2.8 + 1.1) * 3.0);
    cDraw.fillEllipse(x - 16, y + 14 + Math.trunc(sw / 3), 7, 5, coat.furMain);
    cDraw.fillEllipse(x - 21, y + 11 + Math.trunc(sw / 2), 7, 5, coat.accentDark);
    cDraw.fillEllipse(x - 26, y + 8 + sw, 6, 4, coat.furMain);
  } else if (nc === "dog" || nc === "kitty") {
    const sw = Math.trunc(Math.sin(anim.tSec * 4.2 + 1.1) * 3.0);
    cDraw.fillEllipse(x - 17, y + 13 + Math.trunc(sw / 3), 6, 4, coat.furMain);
    cDraw.fillEllipse(x - 24, y + 8 + sw, 6, 4, coat.accentDark);
  } else {
    cDraw.fillCircle(x + 17, y + 14, 7, coat.furShadow);
    cDraw.fillCircle(x + 17, y + 13, 6, coat.belly);
  }
  const pawCol = nc === "raccoon" ? coat.accentDark : coat.furShadow;
  const armCol = nc === "raccoon" ? coat.accentDark : coat.furMain;
  cDraw.fillEllipse(x - 9, y + 23, 5, 4, pawCol);
  cDraw.fillEllipse(x + 9, y + 23, 5, 4, pawCol);
  cDraw.fillRoundRect(x - 16, y - 9, 32, 31, 12, coat.furShadow);
  cDraw.fillRoundRect(x - 15, y - 10, 30, 29, 11, coat.furMain);
  if (nc === "dog") {
    cDraw.fillEllipse(x - 11, y + 12, 8, 8, coat.accentDark);
    cDraw.fillEllipse(x + 11, y + 12, 8, 8, coat.accentDark);
    cDraw.drawFastHLine(x - 11, y + 2, 22, [222, 76, 70]);
    cDraw.drawFastHLine(x - 11, y + 3, 22, [222, 76, 70]);
    cDraw.fillCircle(x, y + 5, 2, [254, 216, 98]);
  } else if (nc === "kitty") {
    cDraw.drawFastHLine(x - 10, y + 2, 20, [238, 114, 152]);
    cDraw.drawFastHLine(x - 10, y + 3, 20, [238, 114, 152]);
    cDraw.fillCircle(x, y + 5, 2, [254, 218, 96]);
  }
  cDraw.fillEllipse(x, y + 13, 9, 7, coat.belly);
  drawTintedArm(x - 12, y + 8, x - 19, y + 12, 4, armCol);
  drawTintedArm(x + 12, y + 8, x + 19, y + 12, 4, armCol);
  const headY = y - 10;
  if (nc === "bunny") {
    const ew = Math.trunc(Math.sin(anim.tSec * 3.2 + 1.0) * 1.5);
    const earY = y - 34;
    cDraw.fillEllipse(x - 10 - ew, earY + 1, 7, 16, coat.furShadow);
    cDraw.fillEllipse(x - 10 - ew, earY, 6, 15, coat.furMain);
    cDraw.fillEllipse(x - 10 - ew, earY + 2, 3, 10, coat.earInner);
    cDraw.fillEllipse(x + 10 + ew, earY + 1, 7, 16, coat.furShadow);
    cDraw.fillEllipse(x + 10 + ew, earY, 6, 15, coat.furMain);
    cDraw.fillEllipse(x + 10 + ew, earY + 2, 3, 10, coat.earInner);
  } else if (nc === "dog") {
    cDraw.fillTriangle(x - 18, headY - 5, x - 5, headY - 13, x - 15, headY - 34, coat.accentDark);
    cDraw.fillTriangle(x - 16, headY - 7, x - 7, headY - 12, x - 14, headY - 27, coat.earInner);
    cDraw.fillTriangle(x + 18, headY - 5, x + 5, headY - 13, x + 15, headY - 34, coat.accentDark);
    cDraw.fillTriangle(x + 16, headY - 7, x + 7, headY - 12, x + 14, headY - 27, coat.earInner);
  } else if (nc === "kitty") {
    cDraw.fillTriangle(x - 18, headY - 4, x - 5, headY - 12, x - 16, headY - 30, coat.furShadow);
    cDraw.fillTriangle(x - 15, headY - 7, x - 8, headY - 12, x - 14, headY - 23, coat.earInner);
    cDraw.fillTriangle(x + 18, headY - 4, x + 5, headY - 12, x + 16, headY - 30, coat.accentDark);
    cDraw.fillTriangle(x + 15, headY - 7, x + 8, headY - 12, x + 14, headY - 23, coat.earInner);
  } else {
    cDraw.fillCircle(x - 14, headY - 14, 7, coat.accentDark);
    cDraw.fillCircle(x - 14, headY - 14, 4, coat.earInner);
    cDraw.fillCircle(x + 14, headY - 14, 7, coat.accentDark);
    cDraw.fillCircle(x + 14, headY - 14, 4, coat.earInner);
  }
  cDraw.fillEllipse(x, headY + 1, 22, 17, coat.furShadow);
  cDraw.fillEllipse(x, headY, 21, 16, coat.furMain);
  const fy = headY + 2;
  if (nc === "raccoon") {
    cDraw.fillEllipse(x - 8, fy, 8, 6, coat.accentDark);
    cDraw.fillEllipse(x + 8, fy, 8, 6, coat.accentDark);
    cDraw.fillRect(x - 4, fy - 3, 8, 5, coat.accentDark);
    cDraw.fillEllipse(x, fy + 6, 7, 4, coat.belly);
  } else if (nc === "dog") {
    cDraw.fillTriangle(x - 8, headY - 14, x + 8, headY - 14, x, headY - 7, coat.accentDark);
    cDraw.fillEllipse(x, fy + 6, 8, 5, coat.belly);
  } else if (nc === "kitty") {
    cDraw.fillEllipse(x + 9, headY - 8, 7, 6, coat.accentDark);
    cDraw.drawFastHLine(x - 22, fy + 3, 6, coat.furShadow);
    cDraw.drawFastHLine(x + 16, fy + 3, 6, coat.furShadow);
  }
  if (vAcc && vAcc !== "none") {
    drawAccessory(x, headY + 3, vAcc, vPal, anim.tSec);
  }
  cDraw.fillEllipse(x - 11, fy + 4, 3, 2, vPal.blush);
  cDraw.fillEllipse(x + 11, fy + 4, 3, 2, vPal.blush);
  if (anim.isHappy) {
    const ec = nc === "raccoon" ? WHITE : vPal.eyeDark;
    cDraw.drawLine(x - 10, fy + 1, x - 7, fy - 2, ec);
    cDraw.drawLine(x - 7, fy - 2, x - 4, fy + 1, ec);
    cDraw.drawLine(x + 4, fy + 1, x + 7, fy - 2, ec);
    cDraw.drawLine(x + 7, fy - 2, x + 10, fy + 1, ec);
  } else if (nc === "raccoon") {
    cDraw.fillCircle(x - 7, fy, 4, WHITE);
    cDraw.fillCircle(x + 7, fy, 4, WHITE);
    cDraw.fillCircle(x - 7, fy, 2, vPal.eyeDark);
    cDraw.fillCircle(x + 7, fy, 2, vPal.eyeDark);
  } else {
    cDraw.fillCircle(x - 7, fy, 3, vPal.eyeDark);
    cDraw.fillCircle(x + 7, fy, 3, vPal.eyeDark);
    cDraw.drawPixel(x - 8, fy - 1, WHITE);
    cDraw.drawPixel(x + 6, fy - 1, WHITE);
  }
  cDraw.fillEllipse(x, fy + 4, 2, 1, (nc === "raccoon" || nc === "dog") ? coat.accentDark : coat.earInner);
  cDraw.drawFastHLine(x - 3, fy + 6, 6, vPal.eyeDark);
}

function drawSproutVisitor(cx, baseY, vPal, vAcc, anim, mini) {
  if (mini) {
    const x = cx;
    const y = baseY + Math.trunc(Math.sin(anim.tSec * 3.1 + 1.4) * 1.5);
    cDraw.fillEllipse(x, baseY + 14, 15, 4, vPal.mossDark);
    cDraw.fillRoundRect(x - 11, y - 5, 22, 18, 7, vPal.stemShadow);
    cDraw.fillRoundRect(x - 10, y - 6, 20, 18, 7, vPal.stemMain);
    cDraw.fillEllipse(x, y - 6, 17, 3, vPal.capUnder);
    cDraw.fillEllipse(x, y - 14, 21, 10, vPal.capDark);
    cDraw.fillEllipse(x, y - 15, 20, 9, vPal.capMain);
    cDraw.fillCircle(x - 9, y - 17, 3, vPal.capSpot);
    cDraw.fillCircle(x + 8, y - 17, 3, vPal.capSpot);
    cDraw.fillCircle(x, y - 20, 2, vPal.capSpot);
    cDraw.fillCircle(x - 4, y + 3, 2, vPal.eyeDark);
    cDraw.fillCircle(x + 4, y + 3, 2, vPal.eyeDark);
    cDraw.fillEllipse(x - 7, y + 6, 2, 1, vPal.blush);
    cDraw.fillEllipse(x + 7, y + 6, 2, 1, vPal.blush);
    cDraw.drawFastHLine(x - 1, y + 7, 3, vPal.eyeDark);
    return;
  }
  const x = cx;
  const hop = Math.trunc(Math.abs(Math.sin(anim.tSec * 3.6 + 1.2)) * 4.0);
  const y = baseY - hop;
  cDraw.fillEllipse(cx, baseY + 26, 22, 6, vPal.mossDark);
  cDraw.fillEllipse(x - 9, y + 23, 5, 4, vPal.stemShadow);
  cDraw.fillEllipse(x + 9, y + 23, 5, 4, vPal.stemShadow);
  cDraw.fillRoundRect(x - 17, y - 9, 34, 31, 12, vPal.stemShadow);
  cDraw.fillRoundRect(x - 16, y - 10, 32, 29, 11, vPal.stemMain);
  drawSproutArm(x - 12, y + 8, x - 20, y + 12, 4, vPal);
  drawSproutArm(x + 12, y + 8, x + 20, y + 12, 4, vPal);
  cDraw.fillEllipse(x, y - 6, 29, 5, vPal.capUnder);
  const capY = y - 21;
  cDraw.fillEllipse(x, capY + 2, 36, 17, vPal.capDark);
  cDraw.fillEllipse(x, capY, 35, 16, vPal.capMain);
  cDraw.fillEllipse(x - 5, capY - 7, 16, 6, vPal.capHighlight);
  cDraw.fillEllipse(x - 18, capY - 1, 6, 4, vPal.capSpot);
  cDraw.fillEllipse(x + 17, capY - 2, 7, 5, vPal.capSpot);
  cDraw.fillEllipse(x, capY - 9, 6, 4, vPal.capSpot);
  if (vAcc && vAcc !== "none") {
    drawAccessory(x, capY + 4, vAcc, vPal, anim.tSec);
  }
  const fy = y + 6;
  cDraw.fillEllipse(x - 11, fy + 4, 4, 2, vPal.blush);
  cDraw.fillEllipse(x + 11, fy + 4, 4, 2, vPal.blush);
  if (anim.isHappy) {
    cDraw.drawLine(x - 10, fy + 1, x - 7, fy - 3, vPal.eyeDark);
    cDraw.drawLine(x - 7, fy - 3, x - 4, fy + 1, vPal.eyeDark);
    cDraw.drawLine(x + 4, fy + 1, x + 7, fy - 3, vPal.eyeDark);
    cDraw.drawLine(x + 7, fy - 3, x + 10, fy + 1, vPal.eyeDark);
  } else {
    cDraw.fillCircle(x - 7, fy, 4, vPal.eyeDark);
    cDraw.fillCircle(x + 7, fy, 4, vPal.eyeDark);
    cDraw.drawPixel(x - 8, fy - 1, WHITE);
    cDraw.drawPixel(x + 6, fy - 1, WHITE);
  }
  cDraw.drawFastHLine(x - 3, fy + 6, 6, vPal.eyeDark);
}

function drawPairingBadge(d, pal) {
  if (!d.pairing_active) return;
  cDraw.fillRoundRect(14, 24, 212, 192, 16, [24, 32, 28]);
  cDraw.drawRoundRect(14, 24, 212, 192, 16, pal.clockAccent);
  cDraw.fillRoundRect(114, 44, 12, 10, 4, pal.stemMain);
  cDraw.fillEllipse(120, 42, 13, 6, pal.capMain);
  cDraw.drawText("Pair with PC", 120, 72, [254, 246, 232], 18, "700", "center", "middle");
  cDraw.fillRoundRect(30, 92, 180, 46, 12, [40, 52, 46]);
  cDraw.drawRoundRect(30, 92, 180, 46, 12, pal.mossLight);
  cDraw.drawText("*** ***", 120, 115, [255, 238, 152], 22, "700", "center", "middle");
  cDraw.drawText("PIN shown on cube", 120, 158, pal.clockSubtext, 12.5, "600", "center", "middle");
  cDraw.drawText("Enter code in app", 120, 178, [188, 214, 198], 12, "600", "center", "middle");
}

function drawPetScene(d, pal, anim, nowMs) {
  // 1. Sky gradient
  drawGradientBg(anim.skyTop, anim.skyBot, 168);

  // 2. Sky celestial bodies / storm clouds / lightning
  if (anim.isTornado || anim.isStormy) {
    const darkCloud = anim.lightningActive ? [178, 188, 206] : [56, 66, 82];
    const midCloud = anim.lightningActive ? [204, 214, 232] : [76, 88, 102];
    const d1 = Math.trunc((anim.tSec * 12.0) % 290.0) - 40;
    drawCloud(18, 36, 13, darkCloud);
    drawCloud(84, 32, 14, midCloud);
    drawCloud(152, 36, 13, darkCloud);
    drawCloud(d1, 52, 10, midCloud);
    if (anim.lightningActive) {
      drawLightningBolt(118, 46);
    }
  } else if (anim.isNight) {
    const sx = [24, 52, 92, 128, 164, 208, 38, 148, 222];
    const sy = [24, 48, 20, 38, 26, 44, 76, 62, 74];
    for (let i = 0; i < 9; i++) {
      const bright = ((Math.floor(nowMs / 320) + i * 3) % 5) !== 0;
      const scol = bright ? [254, 246, 204] : [132, 146, 178];
      cDraw.drawPixel(sx[i], sy[i], scol);
      if (bright && (i % 2 === 0)) {
        cDraw.drawPixel(sx[i] - 1, sy[i], scol);
        cDraw.drawPixel(sx[i] + 1, sy[i], scol);
        cDraw.drawPixel(sx[i], sy[i] - 1, scol);
        cDraw.drawPixel(sx[i], sy[i] + 1, scol);
      }
    }
    if (!anim.hasBubble) {
      cDraw.fillCircle(42, 42, 14, [254, 242, 184]);
      cDraw.fillCircle(49, 38, 12, lerpRgb(anim.skyTop, anim.skyBot, 58));
    }
  } else {
    if (!anim.isRainy && !anim.isSnowy && !anim.hasBubble) {
      const sunY = anim.isDusk ? 72 : (anim.isMorning ? 56 : 42);
      const sunHalo = anim.isDusk ? [252, 188, 134] : [254, 236, 166];
      const sunCore = anim.isDusk ? [254, 152, 96] : [255, 224, 112];
      cDraw.fillCircle(46, sunY, 17, sunHalo);
      cDraw.fillCircle(46, sunY, 12, sunCore);
    }
    const drift1 = Math.trunc((anim.tSec * 6.0) % 290.0) - 40;
    const drift2 = Math.trunc((anim.tSec * 4.2 + 130.0) % 290.0) - 40;
    const cloudCol = anim.isRainy ? [174, 188, 198] : [250, 248, 242];
    if (!anim.hasBubble) {
      drawCloud(drift1, 44, 10, cloudCol);
      drawCloud(drift2, 68, 8, cloudCol);
    }
  }

  // 3. Distant soft woodland pine silhouettes (with pastel rainbow on treat #3)
  if (anim.treatKind === 3) {
    const kArcCols = [[248, 128, 138], [254, 212, 124], [138, 224, 152], [146, 206, 250]];
    for (let rIdx = 0; rIdx < 4; rIdx++) {
      const rad = 104.0 - rIdx * 6.0;
      let prevX = 120 - Math.trunc(rad);
      let prevY = 172;
      for (let i = 1; i <= 20; i++) {
        const ang = Math.PI + (Math.PI * i) / 20.0;
        const px = 120 + Math.round(Math.cos(ang) * rad);
        const py = 172 + Math.round(Math.sin(ang) * (rad * 0.88));
        cDraw.drawLine(prevX, prevY, px, py, kArcCols[rIdx]);
        cDraw.drawLine(prevX, prevY + 1, px, py + 1, kArcCols[rIdx]);
        prevX = px;
        prevY = py;
      }
    }
  }
  const treeCol = anim.isNight ? [32, 54, 48] : lerpRgb(pal.hillBack, anim.skyBot, 70);
  cDraw.fillTriangle(12, 156, 30, 112, 48, 156, treeCol);
  cDraw.fillTriangle(46, 158, 68, 120, 90, 158, treeCol);
  cDraw.fillTriangle(94, 156, 114, 118, 134, 156, treeCol);

  // 4. Rolling cottagecore meadow hills
  const hb = (anim.isNight || anim.isStormy || anim.isTornado) ? lerpRgb(pal.hillBack, [14, 22, 32], 115) : pal.hillBack;
  const hf = (anim.isNight || anim.isStormy || anim.isTornado) ? lerpRgb(pal.hillFront, [14, 22, 32], 115) : pal.hillFront;
  cDraw.fillEllipse(65, 190, 110, 48, hb);
  cDraw.fillEllipse(190, 194, 105, 52, hb);

  if (anim.isTornado) {
    drawTornadoFunnel(anim);
  }

  cDraw.fillRect(0, 176, SCREEN_W, 64, hf);
  cDraw.fillEllipse(115, 204, 155, 42, hf);

  // Cozy wildflowers & grass tufts on meadow
  cDraw.fillCircle(24, 212, 3, pal.flowerA);
  cDraw.fillCircle(42, 222, 2, pal.flowerB);
  cDraw.fillCircle(124, 218, 3, pal.flowerB);
  cDraw.fillCircle(146, 226, 2, pal.flowerA);
  cDraw.fillCircle(218, 214, 3, pal.flowerA);
  cDraw.drawLine(32, 206, 30, 199, pal.mossLight);
  cDraw.drawLine(34, 206, 37, 200, pal.mossLight);
  cDraw.drawLine(134, 208, 132, 201, pal.mossLight);
  cDraw.drawLine(136, 208, 139, 202, pal.mossLight);

  // 5. Character-specific cozy home
  const myChar = d.character || "sprout";
  const myTheme = d.theme || "classic";
  drawCharacterHome(myChar, myTheme, pal, anim, nowMs);

  // Rare Woodland Visitors: Robin perched on mossy roof
  if (anim.visitorKind === 3) {
    const rx = 172;
    const ry = 104 + (Math.sin(anim.tSec * 3.0) > 0.7 ? -2 : 0);
    cDraw.fillEllipse(rx, ry, 7, 5, [98, 76, 64]);
    cDraw.fillEllipse(rx - 2, ry + 1, 4, 3, [228, 108, 78]);
    cDraw.fillCircle(rx - 5, ry - 4, 4, [98, 76, 64]);
    cDraw.drawPixel(rx - 7, ry - 4, WHITE);
    cDraw.fillTriangle(rx - 9, ry - 4, rx - 12, ry - 3, rx - 9, ry - 2, [244, 194, 78]);
  }

  // Birthday Cake Slice sitting next to Sprout
  if (anim.isBirthday && !anim.isSleeping) {
    const kx = 126, ky = 202;
    cDraw.fillEllipse(kx, ky + 7, 13, 4, pal.mossDark);
    cDraw.fillRoundRect(kx - 10, ky - 2, 20, 9, 2, [254, 240, 212]);
    cDraw.fillRect(kx - 10, ky + 1, 20, 2, [248, 146, 174]);
    cDraw.fillRect(kx - 1, ky - 10, 3, 8, [252, 212, 118]);
    const fl = (Math.floor(nowMs / 160) % 2) === 0;
    cDraw.fillCircle(kx, ky - 12, fl ? 3 : 2, [255, 196, 72]);
  }

  // Hidden Bunny Easter eggs nestled in the meadow grass
  if (myChar === "bunny" && anim.isEaster && !anim.isSleeping) {
    cDraw.fillEllipse(142, 212, 4, 5, [146, 226, 178]);
    cDraw.drawFastHLine(139, 212, 7, WHITE);
    cDraw.fillEllipse(152, 216, 4, 5, [198, 168, 246]);
    cDraw.drawPixel(152, 215, [254, 232, 134]);
  }

  // 6. Awake buddy OR visiting signpost OR hosting buddy OR Windy skit
  if (!anim.isSleeping) {
    if (d.visit_state === "away") {
      drawVisitSignpost(64, 178, pal, d, anim, false);
    } else if (d.visit_state === "hosting") {
      drawCharacterAwake(myChar, myTheme, 56, 172, pal, anim, d, false);
      const vTheme = d.peer_theme || "classic";
      const vPal = PALETTES[vTheme] || PALETTES.classic;
      const vAcc = resolveActiveAccessory(d.peer_acc || "none", new Date().getFullYear(), d.month || 1, d.day || 1);
      drawCharacterVisitor(d.peer_character || "sprout", vTheme, 126, 182, vPal, vAcc, anim, false);
      drawVisitorNamePill(126, 226, d.peer_name, vPal);
      if (Math.sin(anim.tSec * 1.4) > -0.2) {
        drawHeart(92, 128 + Math.trunc(Math.sin(anim.tSec * 2.8) * 6.0), 4, pal.heartColor);
      }
    } else if (anim.isWindy && !anim.isHappy) {
      const wp = anim.tSec % 6.4;
      if (wp < 1.5) {
        const brace = { ...anim, shiverX: (Math.floor(nowMs / 45) % 2 === 0) ? -2 : 2 };
        drawCharacterAwake(myChar, myTheme, 78 + Math.trunc(wp * 4.0), 172, pal, brace, d, false);
      } else if (wp < 3.2) {
        const u = (wp - 1.5) / 1.7;
        const fx = 84 + Math.trunc(u * 92.0);
        const fy = 170 - Math.trunc(Math.sin(u * 2.4) * 68.0) - Math.trunc(u * 24.0);
        const sc = 1.0 - u * 0.56;
        drawCharacterScaled(myChar, myTheme, fx, fy, sc, pal, true, false, anim.tSec);
      } else if (wp < 5.5) {
        const u = (wp - 3.2) / 2.3;
        const rx = 166 - Math.trunc(u * 88.0);
        const bounce = -Math.trunc(Math.abs(Math.sin(anim.tSec * 22.0)) * (4.0 + u * 5.0));
        const ry = 142 + Math.trunc(u * 30.0) + bounce;
        const sc = 0.44 + u * 0.56;
        cDraw.fillCircle(rx + Math.trunc(18 * sc), ry + Math.trunc(26 * sc), Math.max(2, Math.trunc(4 * sc)), [228, 224, 206]);
        cDraw.fillCircle(rx + Math.trunc(26 * sc), ry + Math.trunc(24 * sc), Math.max(1, Math.trunc(3 * sc)), [214, 212, 194]);
        drawCharacterScaled(myChar, myTheme, rx, ry, sc, pal, false, true, anim.tSec);
      } else {
        drawCharacterAwake(myChar, myTheme, 78, 172, pal, anim, d, false);
      }
    } else if (anim.treatKind === 5 && myChar === "bunny") {
      drawBunnyCarrotAvalanche(78, 172, pal, myTheme, anim, d);
    } else if (anim.treatKind === 5 && myChar === "raccoon") {
      drawRaccoonTrashcanDive(60, 204, pal, myTheme, anim, d);
    } else if (anim.treatKind === 5 && (myChar === "dog" || myChar === "shepherd")) {
      drawDogTennisFetch(78, 172, pal, myTheme, anim, d);
    } else if (anim.treatKind === 5 && myChar === "kitty") {
      drawKittyYarnChase(78, 172, pal, myTheme, anim, d);
    } else if (anim.treatKind === 5 && myChar === "sprout") {
      drawSproutFairyRing(78, 172, pal, anim, d);
    } else if (anim.treatKind === 4) {
      const zx = 78 + Math.trunc(Math.sin(anim.tSec * 4.5) * 32.0);
      const dir = Math.cos(anim.tSec * 4.5) >= 0.0 ? -1 : 1;
      for (let di = 1; di <= 3; di++) {
        cDraw.fillCircle(zx + dir * (di * 12), 198 - (di % 2) * 4, 5 - di, (di === 1) ? [254, 232, 152] : [238, 232, 214]);
      }
      drawCharacterAwake(myChar, myTheme, zx, 172, pal, anim, d, false);
    } else {
      const standX = anim.toyActive
        ? Math.max(38, Math.min(202, Math.round(anim.toyX)))
        : Math.max(40, Math.min(134, 78 + (anim.tiltShiftX || 0)));
      if (anim.isTumbling) {
        const dir = anim.tumbleDir >= 0 ? 1 : -1;
        const tx = Math.max(36, Math.min(204, 78 + dir * Math.trunc(Math.abs(Math.sin(anim.tSec * 4.2)) * 56)));
        const ty = 180 - Math.trunc(Math.abs(Math.sin(anim.tSec * 10.0)) * 14);
        for (let di = 1; di <= 3; di++) {
          cDraw.fillCircle(Math.max(14, Math.min(226, tx - dir * di * 14)), 204 - (di % 2) * 4, 6 - di, [234, 230, 212]);
        }
        drawCharacterScaled(myChar, myTheme, tx, ty, 0.86, pal, true, true, anim.tSec);
      } else {
        drawCharacterAwake(myChar, myTheme, standX, 172, pal, anim, d, false);
        if (anim.toyActive) {
          const tx = Math.max(18, Math.min(222, Math.round(anim.toyX)));
          cDraw.fillEllipse(tx, 212, 8, 3, [48, 82, 56]);
          if (myChar === "bunny") {
            cDraw.fillEllipse(tx, 204, 8, 5, [242, 128, 44]);
            cDraw.fillCircle(tx + 7, 203, 3, [94, 192, 82]);
          } else if (myChar === "raccoon") {
            cDraw.fillCircle(tx, 204, 7, [214, 166, 104]);
            cDraw.fillCircle(tx - 2, 202, 1.5, [74, 46, 30]);
            cDraw.fillCircle(tx + 2, 205, 1.5, [74, 46, 30]);
          } else if (myChar === "dog" || myChar === "shepherd") {
            cDraw.fillCircle(tx, 204, 7, [198, 238, 64]);
            cDraw.drawLine(tx - 4, 200, tx + 4, 208, WHITE);
          } else if (myChar === "kitty") {
            drawYarnBall(tx, 204);
          } else {
            cDraw.fillCircle(tx, 204, 7, [216, 68, 92]);
            cDraw.fillEllipse(tx, 198, 4, 2, [104, 194, 92]);
          }
        }
      }
      if (anim.isDizzy) {
        drawDizzyStars(standX, 116, anim.tSec);
      }
      if (anim.isCurious) {
        const by = 118 - Math.trunc(Math.abs(Math.sin(anim.tSec * 7.0)) * 5);
        cDraw.fillRoundRect(standX + 15, by - 12, 22, 22, 8, [254, 246, 228]);
        cDraw.drawRoundRect(standX + 15, by - 12, 22, 22, 8, [216, 108, 72]);
        cDraw.drawText("?", standX + 26, by - 1, [198, 74, 52], 14, "700", "center", "middle");
      }
      if (anim.treatKind === 1) {
        for (let si = 0; si < 8; si++) {
          const ang = anim.tSec * 3.0 + si * 0.7854;
          const sx2 = standX + Math.trunc(Math.cos(ang) * 50.0);
          const sy2 = 158 + Math.trunc(Math.sin(ang) * 34.0);
          const sc = (si % 2 === 0) ? [255, 236, 128] : [255, 168, 206];
          cDraw.fillCircle(sx2, sy2, 2, sc);
          cDraw.drawPixel(sx2 - 3, sy2, WHITE);
          cDraw.drawPixel(sx2 + 3, sy2, WHITE);
        }
      } else if (anim.treatKind === 2) {
        drawCharacterAwake(myChar, myTheme, Math.max(88, Math.min(162, standX + 48)), 198, pal, anim, d, true);
      }
    }
  } else if (anim.isCurious) {
    const by = 142 - Math.trunc(Math.abs(Math.sin(anim.tSec * 7.0)) * 5);
    cDraw.fillRoundRect(167, by - 12, 22, 22, 8, [254, 246, 228]);
    cDraw.drawRoundRect(167, by - 12, 22, 22, 8, [216, 108, 72]);
    cDraw.drawText("?", 178, by - 1, [198, 74, 52], 14, "700", "center", "middle");
  }

  if (anim.isSnowglobe) {
    const sgCols = [[255, 242, 148], [255, 186, 214], [168, 232, 255], [255, 252, 240]];
    for (let i = 0; i < 22; i++) {
      const ang = anim.tSec * (2.6 + (i % 4) * 0.45) + i * 0.62;
      const rad = 28 + ((i * 19) % 92) + Math.sin(anim.tSec * 3.1 + i) * 10;
      const px = 120 + Math.trunc(Math.cos(ang) * rad);
      const py = 122 + Math.trunc(Math.sin(ang) * rad * 0.85);
      if (px < 4 || px > 236 || py < 28 || py > 234) continue;
      cDraw.fillCircle(px, py, (i % 3 === 0) ? 2 : 1.2, (anim.isSnowy || anim.isDecember) ? WHITE : sgCols[i % 4]);
    }
  }

  // Treat Easter Egg #3: Three colorful fluttering butterflies
  if (anim.treatKind === 3 && !anim.isSleeping) {
    const kBCols = [[254, 168, 202], [254, 224, 124], [146, 224, 252]];
    const flap = (Math.floor(nowMs / 100) % 2) === 0;
    for (let bi = 0; bi < 3; bi++) {
      const bp = (anim.tSec * (0.18 + 0.04 * bi) + bi * 0.34) % 1.0;
      const bx = Math.trunc(bp * 250.0) - 10;
      const by = 78 + bi * 24 + Math.trunc(Math.sin(anim.tSec * 3.5 + bi * 1.6) * 14.0);
      cDraw.fillEllipse(bx - 4, by, flap ? 5 : 2, flap ? 4 : 3, kBCols[bi]);
      cDraw.fillEllipse(bx + 4, by, flap ? 5 : 2, flap ? 4 : 3, kBCols[bi]);
      cDraw.drawFastVLine(bx, by - 2, 5, [72, 54, 42]);
    }
  }

  // 7. Weather & Magic foreground particles
  if (anim.isNewYears && anim.isNight) {
    const kFwCols = [[255, 224, 114], [248, 114, 152], [126, 216, 255], [168, 244, 142]];
    for (let f = 0; f < 2; f++) {
      const fp = (anim.tSec * 0.45 + f * 0.5) % 1.0;
      const fcx = f === 0 ? 78 : 162;
      const fcy = f === 0 ? 44 : 56;
      const rad = 4 + Math.trunc(fp * 20.0);
      const col = kFwCols[Math.trunc(anim.tSec * 0.5 + f) % 4];
      if (fp < 0.78) {
        for (let a = 0; a < 8; a++) {
          const ang = a * 0.7854;
          cDraw.fillCircle(fcx + Math.trunc(Math.cos(ang) * rad), fcy + Math.trunc(Math.sin(ang) * rad), 1.4, col);
        }
      }
    }
  }
  if (anim.visitorKind === 4 && anim.isNight) {
    const sp = (anim.tSec * 0.35) % 1.0;
    const sx2 = 220 - Math.trunc(sp * 190.0);
    const sy2 = 22 + Math.trunc(sp * 48.0);
    cDraw.drawLine(sx2, sy2, sx2 + 24, sy2 - 6, [255, 246, 204]);
    cDraw.fillCircle(sx2, sy2, 2, WHITE);
  }

  if (anim.isWindy) {
    const gustCol = [242, 248, 246];
    for (let i = 0; i < 6; i++) {
      const gx = ((Math.trunc(nowMs / 4) + i * 67) % 300) - 50;
      const gy = 54 + i * 28 + Math.trunc(Math.sin(anim.tSec * 4.0 + i) * 6.0);
      cDraw.drawFastHLine(gx, gy, 28 + (i % 3) * 10, gustCol);
      cDraw.drawFastHLine(gx + 6, gy + 1, 18, gustCol);
    }
    for (let i = 0; i < 7; i++) {
      const lx = ((Math.trunc(nowMs / 5) + i * 51) % 260) - 15;
      const ly = 72 + i * 22 + Math.trunc(Math.sin(anim.tSec * 7.0 + i * 1.4) * 12.0);
      cDraw.fillEllipse(lx, ly, 4, 2, (i % 2 === 0) ? pal.mossLight : pal.flowerA);
    }
  } else if (anim.isRainy || anim.isTornado) {
    const rainCol = anim.lightningActive ? [244, 250, 255] : [178, 218, 246];
    const dropCount = anim.isStormy ? 26 : 18;
    for (let i = 0; i < dropCount; i++) {
      const rx = (i * 37 + Math.trunc(nowMs / 14)) % SCREEN_W;
      const ry = (i * 53 + Math.trunc(nowMs / (anim.isStormy ? 5 : 7))) % SCREEN_H;
      cDraw.drawLine(rx, ry, rx - (anim.isStormy ? 5 : 3), ry + 9, rainCol);
    }
  } else if (anim.isSnowy) {
    for (let i = 0; i < 18; i++) {
      const sx = (i * 41 + Math.trunc(Math.sin(anim.tSec + i) * 14.0) + SCREEN_W) % SCREEN_W;
      const sy = (i * 29 + Math.trunc(nowMs / 26)) % SCREEN_H;
      cDraw.fillCircle(sx, sy, (i % 3 === 0) ? 2 : 1, WHITE);
    }
  } else if (anim.isNight || anim.isDusk) {
    for (let i = 0; i < 7; i++) {
      const fx = 24 + i * 33 + Math.trunc(Math.sin(anim.tSec * 1.1 + i * 1.7) * 14.0);
      const fy = 110 + (i % 3) * 34 + Math.trunc(Math.cos(anim.tSec * 1.4 + i) * 10.0);
      if (Math.sin(anim.tSec * 3.0 + i * 2.1) > -0.2) {
        cDraw.fillCircle(fx, fy, 3, [120, 114, 48]);
        cDraw.fillCircle(fx, fy, 1, [255, 242, 138]);
      }
    }
  } else if (anim.isSpringSakura) {
    for (let i = 0; i < 10; i++) {
      const px = (i * 29 + Math.trunc(nowMs / 28) + Math.trunc(Math.sin(anim.tSec * 1.8 + i) * 10.0) + SCREEN_W) % SCREEN_W;
      const py = (i * 37 + Math.trunc(nowMs / 34)) % SCREEN_H;
      cDraw.fillEllipse(px, py, 3, 2, (i % 2 === 0) ? [255, 198, 218] : [255, 232, 240]);
    }
  } else if (anim.isAutumnLeaves) {
    for (let i = 0; i < 9; i++) {
      const px = (i * 31 + Math.trunc(nowMs / 24) + Math.trunc(Math.sin(anim.tSec * 1.5 + i) * 12.0) + SCREEN_W) % SCREEN_W;
      const py = (i * 41 + Math.trunc(nowMs / 30)) % SCREEN_H;
      cDraw.fillEllipse(px, py, 3, 2, (i % 2 === 0) ? [232, 128, 56] : [214, 82, 52]);
    }
  }

  // Rare Woodland Visitors: Butterfly & Snail
  if (anim.visitorKind === 1) {
    const bp = (anim.tSec * 0.14) % 1.0;
    const bx = Math.trunc(bp * 260.0) - 10;
    const by = 92 + Math.trunc(Math.sin(anim.tSec * 3.0) * 14.0);
    const flap = (Math.floor(nowMs / 110) % 2) === 0;
    cDraw.fillEllipse(bx - 4, by, flap ? 5 : 2, flap ? 4 : 3, [252, 218, 124]);
    cDraw.fillEllipse(bx + 4, by, flap ? 5 : 2, flap ? 4 : 3, [252, 218, 124]);
    cDraw.drawFastVLine(bx, by - 2, 5, [72, 54, 42]);
  } else if (anim.visitorKind === 2) {
    const sp = (anim.tSec * 0.06) % 1.0;
    const nx = 218 - Math.trunc(sp * 90.0);
    const ny = 222;
    cDraw.fillEllipse(nx, ny, 7, 3, [222, 198, 162]);
    cDraw.fillCircle(nx + 2, ny - 5, 5, [172, 118, 78]);
    cDraw.drawCircle(nx + 2, ny - 5, 3, [118, 78, 48]);
    cDraw.drawLine(nx - 6, ny - 2, nx - 9, ny - 6, [222, 198, 162]);
  }

  // Floating musical notes while Sprout dances
  if (anim.isDancing) {
    const noteCols = [[254, 218, 112], [248, 134, 168], [132, 224, 246]];
    const noteOffX = [-36, 40, 8];
    for (let i = 0; i < 3; i++) {
      const p = (anim.tSec * 0.72 + i * 0.33) % 1.0;
      const nx = 78 + noteOffX[i] + Math.trunc(Math.sin(anim.tSec * 3.8 + i * 2.1) * 6.0);
      const ny = 122 - Math.trunc(p * 44.0);
      drawMusicNote(nx, ny, noteCols[i]);
    }
  }

  // 8. Floating affection hearts & Focus-complete confetti
  if (anim.isConfetti) {
    const confCols = [
      [248, 114, 132], [254, 224, 114],
      [132, 206, 122], [126, 202, 248], [214, 168, 248],
    ];
    for (let i = 0; i < 18; i++) {
      const cx = (i * 43 + Math.trunc(Math.sin(anim.tSec * 3.0 + i) * 14.0) + SCREEN_W) % SCREEN_W;
      const cy = (i * 31 + Math.trunc(nowMs / 12)) % SCREEN_H;
      cDraw.fillRect(cx, cy, (i % 2 === 0) ? 4 : 3, 3, confCols[i % 5]);
    }
  }
  const kRainbow = [[248, 114, 132], [254, 214, 108], [132, 224, 146], [126, 206, 250], [214, 158, 250]];
  for (let i = 0; i < localHearts.length; i++) {
    const h = localHearts[i];
    const hc = anim.rainbowHearts ? kRainbow[(i + Math.floor(nowMs / 180)) % 5] : pal.heartColor;
    drawHeart(Math.trunc(h.x), Math.trunc(h.y), h.size || 4, hc);
  }

  // 9. Top corner weather/time pills OR Focus Timer pill OR severe alert badge OR speech bubble
  if (anim.hasBubble) {
    drawSpeechBubble(d, pal);
  } else if (anim.isFocusing) {
    const pillBg = [34, 46, 40];
    cDraw.fillRoundRect(42, 8, 156, 28, 12, pillBg);
    cDraw.drawRoundRect(42, 8, 156, 28, 12, pal.clockAccent);
    const rem = Number(d.timer_rem || 0);
    const m = Math.floor(rem / 60);
    const s = rem % 60;
    const fbuf = `${d.timer_label || "Focus"} ${String(m).padStart(2, "0")}:${String(s).padStart(2, "0")}${d.timer_paused ? " ||" : ""}`;
    cDraw.drawText(fbuf, 120, 20, [254, 246, 232], 12.5, "600", "center", "middle");
    const barW = 132;
    const total = Number(d.timer_total || 0);
    const prog = total > 0 ? (1.0 - rem / total) : 0.0;
    const fillW = Math.max(0, Math.min(barW, Math.trunc(barW * prog)));
    cDraw.fillRect(54, 31, barW, 3, [58, 74, 66]);
    if (fillW > 0) cDraw.fillRect(54, 31, fillW, 3, pal.clockAccent);
  } else {
    const pillBg = anim.isNight ? [24, 30, 48] : [44, 58, 52];
    if (anim.isTornado || (anim.isStormy && !anim.isSleeping)) {
      const blink = (Math.floor(nowMs / 450) % 2) === 0;
      const alertBg = anim.isTornado
        ? (blink ? [214, 52, 48] : [156, 36, 34])
        : (blink ? [222, 134, 42] : [168, 96, 32]);
      cDraw.fillRoundRect(8, 8, 92, 22, 11, alertBg);
      cDraw.drawText(anim.isTornado ? "! TORNADO" : "! STORM", 54, 19, WHITE, 12, "700", "center", "middle");
    } else if (d.weather_valid) {
      const wk = weatherKindFromWmo(d.weather_code ?? -1);
      cDraw.fillRoundRect(8, 8, 66, 22, 11, pillBg);
      drawMiniWeatherIcon(20, 19, wk, anim.isNight);
      const tempC = Number(d.temp_c ?? 20);
      const dispTemp = d.use_celsius ? Math.round(tempC) : Math.round((tempC * 9.0) / 5.0 + 32.0);
      const tbuf = `${dispTemp}${d.use_celsius ? "C" : "F"}`;
      cDraw.drawText(tbuf, 31, 19, [252, 244, 228], 12.5, "600", "left", "middle");
    }
    const nowDate = new Date();
    const hr = d.time_valid ? d.hour : nowDate.getHours();
    const mn = d.time_valid ? d.minute : nowDate.getMinutes();
    const clk = formatShortTime(hr, mn, Boolean(d.use_24h));
    const w = d.use_24h ? 48 : 66;
    cDraw.fillRoundRect(SCREEN_W - w - 8, 8, w, 22, 11, pillBg);
    cDraw.drawText(clk, SCREEN_W - Math.trunc(w / 2) - 8, 19, [252, 244, 228], 12.5, "600", "center", "middle");
  }
  drawPairingBadge(d, pal);
}

function drawClockScene(d, pal, anim, nowMs, nowDate) {
  drawGradientBg(pal.clockBgTop, pal.clockBgBot, SCREEN_H);

  // Subtle twinkling accent dots in upper background
  for (let i = 0; i < 6; i++) {
    const fx = 22 + i * 38 + Math.trunc(Math.sin(anim.tSec * 0.9 + i) * 8.0);
    const fy = 24 + (i % 2) * 20 + Math.trunc(Math.cos(anim.tSec * 1.1 + i) * 5.0);
    if (Math.sin(anim.tSec * 2.4 + i * 1.8) > 0.0) {
      cDraw.fillCircle(fx, fy, 1, pal.clockAccent);
    }
  }

  // Top name header (shows both buddies while hosting)
  const clockHdr = (d.visit_state === "hosting" && d.peer_name)
    ? formatHostingHeader(d.name, d.peer_name)
    : (d.name || "Sprout");
  cDraw.drawText(clockHdr, 120, 22, pal.clockSubtext, 13, "600", "center", "middle");

  // Big readable Time display
  let dispH = d.time_valid ? d.hour : nowDate.getHours();
  const dispM = d.time_valid ? d.minute : nowDate.getMinutes();
  const isPm = dispH >= 12;
  if (!d.use_24h) {
    dispH = dispH % 12 || 12;
  }
  const timeBuf = d.use_24h
    ? `${String(dispH).padStart(2, "0")}:${String(dispM).padStart(2, "0")}`
    : `${dispH}:${String(dispM).padStart(2, "0")}`;

  const timeX = d.use_24h ? 120 : 104;
  cDraw.drawText(timeBuf, timeX, 76, pal.clockText, 46, "700", "center", "middle");

  if (!d.use_24h) {
    cDraw.fillRoundRect(184, 58, 36, 22, 8, pal.clockAccent);
    cDraw.drawText(isPm ? "PM" : "AM", 202, 69, [255, 250, 244], 12, "700", "center", "middle");
  }

  // Cozy Date line
  const days = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"];
  const months = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];
  const wd = d.time_valid ? Math.max(0, Math.min(6, d.weekday ?? nowDate.getDay())) : nowDate.getDay();
  const mo = d.time_valid ? Math.max(0, Math.min(11, (d.month || (nowDate.getMonth() + 1)) - 1)) : nowDate.getMonth();
  const dy = d.time_valid ? (d.day || nowDate.getDate()) : nowDate.getDate();
  const dateBuf = d.time_valid ? `${days[wd]}, ${months[mo]} ${dy}` : "Cozy Desk Mode";
  cDraw.drawText(dateBuf, 120, 116, pal.clockSubtext, 19, "600", "center", "middle");

  // On Air OR Weather OR Windows "Now Playing" pill
  const pillCol = lerpRgb(pal.clockBgTop, pal.hillFront, 55);
  if (anim.isOnAir) {
    const pulse = (Math.floor(nowMs / 700) % 2) === 0;
    const dotCol = pulse ? [255, 96, 104] : [196, 48, 56];
    cDraw.fillRoundRect(16, 138, 208, 26, 13, [64, 24, 30]);
    cDraw.drawRoundRect(16, 138, 208, 26, 13, [224, 68, 76]);
    cDraw.fillCircle(30, 151, 4, dotCol);
    cDraw.drawText(`ON AIR - ${d.on_air_app || "In a Call"}`, 42, 151, WHITE, 12, "700", "left", "middle");
  } else if (d.media_playing && d.media_title) {
    cDraw.fillRoundRect(16, 138, 208, 26, 13, pillCol);
    cDraw.drawRoundRect(16, 138, 208, 26, 13, pal.clockAccent);
    // Drawn eighth-note icon
    cDraw.fillCircle(30, 155, 3, pal.clockAccent);
    cDraw.drawFastVLine(32, 145, 10, pal.clockAccent);
    cDraw.drawLine(32, 145, 37, 147, pal.clockAccent);
    cDraw.drawLine(32, 146, 37, 148, pal.clockAccent);

    let np = String(d.media_title);
    if (d.media_artist) np += ` - ${d.media_artist}`;
    let shown = np;
    if (np.length > 22) {
      const padded = `${np}   *   ${np}`;
      const shift = Math.floor(nowMs / 260) % (np.length + 7);
      shown = padded.slice(shift, shift + 22);
    }
    cDraw.drawText(shown, 42, 151, pal.clockText, 12, "600", "left", "middle");
  } else {
    const showCountdown = (Number(d.event_days) >= 0 && Boolean(d.event_label)) && ((Math.floor(nowMs / 5000) % 2) === 0);
    const showGame = (Boolean(d.game_quiet) && Boolean(d.game_name)) && !showCountdown && ((Math.floor(nowMs / 5000) % 2) === 1);
    if (showCountdown) {
      cDraw.fillRoundRect(26, 138, 188, 26, 13, pillCol);
      cDraw.drawRoundRect(26, 138, 188, 26, 13, pal.flowerA);
      const ed = Number(d.event_days);
      const ebuf = ed === 0 ? `Today: ${d.event_label}!` : (ed === 1 ? `1d until ${d.event_label}!` : `${ed}d until ${d.event_label}`);
      cDraw.drawText(ebuf, 120, 151, pal.clockText, 12, "600", "center", "middle");
    } else if (showGame) {
      cDraw.fillRoundRect(26, 138, 188, 26, 13, pillCol);
      cDraw.drawRoundRect(26, 138, 188, 26, 13, pal.mossLight);
      cDraw.drawText(`Playing ${d.game_name}`, 120, 151, pal.clockText, 12, "600", "center", "middle");
    } else {
      cDraw.fillRoundRect(46, 138, 148, 26, 13, pillCol);
      if (d.weather_valid) {
        const wk = weatherKindFromWmo(d.weather_code ?? -1);
        drawMiniWeatherIcon(64, 151, wk, anim.isNight);
        const tempC = Number(d.temp_c ?? 20);
        const dispTemp = d.use_celsius ? Math.round(tempC) : Math.round((tempC * 9.0) / 5.0 + 32.0);
        const wbuf = `${dispTemp}${d.use_celsius ? "C" : "F"} - ${weatherKindLabel(wk)}`;
        cDraw.drawText(wbuf, 78, 151, pal.clockText, 12, "600", "left", "middle");
      } else {
        cDraw.drawText(anim.isSleeping ? `${d.name || "Sprout"} is snoozing` : `Double-tap for ${d.name || "Sprout"}`, 120, 151, pal.clockSubtext, 12, "600", "center", "middle");
      }
    }
  }

  // Bottom mossy meadow strip + mini Sprout (or visit signpost / buddy pair)
  cDraw.fillEllipse(120, 234, 150, 34, pal.hillBack);
  cDraw.fillEllipse(120, 240, 155, 28, pal.hillFront);
  cDraw.fillCircle(42, 224, 3, pal.flowerA);
  cDraw.fillCircle(196, 222, 3, pal.flowerB);
  if (d.visit_state === "away") {
    drawVisitSignpost(120, 208, pal, d, anim, true);
  } else if (d.visit_state === "hosting") {
    drawCharacterAwake(d.character || "sprout", d.theme || "classic", 94, 208, pal, anim, d, true);
    const vTheme = d.peer_theme || "classic";
    const vPal = PALETTES[vTheme] || PALETTES.classic;
    const vAcc = resolveActiveAccessory(d.peer_acc || "none", nowDate.getFullYear(), d.month || 1, d.day || 1);
    drawCharacterVisitor(d.peer_character || "sprout", vTheme, 146, 208, vPal, vAcc, anim, true);
  } else {
    const miniX = Math.max(82, Math.min(158, 120 + (anim.tiltShiftX || 0)));
    drawCharacterAwake(d.character || "sprout", d.theme || "classic", miniX, 208, pal, anim, d, true);
    if (anim.isDizzy) {
      drawDizzyStars(miniX, 176, anim.tSec);
    }
  }

  // Hearts & speech bubble still work in Clock mode
  const kRainbow = [[248, 114, 132], [254, 214, 108], [132, 224, 146], [126, 206, 250], [214, 158, 250]];
  for (let i = 0; i < localHearts.length; i++) {
    const h = localHearts[i];
    const hc = anim.rainbowHearts ? kRainbow[(i + Math.floor(nowMs / 180)) % 5] : pal.heartColor;
    drawHeart(Math.trunc(h.x), Math.trunc(h.y), h.size || 4, hc);
  }
  if (anim.hasBubble) {
    drawSpeechBubble(d, pal);
  }
  drawPairingBadge(d, pal);
}

function drawDizzyStars(cx, cy, tSec) {
  const starCols = [[255, 232, 112], [255, 196, 126], [255, 248, 178]];
  for (let i = 0; i < 3; i++) {
    const ang = tSec * 5.2 + i * 2.0944;
    const sx = cx + Math.trunc(Math.cos(ang) * 20.0);
    const sy = cy + Math.trunc(Math.sin(ang) * 6.0);
    const col = starCols[i];
    cDraw.fillCircle(sx, sy, 2, col);
    cDraw.drawFastHLine(sx - 4, sy, 9, col);
    cDraw.drawFastVLine(sx, sy - 4, 9, col);
  }
}

function drawPotionJar(cx, baseY, label, pct, liqCol, liqHi, tSec, phaseIdx, tiltX = 0.0, sloshing = false) {
  const clamped = pct < 0 ? 0 : (pct > 100 ? 100 : pct);
  const bw = 46, bh = 74;
  const bx = cx - Math.trunc(bw / 2);
  const by = baseY - bh;
  const glass = [56, 72, 68];
  const rim = [184, 214, 206];
  cDraw.fillRoundRect(bx, by, bw, bh, 12, glass);
  if (pct >= 0 && clamped > 0) {
    const maxFill = bh - 12;
    const fillH = Math.max(5, Math.trunc((maxFill * clamped) / 100));
    const fy = baseY - 4 - fillH;
    cDraw.fillRoundRect(bx + 4, fy, bw - 8, fillH, 8, liqCol);
    const slosh = Math.round(tiltX * 5.0) + (sloshing ? Math.trunc(Math.sin(tSec * 14.0 + phaseIdx) * 3.0) : 0);
    if (slosh === 0) {
      cDraw.fillRect(bx + 5, fy, bw - 10, 4, liqHi);
    } else {
      const yL = Math.max(by + 4, Math.min(baseY - 6, fy - slosh));
      const yR = Math.max(by + 4, Math.min(baseY - 6, fy + slosh));
      for (let k = 0; k < 4; k++) {
        cDraw.drawLine(bx + 5, yL + k, bx + bw - 6, yR + k, liqHi);
      }
    }
    const bubSpeed = sloshing ? 1.45 : (0.55 + Math.abs(tiltX) * 0.45);
    for (let i = 0; i < 2; i++) {
      const bp = (tSec * (bubSpeed + 0.15 * i) + phaseIdx * 0.37 + i * 0.5) % 1.0;
      const bpx = Math.max(bx + 7, Math.min(bx + bw - 8, cx - 8 + i * 16 + Math.trunc(Math.sin(bp * 6.0 + i) * 3.0) + Math.trunc(tiltX * 4.0)));
      const bpy = (baseY - 8) - Math.trunc(bp * Math.max(4, fillH - 8));
      cDraw.fillCircle(bpx, bpy, 2, liqHi);
    }
  }
  cDraw.drawRoundRect(bx, by, bw, bh, 12, rim);
  cDraw.drawFastVLine(bx + 6, by + 12, bh - 26, [222, 240, 236]);
  cDraw.fillRect(cx - 10, by - 12, 20, 14, glass);
  cDraw.drawRect(cx - 10, by - 12, 20, 14, rim);
  cDraw.fillRoundRect(cx - 8, by - 20, 16, 10, 2, [172, 124, 78]);
  cDraw.drawText(pct < 0 ? "--" : `${Math.round(clamped)}%`, cx, by + Math.trunc(bh / 2), WHITE, 12, "700", "center", "middle");
  cDraw.drawText(label, cx, baseY + 12, [254, 244, 222], 12, "600", "center", "middle");
}

function drawPotionsScene(d, pal, anim, nowMs) {
  drawGradientBg([36, 30, 32], [24, 20, 22], SCREEN_H);
  const potHdr = (d.visit_state === "hosting" && d.peer_name)
    ? formatHostingHeader(d.name, d.peer_name)
    : "PC Potions";
  cDraw.drawText(potHdr, 120, 22, pal.clockSubtext, 13, "600", "center", "middle");
  for (let i = 0; i < 6; i++) {
    const fx = 18 + i * 40 + Math.trunc(Math.sin(anim.tSec * 1.1 + i) * 7.0);
    const fy = 38 + (i % 2) * 18 + Math.trunc(Math.cos(anim.tSec * 1.3 + i) * 4.0);
    if (Math.sin(anim.tSec * 2.5 + i) > 0.1) cDraw.fillCircle(fx, fy, 1.4, [254, 224, 134]);
  }
  const sys = state.system_stats || {};
  const cpu = (d.cpu_pct !== undefined) ? Number(d.cpu_pct) : Number(sys.cpu || 0);
  const ram = (d.ram_pct !== undefined) ? Number(d.ram_pct) : Number(sys.ram || 0);
  const gpu = (d.gpu_pct !== undefined) ? Number(d.gpu_pct) : Number(sys.gpu ?? -1);
  cDraw.fillRoundRect(12, 146, 216, 20, 5, [116, 74, 46]);
  cDraw.fillRoundRect(12, 146, 216, 4, 2, [168, 118, 78]);
  drawPotionJar(48, 146, "CPU", cpu, [214, 76, 86], [252, 152, 156], anim.tSec, 0, anim.imuTiltX || 0, Boolean(anim.isDizzy));
  drawPotionJar(120, 146, "RAM", ram, [74, 178, 118], [152, 232, 178], anim.tSec, 1, anim.imuTiltX || 0, Boolean(anim.isDizzy));
  drawPotionJar(192, 146, "GPU", gpu, [152, 108, 224], [208, 182, 250], anim.tSec, 2, anim.imuTiltX || 0, Boolean(anim.isDizzy));
  cDraw.fillEllipse(120, 234, 150, 34, pal.hillBack);
  cDraw.fillEllipse(120, 240, 155, 28, pal.hillFront);
  if (d.visit_state === "away") {
    drawVisitSignpost(120, 208, pal, d, anim, true);
  } else if (d.visit_state === "hosting") {
    drawCharacterAwake(d.character || "sprout", d.theme || "classic", 94, 208, pal, anim, d, true);
    const vTheme = d.peer_theme || "classic";
    const vPal = PALETTES[vTheme] || PALETTES.classic;
    const vAcc = resolveActiveAccessory(d.peer_acc || "none", new Date().getFullYear(), d.month || 1, d.day || 1);
    drawCharacterVisitor(d.peer_character || "sprout", vTheme, 146, 208, vPal, vAcc, anim, true);
  } else {
    const miniX = Math.max(82, Math.min(158, 120 + (anim.tiltShiftX || 0)));
    drawCharacterAwake(d.character || "sprout", d.theme || "classic", miniX, 208, pal, anim, d, true);
    if (anim.isDizzy) {
      drawDizzyStars(miniX, 176, anim.tSec);
    }
  }
  const kRainbow = [[248, 114, 132], [254, 214, 108], [132, 224, 146], [126, 206, 250], [214, 158, 250]];
  for (let i = 0; i < localHearts.length; i++) {
    const h = localHearts[i];
    const hc = anim.rainbowHearts ? kRainbow[(i + Math.floor(nowMs / 180)) % 5] : pal.heartColor;
    drawHeart(Math.trunc(h.x), Math.trunc(h.y), h.size || 4, hc);
  }
  if (anim.hasBubble) {
    drawSpeechBubble(d, pal);
  }
  drawPairingBadge(d, pal);
}

function drawPreviewLoop(nowMs) {
  if (previewPaused || document.hidden) {
    rafRunning = false;
    return;
  }
  rafRunning = true;
  const dt = lastHeartUpdateMs ? Math.min(100, nowMs - lastHeartUpdateMs) : 16;
  lastHeartUpdateMs = nowMs;
  const step = dt / 55.0; // Match ESP32 18 FPS (~55ms/frame) particle speed

  if (localHearts.length > 0) {
    let writeIdx = 0;
    for (let i = 0; i < localHearts.length; i++) {
      const h = localHearts[i];
      if (nowMs - h.born < h.life) {
        h.x += (h.vx + Math.sin(nowMs * 0.006 + i) * 0.22) * step;
        h.y += h.vy * step;
        localHearts[writeIdx++] = h;
      }
    }
    localHearts.length = writeIdx;
  }

  const d = state.device;
  const pal = PALETTES[d.theme] || PALETTES.classic;
  const nowDate = new Date();
  const anim = computeAnim(d, nowMs, nowDate);

  ctx.clearRect(0, 0, SCREEN_W, SCREEN_H);
  if (d.mode === "clock") {
    drawClockScene(d, pal, anim, nowMs, nowDate);
  } else if (d.mode === "potions") {
    drawPotionsScene(d, pal, anim, nowMs);
  } else {
    drawPetScene(d, pal, anim, nowMs);
  }

  requestAnimationFrame(drawPreviewLoop);
}

/* ========================================================
   Event Wiring (Connect UI controls to Python pywebview API)
   ======================================================== */
const _OFFLINE_SAFE_METHODS = new Set([
  "get_state", "reconnect", "set_ui_theme", "set_minimize_to_tray",
  "set_windows_notifications", "set_now_playing_enabled", "set_on_air_enabled",
  "set_game_quiet_enabled", "set_birthday", "set_countdown", "save_outfit", "apply_outfit", "delete_outfit",
  "set_start_with_windows", "set_auto_update_enabled",
  "scan_cubes", "refresh_neighbors", "start_pairing", "confirm_pairing", "cancel_pairing",
  "unpair_cube", "usb_reset_pairing", "ota_update_legacy",
  "set_manual_ip", "check_updates", "install_app_update", "refresh_usb_ports",
  "flash_cube_first_time", "ota_update_firmware", "set_firmware_variant", "scan_wifi", "lookup_and_set_location",
  "refresh_weather", "add_reminder", "toggle_reminder", "delete_reminder",
  "save_nudge_settings",
]);

async function startPairFlow(target) {
  activePairTarget = target;
  const box = document.getElementById("pinEntryBox");
  const lbl = document.getElementById("pinTargetLabel");
  const inp = document.getElementById("inpPairPin");
  const fb = document.getElementById("pairFeedback");
  lbl.textContent = `Enter the 6-digit PIN shown on ${target.name}${target.device_id ? ` (${target.device_id})` : ""}`;
  inp.value = "";
  fb.textContent = "Requesting pairing PIN on cube...";
  box.classList.remove("hidden");
  const res = await apiCall("start_pairing", target.device_id, target.ip, target.usb_port);
  const pr = res && res.pair_result;
  if (pr && pr.ok) {
    fb.textContent = "Look at the cube screen and enter the 6-digit code.";
    inp.focus();
  } else {
    fb.textContent = (pr && pr.error) || "Could not start pairing on cube.";
  }
}

async function apiCall(method, ...args) {
  if (!window.pywebview || !window.pywebview.api) return null;
  if (!state.connection.connected && !_OFFLINE_SAFE_METHODS.has(method)) {
    showToast("Sprout is not connected yet");
  }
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
      if (btn.dataset.tab === "buddies") {
        apiCall("refresh_neighbors");
      }
    });
  });

  // Top bar
  const runCheckUpdates = async () => {
    const statusMsg = document.getElementById("updateStatusMsg");
    const fb = document.getElementById("wifiFeedback");
    statusMsg.textContent = "Checking GitHub Releases...";
    fb.textContent = "Checking GitHub Releases...";
    updateBannerDismissed = false;
    const res = await apiCall("check_updates");
    const chk = res && res.update_check;
    if (chk && chk.ok) {
      if (chk.update_available) {
        const msg = `New release v${chk.latest_version} available! Click Update App & Restart or Update Cube.`;
        statusMsg.textContent = msg;
        fb.textContent = msg;
        showToast(`Sprout v${chk.latest_version} available!`);
      } else if (state.cube_update_available) {
        const msg = `App is up to date (v${chk.current_version}). Cube update v${state.target_fw_version} is ready!`;
        statusMsg.textContent = msg;
        fb.textContent = msg;
        showToast(`Cube update v${state.target_fw_version} ready!`);
      } else {
        const msg = `You're up to date (App v${chk.current_version})!`;
        statusMsg.textContent = msg;
        fb.textContent = msg;
        showToast("Sprout is up to date!");
      }
    } else {
      const msg = (chk && chk.error) || "Could not reach GitHub Releases.";
      statusMsg.textContent = msg;
      fb.textContent = msg;
    }
  };

  const runOtaUpdate = async () => {
    if (otaInProgress) return;
    otaInProgress = true;
    const btnDrawer = document.getElementById("btnBannerOta");
    const btnTab = document.getElementById("btnOtaUpdate");
    const statusMsg = document.getElementById("updateStatusMsg");
    const fb = document.getElementById("wifiFeedback");
    btnDrawer.disabled = true;
    btnTab.disabled = true;
    const chosenVar = state.firmware_variant || "standard";
    const varLabel = chosenVar === "sensors" ? "Beeper + MPU-6050 Mod" : "Standard";
    const progMsg = `Beaming ${varLabel} firmware to Sprout over Wi-Fi (~15s)...`;
    statusMsg.textContent = progMsg;
    fb.textContent = progMsg;
    try {
      const res = await apiCall("ota_update_firmware", chosenVar);
      if (res && res.ok) {
        const msg = res.ota_message || "Sprout updated wirelessly!";
        statusMsg.textContent = msg;
        fb.textContent = msg;
        showToast("Wireless OTA update complete!");
      } else {
        const msg = (res && res.error) || "Wireless OTA failed.";
        statusMsg.textContent = msg;
        fb.textContent = msg;
      }
    } finally {
      otaInProgress = false;
      btnDrawer.disabled = false;
      btnTab.disabled = false;
    }
  };

  document.getElementById("btnTopUpdate").addEventListener("click", async () => {
    updateDrawerOpen = !updateDrawerOpen;
    if (updateDrawerOpen) {
      updateBannerDismissed = false;
      renderControls();
      await runCheckUpdates();
    } else {
      renderControls();
    }
  });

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
    const sleeping = (state.device.mood === "sleepy") || (state.device.mood === "auto" && Boolean(state.device.sleeping));
    spawnPreviewHearts(sleeping ? 2 : 5);
    await apiCall("pet_sprout");
  };
  document.getElementById("btnPet").addEventListener("click", doPet);
  document.getElementById("btnTreat").addEventListener("click", async () => {
    const ch = normalizeChar(state.device.character);
    const treatCount = 5;
    const nextKind = ((Number(state.device.treats || 0)) % treatCount) + 1;
    const now = performance.now();
    localTreatKind = nextKind;
    localTreatStart = now;
    localTreatUntil = now + (nextKind === 5 ? ((ch === "dog" || ch === "kitty") ? 9500 : 9000) : 8500);
    spawnPreviewHearts(6);
    const res = await apiCall("give_treat");
    const kind = Number((res && res.device && res.device.treat_kind) || nextKind);
    localTreatKind = kind;
    const msgs = {
      1: ch === "bunny" ? "Carrot magic! Shimmering sparkles!" : (ch === "raccoon" ? "Cookie magic! Shimmering sparkles!" : (ch === "dog" ? "Arf! Bone treat magic!" : (ch === "kitty" ? "Mew! Fishy treat magic!" : "Berry magic! Shimmering sparkles!"))),
      2: ch === "bunny" ? "Surprise! A mini Bunny hopped in!" : (ch === "raccoon" ? "Surprise! A mini Raccoon appeared!" : (ch === "dog" ? "Surprise! A mini Pup trotted in!" : (ch === "kitty" ? "Surprise! A mini Kitten padded in!" : "Surprise! A mini Sprout popped up!"))),
      3: ch === "dog" ? "Rainbow bone magic!" : (ch === "kitty" ? "Rainbow fishy magic!" : "Surprise! Rainbow & butterflies!"),
      4: ch === "dog" ? "Puppy zoomies! Woof!" : (ch === "kitty" ? "3 AM Kitty zoomies! Mew!" : "Surprise! Sugar zoomies!"),
      5: ch === "bunny" ? "Carrot avalanche! Hehe!" : (ch === "raccoon" ? "Trashcan jackpot! Apple core!" : (ch === "dog" ? "Fetch time! Tennis ball!" : (ch === "kitty" ? "Yarn ball chase! Purr!" : "Fairy ring magic! Glowy!"))),
    };
    showToast(msgs[kind] || "Yum! Treat surprise!");
  });
  document.querySelector(".cube-frame").addEventListener("click", doPet);

  document.getElementById("btnToggleMode").addEventListener("click", async () => {
    const cur = state.device.mode || "pet";
    const next = cur === "pet" ? "clock" : (cur === "clock" ? "potions" : "pet");
    await apiCall("set_mode", next);
  });

  document.querySelectorAll("#viewPills .pill-btn").forEach((btn) => {
    btn.addEventListener("click", () => apiCall("set_mode", btn.dataset.view));
  });

  document.getElementById("btnSaveOutfit").addEventListener("click", async () => {
    const inp = document.getElementById("inpOutfitName");
    const name = inp.value.trim();
    if (!name) return;
    inp.value = "";
    await apiCall("save_outfit", name);
    showToast(`Saved outfit "${name}"!`);
  });

  document.getElementById("btnSaveCountdown").addEventListener("click", async () => {
    const lbl = document.getElementById("inpCountdownLabel").value.trim();
    const dt = document.getElementById("inpCountdownDate").value;
    _countdownDirty = false;
    _lastCountdownSig = "";
    await apiCall("set_countdown", lbl, dt);
    showToast(lbl && dt ? `Countdown saved for ${lbl}!` : "Countdown cleared");
  });

  document.getElementById("btnClearCountdown").addEventListener("click", async () => {
    document.getElementById("inpCountdownLabel").value = "";
    document.getElementById("inpCountdownDate").value = "";
    _countdownDirty = false;
    _lastCountdownSig = "";
    await apiCall("set_countdown", "", "");
    showToast("Countdown cleared");
  });

  document.getElementById("inpCountdownLabel").addEventListener("input", () => { _countdownDirty = true; });
  document.getElementById("inpCountdownDate").addEventListener("input", () => { _countdownDirty = true; });
  document.getElementById("inpCountdownDate").addEventListener("change", () => { _countdownDirty = true; });

  document.getElementById("chkGameQuiet").addEventListener("change", (e) => {
    apiCall("set_game_quiet_enabled", e.target.checked);
  });

  document.getElementById("inpPetName").addEventListener("input", () => { _petNameDirty = true; });
  document.getElementById("btnSavePetName").addEventListener("click", async () => {
    const name = document.getElementById("inpPetName").value.trim() || "Sprout";
    _petNameDirty = false;
    _lastPetNameSig = "";
    await apiCall("set_pet_name", name);
    showToast(`Renamed to ${name}!`);
  });

  document.getElementById("btnSaveBirthday").addEventListener("click", async () => {
    const mo = Number(document.getElementById("selBdayMonth").value || 0);
    const bdyEl = document.getElementById("inpBdayDay");
    let dy = 0;
    if (mo > 0) {
      const maxDay = maxDaysForMonth(mo);
      const rawDy = bdyEl.value.trim();
      const parsed = /^\d+$/.test(rawDy) ? Number(rawDy) : NaN;
      if (!Number.isInteger(parsed) || parsed < 1 || parsed > maxDay) {
        showToast(`Please enter a valid day (1-${maxDay}).`);
        bdyEl.focus();
        return;
      }
      dy = parsed;
    }
    const res = await apiCall("set_birthday", mo, dy);
    if (res && res.birthday_saved === false) {
      showToast(res.birthday_error || "Please enter a valid day for that month.");
      return;
    }
    _bdayDirty = false;
    _lastBdaySig = "";
    renderControls();
    if (mo === 0 || (res && res.birthday_cleared)) {
      showToast("Birthday magic turned off");
    } else {
      showToast("Birthday magic saved!");
    }
  });

  document.getElementById("selDoubleTap").addEventListener("change", () => { _gesturesDirty = true; });
  document.getElementById("selLongPress").addEventListener("change", () => { _gesturesDirty = true; });
  document.getElementById("btnSaveGestures").addEventListener("click", async () => {
    const dt = Number(document.getElementById("selDoubleTap").value || 0);
    const lp = Number(document.getElementById("selLongPress").value || 0);
    _gesturesDirty = false;
    _lastGesturesSig = "";
    await apiCall("set_gestures", dt, lp);
    showToast("Top button gestures saved!");
  });

  document.getElementById("btnToggleSleep").addEventListener("click", async () => {
    await apiCall("set_sleep", !state.device.sleeping);
  });

  // Characters, themes & moods
  document.querySelectorAll("#charGrid .pill-btn").forEach((btn) => {
    btn.addEventListener("click", async () => {
      localTreatUntil = 0;
      localTreatKind = 0;
      await apiCall("set_character", btn.dataset.char);
      showToast(`Buddy: ${btn.textContent.trim()}`);
    });
  });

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
      if (btn.dataset.acc === "crown" && Number(state.device.pats || 0) < 100) {
        const left = 100 - Number(state.device.pats || 0);
        showToast(`Pet ${state.device.name || "Sprout"} ${left} more time${left === 1 ? "" : "s"} to unlock the Golden Crown!`);
        return;
      }
      await apiCall("set_accessory", btn.dataset.acc);
      showToast(`Accessory: ${btn.textContent.trim()}`);
    });
  });

  // Birthday month/day smart bounds UX (never clobbers partial typing)
  document.getElementById("selBdayMonth").addEventListener("change", (e) => {
    _bdayDirty = true;
    const mo = Number(e.target.value || 0);
    const dayEl = document.getElementById("inpBdayDay");
    if (mo === 0) {
      dayEl.value = "";
      dayEl.disabled = true;
      dayEl.max = "31";
      return;
    }
    const maxDay = maxDaysForMonth(mo);
    dayEl.disabled = false;
    dayEl.max = String(maxDay);
    const raw = dayEl.value.trim();
    const curDay = /^\d+$/.test(raw) ? Number(raw) : 0;
    if (curDay < 1) {
      dayEl.value = "1";
    } else if (curDay > maxDay) {
      dayEl.value = String(maxDay);
    }
    dayEl.focus();
    dayEl.select();
  });
  document.getElementById("inpBdayDay").addEventListener("input", () => { _bdayDirty = true; });
  document.getElementById("inpBdayDay").addEventListener("change", () => { _bdayDirty = true; });

  // Enter-key shortcuts on text inputs
  const bindEnter = (inputId, btnId) => {
    document.getElementById(inputId).addEventListener("keydown", (e) => {
      if (e.key === "Enter") {
        e.preventDefault();
        document.getElementById(btnId).click();
      }
    });
  };
  bindEnter("inpPetName", "btnSavePetName");
  bindEnter("inpBdayDay", "btnSaveBirthday");
  bindEnter("inpOutfitName", "btnSaveOutfit");
  bindEnter("inpRemText", "btnAddReminder");
  bindEnter("inpCity", "btnSetCity");
  bindEnter("inpManualIp", "btnSaveManualIp");
  bindEnter("inpCountdownLabel", "btnSaveCountdown");
  document.getElementById("noteInput").addEventListener("keydown", (e) => {
    if (e.key === "Enter" && (e.ctrlKey || e.metaKey)) {
      e.preventDefault();
      document.getElementById("btnSendNote").click();
    }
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

  document.getElementById("inpCustomMins").addEventListener("input", () => {
    if (!state.device.timer_running) {
      const cm = Math.max(1, Math.min(120, Number(document.getElementById("inpCustomMins").value || 25)));
      document.getElementById("timerClock").textContent = `${String(cm).padStart(2, "0")}:00`;
    }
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

  document.getElementById("chkOnAir").addEventListener("change", (e) => {
    apiCall("set_on_air_enabled", e.target.checked);
  });

  // One-Click Wireless Firmware Update (OTA) & GitHub App Auto-Updater
  document.getElementById("btnOtaUpdate").addEventListener("click", runOtaUpdate);
  document.getElementById("btnBannerOta").addEventListener("click", runOtaUpdate);

  document.getElementById("btnCheckUpdates").addEventListener("click", runCheckUpdates);
  document.getElementById("btnBannerCheck").addEventListener("click", runCheckUpdates);

  document.getElementById("btnInstallUpdate").addEventListener("click", async () => {
    const statusMsg = document.getElementById("updateStatusMsg");
    statusMsg.textContent = "Downloading update from GitHub...";
    showToast("Downloading update from GitHub...");
    const res = await apiCall("install_app_update");
    if (res && !res.ok) {
      statusMsg.textContent = res.error || "Update failed";
      showToast(res.error || "Update failed");
    }
  });

  document.getElementById("btnDismissUpdate").addEventListener("click", () => {
    updateDrawerOpen = false;
    updateBannerDismissed = true;
    renderControls();
  });

  // First-Time USB Cube Flasher
  document.getElementById("btnRefreshPorts").addEventListener("click", async () => {
    await apiCall("refresh_usb_ports");
    showToast("Refreshed USB COM ports");
  });

  document.getElementById("btnUsbFlash").addEventListener("click", async (e) => {
    const btn = e.currentTarget;
    const port = document.getElementById("selUsbPort").value;
    const fb = document.getElementById("flashFeedback");
    if (!port) { fb.textContent = "Connect your NM-TV-1.54 cube via USB-C and refresh ports first."; return; }
    btn.disabled = true;
    const chosenVar = state.firmware_variant || "standard";
    const varLabel = chosenVar === "sensors" ? "Beeper + MPU-6050 Mod" : "Standard";
    fb.textContent = `Flashing Sprout (${varLabel}) onto ${port} (keep cable connected, ~20s)...`;
    try {
      const res = await apiCall("flash_cube_first_time", port, true, chosenVar);
      if (res && res.ok) {
        fb.textContent = res.message || "Flashed cleanly! Cube is rebooting now.";
        showToast("Sprout flashed onto cube!");
      } else {
        fb.textContent = (res && res.error) || "USB flashing failed.";
      }
    } finally {
      btn.disabled = false;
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
    _lastBrightInputMs = performance.now();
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
  document.getElementById("inpWakeTime").addEventListener("input", () => { _scheduleDirty = true; });
  document.getElementById("inpWakeTime").addEventListener("change", () => { _scheduleDirty = true; });
  document.getElementById("inpSleepTime").addEventListener("input", () => { _scheduleDirty = true; });
  document.getElementById("inpSleepTime").addEventListener("change", () => { _scheduleDirty = true; });
  document.getElementById("btnSaveSchedule").addEventListener("click", async () => {
    _scheduleDirty = false;
    _lastScheduleSig = "";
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

  // Firmware Option selector (Standard vs Beeper + MPU-6050 Mod)
  document.querySelectorAll("#fwVariantGroup button").forEach((btn) => {
    btn.addEventListener("click", async () => {
      const v = btn.dataset.fwvar || "standard";
      await apiCall("set_firmware_variant", v);
      showToast(v === "sensors" ? "Selected: Beeper + MPU-6050 Mod firmware" : "Selected: Standard stock firmware");
    });
  });

  // Maker Hardware Mods: Cozy Kawaii Beeper, Quick Silence, Sing & MPU-6050 Motion controls
  const pushBuzzer = async (styleOverride = null) => {
    const style = styleOverride || state.device.buzzer_style || "cozy";
    const quiet = document.getElementById("chkBuzzerQuiet").checked;
    const muted = Boolean(document.getElementById("chkBuzzerMuted")?.checked);
    const hourly = Boolean(document.getElementById("chkBuzzerHourly")?.checked);
    await apiCall("set_buzzer_settings", "tone", style, quiet, muted, hourly);
  };
  const toggleBuzzerMute = async () => {
    const curMuted = Boolean(state.device.buzzer_muted);
    const nextMuted = !curMuted;
    await apiCall("set_buzzer_muted", nextMuted);
    showToast(nextMuted ? "Cube beeper silenced!" : "Cube beeper sound restored!");
  };
  document.getElementById("btnTopMute").addEventListener("click", toggleBuzzerMute);
  document.getElementById("btnQuickMute").addEventListener("click", toggleBuzzerMute);
  document.getElementById("btnSing").addEventListener("click", async () => {
    spawnPreviewHearts(5);
    await apiCall("sing_sprout");
    showToast("Playing cute buddy song!");
  });
  document.querySelectorAll("#buzzerStyleGroup button").forEach((btn) => {
    btn.addEventListener("click", async () => {
      await pushBuzzer(btn.dataset.bzstyle);
      await apiCall("test_buzzer", "pat");
      showToast(`Volume: ${btn.textContent.trim()}`);
    });
  });
  document.getElementById("chkBuzzerQuiet").addEventListener("change", () => pushBuzzer(null));
  document.getElementById("chkBuzzerMuted").addEventListener("change", async (e) => {
    await apiCall("set_buzzer_muted", e.target.checked);
    showToast(e.target.checked ? "Cube beeper silenced!" : "Cube beeper sound restored!");
  });
  document.getElementById("chkBuzzerHourly").addEventListener("change", async () => {
    await pushBuzzer(null);
    showToast(document.getElementById("chkBuzzerHourly").checked ? "Top-of-hour retro watch pip enabled!" : "Hourly pip turned off");
  });
  document.querySelectorAll(".btn-test-chirp").forEach((btn) => {
    btn.addEventListener("click", async () => {
      await apiCall("test_buzzer", btn.dataset.sound || "pat");
      showToast(`Played ${btn.textContent.trim()} on cube!`);
    });
  });

  // Closable Customize Buddy & Settings Popup Modals
  const customizeModal = document.getElementById("customizeModal");
  const settingsModal = document.getElementById("settingsModal");

  const openCustomizeModal = (tabName = "wardrobe") => {
    document.querySelectorAll("#customizeModalTabs .sheet-tab").forEach((b) => {
      b.classList.toggle("active", b.dataset.ctab === tabName);
    });
    document.querySelectorAll("#customizeModal .sheet-panel").forEach((p) => {
      p.classList.toggle("active", p.id === `ctab-${tabName}`);
    });
    customizeModal.classList.remove("hidden");
  };
  const closeCustomizeModal = () => customizeModal.classList.add("hidden");

  const openSettingsModal = (tabName = "display") => {
    document.querySelectorAll("#settingsModalTabs .sheet-tab").forEach((b) => {
      b.classList.toggle("active", b.dataset.stab === tabName);
    });
    document.querySelectorAll("#settingsModal .sheet-panel").forEach((p) => {
      p.classList.toggle("active", p.id === `stab-${tabName}`);
    });
    settingsModal.classList.remove("hidden");
  };
  const closeSettingsModal = () => settingsModal.classList.add("hidden");

  document.getElementById("btnOpenCustomize").addEventListener("click", () => openCustomizeModal("wardrobe"));
  document.getElementById("btnCloseCustomize").addEventListener("click", closeCustomizeModal);
  document.getElementById("btnDoneCustomize").addEventListener("click", closeCustomizeModal);
  customizeModal.addEventListener("click", (e) => { if (e.target === customizeModal) closeCustomizeModal(); });
  document.querySelectorAll("#customizeModalTabs .sheet-tab").forEach((b) => {
    b.addEventListener("click", () => openCustomizeModal(b.dataset.ctab));
  });

  document.getElementById("btnOpenSettings").addEventListener("click", () => openSettingsModal("display"));
  document.getElementById("btnShortcutMods").addEventListener("click", () => openSettingsModal("hardware"));
  document.getElementById("btnShortcutConnect").addEventListener("click", () => openSettingsModal("connect"));
  document.getElementById("btnCloseSettings").addEventListener("click", closeSettingsModal);
  document.getElementById("btnDoneSettings").addEventListener("click", closeSettingsModal);
  settingsModal.addEventListener("click", (e) => { if (e.target === settingsModal) closeSettingsModal(); });
  document.querySelectorAll("#settingsModalTabs .sheet-tab").forEach((b) => {
    b.addEventListener("click", () => openSettingsModal(b.dataset.stab));
  });

  const pushImu = () => apiCall(
    "set_imu_settings",
    document.getElementById("chkImuEnabled").checked,
    document.getElementById("chkImuShake").checked,
    document.getElementById("chkImuFlipSleep").checked,
    document.getElementById("chkImuAutoRot").checked,
    document.getElementById("chkImuInvert").checked,
    document.getElementById("chkImuRollToy").checked,
    document.getElementById("chkImuKnock").checked
  );
  ["chkImuEnabled", "chkImuRollToy", "chkImuShake", "chkImuKnock", "chkImuFlipSleep", "chkImuAutoRot", "chkImuInvert"].forEach((id) => {
    document.getElementById(id).addEventListener("change", pushImu);
  });

  // Guided 3-Step Animated Accelerometer Calibration Modal
  const calState = {
    open: false,
    step: 1,
    pct: 0,
    steady: false,
    tiltX: 0,
    tiltY: 0,
    smoothRoll: 0,
    smoothPitch: 0,
    pollTimer: null,
    rafId: 0,
    pollBusy: false,
  };

  function draw3dSproutCube(c2d, cx, cy, rollRad, pitchRad) {
    // Simple software 3D cube vertices (width=66, height=66, depth=48)
    const hw = 33, hh = 33, hd = 24;
    const verts = [
      [-hw, -hh,  hd], [ hw, -hh,  hd], [ hw,  hh,  hd], [-hw,  hh,  hd], // 0..3 Front
      [-hw, -hh, -hd], [ hw, -hh, -hd], [ hw,  hh, -hd], [-hw,  hh, -hd], // 4..7 Back
    ];
    const cr = Math.cos(rollRad), sr = Math.sin(rollRad);
    const cp = Math.cos(pitchRad), sp = Math.sin(pitchRad);
    const cyaw = Math.cos(0.24), syaw = Math.sin(0.24);
    const proj = (pt) => {
      let [x, y, z] = pt;
      // Roll around Z (left/right tilt)
      const x1 = x * cr - y * sr;
      const y1 = x * sr + y * cr;
      // Pitch around X (forward/back tilt)
      const y2 = y1 * cp - z * sp;
      const z2 = y1 * sp + z * cp;
      // Slight cozy 3/4 view yaw
      const x3 = x1 * cyaw + z2 * syaw;
      const z3 = -x1 * syaw + z2 * cyaw;
      const persp = 260 / (260 - z3);
      return [cx + x3 * persp, cy + y2 * persp, z3];
    };
    const p = verts.map(proj);
    const faces = [
      { idx: [4, 5, 6, 7], col: "#b58619", name: "back" },
      { idx: [0, 4, 7, 3], col: "#c9971d", name: "left" },
      { idx: [1, 5, 6, 2], col: "#e0ad26", name: "right" },
      { idx: [3, 2, 6, 7], col: "#a87b16", name: "bottom" },
      { idx: [0, 1, 5, 4], col: "#ffe278", name: "top" },
      { idx: [0, 1, 2, 3], col: "#f5c83b", name: "front" },
    ];
    faces.forEach((f) => {
      f.zAvg = (p[f.idx[0]][2] + p[f.idx[1]][2] + p[f.idx[2]][2] + p[f.idx[3]][2]) * 0.25;
    });
    faces.sort((a, b) => a.zAvg - b.zAvg);

    const drawPoly = (pts, fill, stroke) => {
      c2d.beginPath();
      c2d.moveTo(pts[0][0], pts[0][1]);
      for (let i = 1; i < pts.length; i++) c2d.lineTo(pts[i][0], pts[i][1]);
      c2d.closePath();
      c2d.fillStyle = fill;
      c2d.fill();
      if (stroke) {
        c2d.strokeStyle = stroke;
        c2d.lineWidth = 1.5;
        c2d.lineJoin = "round";
        c2d.stroke();
      }
    };

    const lerpFront = (u, v) => {
      const x = -hw + u * (hw * 2);
      const y = -hh + v * (hh * 2);
      return proj([x, y, hd + 0.5]);
    };

    for (const f of faces) {
      drawPoly(f.idx.map((i) => p[i]), f.col, "#8b6410");
      if (f.name === "front") {
        // Dark screen bezel + meadow screen + tiny Sprout silhouette
        drawPoly([lerpFront(0.14, 0.14), lerpFront(0.86, 0.14), lerpFront(0.86, 0.86), lerpFront(0.14, 0.86)], "#1e2523", "#111615");
        drawPoly([lerpFront(0.20, 0.20), lerpFront(0.80, 0.20), lerpFront(0.80, 0.80), lerpFront(0.20, 0.80)], "#63a987", null);
        // Cute mini Sprout stem + red cap projected onto front screen
        const spCenter = lerpFront(0.50, 0.62);
        const capCenter = lerpFront(0.50, 0.45);
        c2d.fillStyle = "#faf0dc";
        c2d.beginPath();
        c2d.arc(spCenter[0], spCenter[1], 7, 0, Math.PI * 2);
        c2d.fill();
        c2d.fillStyle = "#df5a47";
        c2d.beginPath();
        c2d.ellipse(capCenter[0], capCenter[1], 11, 6.5, rollRad, 0, Math.PI * 2);
        c2d.fill();
        c2d.fillStyle = "#fff4df";
        c2d.beginPath();
        c2d.arc(capCenter[0] - 4, capCenter[1] - 1, 2, 0, Math.PI * 2);
        c2d.arc(capCenter[0] + 4, capCenter[1] - 1, 2, 0, Math.PI * 2);
        c2d.fill();
      }
    }
  }

  function renderCalCanvas(nowMs) {
    if (!calState.open) return;
    const cv = document.getElementById("imuCalCanvas");
    if (!cv) return;
    const c2d = cv.getContext("2d");
    const W = cv.width, H = cv.height;
    const t = nowMs * 0.001;
    c2d.clearRect(0, 0, W, H);

    const cx = W * 0.5;
    const cy = H * 0.52;

    // Circular progress ring behind the yellow cube
    const ringR = 76;
    c2d.beginPath();
    c2d.arc(cx, cy, ringR, 0, Math.PI * 2);
    c2d.strokeStyle = "rgba(140, 168, 152, 0.22)";
    c2d.lineWidth = 6;
    c2d.stroke();

    const pctFrac = calState.step === 4 ? 1.0 : Math.max(0, Math.min(1, calState.pct / 100));
    if (pctFrac > 0.01) {
      c2d.beginPath();
      c2d.arc(cx, cy, ringR, -Math.PI * 0.5, -Math.PI * 0.5 + pctFrac * Math.PI * 2);
      c2d.strokeStyle = (calState.step === 4 || calState.steady) ? "#78c882" : "#f5c83b";
      c2d.lineWidth = 6;
      c2d.lineCap = "round";
      c2d.stroke();
    }

    // Soft desk shadow line for step 1
    if (calState.step === 1) {
      c2d.strokeStyle = "rgba(150, 185, 160, 0.45)";
      c2d.lineWidth = 2;
      c2d.beginPath();
      c2d.moveTo(cx - 58, cy + 44);
      c2d.lineTo(cx + 58, cy + 44);
      c2d.stroke();
    }

    // Compute animated guide angles or live Step 4 mirror angles
    let targetRoll = 0;
    let targetPitch = 0.08;
    if (calState.step === 1) {
      targetRoll = Math.sin(t * 2.0) * 0.03;
      targetPitch = 0.10;
    } else if (calState.step === 2) {
      const wave = 0.5 - 0.5 * Math.cos(t * 2.6);
      targetRoll = -(0.12 + wave * 0.68); // Smoothly tilts left ~45 deg
      targetPitch = 0.08;
    } else if (calState.step === 3) {
      const wave = 0.5 - 0.5 * Math.cos(t * 2.6);
      targetRoll = 0;
      targetPitch = 0.10 + wave * 0.72; // Smoothly pitches forward so top face shows
    } else {
      targetRoll = Math.max(-0.9, Math.min(0.9, calState.tiltX * 0.85));
      targetPitch = Math.max(-0.85, Math.min(0.85, calState.tiltY * 0.78));
    }

    calState.smoothRoll += (targetRoll - calState.smoothRoll) * 0.18;
    calState.smoothPitch += (targetPitch - calState.smoothPitch) * 0.18;

    draw3dSproutCube(c2d, cx, cy, calState.smoothRoll, calState.smoothPitch);

    // Clear animated directional arrow guide for Steps 2 & 3
    if (calState.step === 2) {
      const shift = Math.abs(Math.sin(t * 3.5)) * 7;
      const ax = 26 - shift;
      c2d.fillStyle = "#78c882";
      c2d.beginPath();
      c2d.moveTo(ax, cy);
      c2d.lineTo(ax + 14, cy - 10);
      c2d.lineTo(ax + 14, cy - 4);
      c2d.lineTo(ax + 26, cy - 4);
      c2d.lineTo(ax + 26, cy + 4);
      c2d.lineTo(ax + 14, cy + 4);
      c2d.lineTo(ax + 14, cy + 10);
      c2d.closePath();
      c2d.fill();
    } else if (calState.step === 3) {
      const shift = Math.abs(Math.sin(t * 3.5)) * 7;
      const ay = cy + 14 + shift;
      const ax = W - 34;
      c2d.fillStyle = "#78c882";
      c2d.beginPath();
      c2d.moveTo(ax, ay + 14);
      c2d.lineTo(ax - 10, ay);
      c2d.lineTo(ax - 4, ay);
      c2d.lineTo(ax - 4, ay - 14);
      c2d.lineTo(ax + 4, ay - 14);
      c2d.lineTo(ax + 4, ay);
      c2d.lineTo(ax + 10, ay);
      c2d.closePath();
      c2d.fill();
    }

    calState.rafId = requestAnimationFrame(renderCalCanvas);
  }

  function updateCalModalUi() {
    const titleEl = document.getElementById("imuCalTitle");
    const descEl = document.getElementById("imuCalDesc");
    const fillEl = document.getElementById("imuCalProgressFill");
    const statEl = document.getElementById("imuCalStatus");
    const btnDone = document.getElementById("btnImuCalDone");
    const btnCancel = document.getElementById("btnImuCalCancel");

    document.querySelectorAll("#imuCalSteps .cal-pill").forEach((el) => {
      const s = Number(el.dataset.step);
      el.classList.toggle("active", s === calState.step);
      el.classList.toggle("done", s < calState.step || (calState.step === 4 && s === 4));
    });

    if (calState.step === 1) {
      titleEl.textContent = "Step 1: Set the cube flat on your desk";
      descEl.textContent = "Place Sprout upright facing you and hold still for 1 second.";
      statEl.textContent = calState.steady ? `Hold steady... ${calState.pct}%` : "Waiting for cube to sit still...";
    } else if (calState.step === 2) {
      titleEl.textContent = "Step 2: Tilt the cube to the LEFT";
      descEl.textContent = "Tip Sprout ~45 deg to the left and hold steady until it fills.";
      statEl.textContent = calState.steady ? `Nice! Hold steady... ${calState.pct}%` : "Tilt left ~45 deg and hold...";
    } else if (calState.step === 3) {
      titleEl.textContent = "Step 3: Tilt the cube FORWARD";
      descEl.textContent = "Tip the screen forward toward the desk ~45 deg and hold steady.";
      statEl.textContent = calState.steady ? `Almost done! Hold steady... ${calState.pct}%` : "Tilt forward ~45 deg and hold...";
    } else {
      titleEl.textContent = "All set! Tilt your cube to test";
      descEl.textContent = "Watch the animated cube mirror your real Sprout cube live!";
      const tx = Math.round(calState.tiltX * 100);
      const ty = Math.round(calState.tiltY * 100);
      statEl.textContent = `Saved! Live tilt: X ${tx >= 0 ? "+" : ""}${tx}% · Y ${ty >= 0 ? "+" : ""}${ty}%`;
    }

    const barPct = calState.step === 4 ? 100 : Math.max(0, Math.min(100, calState.pct));
    fillEl.style.width = `${barPct}%`;
    statEl.classList.toggle("steady", calState.steady || calState.step === 4);
    btnDone.classList.toggle("hidden", calState.step !== 4);
    btnCancel.classList.toggle("hidden", calState.step === 4);
  }

  async function closeImuCalModal(sendCancel = true) {
    calState.open = false;
    if (calState.pollTimer) {
      clearInterval(calState.pollTimer);
      calState.pollTimer = null;
    }
    if (calState.rafId) {
      cancelAnimationFrame(calState.rafId);
      calState.rafId = 0;
    }
    document.getElementById("imuCalModal").classList.add("hidden");
    if (sendCancel && window.pywebview && window.pywebview.api) {
      await apiCall("cancel_imu_calibration");
    }
  }

  async function openImuCalModal() {
    if (!state.connection.connected) {
      showToast("Connect your modded Sprout cube first!");
      return;
    }
    if (!window.pywebview || !window.pywebview.api) return;
    const res = await window.pywebview.api.start_imu_calibration();
    if (!res || !res.ok) {
      showToast("MPU-6050 not detected yet. Check I2C wiring (SDA 27 / SCL 22)!");
      return;
    }
    calState.open = true;
    calState.step = Number(res.step || 1);
    calState.pct = Number(res.pct || 0);
    calState.steady = Boolean(res.steady);
    calState.tiltX = Number(res.tilt_x || 0) / 100.0;
    calState.tiltY = Number(res.tilt_y || 0) / 100.0;
    calState.smoothRoll = 0;
    calState.smoothPitch = 0.08;
    document.getElementById("imuCalModal").classList.remove("hidden");
    updateCalModalUi();

    if (calState.rafId) cancelAnimationFrame(calState.rafId);
    calState.rafId = requestAnimationFrame(renderCalCanvas);

    if (calState.pollTimer) clearInterval(calState.pollTimer);
    calState.pollTimer = setInterval(async () => {
      if (!calState.open || calState.pollBusy) return;
      calState.pollBusy = true;
      try {
        const p = await window.pywebview.api.poll_imu_calibration();
        if (!calState.open) return;
        if (p && p.ok) {
          const prevStep = calState.step;
          const nextStep = Number(p.step || 0);
          calState.tiltX = Number(p.tilt_x || 0) / 100.0;
          calState.tiltY = Number(p.tilt_y || 0) / 100.0;
          if (nextStep === 0 && prevStep >= 1 && prevStep <= 3) {
            await closeImuCalModal(false);
            showToast("Calibration timed out. Try again!");
            return;
          }
          if (nextStep === 0 && prevStep === 4) {
            calState.step = 4;
          } else if (nextStep >= 1) {
            calState.step = nextStep;
          }
          calState.pct = Number(p.pct || 0);
          calState.steady = Boolean(p.steady);
          if (prevStep < 4 && calState.step === 4) {
            showToast("Accelerometer calibrated! Tilt to test it live!");
          }
          updateCalModalUi();
        }
      } catch (_err) {
        // Ignore transient poll error
      } finally {
        calState.pollBusy = false;
      }
    }, 180);
  }

  document.getElementById("btnCalibrateImu").addEventListener("click", () => openImuCalModal());
  document.getElementById("btnImuCalRestart").addEventListener("click", () => openImuCalModal());
  document.getElementById("btnImuCalClose").addEventListener("click", () => closeImuCalModal(true));
  document.getElementById("btnImuCalCancel").addEventListener("click", () => closeImuCalModal(true));
  document.getElementById("btnImuCalDone").addEventListener("click", async () => {
    await closeImuCalModal(true);
    showToast("Accelerometer calibration saved!");
  });

  // Weather city
  document.getElementById("btnSetCity").addEventListener("click", async (e) => {
    const btn = e.currentTarget;
    const q = document.getElementById("inpCity").value.trim();
    const fb = document.getElementById("weatherFeedback");
    btn.disabled = true;
    fb.textContent = "Looking up location & live weather...";
    try {
      const res = await apiCall("lookup_and_set_location", q);
      if (res && res.ok) {
        fb.textContent = `Synced live weather for ${res.resolved_city}!`;
        showToast("Weather synced to Sprout!");
      } else {
        fb.textContent = (res && res.error) || "Could not find location.";
      }
    } finally {
      btn.disabled = false;
    }
  });

  document.getElementById("btnRefreshWeather").addEventListener("click", async () => {
    await apiCall("refresh_weather");
    showToast("Weather refreshed!");
  });

  // Wi-Fi scan & setup
  document.getElementById("btnScanWifi").addEventListener("click", async (e) => {
    const btn = e.currentTarget;
    const fb = document.getElementById("wifiFeedback");
    const listEl = document.getElementById("wifiScanList");
    btn.disabled = true;
    fb.textContent = "Scanning for 2.4 GHz Wi-Fi networks...";
    try {
      const res = await apiCall("scan_wifi");
      if (res && res.ok && Array.isArray(res.networks) && res.networks.length > 0) {
        const src = res.source === "cube" ? "cube" : "Windows";
        listEl.innerHTML = res.networks.map((n) => {
          const ssid = String(n.ssid || "");
          const rssi = typeof n.rssi === "number" ? `${n.rssi} dBm` : "";
          const lock = n.secure ? "Locked" : "Open";
          const band = n.band_24 ? "2.4 GHz" : "5 GHz";
          return `<button type="button" class="wifi-net-btn" data-ssid="${escapeHtml(ssid)}">
            <span>${escapeHtml(ssid)}</span>
            <span class="wifi-net-meta">
              <span class="pill-stat ${n.band_24 ? "badge-ok" : "badge-warn"}">${band}</span>
              <span>${lock}${rssi ? " · " + rssi : ""}</span>
            </span>
          </button>`;
        }).join("");
        listEl.classList.remove("hidden");
        listEl.querySelectorAll(".wifi-net-btn").forEach((nb) => {
          nb.addEventListener("click", () => {
            const chosen = nb.dataset.ssid || "";
            document.getElementById("inpSsid").value = chosen;
            listEl.classList.add("hidden");
            document.getElementById("inpWifiPass").focus();
            showToast(`Selected ${chosen}`);
          });
        });
        fb.textContent = res.source === "cube"
          ? `Found ${res.networks.length} 2.4 GHz networks from cube.`
          : `Found ${res.networks.length} networks from Windows (pick a 2.4 GHz network).`;
      } else {
        listEl.classList.add("hidden");
        listEl.innerHTML = "";
        fb.textContent = (res && res.error) || "No Wi-Fi networks found.";
      }
    } finally {
      btn.disabled = false;
    }
  });

  document.getElementById("btnSaveWifi").addEventListener("click", async (e) => {
    const btn = e.currentTarget;
    const ssid = document.getElementById("inpSsid").value.trim();
    const pass = document.getElementById("inpWifiPass").value;
    const fb = document.getElementById("wifiFeedback");
    if (!ssid) { fb.textContent = "Please enter your Wi-Fi network name."; return; }
    btn.disabled = true;
    fb.textContent = "Sending credentials & connecting cube (up to 12s)...";
    try {
      const res = await apiCall("setup_wifi", ssid, pass);
      const wr = res && res.wifi_setup_result;
      if (wr && wr.connected) {
        fb.textContent = `Connected! Cube IP: ${wr.ip} (${wr.hostname || "sprout.local"})`;
        showToast("Sprout connected to Wi-Fi!");
      } else {
        fb.textContent = "Could not connect. Check your 2.4 GHz SSID & password.";
      }
    } finally {
      btn.disabled = false;
    }
  });

  document.getElementById("btnSaveManualIp").addEventListener("click", async () => {
    const ip = document.getElementById("inpManualIp").value.trim();
    await apiCall("set_manual_ip", ip);
    showToast(ip ? `Trying ${ip}...` : "Manual IP cleared");
  });

  const wifiTxLabels = {
    max: "Max (19.5 dBm)",
    balanced: "Balanced (17 dBm)",
    low_noise: "Low-Noise (15 dBm)",
  };
  document.querySelectorAll("#wifiTxGroup button").forEach((btn) => {
    btn.addEventListener("click", async () => {
      const tx = btn.dataset.tx || "max";
      await apiCall("set_wifi_tx_power", tx);
      showToast(`Wi-Fi TX power: ${wifiTxLabels[tx] || wifiTxLabels.max}`);
    });
  });

  // Pairing & Buddy Visit events
  const closePairingBanner = async () => {
    if (activePairTarget) {
      await apiCall("cancel_pairing", activePairTarget.device_id, activePairTarget.ip, activePairTarget.usb_port);
      activePairTarget = null;
    }
    document.getElementById("pinEntryBox").classList.add("hidden");
    document.getElementById("pairFeedback").textContent = "";
    pairPickerOpen = false;
    pairBannerDismissed = true;
    renderControls();
  };
  const runScanCubes = async (openBanner = false) => {
    if (openBanner) {
      closeSettingsModal();
      closeCustomizeModal();
      pairPickerOpen = true;
      pairBannerDismissed = false;
      window.scrollTo({ top: 0, behavior: "smooth" });
    }
    renderControls();
    showToast("Scanning Wi-Fi & USB for Sprout cubes...");
    await apiCall("scan_cubes");
  };
  document.getElementById("btnScanCubes").addEventListener("click", () => runScanCubes(false));
  document.getElementById("btnScanCubesConnect").addEventListener("click", () => runScanCubes(true));
  document.getElementById("btnClosePairing").addEventListener("click", closePairingBanner);
  const connBadgeEl = document.getElementById("connBadge");
  connBadgeEl.addEventListener("click", () => runScanCubes(true));
  connBadgeEl.addEventListener("keydown", (e) => {
    if (e.key === "Enter" || e.key === " ") {
      e.preventDefault();
      runScanCubes(true);
    }
  });
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      if (calState.open) {
        closeImuCalModal(true);
      } else if (!customizeModal.classList.contains("hidden")) {
        closeCustomizeModal();
      } else if (!settingsModal.classList.contains("hidden")) {
        closeSettingsModal();
      } else if (!document.getElementById("pairingBanner").classList.contains("hidden")) {
        closePairingBanner();
      } else if (updateDrawerOpen) {
        updateDrawerOpen = false;
        updateBannerDismissed = true;
        renderControls();
      }
    }
  });

  document.getElementById("btnConfirmPin").addEventListener("click", async () => {
    if (!activePairTarget) return;
    const pin = (document.getElementById("inpPairPin").value || "").replace(/\D/g, "");
    const fb = document.getElementById("pairFeedback");
    if (pin.length !== 6) {
      fb.textContent = "Please enter all 6 digits.";
      return;
    }
    fb.textContent = "Verifying PIN...";
    const res = await apiCall(
      "confirm_pairing",
      activePairTarget.device_id,
      activePairTarget.ip,
      activePairTarget.usb_port,
      pin
    );
    const pr = res && res.pair_result;
    if (pr && pr.ok) {
      activePairTarget = null;
      pairPickerOpen = false;
      document.getElementById("pinEntryBox").classList.add("hidden");
      document.getElementById("inpPairPin").value = "";
      fb.textContent = "";
      showToast(`Paired with ${pr.name || "Sprout"}!`);
      renderControls();
    } else {
      if (pr && pr.code === "already_paired") {
        fb.textContent = "Cube is already paired. Click Reset Pairing (USB) or hold the top pad for 8 seconds.";
      } else {
        fb.textContent = (pr && pr.error) || "Incorrect PIN. Try again.";
      }
    }
  });
  document.getElementById("inpPairPin").addEventListener("keydown", (e) => {
    if (e.key === "Enter") {
      e.preventDefault();
      document.getElementById("btnConfirmPin").click();
    }
  });
  document.getElementById("btnCancelPin").addEventListener("click", async () => {
    if (activePairTarget) {
      await apiCall("cancel_pairing", activePairTarget.device_id, activePairTarget.ip, activePairTarget.usb_port);
    }
    activePairTarget = null;
    document.getElementById("pinEntryBox").classList.add("hidden");
    document.getElementById("pairFeedback").textContent = "";
  });
  document.getElementById("btnUnpairCube").addEventListener("click", async () => {
    closeSettingsModal();
    await apiCall("unpair_cube");
    pairPickerOpen = true;
    pairBannerDismissed = false;
    showToast("Cube unpaired! Ready to pair a cube.");
    renderControls();
  });

  const saveVisits = () => apiCall(
    "set_visits_settings",
    document.getElementById("chkVisitsEnabled").checked,
    document.getElementById("chkAutoVisits").checked
  );
  document.getElementById("chkVisitsEnabled").addEventListener("change", saveVisits);
  document.getElementById("chkAutoVisits").addEventListener("change", saveVisits);
  document.getElementById("btnRecallVisit").addEventListener("click", async () => {
    await apiCall("recall_visit");
    showToast("Calling Sprout back home!");
  });
  document.getElementById("btnRefreshNeighbors").addEventListener("click", async () => {
    showToast("Refreshing nearby Sprouts...");
    await apiCall("scan_cubes");
  });

  // Desktop preferences
  document.getElementById("chkWinNotify").addEventListener("change", (e) => apiCall("set_windows_notifications", e.target.checked));
  document.getElementById("chkMinTray").addEventListener("change", (e) => apiCall("set_minimize_to_tray", e.target.checked));
  document.getElementById("chkAutoUpdate").addEventListener("change", async (e) => {
    await apiCall("set_auto_update_enabled", e.target.checked);
    showToast(e.target.checked ? "Quiet GitHub auto-updates enabled" : "Manual updates only");
  });
  document.getElementById("chkAutoStart").addEventListener("change", async (e) => {
    await apiCall("set_start_with_windows", e.target.checked);
    showToast(e.target.checked ? "Will start with Windows" : "Removed from Windows startup");
  });
}

window.addEventListener("DOMContentLoaded", () => {
  wireEvents();
  document.addEventListener("visibilitychange", () => setPreviewPaused(document.hidden));
  window.addEventListener("focus", () => { if (!document.hidden) setPreviewPaused(false); });
  window.addEventListener("pageshow", () => { if (!document.hidden) setPreviewPaused(false); });
  setPreviewPaused(document.hidden);
  setInterval(() => {
    const d = state.device;
    if (d && d.timer_running && !d.timer_paused && Number(d.timer_rem) > 0) {
      d.timer_rem = Math.max(0, Number(d.timer_rem) - 1);
      if (!previewPaused && !document.hidden) {
        const rm = Math.floor(d.timer_rem / 60);
        const rs = d.timer_rem % 60;
        const el = document.getElementById("timerClock");
        if (el) el.textContent = `${String(rm).padStart(2, "0")}:${String(rs).padStart(2, "0")}`;
      }
    }
  }, 1000);
});

window.addEventListener("pywebviewready", async () => {
  const st = await apiCall("get_state");
  if (st && st.pairing && !st.pairing.paired) {
    await apiCall("scan_cubes");
  }
});
