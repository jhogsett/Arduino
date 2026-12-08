#include <Wire.h>
#include <RHDatagram.h>
#include <RHReliableDatagram.h>
#include <RH_ASK.h>
#include <SPI.h> // Required by RadioHead to compile
#include <HT16K33Disp.h>

// --- Radio Setup ---
// 480 bps, RX pin 11, TX pin 12 (PTT omitted since sniffer is receive-only)
RH_ASK driver(480, 11, 12);
RHDatagram manager(driver, 254); // Address 254 is arbitrary in promiscuous mode

// --- Display Setup ---
HT16K33Disp display(0x70, 3);
#define DISPLAY_BRIGHTNESS 2

// --- Network Pair Definitions ---
struct LinkPair {
  uint8_t clientAddr;
  uint8_t serverAddr;
  const char* name;      // Full label for scrolling display
  uint32_t silentLimit;  // 0 = disable silent alert (for event-only nodes)
  uint8_t lastId;
  bool hasSeenPacket;
  uint32_t dataSent;     // Total DATA packets heard from client
  uint32_t retries;      // Repeated DATA packets with same ID
  uint32_t acksSent;     // Total ACK packets heard from server
  uint32_t lastClientMs; // Last time client transmitted
  uint32_t lastServerMs; // Last time server ACKed
};

LinkPair links[3] = {
  {3, 4, "GARAGE", 90000, 0, false, 0, 0, 0, 0, 0}, // Client 3 -> Server 4
  {5, 6, "SHED",   90000, 0, false, 0, 0, 0, 0, 0}, // Client 5 -> Server 6
  {7, 8, "DOOR",   90000, 0, false, 0, 0, 0, 0, 0}  // Client 7 -> Server 8 (set silentLimit to 0 if event-only)
};

uint32_t unknownPackets = 0;
uint8_t currentScreen = 0;
char scrollBuf[48]; // Persistent buffer for non-blocking scroll

// Scroll state tracking
bool isScrolling = false;
uint32_t scrollDoneMs = 0;
const int SHOW_DELAY_MS   = 1000; // Pause on first 12 chars before scrolling starts
const int SCROLL_DELAY_MS = 100;  // Delay per character step
const uint32_t END_HOLD_MS = 1500; // Pause after final character before next screen

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // Initialize your 3 daisy-chained 4-digit HT16K33 displays:
  byte brightness1[3] = { DISPLAY_BRIGHTNESS, DISPLAY_BRIGHTNESS, DISPLAY_BRIGHTNESS };
  display.init(brightness1);

  if (!manager.init()) {
    Serial.println(F("RH_ASK init failed!"));
    // display.show_string((char*)"RADIO FAIL  ");
    while (1);
  }

  // Accept packets addressed to ANY node ID
  driver.setPromiscuous(true);

  Serial.println(F("433.92MHz 480bps Sniffer Online"));
  Serial.println(F("MS\tLINK\tTYPE\tFROM->TO\tID\tBAD_CRC"));

  // Start screen 0 immediately
  loadScreen(currentScreen, millis());
}

void loopD() {
  if (driver.available()) {
    uint8_t buf[RH_ASK_MAX_MESSAGE_LEN];
    uint8_t len = sizeof(buf);

    if (driver.recv(buf, &len)) {
      Serial.print(millis());
      Serial.print(F(" | len="));   Serial.print(len);
      Serial.print(F(" from="));    Serial.print(driver.headerFrom());
      Serial.print(F(" to="));      Serial.print(driver.headerTo());
      Serial.print(F(" id="));      Serial.print(driver.headerId());
      Serial.print(F(" flags=0x")); Serial.print(driver.headerFlags(), HEX);
      Serial.print(F(" rxBad="));   Serial.println(driver.rxBad());
    }
  }
}

void loop_bad() {
  static uint32_t lastBad = 0;

  // 1. Report the exact instant a corrupted/failed CRC frame happens
  uint32_t curBad = driver.rxBad();
  if (curBad != lastBad) {
    Serial.print(millis());
    Serial.print(F(" | BAD_CRC count="));
    Serial.println(curBad);
    lastBad = curBad;
  }

  // 2. Dump every valid frame straight from driver.recv()
  if (driver.available()) {
    uint8_t buf[RH_ASK_MAX_MESSAGE_LEN];
    uint8_t len = sizeof(buf);
    if (driver.recv(buf, &len)) {
      Serial.print(millis());
      Serial.print(F(" | VALID len=")); Serial.print(len);
      Serial.print(F(" from=")); Serial.print(driver.headerFrom());
      Serial.print(F(" to=")); Serial.print(driver.headerTo());
      Serial.print(F(" id=")); Serial.print(driver.headerId());
      Serial.print(F(" flags=0x")); Serial.println(driver.headerFlags(), HEX);
    }
  }
}

