#include <LiquidCrystal.h>
#include <LedControl.h>

// --- PIN DEFINITIONS ---
const int BUZZER_PIN = 8;
const int TRIG_PIN   = 2;
const int ECHO_PIN   = 3;

// 16-Pin Parallel LCD Pins (RS, E, D4, D5, D6, D7)
LiquidCrystal lcd(22, 23, 24, 25, 26, 27);

// MAX7219 Matrix Pins (DIN, CLK, CS, Number of Devices)
LedControl lc = LedControl(11, 12, 10, 1);

// --- DISTANCE SETTINGS ---
const int MIN_DISTANCE_CM = 2;              // Ignore 0cm ultrasonic echo glitches
const int TRIGGER_DISTANCE_CM = 15;         // ~6 inches max range

// --- NOTE FREQUENCIES (Hz) ---
#define NOTE_D4  294
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_E5  659
#define NOTE_G5  784
#define NOTE_A5  880
#define NOTE_C6  1047
#define NOTE_D6  1175
#define REST     0

// =========================================================================
// SONG 1: "I WANT A HIPPOPOTAMUS FOR CHRISTMAS" (TITLE LINE ONLY - NICE LIST)
// =========================================================================
const float HIPPO_TEMPO_SCALE = 1.35;

const int hippoMelody[] = {
  // "I want a hip-po-pot-a-mus for Christ-mas"
  NOTE_G5, NOTE_C6, NOTE_C6, NOTE_G5, NOTE_G5, NOTE_A5, NOTE_A5, NOTE_E5, NOTE_E5, NOTE_G5
};

const int hippoLengthsMs[] = {
  124, 186, 124, 186, 124, 186, 124, 186, 124, 496
};
const int HIPPO_NOTE_COUNT = sizeof(hippoMelody) / sizeof(hippoMelody[0]);

// =========================================================================
// SONG 2: "YOU'RE A MEAN ONE, MR. GRINCH" (TITLE LINE ONLY - NAUGHTY LIST)
// =========================================================================
const float GRINCH_TEMPO_SCALE = 0.4;

const int grinchMelody[] = {
  // "You're a mean one, Mr. Grinch"
  NOTE_F4, NOTE_G4, NOTE_A4, NOTE_D4
};

const int grinchLengthsMs[] = {
  480, 480, 480, 1440
};
const int GRINCH_NOTE_COUNT = sizeof(grinchMelody) / sizeof(grinchMelody[0]);

// =========================================================================
// 8x8 MATRIX REACTION BITMAPS (NICE = PULSING HEART, NAUGHTY = FLASHING X)
// =========================================================================
const byte HEART_LARGE[8] = {
  B01100110,
  B11111111,
  B11111111,
  B11111111,
  B01111110,
  B00111100,
  B00011000,
  B00000000
};

const byte HEART_SMALL[8] = {
  B00000000,
  B00100100,
  B01111110,
  B01111110,
  B00111100,
  B00011000,
  B00000000,
  B00000000
};

const byte NAUGHTY_X[8] = {
  B11000011,
  B11100111,
  B01111110,
  B00111100,
  B00111100,
  B01111110,
  B11100111,
  B11000011
};

// --- STATE VARIABLES ---
bool isPlaying = false;
int activeSong = 0; // 0 = Hippo song (Nice), 1 = Grinch song (Naughty)
int currentNote = 0;
unsigned long prevNoteMillis = 0;
unsigned long noteInterval = 0;

// Ultrasonic Proximity state
int closeHits = 0;
unsigned long prevPingMillis = 0;

