autowatch = 1;
inlets = 1;
outlets = 1;

// State (matches the default values set by the device's loadbang cluster).
var rootNote = 0;      // 0-11, semitone offset from C
var scaleIndex = 0;    // 0=Natural Minor, 1=Phrygian Dominant, 2=Minor Pentatonic, 3=Dorian
var octaveBase = 5;    // base octave
var densityPct = 75;   // 0-100, chance a template step actually fires
var leapPct = 20;      // 0-100, chance of an accent leap (+/- a 7th scale-degree, ~an octave)
var barLenBars = 1;    // 1 or 2 bars
var gatePercent = 70;  // 0-100, note length as % of the gap to the next hit

var SCALES = [
  [0, 2, 3, 5, 7, 8, 10],  // Natural minor
  [0, 1, 4, 5, 7, 8, 10],  // Phrygian dominant (festival/"bounce" flavor)
  [0, 3, 5, 7, 10],        // Minor pentatonic
  [0, 2, 3, 5, 7, 9, 10]   // Dorian
];

// Syncopated 16th-note hit template (2 bars = 32 steps), typical of German
// bounce/big-room hook riffs: off-beat 16ths around a four-on-the-floor pulse.
var TEMPLATE = [
  1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0,
  1, 0, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0
];

var motif = [];
var stepCounter = 0;

function totalSteps() {
  return barLenBars * 16;
}

function buildMotif() {
  motif = [];
  var scl = SCALES[scaleIndex % SCALES.length];
  var deg = 0;
  var n = totalSteps();
  for (var i = 0; i < n; i++) {
    if (TEMPLATE[i % TEMPLATE.length]) {
      // Random walk across the scale, biased to stay close: keeps the hook
      // singable/repetitive instead of wandering all over the range.
      var move = Math.floor(Math.random() * 3) - 1; // -1, 0, +1
      deg += move;
      if (deg < 0) deg = 0;
      if (deg > scl.length + 3) deg = scl.length + 3;
      motif.push(deg);
    } else {
      motif.push(null);
    }
  }
}

buildMotif();

function degreeToMidi(deg) {
  var scl = SCALES[scaleIndex % SCALES.length];
  var len = scl.length;
  var oct = Math.floor(deg / len);
  var idx = ((deg % len) + len) % len;
  return 12 * (octaveBase + oct) + rootNote + scl[idx];
}

function msPerStep() {
  var bpm = 128;
  try {
    var api = new LiveAPI("live_set");
    var t = api.get("tempo");
    if (t && t[0]) bpm = t[0];
  } catch (e) {
    // Standalone Max (no Live transport) falls back to 128 BPM.
  }
  return (60000 / bpm) / 4; // ms per 16th note
}

function bang() {
  var n = totalSteps();
  var idx = stepCounter % n;
  var hit = motif[idx];
  var active = (hit !== null) && (Math.random() * 100 < densityPct);

  if (active) {
    var deg = hit;
    var accent = false;
    if (Math.random() * 100 < leapPct) {
      deg += (Math.random() < 0.5) ? 7 : -7; // ~octave leap for an energetic accent
      accent = true;
    }

    var midi = degreeToMidi(deg);
    if (midi < 0) midi = 0;
    if (midi > 127) midi = 127;

    var gapSteps = 1;
    for (var k = 1; k <= n; k++) {
      var nextHit = motif[(idx + k) % n];
      if (nextHit !== null) {
        gapSteps = k;
        break;
      }
    }

    var stepMs = msPerStep();
    var durMs = Math.max(30, gapSteps * stepMs * (gatePercent / 100));
    var vel = 96 + Math.floor(Math.random() * 24); // 96-119, energetic lead velocity
    if (accent) vel = Math.min(127, vel + 8);

    outlet(0, [midi, vel, Math.round(durMs)]);
  }

  stepCounter++;
}

function regenerate() {
  stepCounter = 0;
  buildMotif();
}

function root(v) {
  rootNote = ((Math.round(v) % 12) + 12) % 12;
}

function scale(v) {
  scaleIndex = Math.max(0, Math.min(SCALES.length - 1, Math.round(v)));
  buildMotif();
}

function octave(v) {
  octaveBase = Math.round(v);
}

function density(v) {
  densityPct = Math.max(0, Math.min(100, v));
}

function leap(v) {
  leapPct = Math.max(0, Math.min(100, v));
}

function barlen(v) {
  barLenBars = (Math.round(v) >= 2) ? 2 : 1;
  buildMotif();
}

function gate(v) {
  gatePercent = Math.max(10, Math.min(100, v));
}