void loop() {
  // 1. Poll for any incoming validated datagram
  if (manager.available()) {
    uint8_t buf[RH_ASK_MAX_MESSAGE_LEN];
    uint8_t len = sizeof(buf);
    uint8_t from, to, id, flags;

    if (manager.recvfrom(buf, &len, &from, &to, &id, &flags)) {
      bool isAck = (flags & RH_FLAGS_ACK);
      processPacket(from, to, id, isAck);
    }
  }

  // 2. Drive the non-blocking scroll and rotate screens upon completion
  uint32_t now = millis();
  if (isScrolling) {
    // step_scroll_string() returns true while more steps remain
    isScrolling = display.step_scroll_string(now);
    if (!isScrolling) {
      scrollDoneMs = now;
    }
  } else if (now - scrollDoneMs >= END_HOLD_MS) {
    currentScreen = (currentScreen + 1) % 4;
    loadScreen(currentScreen, now);
  }
}

void processPacket(uint8_t from, uint8_t to, uint8_t id, bool isAck) {
  uint32_t now = millis();
  int matchedIdx = -1;

  for (int i = 0; i < 3; i++) {
    if (!isAck && from == links[i].clientAddr && to == links[i].serverAddr) {
      matchedIdx = i;
      links[i].dataSent++;
      if (links[i].hasSeenPacket && id == links[i].lastId) {
        links[i].retries++;
      }
      links[i].lastId = id;
      links[i].hasSeenPacket = true;
      links[i].lastClientMs = now;
      break;
    } 
    else if (isAck && from == links[i].serverAddr && to == links[i].clientAddr) {
      matchedIdx = i;
      links[i].acksSent++;
      links[i].lastServerMs = now;
      break;
    }
  }

  if (matchedIdx == -1) {
    unknownPackets++;
  }

  Serial.print(now);
  Serial.print('\t');
  Serial.print(matchedIdx >= 0 ? links[matchedIdx].name : "UNKNOWN");
  Serial.print('\t');
  Serial.print(isAck ? F("ACK ") : F("DATA"));
  Serial.print('\t');
  Serial.print(from);
  Serial.print(F("->"));
  Serial.print(to);
  Serial.print('\t');
  Serial.print(id);
  Serial.print('\t');
  Serial.println(driver.rxBad());
}

void loadScreen(uint8_t screenIdx, uint32_t now) {
  if (screenIdx == 0) {
    // Screen 0: Overall network ACK percentage, totals, and CRC errors
    uint32_t totalData = 0;
    uint32_t totalAcks = 0;
    uint32_t totalRetries = 0;
    for (int i = 0; i < 3; i++) {
      totalData += links[i].dataSent;
      totalAcks += links[i].acksSent;
      totalRetries += links[i].retries;
    }

    float pct = (totalData > 0) ? ((float)totalAcks / totalData) * 100.0f : 0.0f;
    if (pct > 100.0f) pct = 100.0f;

    char pctStr[7];
    dtostrf(pct, 5, 1, pctStr); // Decimal point uses dedicated DP LED

    snprintf(scrollBuf, sizeof(scrollBuf),
             "Net %s%%  D-%lu R-%lu Bad-%u",
             pctStr, totalData, totalRetries, driver.rxBad());
  } 
  else {
    // Screens 1, 2, 3: Individual link stats (GARAGE, SHED, DOOR)
    LinkPair &lk = links[screenIdx - 1];

    bool clientSilent = (lk.silentLimit > 0) && (lk.lastClientMs > 0) &&
                        (now - lk.lastClientMs > lk.silentLimit);
    bool serverSilent = (lk.silentLimit > 0) && (lk.lastServerMs > 0) &&
                        (now - lk.lastServerMs > lk.silentLimit);

    if (clientSilent) {
      snprintf(scrollBuf, sizeof(scrollBuf),
               "%s Client Silent (%lus)", lk.name, (now - lk.lastClientMs) / 1000UL);
    } else if (serverSilent) {
      snprintf(scrollBuf, sizeof(scrollBuf),
               "%s Server Silent (%lus)", lk.name, (now - lk.lastServerMs) / 1000UL);
    } else {
      float pct = (lk.dataSent > 0) ? ((float)lk.acksSent / lk.dataSent) * 100.0f : 0.0f;
      if (pct > 100.0f) pct = 100.0f;

      char pctStr[7];
      dtostrf(pct, 5, 1, pctStr);

      snprintf(scrollBuf, sizeof(scrollBuf),
               "%s %s%%  D-%lu A-%lu R-%lu",
               lk.name, pctStr, lk.dataSent, lk.acksSent, lk.retries);
    }
  }

  // Begin non-blocking scroll; returns >0 if string exceeds 12 visible chars
  int steps = display.begin_scroll_string(scrollBuf, SHOW_DELAY_MS, SCROLL_DELAY_MS);
  isScrolling = (steps > 0);
  if (!isScrolling) {
    scrollDoneMs = now;
  }

  Serial.print(F("[DISP] "));
  Serial.println(scrollBuf);
}

