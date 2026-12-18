#include <Arduino.h>
#include <NimBLEDevice.h>
#include <math.h>

// Synthetic test instrument; never a measurement of a human subject.
NimBLECharacteristic *measurement;
NimBLEServer *server;
enum Mode { MANUAL, EXERCISE, SEATED };
Mode mode = MANUAL;
float hr = 76, resting = 76, cadence = 0, manual = 76;
bool mute = false;
uint32_t last = 0;
String line;
class Callbacks : public NimBLEServerCallbacks {
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    NimBLEDevice::startAdvertising();
  }
};
void help() {
  Serial.println("manual 76 | exercise | seated | cadence 90 | rest 76 | mute | resume | drop | status | help");
}
void command(String s) {
  s.trim(); s.toLowerCase();
  int split = s.indexOf(' ');
  String key = split < 0 ? s : s.substring(0,split);
  String arg = split < 0 ? "" : s.substring(split+1);
  char *end; float n = strtof(arg.c_str(), &end);
  bool valid = arg.length() && *end == 0 && isfinite(n);
  if (key == "manual" && valid && n >= 20 && n <= 240) { mode=MANUAL; manual=n; hr=n; }
  else if (s == "exercise") mode=EXERCISE;
  else if (s == "seated") mode=SEATED;
  else if (key == "cadence" && valid && n>=0 && n<=200) cadence=n;
  else if (key == "rest" && valid && n>=40 && n<=120) resting=n;
  else if (s == "mute") mute=true;
  else if (s == "resume") mute=false;
  else if (s == "drop") { for (auto handle : server->getPeerDevices()) server->disconnect(handle); }
  else if (s == "help") { help(); return; }
  else if (s != "status") { Serial.println("Invalid command or range"); return; }
  Serial.printf("mode=%d HR=%.1f cadence=%.0f rest=%.0f mute=%d\n",mode,hr,cadence,resting,mute);
}
void setup() {
  Serial.begin(115200);
  NimBLEDevice::init("FFT HR Simulator");
  server=NimBLEDevice::createServer();
  server->setCallbacks(new Callbacks());
  auto service=server->createService("180D");
  measurement=service->createCharacteristic("2A37",NIMBLE_PROPERTY::NOTIFY);
  uint8_t initial[]={0x06,76}; measurement->setValue(initial,sizeof(initial));
  auto location=service->createCharacteristic("2A38",NIMBLE_PROPERTY::READ);
  uint8_t chest=1; location->setValue(&chest,1);
  service->start();
  auto battery=server->createService("180F");
  auto level=battery->createCharacteristic("2A19",NIMBLE_PROPERTY::READ);
  uint8_t percent=100; level->setValue(&percent,1); battery->start();
  auto adv=NimBLEDevice::getAdvertising();
  adv->setName("FFT HR Simulator"); adv->addServiceUUID("180D");
  adv->enableScanResponse(true); adv->start();
  last=millis(); help();
}
void loop() {
  while(Serial.available()) {
    char c=Serial.read();
    if(c=='\n'||c=='\r') { if(line.length()) command(line); line=""; }
    else if(line.length()<100) line+=c;
  }
  uint32_t now=millis();
  if(now-last>=1000) {
    float dt=(now-last)/1000.0f; last=now;
    // First-order response, slower recovery; illustrative, not clinically calibrated.
    float target=resting+cadence*(mode==SEATED?0.32f:0.65f);
    target=fminf(target,190);
    if(mode==MANUAL) hr=manual;
    else hr+=(target-hr)*(1-expf(-dt/(target>hr?45.0f:65.0f)));
    uint8_t bpm=(uint8_t)lroundf(hr);
    // Flags: uint8 BPM, sensor contact supported and detected, no RR or energy.
    uint8_t packet[]={0x06,bpm};
    measurement->setValue(packet,sizeof(packet));
    if(!mute && server->getConnectedCount()) measurement->notify();
    Serial.printf("HR=%u bpm cadence=%.0f steps/min connected=%u\n",bpm,cadence,(unsigned)server->getConnectedCount());
  }
  delay(5);
}
