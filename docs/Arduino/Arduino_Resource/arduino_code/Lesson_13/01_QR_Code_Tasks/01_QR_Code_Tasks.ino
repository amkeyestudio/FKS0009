// QR code expression cards: scan a QR code and the 8×16 dot matrix shows a matching kaomoji
// Six cards: HAPPY / LOVE / SAD / SPEECHLESS / WINK show a still face, PARTY plays a celebration animation
// Wiring: dot matrix CLK=9 DIN=8; vision module RX=18 TX=17 (same as earlier lessons, common ground)

#include "AiCam.h"  // Vision module driver

// ===== Pins =====
#define CLK_Pin 9   // Dot matrix clock, connect to module CLK
#define DIN_Pin 8   // Dot matrix data, connect to module DIN
#define CAM_RX  18  // Development board RX pin, connect to module TX
#define CAM_TX  17  // Development board TX pin, connect to module RX

// ===== Animation parameters =====
#define BLINK_MS       120  // Blank frame of the celebration animation
#define PARTY_FRAME_MS 280  // Duration of each celebration frame
#define DEBUG_OUT        1  // 1 prints scanned QR codes, 0 turns it off

// ===== Expression numbers =====
// One number per bitmap; showFace uses the number to avoid redundant display writes
#define FACE_HAPPY_ID       0
#define FACE_LOVE_ID        1
#define FACE_SAD_ID         2
#define FACE_SPEECHLESS_ID  3
#define FACE_WINK_ID        4
#define FACE_LAUGH_ID       5  // Used by the PARTY animation only
#define FACE_BLANK_ID       6  // Blank frame, used by the PARTY animation only
#define FACE_COUNT          7  // Total expressions

// ===== Expression bitmaps =====
// Column format: 16 bytes for 16 columns, 8 bits per byte for 8 rows, bit0 is the top row
const unsigned char FACE_HAPPY[16] = {
  0x00, 0x00, 0x04, 0x02, 0x04, 0x20, 0x40, 0x40,
  0x40, 0x40, 0x20, 0x04, 0x02, 0x04, 0x00, 0x00
};  // Happy ^_^
const unsigned char FACE_LOVE[16] = {
  0x00, 0x00, 0x06, 0x0C, 0x06, 0x20, 0x40, 0x40,
  0x40, 0x40, 0x20, 0x06, 0x0C, 0x06, 0x00, 0x00
};  // Heart eyes ♥_♥
const unsigned char FACE_SAD[16] = {
  0x00, 0x00, 0x04, 0x1C, 0x04, 0x40, 0x20, 0x20,
  0x20, 0x20, 0x40, 0x04, 0x1C, 0x04, 0x00, 0x00
};  // Sad T_T
const unsigned char FACE_SPEECHLESS[16] = {
  0x00, 0x00, 0x04, 0x04, 0x04, 0x00, 0x40, 0x40,
  0x40, 0x40, 0x00, 0x04, 0x04, 0x04, 0x00, 0x00
};  // Speechless -_-
const unsigned char FACE_WINK[16] = {
  0x00, 0x00, 0x0A, 0x04, 0x00, 0x20, 0x40, 0x40,
  0x40, 0x40, 0x20, 0x04, 0x04, 0x04, 0x00, 0x00
};  // Wink >_~
const unsigned char FACE_LAUGH[16] = {
  0x00, 0x00, 0x04, 0x02, 0x04, 0x00, 0x40, 0xA0,
  0xA0, 0x40, 0x00, 0x04, 0x02, 0x04, 0x00, 0x00
};  // Laugh ^o^, used by the PARTY animation
const unsigned char FACE_BLANK[16] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};  // Blank, used by the PARTY animation

// Number -> bitmap pointer table, showFace looks up the bitmap by number
const unsigned char* FACE_TABLE[FACE_COUNT] = {
  FACE_HAPPY, FACE_LOVE, FACE_SAD, FACE_SPEECHLESS,
  FACE_WINK, FACE_LAUGH, FACE_BLANK
};

// QR code text -> expression number, five still expression cards
struct QrFace {
  const char *text;  // QR code text, compared in uppercase
  int faceId;        // Matching expression number
};
const QrFace QR_MAP[] = {
  {"HAPPY",      FACE_HAPPY_ID},
  {"LOVE",       FACE_LOVE_ID},
  {"SAD",        FACE_SAD_ID},
  {"SPEECHLESS", FACE_SPEECHLESS_ID},
  {"WINK",       FACE_WINK_ID}
};

AiCam aiCam(CAM_RX, CAM_TX);  // Vision module instance

// ===== Runtime state =====
String lastQr = "";             // Last card: only a different card triggers, face stays until then
int curFace = -1;               // Current expression number, -1 means not shown

// Animation sequence: used by PARTY
int   animSeq[8];               // Frame sequence, stores expression numbers
unsigned long animDur[8];       // Duration of each frame
int   animLen = 0;              // Frame count, 0 means a still display
int   animStep = 0;             // Current frame index
bool  animOnce = false;         // true plays one round and stops, false loops
unsigned long animStartMs = 0;  // Start time of the current frame

// ===== Function declarations =====
void showFace(int faceId);
void onCard(String qr);
void startAnim(const int seq[], const unsigned long dur[], int len, bool once);
void tickAnim();
void matrix_display(unsigned char matrix_value[]);
void IIC_start();
void IIC_send(unsigned char send_data);
void IIC_end();

