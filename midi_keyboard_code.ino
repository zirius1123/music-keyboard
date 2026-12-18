/*
  MIDI Keyboard - Waveshare ESP32-S3-Zero

  Pin map taken from CAD/midi keyboard.kicad_pcb:
    GP1..GP5   TOUCH1..TOUCH5   capacitive pads  -> notes
    GP6        ENC1_A           RV1 rotary pot
    GP7        ENC1_B           RV2 slider pot
    GP8        ENC1_C           RV3 slider pot
    GP9..GP11  COLUMN1..3       switch matrix columns
    GP44/GP43  ROW1/ROW2        switch matrix rows (the RX/TX pads)
    GP12       LED1             3x SK6812MINI-E, daisy chained

  Matrix wiring is COLUMN -> switch -> diode anode -> cathode -> ROW,
  so columns are driven HIGH and the rows are read with pulldowns.

  Arduino IDE settings:
    Board      : "Waveshare ESP32-S3-Zero" (or any ESP32S3 Dev Module)
    USB Mode   : "USB-OTG (TinyUSB)"      <-- required for USB MIDI
    USB CDC On Boot : Enabled              (so Serial still works)

  Libraries: Adafruit TinyUSB, MIDI Library (FortySevenEffects),
             Adafruit NeoPixel
*/

#include <Adafruit_TinyUSB.h>
#include <MIDI.h>
#include <Adafruit_NeoPixel.h>

// ===================== PINS =====================
const int TOUCH_PINS[5] = {1, 2, 3, 4, 5};
const int COLS[3]       = {9, 10, 11};
const int ROWS[2]       = {44, 43};

#define POT_ROTARY   6
#define POT_SLIDER_A 7
#define POT_SLIDER_B 8

#define LED_PIN   12
#define NUM_LEDS  3
// ================================================

// Notes the five pads play: C, C#, D, D#, F#  (middle octave)
const uint8_t NOTES[5] = {60, 61, 62, 63, 66};
const uint8_t MIDI_CHANNEL = 1;
const uint8_t VELOCITY     = 100;

Adafruit_USBD_MIDI usb_midi;
MIDI_CREATE_INSTANCE(Adafruit_USBD_MIDI, usb_midi, MIDI);

