#include <M5Unified.h>
#include <NimBLEDevice.h>

static NimBLEUUID hrSvc((uint16_t)0x180D), hrChr((uint16_t)0x2A37);
static NimBLEAddress hrAddr;
static volatile bool found = false;
static bool everConnected = false;
static NimBLEClient* cl = nullptr;
volatile int bpm = 0;
volatile uint32_t lastRx = 0;

const int LO = 50, HI = 150;          // limits
const uint32_t DEBOUNCE = 5000;       // ms out of range before alerting
const uint32_t STALE = 5000;          // ms without data = signal loss

class CB : public NimBLEAdvertisedDeviceCallbacks {
  void onResult(NimBLEAdvertisedDevice* d) override {
    if (d->isAdvertisingService(hrSvc)) {
      if (found) return;
      hrAddr = d->getAddress();
      found = true;
      NimBLEDevice::getScan()->stop();
    }
  }
};

void onHR(NimBLERemoteCharacteristic*, uint8_t* d, size_t n, bool) {
  if (n < 2) return;
  if (d[0] & 1) { if (n < 3) return; bpm = d[1] | (d[2] << 8); }
  else bpm = d[1];
  lastRx = millis();
}

bool connectHR() {
  cl = NimBLEDevice::createClient();
  if (cl->connect(hrAddr)) {
    auto* s = cl->getService(hrSvc);
    auto* c = s ? s->getCharacteristic(hrChr) : nullptr;
    if (c && c->subscribe(true, onHR)) {
      lastRx = millis();                // don't count the wait for the first notification as stale
      everConnected = true;
      return true;
    }
  }
  NimBLEDevice::deleteClient(cl);       // also disconnects if connect worked but subscribe didn't
  cl = nullptr;
  return false;
}

void draw(const char* msg, uint16_t col) {
  M5.Display.fillScreen(col);
  M5.Display.setTextColor(WHITE, col);
  M5.Display.setTextSize(2);
  M5.Display.setCursor(10, 10);  M5.Display.print(msg);
  M5.Display.setTextSize(9);
  M5.Display.setCursor(40, 90);
  if (bpm > 0) M5.Display.printf("%3d", bpm);
}

void setup() {
  M5.begin(M5.config());
  NimBLEDevice::init("");
  auto* sc = NimBLEDevice::getScan();
  sc->setAdvertisedDeviceCallbacks(new CB());
  sc->setActiveScan(true);
}

void loop() {
  M5.update();
  static uint32_t badSince = 0, lastDraw = 0;

  if (!cl || !cl->isConnected()) {
    if (cl) { NimBLEDevice::deleteClient(cl); cl = nullptr; }
    bpm = 0; draw("NO SIGNAL - scanning", RED);
    if (everConnected) { M5.Speaker.tone(2000, 200); M5.Power.setVibration(255); }
    else M5.Power.setVibration(0);
    found = false;
    NimBLEDevice::getScan()->start(2, false);  // short scan so the lost-signal beep repeats
    if (found) connectHR();
    return;
  }

  uint32_t now = millis();
  bool stale = now - lastRx > STALE;
  bool oor = !stale && (bpm < LO || bpm > HI);
  if (oor) { if (!badSince) badSince = now; } else badSince = 0;
  bool alarm = stale || (badSince && now - badSince > DEBOUNCE);

  if (now - lastDraw > 250) {
    lastDraw = now;
    draw(stale ? "NO DATA" : alarm ? "OUT OF RANGE" : "OK",
         alarm ? RED : DARKGREEN);
    if (alarm) { M5.Speaker.tone(2000, 200); M5.Power.setVibration(255); }
    else M5.Power.setVibration(0);
  }
}