void setup() {
#if DEBUG_OUT
  Serial.begin(115200);  // Debug serial port
#endif

  // Pull both lines HIGH to set the bus idle
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);

  // Show happy as the initial expression, held still
  showFace(FACE_HAPPY_ID);

  // Vision module: start and switch to QR code mode
  aiCam.begin();          // Open Serial2 and bind pins
  aiCam.setMode("qr");    // Send MODE:QR
  delay(1000);            // Wait for mode switch to finish, avoid stray data
}

void loop() {
  aiCam.readSerial();             // Read the serial port and update the buffer

  String qr = aiCam.getQrCode();  // Current QR code content, empty means no card

#if DEBUG_OUT
  // Print once when content changes
  static String lastPrinted = "";
  if (qr.length() > 0 && qr != lastPrinted) {
    lastPrinted = qr;
    Serial.print("QR code scanned: ");
    Serial.println(qr);
  }
#endif

  // Respond only to a new card; no card or the same card keeps the current face
  if (qr.length() > 0 && qr != lastQr) {
    lastQr = qr;    // Record this card to avoid repeated triggering
    onCard(qr);     // Show a face or start an animation
  }

  tickAnim();  // Advance the animation without blocking
}

// Scanned a new card: show a face or start an animation
void onCard(String qr) {
  String key = qr;
  key.trim();        // Remove leading and trailing whitespace
  key.toUpperCase(); // Uppercase makes the QR text case-insensitive

  // PARTY card plays the celebration animation, looping
  if (key == "PARTY") {
    // Happy -> laugh -> love -> happy -> blank -> happy, looping
    int seq[] = {FACE_HAPPY_ID, FACE_LAUGH_ID, FACE_LOVE_ID,
                 FACE_HAPPY_ID, FACE_BLANK_ID, FACE_HAPPY_ID};
    unsigned long dur[] = {PARTY_FRAME_MS, PARTY_FRAME_MS, PARTY_FRAME_MS,
                           PARTY_FRAME_MS, BLINK_MS, PARTY_FRAME_MS};
    startAnim(seq, dur, 6, false);
    return;
  }

  // Five expression cards: look up and show the still face
  for (int i = 0; i < (int)(sizeof(QR_MAP) / sizeof(QR_MAP[0])); i++) {
    if (key == QR_MAP[i].text) {
      animLen = 0;    // Still display, stop any running animation
      showFace(QR_MAP[i].faceId);
      return;
    }
  }

  // Unlisted content is ignored, keeping the current face
}

// Start an animation: seq is expression numbers, dur is per-frame durations
// once=true plays one round and stops at the last frame, false loops
void startAnim(const int seq[], const unsigned long dur[], int len, bool once) {
  for (int i = 0; i < len && i < 8; i++) {
    animSeq[i] = seq[i];       // Copy the frame number
    animDur[i] = dur[i];       // Copy the frame duration
  }
  animLen = len;               // Record the frame count
  animOnce = once;             // Record the play mode
  animStep = 0;                // Start at the first frame
  animStartMs = millis();      // Record the start time
  showFace(animSeq[0]);        // Show the first frame immediately
}

// Advance the animation without blocking: switch frames when due, no delay in the main loop
void tickAnim() {
  if (animLen == 0) return;  // Still display, nothing to advance

  unsigned long now = millis();
  if (now - animStartMs < animDur[animStep]) return;  // Current frame not due yet

  animStartMs = now;  // Update the start time

  if (animStep < animLen - 1) {
    animStep++;                 // Move to the next frame
  } else if (animOnce) {
    animLen = 0;                // One round only, stop at the last frame
    return;
  } else {
    animStep = 0;               // Loop back to the first frame
  }
  showFace(animSeq[animStep]);
}

// Show one expression frame; skip if unchanged, software I2C is slow so avoid redundant writes
void showFace(int faceId) {
  if (faceId == curFace) return;  // Expression unchanged
  curFace = faceId;               // Record the current expression
  matrix_display((unsigned char*)FACE_TABLE[faceId]);
}

// Write the 16-byte bitmap into the dot matrix display buffer
// Sequence: write data command -> start address -> send 16 bytes -> turn display on
void matrix_display(unsigned char matrix_value[]) {
  IIC_start();
  IIC_send(0x40);  // Write data mode, auto-increment address
  IIC_end();

  IIC_start();
  IIC_send(0xC0);  // Start address 0
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);  // Write 16 columns consecutively
  }
  IIC_end();

  IIC_start();
  IIC_send(0x8A);  // Display on
  IIC_end();
}

// Start condition: falling edge of DIN while CLK is HIGH
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

// Send one byte, LSB first: set data while CLK is LOW, sample on rising edge
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);  // Pull clock LOW to prepare data
    delayMicroseconds(3);
    if (send_data & 0x01) {      // Send bit by bit starting from bit0
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);
    digitalWrite(CLK_Pin, HIGH); // Pull clock HIGH for the module to sample
    delayMicroseconds(3);
    send_data = send_data >> 1;  // Shift right to get the next bit
  }
}

// Stop condition: rising edge of DIN while CLK is HIGH
void IIC_end() {
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
}