Adafruit_NeoPixel leds(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// ---- touch ----
uint32_t touchBaseline[5] = {0};
const float TOUCH_FACTOR  = 1.25;   // fires at 25% above the resting reading
bool noteOn[5] = {false};

// ---- matrix ----
const unsigned long DEBOUNCE_MS = 30;
bool rawPrev[2][3]  = {};
bool swStable[2][3] = {};
unsigned long lastFlip[2][3] = {};
uint8_t patch = 0;

// ---- pots ----
int lastVolume = -1, lastMod = -1, lastBend = -99999;

// ================= TOUCH =================

void calibrateTouch() {
  for (int i = 0; i < 5; i++) {
    uint32_t sum = 0;
    for (int n = 0; n < 16; n++) {
      sum += touchRead(TOUCH_PINS[i]);
      delay(5);
    }
    touchBaseline[i] = sum / 16;
    Serial.printf("pad %d baseline %lu\n", i + 1, (unsigned long)touchBaseline[i]);
  }
}

void scanTouch() {
  for (int i = 0; i < 5; i++) {
    uint32_t v = touchRead(TOUCH_PINS[i]);
    bool down = v > (uint32_t)(touchBaseline[i] * TOUCH_FACTOR);

    if (down && !noteOn[i]) {
      MIDI.sendNoteOn(NOTES[i], VELOCITY, MIDI_CHANNEL);
      noteOn[i] = true;
      Serial.printf("note on  %d\n", NOTES[i]);
    } else if (!down && noteOn[i]) {
      MIDI.sendNoteOff(NOTES[i], 0, MIDI_CHANNEL);
      noteOn[i] = false;
      Serial.printf("note off %d\n", NOTES[i]);
    }
  }
}

// ================= SWITCH MATRIX =================

void onSwitch(int r, int c) {
  patch = r * 3 + c;                       // 6 switches -> patches 0..5
  MIDI.sendProgramChange(patch, MIDI_CHANNEL);
  Serial.printf("patch %d\n", patch);
}

void scanMatrix() {
  bool now[2][3] = {};

  for (int c = 0; c < 3; c++) {
    digitalWrite(COLS[c], HIGH);
    delayMicroseconds(20);
    for (int r = 0; r < 2; r++) now[r][c] = digitalRead(ROWS[r]);
    digitalWrite(COLS[c], LOW);
  }

  unsigned long t = millis();
  for (int r = 0; r < 2; r++) {
    for (int c = 0; c < 3; c++) {
      if (now[r][c] != rawPrev[r][c]) {
        rawPrev[r][c]  = now[r][c];
        lastFlip[r][c] = t;
      }
      if (t - lastFlip[r][c] >= DEBOUNCE_MS && swStable[r][c] != now[r][c]) {
        swStable[r][c] = now[r][c];
        if (swStable[r][c]) onSwitch(r, c);
      }
    }
  }
}

// ================= POTS =================

int readPotAvg(int pin) {
  long sum = 0;
  for (int i = 0; i < 8; i++) sum += analogRead(pin);
  return sum / 8;
}

void scanPots() {
  // Slider A -> channel volume (CC7)
  int vol = readPotAvg(POT_SLIDER_A) >> 5;          // 0..4095 -> 0..127
  if (vol > 127) vol = 127;
  if (abs(vol - lastVolume) > 1) {
    lastVolume = vol;
    MIDI.sendControlChange(7, vol, MIDI_CHANNEL);
  }

  // Rotary -> modulation (CC1)
  int mod = readPotAvg(POT_ROTARY) >> 5;
  if (mod > 127) mod = 127;
  if (abs(mod - lastMod) > 1) {
    lastMod = mod;
    MIDI.sendControlChange(1, mod, MIDI_CHANNEL);
  }

  // Slider B -> pitch bend, centre of travel = no bend
  int raw  = readPotAvg(POT_SLIDER_B);
  int bend = map(raw, 0, 4095, -8192, 8191);
  if (abs(bend - lastBend) > 100) {
    lastBend = bend;
    MIDI.sendPitchBend(bend, MIDI_CHANNEL);
  }
}

// ================= LEDS =================

void updateLeds() {
  bool anyNote = false;
  for (int i = 0; i < 5; i++) if (noteOn[i]) anyNote = true;

  // LED 0: lights while a pad is held
  leds.setPixelColor(0, anyNote ? leds.Color(0, 255, 80) : 0);

  // LED 1: colour shows which patch is selected
  const uint8_t HUE[6][3] = {
    {255,0,0}, {255,120,0}, {255,255,0},
    {0,255,0}, {0,120,255}, {180,0,255}
  };
  leds.setPixelColor(1, leds.Color(HUE[patch][0], HUE[patch][1], HUE[patch][2]));

  // LED 2: brightness tracks the volume slider
  int v = (lastVolume < 0) ? 0 : lastVolume * 2;
  leds.setPixelColor(2, leds.Color(v, v, v));

  leds.show();
}

// ================= SETUP / LOOP =================

void setup() {
  Serial.begin(115200);

  for (int c = 0; c < 3; c++) {
    pinMode(COLS[c], OUTPUT);
    digitalWrite(COLS[c], LOW);
  }
  for (int r = 0; r < 2; r++) pinMode(ROWS[r], INPUT_PULLDOWN);

  analogReadResolution(12);

  leds.begin();
  leds.setBrightness(60);
  leds.clear();
  leds.show();

  usb_midi.setStringDescriptor("Music Keyboard");
  MIDI.begin(MIDI_CHANNEL_OMNI);

  unsigned long t0 = millis();
  while (!TinyUSBDevice.mounted() && millis() - t0 < 3000) delay(10);

  calibrateTouch();
  Serial.println("ready");
}

void loop() {
  MIDI.read();        // keeps the MIDI stack serviced

  scanTouch();
  scanMatrix();
  scanPots();
  updateLeds();

  delay(5);
}