// Matrix Reaction Animation state
bool animFrameToggle = true;
unsigned long prevAnimMillis = 0;

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);

  // Seed random generator from unconnected analog pin A0
  randomSeed(analogRead(A0));

  lcd.begin(16, 2);

  lc.shutdown(0, false);
  lc.setIntensity(0, 2);
  lc.clearDisplay(0);

  // Startup sequence: display "Initializing...", play beep-beep, then go to ready screen
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Initializing...");
  delay(400);

  tone(BUZZER_PIN, NOTE_A5, 110);
  delay(170);
  tone(BUZZER_PIN, NOTE_D6, 130);
  delay(450);
  noTone(BUZZER_PIN);

  showPromptScreen();
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. Update 8x8 Matrix reaction animation while a verdict is playing
  updateMatrixReaction(currentMillis);

  // 2. When idle, ping every 25ms; trigger immediately after 2 close readings (50ms)
  if (!isPlaying) {
    if (currentMillis - prevPingMillis >= 25) {
      prevPingMillis = currentMillis;
      int dist = readDistanceCm();

      if (dist >= MIN_DISTANCE_CM && dist <= TRIGGER_DISTANCE_CM) {
        closeHits++;
        if (closeHits >= 2) {
          closeHits = 0;
          bool isNice = (random(2) == 0);
          showVerdictScreen(isNice);
          startSong(isNice ? 0 : 1);
        }
      } else {
        closeHits = 0;
      }
    }
  }

  // 3. Play active song
  if (isPlaying) {
    updateMusic(currentMillis);
  }
}

int readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // 6000 us timeout (~100 cm max) keeps loop fast and non-blocking
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 6000);
  if (duration == 0) {
    return 999; // Nothing within ~3 feet
  }
  return (int)(duration * 0.034 / 2);
}

void drawBitmap(const byte pattern[8]) {
  for (int row = 0; row < 8; row++) {
    lc.setRow(0, row, pattern[row]);
  }
}

void startSong(int songId) {
  activeSong = songId;
  isPlaying = true;
  currentNote = 0;
  noteInterval = 15;
  prevNoteMillis = millis();
  animFrameToggle = true;
  prevAnimMillis = prevNoteMillis;

  // Draw initial reaction frame immediately
  if (activeSong == 0) {
    drawBitmap(HEART_LARGE);
  } else {
    drawBitmap(NAUGHTY_X);
  }
}

void updateMatrixReaction(unsigned long currentMillis) {
  if (!isPlaying) {
    return;
  }

  if (activeSong == 0) {
    // NICE LIST: Pulse between large heart and small heart every 280ms
    if (currentMillis - prevAnimMillis >= 280) {
      prevAnimMillis = currentMillis;
      animFrameToggle = !animFrameToggle;
      drawBitmap(animFrameToggle ? HEART_LARGE : HEART_SMALL);
    }
  } else {
    // NAUGHTY LIST: Flash X on and off every 200ms
    if (currentMillis - prevAnimMillis >= 200) {
      prevAnimMillis = currentMillis;
      animFrameToggle = !animFrameToggle;
      if (animFrameToggle) {
        drawBitmap(NAUGHTY_X);
      } else {
        lc.clearDisplay(0);
      }
    }
  }
}

void showPromptScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Naughty or Nice?");
  lcd.setCursor(0, 1);
  lcd.print("Wave Hand Close");
}

void showVerdictScreen(bool isNice) {
  lcd.clear();
  if (isNice) {
    lcd.setCursor(3, 0);
    lcd.print("NICE LIST!");
    lcd.setCursor(0, 1);
    lcd.print("Merry Christmas!");
  } else {
    lcd.setCursor(2, 0);
    lcd.print("NAUGHTY LIST!");
    lcd.setCursor(0, 1);
    lcd.print("You're A Mean 1!");
  }
}

void updateMusic(unsigned long currentMillis) {
  int totalNotes = (activeSong == 0) ? HIPPO_NOTE_COUNT : GRINCH_NOTE_COUNT;

  if (currentMillis - prevNoteMillis >= noteInterval) {
    prevNoteMillis = currentMillis;

    if (currentNote < totalNotes) {
      int freq;
      int duration;

      if (activeSong == 0) {
        freq = hippoMelody[currentNote];
        duration = (int)(hippoLengthsMs[currentNote] * HIPPO_TEMPO_SCALE);
      } else {
        freq = grinchMelody[currentNote];
        duration = (int)(grinchLengthsMs[currentNote] * GRINCH_TEMPO_SCALE);
      }

      if (freq != REST) {
        tone(BUZZER_PIN, freq, duration * 0.85);
      } else {
        noTone(BUZZER_PIN);
      }

      noteInterval = duration;
      currentNote++;
    } else {
      noTone(BUZZER_PIN);
      isPlaying = false;
      closeHits = 0;
      lc.clearDisplay(0);
      showPromptScreen();
    }
  }
}
