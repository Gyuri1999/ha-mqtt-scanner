// =====================================================================
//  NODE B  (ESP32-C6 #2) — Κόμβος εκτελεστών + Gateway προς MQTT
// =====================================================================
//
//  ΤΙ ΚΑΝΕΙ ΑΥΤΟΣ Ο ΚΟΜΒΟΣ
//  -----------------------
//  1. Λαμβάνει δεδομένα από το Node A με ΔΥΟ πρωτόκολλα:
//
//     Από LoRa:
//       • νερό        -> publish στο MQTT
//       • κουμπί      -> ανάβει/σβήνει το LED_LORA + publish στο MQTT
//
//     Από Zigbee:
//       • φλόγα       -> ανάβει LED/buzzer alarm + publish στο MQTT
//       • κουμπί      -> ανάβει/σβήνει το LED_ZB + publish στο MQTT
//       • ποτενσιόμ.  -> αλλάζει χρώμα το RGB + publish στο MQTT
//
//  2. Στέλνει ΟΛΑ στον MQTT broker μέσω WiFi. Κάθε μήνυμα έχει το
//     πεδίο "source" που λέει από πού ήρθε: "LoRa" ή "Zigbee".
//
//  3. ΔΟΥΛΕΥΕΙ ΣΑΝ ΕΤΟΙΜΟ ΠΡΟΪΟΝ (έκδοση 2):
//     • Δεν γράφεις WiFi / MQTT μέσα στον κώδικα. Στην πρώτη εκκίνηση
//       η πλακέτα βγάζει δικό της WiFi "LoRaZigbee-XXXX". Συνδέεσαι με
//       το κινητό, ανοίγει μια σελίδα και γράφεις εκεί τις ρυθμίσεις.
//       Αποθηκεύονται στη μνήμη της πλακέτας (NVS) και μένουν για πάντα.
//     • Μόλις συνδεθεί στον MQTT server, "συστήνεται" μόνη της στο Home
//       Assistant (MQTT Discovery): η συσκευή και οι αισθητήρες της
//       εμφανίζονται χωρίς να γράψεις τίποτα.
//     • Κρατάς πατημένο το κουμπί BOOT 5 s = επαναφορά εργοστασίου.
//     • Στο http://<IP της πλακέτας>/ υπάρχει σελίδα κατάστασης.
//     • ΕΛΕΓΧΟΣ ΑΠΟ ΤΟ HOME ASSISTANT: το LED LoRa και το LED Zigbee
//       εμφανίζονται ως διακόπτες, και το RGB ως λάμπα με χρώμα. Τα
//       ανάβεις / σβήνεις από το Home Assistant, και τα κουμπιά του
//       Node A συνεχίζουν να δουλεύουν κανονικά.
//     • "Ζευγαρώνει" με το πρώτο Node A που θα ακούσει και αγνοεί τα
//       υπόλοιπα, ώστε πολλά κιτ στον ίδιο χώρο να μη μπερδεύονται.
//
//  MQTT TOPICS   (το "home" αλλάζει από τη σελίδα ρυθμίσεων)
//  -----------
//   home/lora/water     {"source":"LoRa","sensor":"water","raw":..,"pct":..,"rssi":..,"snr":..}
//   home/lora/led       {"source":"LoRa","sensor":"button","led":"ON"/"OFF","rssi":..}
//   home/lora/motion    {"source":"LoRa","sensor":"pir","state":"DETECTED"/"CLEAR","rssi":..}
//   home/zigbee/flame   {"source":"Zigbee","sensor":"flame","state":"FIRE"/"OK"}
//   home/zigbee/led     {"source":"Zigbee","sensor":"button","led":"ON"/"OFF"}
//   home/zigbee/rgb     {"source":"Zigbee","sensor":"potentiometer","r":..,"g":..,"b":..}
//   home/status         όλα μαζί κάθε 30 s, χωρισμένα σε "lora" και "zigbee"
//   home/rgb/state      κατάσταση του RGB για το Home Assistant (ON/OFF + χρώμα)
//   home/cmd/lora_led   <- ΕΝΤΟΛΗ από το Home Assistant: "ON" / "OFF"
//   home/cmd/zb_led     <- ΕΝΤΟΛΗ από το Home Assistant: "ON" / "OFF"
//   home/cmd/rgb        <- ΕΝΤΟΛΗ: {"state":"ON","color":{"r":255,"g":0,"b":0}}
//   home/lora/button    {"event_type":"press"}  κάθε φορά που πατιέται το κουμπί LoRa
//   home/zigbee/button  {"event_type":"press"}  κάθε φορά που πατιέται το κουμπί Zigbee
//   home/cmd/lora_btn   <- "PRESS": το Home Assistant "πατάει" το κουμπί LoRa
//   home/cmd/zb_btn     <- "PRESS": το Home Assistant "πατάει" το κουμπί Zigbee
//   home/nodeB/online   "online" / "offline" (το "offline" το στέλνει ο broker
//                       μόνος του αν χαθεί το Node B — Last Will)
//
//  Για να τα δεις όλα:   mosquitto_sub -h <broker> -t "home/#" -v
//
//  ΡΟΛΟΣ ΣΤΟ ZIGBEE: END DEVICE
//  ----------------------------
//  Μπαίνει στο δίκτυο που έφτιαξε ο Node A (Coordinator).
//  Προσοχή: WiFi και Zigbee μοιράζονται το ίδιο ράδιο 2.4 GHz στο C6.
//  Δουλεύουν μαζί με εναλλαγή χρόνου (coexistence), αλλά μπορεί κάποιες
//  φορές να υπάρξει μικρή καθυστέρηση στις εντολές Zigbee.
//
//  ΡΥΘΜΙΣΕΙΣ ARDUINO IDE  (Tools)
//  ------------------------------
//    Board:        ESP32C6 Dev Module
//    Zigbee mode:  Zigbee ED (end device)
//    Partition:    Custom (το partitions.csv δίπλα σε αυτό το αρχείο)
//    USB CDC On Boot: Enabled
//    Την 1η φορά:  Erase All Flash Before Sketch Upload = Enabled
//
//  ΒΙΒΛΙΟΘΗΚΕΣ
//  -----------
//    LoRa (Sandeep Mistry), PubSubClient (Nick O'Leary)
//    Zigbee, WiFi, WebServer, DNSServer, Preferences — έρχονται μαζί
//    με το ESP32 core 3.x
// =====================================================================

// ---------------------------------------------------------------------
//  ΔΙΑΚΟΠΤΗΣ ZIGBEE
//   1 = κανονική λειτουργία (LoRa + Zigbee -> MQTT)
//       Tools: Zigbee mode = Zigbee ED, Partition = Custom
//   0 = ΜΟΝΟ LoRa -> MQTT (το ράδιο 2.4 GHz μένει ολόκληρο για το WiFi)
//       Tools: Zigbee mode = Disabled, Partition = Default 4MB
// ---------------------------------------------------------------------
#define USE_ZIGBEE  1

#if USE_ZIGBEE && !defined(ZIGBEE_MODE_ED)
#error "Tools -> Zigbee mode -> Zigbee ED (end device)"
#endif

#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <WebServer.h>      // μικρός web server (σελίδα ρυθμίσεων / κατάστασης)
#include <DNSServer.h>      // για να ανοίγει ΜΟΝΗ ΤΗΣ η σελίδα στο κινητό
#include <Preferences.h>    // μόνιμη αποθήκευση ρυθμίσεων στη flash (NVS)
#include <PubSubClient.h>   // MQTT client
#include "esp_sleep.h"      // για το "καθάρισμα" του ράδιου στην εκκίνηση
#if USE_ZIGBEE
#include "Zigbee.h"
#include "esp_coexist.h"   // συνύπαρξη WiFi + Zigbee στο ίδιο ράδιο
#include "esp_coex_i154.h"     // προτεραιότητες του Zigbee (802.15.4) απέναντι στο WiFi
#include "esp_ieee802154.h"
#endif
#include "portal.h"         // το HTML των σελίδων

#define FW_VERSION "2.4.0"
#define ZB_PRIORITY_BOOST 0     // 1 = δώσε στο Zigbee μεγαλύτερη προτεραιότητα στο ράδιο (πειραματικό)

// ---------------------------------------------------------------------
//  ΡΥΘΜΙΣΕΙΣ — ΔΕΝ γράφονται πια εδώ!
// ---------------------------------------------------------------------
//  Τις δίνει ο χρήστης από τη σελίδα ρυθμίσεων και αποθηκεύονται στη
//  flash με τη βιβλιοθήκη Preferences. Έτσι ο ίδιος κώδικας δουλεύει σε
//  κάθε σπίτι, και στο GitHub δεν ανεβαίνει ποτέ κανένας κωδικός.
struct Config {
  String ssid, wpass;            // WiFi
  String mhost, muser, mpass;    // MQTT server
  uint16_t mport = 1883;
  String base = "home";          // πρώτο κομμάτι των topics
  String pair;                   // ID του Node A με το οποίο "ζευγάρωσε"
  bool   verified = false;       // true = συνδέθηκε τουλάχιστον μία φορά στο WiFi
} cfg;

Preferences prefs;
WebServer   web(80);
DNSServer   dns;

String devId;                    // 4 τελευταία ψηφία της MAC, π.χ. "A1B2"
String apName;                   // "LoRaZigbee-A1B2"
bool   portalMode = false;       // true = λειτουργία ρύθμισης (δικό της WiFi)
String portalMsg;                // μήνυμα λάθους πάνω από τη φόρμα
uint32_t restartAt = 0;          // αν != 0: κάνε restart όταν φτάσει αυτή η ώρα

#define BOOT_BTN 9               // το κουμπί BOOT της πλακέτας (πατημένο = LOW)

// ---------------------------------------------------------------------
//  PINS: SX1278 LoRa  (ίδια με Node A)
//  Στα GPIO 18-23 ώστε τα GPIO 0-6 (τα μόνα με ADC στο C6) να μείνουν
//  ελεύθερα για τους αναλογικούς αισθητήρες Gravity.
// ---------------------------------------------------------------------
#define LORA_SCK  21     // SPI clock
#define LORA_MISO 22     // SPI: δεδομένα από SX1278 προς ESP
#define LORA_MOSI 23     // SPI: δεδομένα από ESP προς SX1278
#define LORA_NSS  18     // Chip select (επιλογή του SX1278 στο SPI)
#define LORA_RST  19     // Reset του SX1278
#define LORA_DIO0 20     // Interrupt: "τελείωσε η αποστολή / ήρθε πακέτο"
// Κανάλι μέσα στη ζώνη των 433 MHz (433.05 - 434.79 MHz). ΔΕΝ είναι το συνηθισμένο
// 433.0: στις δοκιμές υπήρχε άλλη συσκευή LoRa στο εργαστήριο στο ίδιο κανάλι, και
// τα πακέτα της μπλέκονταν με τα δικά μας. Ίδια τιμή και στους δύο κόμβους!
#define LORA_FREQ  434.4E6
// "Κωδικός δικτύου" του LoRa: ο δέκτης αγνοεί πακέτα με άλλον κωδικό. Το 0x34 που
// είχαμε είναι ο ΔΗΜΟΣΙΟΣ κωδικός του LoRaWAN (τον χρησιμοποιούν πολλοί). Ίδιος και στους δύο!
#define LORA_SYNC  0x5A

// ---------------------------------------------------------------------
//  PINS: έξοδοι — DFRobot Gravity modules (καλώδιο 3 ποδιών)
// ---------------------------------------------------------------------
//  Τα Gravity LED / buzzer έχουν ήδη αντίσταση πάνω στο πλακάκι,
//  οπότε συνδέονται ΚΑΤΕΥΘΕΙΑΝ (χωρίς 220Ω). HIGH = αναμμένο.
#define LED_LORA   2    // Gravity Digital LED   -> κουμπί LoRa
#define LED_ZB     3    // Gravity Digital LED   -> κουμπί Zigbee
#define FLAME_OUT  4    // Gravity LED ή Gravity Digital Buzzer -> alarm φλόγας
#define RGB_PIN    5    // RGB LED 4 ποδιών: πόδι R (κόκκινο)

// RGB LED με 4 πόδια: R, G, B + ένα κοινό (το ΜΑΚΡΥΤΕΡΟ πόδι).
// Κάθε χρώμα ελέγχεται με PWM από δικό του pin: R=5, G=6, B=7.
// Αν έχεις το Gravity WS2812 (ένα καλώδιο δεδομένων), βάλε true.
#define RGB_IS_WS2812     false
#define RGB_G_PIN         6       // πόδι G (πράσινο)
#define RGB_B_PIN         7       // πόδι B (μπλε)
// Κοινό πόδι στο GND  = common cathode -> false
// Κοινό πόδι στο 3V3  = common anode   -> true
#define RGB_COMMON_ANODE  false

// ---------------------------------------------------------------------
//  ZIGBEE ENDPOINTS  (ίδιοι αριθμοί με το Node A!)
// ---------------------------------------------------------------------
//  Το Node B εμφανίζεται στο δίκτυο Zigbee σαν 3 ξεχωριστές "λάμπες":
#define EP_RGB     10   // Χρωματιστή λάμπα   -> RGB LED (ποτενσιόμετρο)
#define EP_LED_ZB  11   // Απλή on/off λάμπα  -> LED_ZB  (κουμπί Zigbee)
#define EP_FLAME   12   // Απλή on/off λάμπα  -> alarm   (flame sensor)

#if USE_ZIGBEE
ZigbeeColorDimmableLight zbRgb(EP_RGB);
ZigbeeLight              zbLed(EP_LED_ZB);
ZigbeeLight              zbFlame(EP_FLAME);
#endif

WiFiClient   net;          // TCP σύνδεση
PubSubClient mqtt(net);    // MQTT πάνω από τη TCP σύνδεση

// ---------------------------------------------------------------------
//  ΚΟΙΝΗ ΚΑΤΑΣΤΑΣΗ
// ---------------------------------------------------------------------
//  ΣΗΜΑΝΤΙΚΟ: τα callbacks του Zigbee τρέχουν σε ΑΛΛΟ task (νήμα) από
//  το loop(). Η PubSubClient δεν είναι ασφαλής να καλείται από δύο
//  νήματα ταυτόχρονα. Γι' αυτό: στο callback ανάβουμε το LED και
//  σημειώνουμε "έχει αλλαγή" (dirty = true). Το publish στο MQTT
//  γίνεται μετά, μέσα στο loop().
//  Το "volatile" λέει στον compiler ότι η τιμή αλλάζει από άλλο νήμα.

// -- Από Zigbee --
volatile bool    zbLedState = false, zbLedDirty = false;
volatile bool    flameState = false, flameDirty = false;
volatile uint8_t rgbR = 0, rgbG = 0, rgbB = 0;
volatile bool    rgbDirty = false;
volatile uint32_t rgbChangedAt = 0;  // πότε ήρθε η τελευταία αλλαγή χρώματος

// Κουμπί Zigbee: το callback σημειώνει "πατήθηκε" και το loop() το στέλνει
// στο MQTT. Όταν την αλλαγή την κάνει το Home Assistant (όχι το κουμπί),
// το zbFromHA είναι true και ΔΕΝ το μετράμε για πάτημα.
volatile bool zbBtnPressed = false;
volatile bool zbFromHA     = false;

// "Υγεία" του κόμβου, για να φαίνεται στο Home Assistant αν κάτι πάει στραβά:
//   loopMaxMs = ο πιο αργός γύρος του loop() στο τελευταίο μισό λεπτό. Κανονικά
//               λίγα ms. Αν ανέβει σε εκατοντάδες, κάτι μπλοκάρει τον κόμβο.
uint32_t loopMaxMs = 0;

// Ποια κομμάτια ξεκίνησαν σωστά (αν λείπει κάτι, τα υπόλοιπα δουλεύουν)
bool loraOk = false;
bool zbOk   = false;

// -- Από LoRa --
bool  motionState  = false;           // αισθητήρας κίνησης (PIR) του Node A
bool  loraLedState = false;
int   waterRaw = -1, waterPct = -1;   // -1 = δεν έχει έρθει ακόμα τιμή
int   lastRssi = 0;                   // ισχύς σήματος LoRa (dBm, πιο κοντά στο 0 = καλύτερο)
float lastSnr  = 0;                   // σήμα / θόρυβος (dB, μεγαλύτερο = καλύτερο)

// =====================================================================
//  ZIGBEE CALLBACKS — καλούνται όταν το Node A στέλνει εντολή
// =====================================================================

// Γράφει χρώμα στο RGB LED (0 = σβηστό, 255 = full).
void writeRgb(uint8_t r, uint8_t g, uint8_t b) {
#if RGB_IS_WS2812
  // Έτοιμη συνάρτηση του ESP32 core για LED τύπου WS2812 (NeoPixel)
  rgbLedWrite(RGB_PIN, r, g, b);
#else
  if (RGB_COMMON_ANODE) {        // στο common anode η λογική είναι ανάποδη
    r = 255 - r; g = 255 - g; b = 255 - b;
  }
  ledcWrite(RGB_PIN,   r);
  ledcWrite(RGB_G_PIN, g);
  ledcWrite(RGB_B_PIN, b);
#endif
}

// Ήρθε νέο χρώμα / φωτεινότητα / on-off για το RGB (endpoint 10).
//   state = αναμμένο ή σβηστό
//   r,g,b = χρώμα (0-255)
//   level = φωτεινότητα (0-255)
void onRgbChange(bool state, uint8_t r, uint8_t g, uint8_t b, uint8_t level) {
  if (!state) {
    r = g = b = 0;
  } else {
    // Εφαρμόζουμε τη φωτεινότητα στο χρώμα
    r = (uint16_t)r * level / 255;
    g = (uint16_t)g * level / 255;
    b = (uint16_t)b * level / 255;
  }
  writeRgb(r, g, b);
  rgbR = r; rgbG = g; rgbB = b;
  rgbChangedAt = millis();
  rgbDirty = true;               // -> το loop() θα κάνει publish
}

// Κουμπί Zigbee πατήθηκε στο Node A (endpoint 11).
void onLedZbChange(bool state) {
  digitalWrite(LED_ZB, state);
  zbLedState = state;
  zbLedDirty = true;
  if (!zbFromHA) zbBtnPressed = true;   // ήρθε από το Node A = πατήθηκε το κουμπί
}

// Αλλαγή κατάστασης flame sensor στο Node A (endpoint 12).
void onFlameChange(bool state) {
  digitalWrite(FLAME_OUT, state || motionState);   // το ίδιο LED δείχνει και την κίνηση
  flameState = state;
  flameDirty = true;
}

// =====================================================================
//  ΡΥΘΜΙΣΕΙΣ: φόρτωμα / αποθήκευση στη flash
// =====================================================================
//  Η Preferences δουλεύει σαν μικρό λεξικό: κλειδί -> τιμή. Ό,τι
//  γράψεις μένει και μετά το κόψιμο ρεύματος.
void loadConfig() {
  prefs.begin("cfg", true);                    // true = μόνο διάβασμα
  cfg.ssid     = prefs.getString("ssid", "");
  cfg.wpass    = prefs.getString("wpass", "");
  cfg.mhost    = prefs.getString("mhost", "");
  cfg.mport    = prefs.getUShort("mport", 1883);
  cfg.muser    = prefs.getString("muser", "");
  cfg.mpass    = prefs.getString("mpass", "");
  cfg.base     = prefs.getString("base", "home");
  cfg.pair     = prefs.getString("pair", "");
  cfg.verified = prefs.getBool("ok", false);
  prefs.end();
}

void saveConfig() {
  prefs.begin("cfg", false);
  prefs.putString("ssid", cfg.ssid);
  prefs.putString("wpass", cfg.wpass);
  prefs.putString("mhost", cfg.mhost);
  prefs.putUShort("mport", cfg.mport);
  prefs.putString("muser", cfg.muser);
  prefs.putString("mpass", cfg.mpass);
  prefs.putString("base", cfg.base);
  prefs.putString("pair", cfg.pair);
  prefs.putBool("ok", cfg.verified);
  prefs.end();
}

// Έχουμε τα ελάχιστα για να δουλέψουμε; (όνομα WiFi + διεύθυνση MQTT)
bool configured() { return cfg.ssid.length() > 0 && cfg.mhost.length() > 0; }

// =====================================================================
//  WiFi / MQTT
// =====================================================================

// Σύνδεση στο WiFi με όριο 20 s (για να μην κολλάει για πάντα).
bool connectWiFi() {
  // Όταν αποτυγχάνει η σύνδεση, τυπώνουμε τον ΛΟΓΟ (reason code).
  // Συνηθισμένοι: 15/204 = λάθος κωδικός, 201 = δεν βρέθηκε το δίκτυο,
  // 2/202 = πρόβλημα αυθεντικοποίησης/ασφάλειας.
  static bool handlerSet = false;
  if (!handlerSet) {
    handlerSet = true;
    WiFi.onEvent([](WiFiEvent_t e, WiFiEventInfo_t info) {
      Serial.printf("[WiFi] αποσύνδεση, reason=%d\n", info.wifi_sta_disconnected.reason);
    }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  }
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(("lorazigbee-" + devId).c_str());
  WiFi.begin(cfg.ssid.c_str(), cfg.wpass.c_str());
  Serial.print("WiFi");
  uint32_t t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < 20000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(" OK, IP: ");
    Serial.println(WiFi.localIP());
    return true;
  }
  Serial.println(" FAILED");
  return false;
}

// Βοηθητική: publish στο MQTT + εκτύπωση στο Serial Monitor.
// Το topic είναι "<base>/<sub>", π.χ. "home/lora/water".
// retain = true: ο broker κρατάει το τελευταίο μήνυμα κάθε topic, ώστε
// όταν κάνεις restart το Home Assistant να δείχνει αμέσως την τελευταία
// τιμή αντί για "Unknown".
//
// ΔΙΑΧΕΙΡΙΣΗ ΜΝΗΜΗΣ: αυτή η συνάρτηση τρέχει πολλές φορές το δευτερόλεπτο.
// Αν έφτιαχνε το topic με String ("home" + "/" + sub), κάθε κλήση θα ζητούσε
// και θα επέστρεφε μνήμη από τον σωρό (heap). Σε συσκευή που μένει αναμμένη
// μήνες, αυτό "κατακερματίζει" τη μνήμη σε μικρά κομμάτια που κάποια στιγμή
// δεν φτάνουν. Γι' αυτό γράφουμε σε ΕΝΑΝ σταθερό πίνακα που υπάρχει πάντα.
char topicBuf[64];
const char* fullTopic(const char* sub) {
  snprintf(topicBuf, sizeof(topicBuf), "%s/%s", cfg.base.c_str(), sub);
  return topicBuf;
}
void pub(const char* sub, const char* payload) {
  const char* topic = fullTopic(sub);
  if (mqtt.connected()) mqtt.publish(topic, payload, true);
  Serial.printf("[MQTT] %s  %s\n", topic, payload);
}

// Στέλνει ένα "γεγονός" (πατήθηκε κουμπί). ΧΩΡΙΣ retain: αν ο broker το
// κρατούσε, το Home Assistant θα νόμιζε ότι το κουμπί ξαναπατήθηκε κάθε
// φορά που κάνει restart.
void pubEvent(const char* sub) {
  const char* topic = fullTopic(sub);
  if (mqtt.connected()) mqtt.publish(topic, "{\"event_type\":\"press\"}", false);
  Serial.printf("[MQTT] %s  press\n", topic);
}

// ---------------------------------------------------------------------
//  MQTT DISCOVERY — το Node B "συστήνεται" μόνο του στο Home Assistant
// ---------------------------------------------------------------------
//  Το Home Assistant ακούει στο topic  homeassistant/<είδος>/<id>/config.
//  Αν στείλουμε εκεί ένα JSON που περιγράφει έναν αισθητήρα (όνομα, από
//  ποιο topic παίρνει τιμή, μονάδα), τον φτιάχνει μόνο του. Όλοι οι
//  αισθητήρες δηλώνουν την ίδια "device", άρα στο HA εμφανίζονται μαζί
//  κάτω από μία συσκευή: "LoRa Zigbee Gateway XXXX".
//
//    comp  = "sensor" (τιμή) ή "binary_sensor" (ναι/όχι)
//    key   = σύντομο όνομα για το μοναδικό id
//    sub   = το topic (χωρίς το base) από όπου έρχεται η τιμή
//    extra = επιπλέον πεδία JSON (μονάδα, εικονίδιο, πώς βγαίνει η τιμή)
//    remove = true: στέλνει ΚΕΝΟ μήνυμα = "σβήσε αυτόν τον αισθητήρα"
void discover(const char* comp, const char* key, const char* name,
              const char* sub, const String& extra, bool remove) {
  String uid   = "lzgw_" + devId + "_" + key;
  String topic = String("homeassistant/") + comp + "/" + uid + "/config";
  if (remove) { mqtt.publish(topic.c_str(), "", true); return; }

  String p = "{\"name\":\"" + String(name) + "\",\"unique_id\":\"" + uid + "\",";
  // (τα "button" του Home Assistant δεν έχουν κατάσταση, άρα ούτε state_topic)
  if (sub[0]) p += "\"state_topic\":\"" + cfg.base + "/" + sub + "\",";
  p += extra;
  // Όταν το Node B χαθεί, το HA δείχνει τους αισθητήρες "μη διαθέσιμους".
  // (Εκτός από τον ίδιο τον αισθητήρα "σύνδεση", που πρέπει να δείχνει offline.)
  if (strcmp(key, "online") != 0)
    p += "\"availability_topic\":\"" + cfg.base + "/nodeB/online\",";
  p += "\"device\":{\"identifiers\":[\"lzgw_" + devId + "\"],"
       "\"name\":\"LoRa Zigbee Gateway " + devId + "\","
       "\"manufacturer\":\"Thesis\",\"model\":\"ESP32-C6 + SX1278\","
       "\"sw_version\":\"" FW_VERSION "\","
       "\"configuration_url\":\"http://" + WiFi.localIP().toString() + "/\"}}";
  if (!mqtt.publish(topic.c_str(), p.c_str(), true))
    Serial.printf("[discovery] ΑΠΕΤΥΧΕ: %s (%u bytes)\n", key, p.length());
}

void publishDiscovery(bool remove) {
  const String M = "\"state_class\":\"measurement\",";
  discover("sensor", "water_pct", "Νερό", "lora/water",
    "\"value_template\":\"{{ value_json.pct }}\",\"unit_of_measurement\":\"%\",\"icon\":\"mdi:water-percent\"," + M, remove);
  discover("sensor", "water_raw", "Νερό (ωμή τιμή)", "lora/water",
    "\"value_template\":\"{{ value_json.raw }}\",\"icon\":\"mdi:water\",\"entity_category\":\"diagnostic\"," + M, remove);
  discover("sensor", "lora_rssi", "LoRa σήμα (RSSI)", "lora/water",
    "\"value_template\":\"{{ value_json.rssi }}\",\"unit_of_measurement\":\"dBm\",\"device_class\":\"signal_strength\",\"entity_category\":\"diagnostic\"," + M, remove);
  discover("sensor", "lora_snr", "LoRa SNR", "lora/water",
    "\"value_template\":\"{{ value_json.snr }}\",\"unit_of_measurement\":\"dB\",\"icon\":\"mdi:signal\",\"entity_category\":\"diagnostic\"," + M, remove);
  // Διακόπτες (switch): το HA δείχνει κουμπί on/off. Όταν το πατάς, το HA
  // στέλνει "ON" ή "OFF" στο command_topic, και εμείς το ακούμε (δες
  // onMqttMessage). Την κατάσταση τη διαβάζει από το ίδιο topic όπου
  // ήδη γράφουμε όταν πατιέται το κουμπί στο Node A.
  const String SW = "\"value_template\":\"{{ value_json.led }}\",\"payload_on\":\"ON\",\"payload_off\":\"OFF\","
                    "\"state_on\":\"ON\",\"state_off\":\"OFF\",\"icon\":\"mdi:led-on\",";
  discover("switch", "lora_led", "LED LoRa", "lora/led",
    SW + "\"command_topic\":\"" + cfg.base + "/cmd/lora_led\",", remove);
  discover("switch", "zb_led", "LED Zigbee", "zigbee/led",
    SW + "\"command_topic\":\"" + cfg.base + "/cmd/zb_led\",", remove);
  // Λάμπα με χρώμα (light, "σχήμα JSON"): το HA στέλνει π.χ.
  //   {"state":"ON","color":{"r":255,"g":0,"b":0}}   ή   {"state":"OFF"}
  discover("light", "rgb_light", "RGB LED", "rgb/state",
    "\"schema\":\"json\",\"command_topic\":\"" + cfg.base + "/cmd/rgb\","
    "\"supported_color_modes\":[\"rgb\"],\"icon\":\"mdi:led-strip-variant\",", remove);
  // Τα ΚΟΥΜΠΙΑ του Node A, με δύο τρόπους:
  //  α) "event": το HA δείχνει πότε πατήθηκε τελευταία φορά το πραγματικό
  //     κουμπί, και μπορείς να το βάλεις σε αυτοματισμό ("όταν πατηθεί...").
  //  β) "button": ένα κουμπί ΜΕΣΑ στο HA που κάνει ό,τι και το πραγματικό.
  const String EV = "\"event_types\":[\"press\"],\"device_class\":\"button\",\"icon\":\"mdi:gesture-tap-button\",";
  discover("event", "lora_btn", "Κουμπί LoRa", "lora/button", EV, remove);
  discover("event", "zb_btn", "Κουμπί Zigbee", "zigbee/button", EV, remove);
  discover("button", "lora_press", "Πάτα το κουμπί LoRa", "",
    "\"command_topic\":\"" + cfg.base + "/cmd/lora_btn\",\"payload_press\":\"PRESS\",\"icon\":\"mdi:gesture-tap\",", remove);
  discover("button", "zb_press", "Πάτα το κουμπί Zigbee", "",
    "\"command_topic\":\"" + cfg.base + "/cmd/zb_btn\",\"payload_press\":\"PRESS\",\"icon\":\"mdi:gesture-tap\",", remove);
  // Στην έκδοση 2.0.0 τα δύο LED ήταν "binary_sensor" (μόνο ένδειξη).
  // Τα σβήνουμε για να μη μείνουν διπλά στο Home Assistant.
  discover("binary_sensor", "lora_led", "", "", "", true);
  discover("binary_sensor", "zb_led", "", "", "", true);
  discover("binary_sensor", "flame", "Φλόγα", "zigbee/flame",
    "\"value_template\":\"{{ value_json.state }}\",\"payload_on\":\"FIRE\",\"payload_off\":\"OK\",\"device_class\":\"smoke\",\"icon\":\"mdi:fire\",", remove);
  discover("binary_sensor", "motion", "Κίνηση", "lora/motion",
    "\"value_template\":\"{{ value_json.state }}\",\"payload_on\":\"DETECTED\",\"payload_off\":\"CLEAR\",\"device_class\":\"motion\",", remove);
  discover("sensor", "rgb", "Χρώμα RGB", "zigbee/rgb",
    "\"value_template\":\"{{ '#%02x%02x%02x' | format(value_json.r, value_json.g, value_json.b) }}\",\"icon\":\"mdi:palette\",", remove);
  // Διαγνωστικά "υγείας" από το <base>/status (κάθε 30 s)
  discover("sensor", "heap", "Ελεύθερη μνήμη", "status",
    "\"value_template\":\"{{ value_json.sys.heap }}\",\"unit_of_measurement\":\"B\",\"device_class\":\"data_size\",\"entity_category\":\"diagnostic\"," + M, remove);
  discover("sensor", "heap_min", "Ελάχιστη ελεύθερη μνήμη", "status",
    "\"value_template\":\"{{ value_json.sys.heap_min }}\",\"unit_of_measurement\":\"B\",\"device_class\":\"data_size\",\"entity_category\":\"diagnostic\"," + M, remove);
  discover("sensor", "loop_max", "Πιο αργός γύρος", "status",
    "\"value_template\":\"{{ value_json.sys.loop_max_ms }}\",\"unit_of_measurement\":\"ms\",\"icon\":\"mdi:timer-alert-outline\",\"entity_category\":\"diagnostic\"," + M, remove);
  discover("binary_sensor", "online", "Σύνδεση", "nodeB/online",
    "\"payload_on\":\"online\",\"payload_off\":\"offline\",\"device_class\":\"connectivity\",\"entity_category\":\"diagnostic\",", remove);
  if (!remove) Serial.println("[discovery] το Home Assistant ενημερώθηκε (18 οντότητες)");
}

// ---------------------------------------------------------------------
//  ΕΝΤΟΛΕΣ ΑΠΟ ΤΟ HOME ASSISTANT
// ---------------------------------------------------------------------
//  Μέχρι τώρα το Node B μόνο ΕΣΤΕΛΝΕ στο MQTT. Τώρα και ΑΚΟΥΕΙ: κάνει
//  subscribe στο <base>/cmd/# και όταν το Home Assistant γράψει εκεί,
//  η PubSubClient καλεί αυτή τη συνάρτηση (μέσα από το mqtt.loop(),
//  άρα στο ίδιο νήμα με το loop(): είναι ασφαλές να πειράξουμε LED).
bool    rgbOn = true;                   // "αναμμένη" η λάμπα RGB;
uint8_t rgbWantR = 255, rgbWantG = 255, rgbWantB = 255;   // το χρώμα της όταν είναι αναμμένη

// ---------------------------------------------------------------------
//  ΜΝΗΜΗ ΜΕΤΑ ΑΠΟ ΕΠΑΝΕΚΚΙΝΗΣΗ
// ---------------------------------------------------------------------
//  Όταν το Node B ξαναξεκινάει (ρεύμα, RESET), τα LED σβήνουν και το RGB
//  γίνεται άσπρο, ενώ το Home Assistant δείχνει ακόμα την παλιά κατάσταση.
//  Λύση χωρίς να γράφουμε συνέχεια στη flash: ο ίδιος ο MQTT broker
//  θυμάται το τελευταίο μήνυμα κάθε topic (retain). Στην πρώτη σύνδεση
//  κάνουμε για λίγο subscribe στα ΔΙΚΑ ΜΑΣ topics κατάστασης, ο broker
//  μας στέλνει τις τελευταίες τιμές, και τις ξαναεφαρμόζουμε.
uint32_t restoreUntil = 0;              // != 0: μαζεύουμε τις παλιές τιμές μέχρι τότε
int8_t   restLora = -1, restZb = -1;    // -1 = δεν ήρθε τίποτα, 0 = OFF, 1 = ON
String   restRgb;                       // το τελευταίο μήνυμα του <base>/rgb/state

void onMqttMessage(char* topic, uint8_t* payload, unsigned int len) {
  // (η PubSubClient ξαναχρησιμοποιεί τον δικό της buffer μόλις κάνουμε publish,
  //  γι' αυτό αντιγράφουμε topic και μήνυμα. Τα Strings είναι static + reserve:
  //  ζητάνε μνήμη ΜΙΑ φορά και μετά τη χρησιμοποιούν ξανά και ξανά.)
  static String t, msg, cmd;
  static bool reserved = false;
  if (!reserved) { reserved = true; msg.reserve(220); t.reserve(64); cmd.reserve(24); }
  t = topic;
  msg = "";
  for (unsigned int i = 0; i < len && i < 200; i++) msg += (char)payload[i];

  // Δεν είναι εντολή αλλά παλιά κατάσταση από τον broker: κράτα τη για μετά.
  size_t bl = cfg.base.length();              // είναι "<base>/cmd/..." ; (σύγκριση χωρίς να φτιάξουμε νέο String)
  bool isCmd = t.length() > bl + 5 && strncmp(t.c_str(), cfg.base.c_str(), bl) == 0 && strncmp(t.c_str() + bl, "/cmd/", 5) == 0;
  if (!isCmd) {
    if (restoreUntil) {
      if (t.endsWith("/lora/led"))        restLora = msg.indexOf("\"ON\"") >= 0;
      else if (t.endsWith("/zigbee/led")) restZb   = msg.indexOf("\"ON\"") >= 0;
      else if (t.endsWith("/rgb/state"))  restRgb  = msg;
    }
    return;
  }
  cmd = t.c_str() + bl + 5;                             // ό,τι ακολουθεί το "<base>/cmd/"
  Serial.printf("[HA -> %s] %s\n", cmd.c_str(), msg.c_str());

  // "Πάτημα" κουμπιού από το Home Assistant = άλλαξε την κατάσταση του LED,
  // ακριβώς όπως το πραγματικό κουμπί. Το μετατρέπουμε σε ON / OFF και
  // αφήνουμε τον παρακάτω κώδικα να το εκτελέσει.
  if (cmd == "lora_btn") { cmd = "lora_led"; msg = loraLedState ? "OFF" : "ON"; }
  if (cmd == "zb_btn")   { cmd = "zb_led";   msg = zbLedState   ? "OFF" : "ON"; }

  if (cmd == "lora_led") {
    loraLedState = (msg == "ON");
    digitalWrite(LED_LORA, loraLedState);
    char p[96];
    snprintf(p, sizeof(p), "{\"source\":\"LoRa\",\"sensor\":\"button\",\"led\":\"%s\",\"rssi\":%d}",
             loraLedState ? "ON" : "OFF", lastRssi);
    pub("lora/led", p);                 // επιβεβαίωση: το HA βλέπει τη νέα κατάσταση
  }
  else if (cmd == "zb_led") {
    bool on = (msg == "ON");
#if USE_ZIGBEE
    // Το λέμε ΚΑΙ στο Zigbee endpoint, ώστε το επόμενο "άλλαξε" (toggle)
    // από το κουμπί του Node A να ξεκινήσει από τη σωστή κατάσταση.
    // Η setLight() καλεί μόνη της το onLedZbChange (ανάβει LED + publish).
    zbFromHA = true;                    // "αυτή η αλλαγή δεν είναι πάτημα κουμπιού"
    if (zbOk) zbLed.setLight(on); else onLedZbChange(on);
    zbFromHA = false;
    return;
#endif
    onLedZbChange(on);
  }
  else if (cmd == "rgb") {
    // Απλό διάβασμα του JSON, όπως στα πακέτα LoRa
    if (msg.indexOf("\"OFF\"") >= 0) rgbOn = false;
    else if (msg.indexOf("\"ON\"") >= 0) rgbOn = true;
    if (msg.indexOf("\"color\"") >= 0) {
      rgbWantR = constrain(jsonInt(msg, "\"r\":", rgbWantR), 0, 255);
      rgbWantG = constrain(jsonInt(msg, "\"g\":", rgbWantG), 0, 255);
      rgbWantB = constrain(jsonInt(msg, "\"b\":", rgbWantB), 0, 255);
    }
    if (rgbOn) { rgbR = rgbWantR; rgbG = rgbWantG; rgbB = rgbWantB; }
    else       { rgbR = rgbG = rgbB = 0; }
    writeRgb(rgbR, rgbG, rgbB);
    rgbChangedAt = millis() - 150;      // publish αμέσως (χωρίς την αναμονή του Zigbee)
    rgbDirty = true;
  }
}

// Σύνδεση στο MQTT.
// ΠΡΟΣΟΧΗ: η mqtt.connect() ΜΠΛΟΚΑΡΕΙ όσο περιμένει τον server. Όταν ο server
// ήταν εκτός λειτουργίας, κάθε προσπάθεια κρατούσε 3 s και γινόταν κάθε 3 s,
// δηλαδή ο κόμβος ήταν συνέχεια "παγωμένος": έπιανε 2 από 9 πακέτα LoRa και
// τα κουμπιά κολλούσαν. Τώρα: (α) περιμένουμε το πολύ 0,7 s (στο setup),
// (β) αν αποτύχει, η επόμενη προσπάθεια αργεί όλο και πιο πολύ: 3, 6, 12, 24,
// 30 s. Έτσι με πεσμένο server ο κόμβος χάνει το πολύ 0,7 s κάθε 30 s.
// Ορίζουμε και "Last Will": αν το Node B χαθεί ξαφνικά, ο broker
// γράφει μόνος του "offline" στο <base>/nodeB/online.
int mqttLastRc = 0;                       // για τη σελίδα κατάστασης
void ensureMQTT() {
  static uint32_t lastTry = 0, retryMs = 3000;
  if (mqtt.connected() || WiFi.status() != WL_CONNECTED) return;
  if (lastTry && millis() - lastTry < retryMs) return;
  lastTry = millis();

  String id   = "lz-gw-" + devId;         // μοναδικό όνομα client στον broker
  String will = cfg.base + "/nodeB/online";
  //           client id, user, pass, will topic, qos, retain, will msg
  if (mqtt.connect(id.c_str(), cfg.muser.c_str(), cfg.mpass.c_str(), will.c_str(), 0, true, "offline")) {
    Serial.println("MQTT connected");
    mqttLastRc = 0;
    retryMs = 3000;                      // την επόμενη φορά ξεκίνα πάλι από γρήγορες προσπάθειες
    mqtt.publish(will.c_str(), "online", true);   // retained
    mqtt.subscribe((cfg.base + "/cmd/#").c_str());   // άκου τις εντολές του Home Assistant
    static bool restoredOnce = false;
    if (!restoredOnce) {                 // μόνο στην πρώτη σύνδεση μετά την εκκίνηση
      restoredOnce = true;
      restoreUntil = millis() + 2000;
      mqtt.subscribe((cfg.base + "/lora/led").c_str());
      mqtt.subscribe((cfg.base + "/zigbee/led").c_str());
      mqtt.subscribe((cfg.base + "/rgb/state").c_str());
    }
    publishDiscovery(false);
  } else {
    mqttLastRc = mqtt.state();
    // 4 = λάθος χρήστης/κωδικός, 5 = δεν επιτρέπεται, -2 = δεν απαντά ο server
    retryMs = min<uint32_t>(retryMs * 2, 30000);
    Serial.printf("MQTT failed rc=%d, ξαναδοκιμάζω σε %u s\n", mqttLastRc, (unsigned)(retryMs / 1000));
  }
}

// =====================================================================
//  WEB SERVER — σελίδα ρυθμίσεων και σελίδα κατάστασης
// =====================================================================

// Κάνει ένα κείμενο ασφαλές για να μπει μέσα σε HTML (π.χ. όνομα WiFi με ").
String esc(const String& in) {
  String o;
  for (char c : in) {
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

String pageHead() {
  String h = FPSTR(PAGE_HEAD);
  h.replace("%ID%", devId);
  h.replace("%VER%", FW_VERSION);
  return h;
}

String netsHtml;      // τα WiFi που βρήκε η σάρωση (για να τα πατάς αντί να γράφεις)

// Η φόρμα ρυθμίσεων. Οι κωδικοί ΔΕΝ στέλνονται ποτέ πίσω στον browser:
// αν αφήσεις το πεδίο κενό, κρατιέται ο παλιός.
void handleForm() {
  String p = pageHead() + FPSTR(PAGE_FORM);
  p.replace("%MSG%", portalMsg.length() ? "<div class=\"err\">" + portalMsg + "</div>" : "");
  p.replace("%SSID%", esc(cfg.ssid));
  p.replace("%NETS%", netsHtml);
  p.replace("%WPH%", cfg.wpass.length() ? "(άφησέ το κενό για να μείνει ο ίδιος)" : "");
  p.replace("%MHOST%", esc(cfg.mhost));
  p.replace("%MPORT%", String(cfg.mport));
  p.replace("%MUSER%", esc(cfg.muser));
  p.replace("%MPH%", cfg.mpass.length() ? "(άφησέ το κενό για να μείνει ο ίδιος)" : "");
  p.replace("%BASE%", esc(cfg.base));
  p.replace("%BACK%", portalMode ? "" : "<a class=\"btn gray\" href=\"/\">Πίσω χωρίς αλλαγές</a>");
  web.send(200, "text/html; charset=utf-8", p);
}

// Πατήθηκε "Αποθήκευση".
void handleSave() {
  String ssid = web.arg("ssid"); ssid.trim();
  String host = web.arg("mhost"); host.trim();
  if (ssid.length() == 0 || host.length() == 0) {
    portalMsg = "Συμπλήρωσε το όνομα του WiFi και τη διεύθυνση του MQTT server.";
    handleForm();
    return;
  }
  // Κενός κωδικός = "κράτα τον παλιό" (μόνο αν δεν άλλαξε το δίκτυο)
  String wpass = web.arg("wpass");
  if (wpass.length() > 0 || ssid != cfg.ssid) cfg.wpass = wpass;
  String mpass = web.arg("mpass");
  if (mpass.length() > 0) cfg.mpass = mpass;

  cfg.ssid  = ssid;
  cfg.mhost = host;
  int port  = web.arg("mport").toInt();
  cfg.mport = (port > 0 && port < 65536) ? port : 1883;
  cfg.muser = web.arg("muser"); cfg.muser.trim();
  String base = web.arg("base"); base.trim();
  while (base.endsWith("/")) base.remove(base.length() - 1);
  cfg.base = base.length() ? base : "home";
  cfg.verified = false;                 // θα επιβεβαιωθεί στην επόμενη σύνδεση
  saveConfig();
  Serial.println("[ρυθμίσεις] αποθηκεύτηκαν, restart");

  String p = pageHead() + FPSTR(PAGE_SAVED);
  p.replace("%SSID%", esc(cfg.ssid));
  p.replace("%AP%", apName);
  p.replace("%ID%", devId);
  web.send(200, "text/html; charset=utf-8", p);
  restartAt = millis() + 2000;          // άφησε χρόνο να φτάσει η σελίδα στο κινητό
}

String yesNo(bool ok, const String& yes, const String& no) {
  return ok ? "<span class=\"g\">" + yes + "</span>" : "<span class=\"r\">" + no + "</span>";
}

// Η σελίδα κατάστασης (μόνο στην κανονική λειτουργία).
void handleStatus() {
  String p = pageHead() + FPSTR(PAGE_STATUS);
  p.replace("%WIFI%", yesNo(WiFi.status() == WL_CONNECTED,
            esc(cfg.ssid) + " · " + WiFi.localIP().toString() + " · " + String(WiFi.RSSI()) + " dBm", "όχι συνδεδεμένο"));
  p.replace("%MQTT%", yesNo(mqtt.connected(), esc(cfg.mhost) + ":" + String(cfg.mport),
            esc(cfg.mhost) + " — όχι συνδεδεμένο (κωδικός λάθους " + String(mqttLastRc) + ")"));
  p.replace("%LORA%", yesNo(loraOk, waterRaw >= 0 ? "OK · " + String(lastRssi) + " dBm" : "OK · περιμένει το πρώτο πακέτο",
            "δεν βρέθηκε το SX1278"));
#if USE_ZIGBEE
  p.replace("%ZB%", yesNo(zbOk && Zigbee.connected(), "συνδεδεμένο με το Node A", "ψάχνει το Node A"));
#else
  p.replace("%ZB%", "απενεργοποιημένο");
#endif
  p.replace("%PAIR%", cfg.pair.length() ? cfg.pair : "κανένα ακόμα");
  uint32_t s = millis() / 1000;
  p.replace("%UP%", String(s / 3600) + " ώ " + String((s / 60) % 60) + " λ " + String(s % 60) + " δ");
  p.replace("%WATER%", waterPct >= 0 ? String(waterPct) + " % (ωμή " + String(waterRaw) + ")" : "—");
  p.replace("%LLED%", loraLedState ? "ON" : "OFF");
  p.replace("%ZLED%", zbLedState ? "ON" : "OFF");
  p.replace("%FLAME%", flameState ? "<span class=\"r\">ΦΩΤΙΑ</span>" : "OK");
  char c[40];
  snprintf(c, sizeof(c), "R %u · G %u · B %u", rgbR, rgbG, rgbB);
  p.replace("%RGB%", c);
  web.send(200, "text/html; charset=utf-8", p);
}

void startWeb() {
  web.on("/", HTTP_GET, []() { if (portalMode) handleForm(); else handleStatus(); });
  web.on("/setup", HTTP_GET, handleForm);
  web.on("/save", HTTP_POST, handleSave);
  // Στη λειτουργία ρύθμισης, ό,τι άλλο ζητήσει το κινητό το στέλνουμε
  // στη φόρμα. Έτσι το κινητό καταλαβαίνει "εδώ θέλει σύνδεση" και
  // ανοίγει μόνο του τη σελίδα (captive portal).
  web.onNotFound([]() {
    if (portalMode) {
      web.sendHeader("Location", "http://192.168.4.1/", true);
      web.send(302, "text/plain", "");
    } else {
      web.send(404, "text/plain", "404");
    }
  });
  web.begin();
}

// ---------------------------------------------------------------------
//  ΛΕΙΤΟΥΡΓΙΑ ΡΥΘΜΙΣΗΣ: η πλακέτα γίνεται η ίδια "router"
// ---------------------------------------------------------------------
//  Ξεκινάει όταν δεν υπάρχουν ρυθμίσεις, ή όταν οι νέες ρυθμίσεις δεν
//  κατάφεραν να συνδεθούν ούτε μία φορά (π.χ. λάθος κωδικός WiFi).
//  ΔΕΝ ξεκινάμε Zigbee εδώ: το ράδιο 2.4 GHz μένει όλο για το WiFi.
void startPortal() {
  portalMode = true;
  WiFi.mode(WIFI_AP_STA);                // AP = δικό μας δίκτυο, STA = για να σαρώσουμε
  WiFi.disconnect();

  // Σάρωση: ποια WiFi υπάρχουν γύρω; (τα δείχνουμε για να τα πατάς)
  netsHtml = "";
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n && i < 12; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0 || netsHtml.indexOf(">" + esc(s) + "<") >= 0) continue;
    netsHtml += "<a href=\"#\">" + esc(s) + "</a>";
  }
  if (netsHtml.length()) netsHtml = "Δίκτυα που βλέπει η συσκευή (πάτα ένα): " + netsHtml;
  WiFi.scanDelete();

  WiFi.softAP(apName.c_str());           // ανοιχτό δίκτυο, χωρίς κωδικό
  delay(200);
  dns.start(53, "*", WiFi.softAPIP());   // κάθε όνομα ιστοσελίδας -> εμάς
  startWeb();
  Serial.println();
  Serial.println("=== ΛΕΙΤΟΥΡΓΙΑ ΡΥΘΜΙΣΗΣ ===");
  Serial.printf("1. Σύνδεσε το κινητό στο WiFi:  %s  (χωρίς κωδικό)\n", apName.c_str());
  Serial.println("2. Αν δεν ανοίξει μόνη της η σελίδα, γράψε στον browser:  192.168.4.1");
  Serial.println("   (ή στείλε εδώ:  help   για ρύθμιση από το USB)");
}

// ---------------------------------------------------------------------
//  ΡΥΘΜΙΣΗ ΑΠΟ ΤΟ USB (Serial Monitor) — εναλλακτικά του κινητού
// ---------------------------------------------------------------------
//  Γράφεις γραμμές όπως:   set ssid ΤοWiFiΜου     set mhost 192.168.1.50
//  και στο τέλος:          save
void handleSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') { if (line.length() < 200) line += c; continue; }
    line.trim();
    if (line.startsWith("set ")) {
      int sp = line.indexOf(' ', 4);
      String k = sp > 0 ? line.substring(4, sp) : line.substring(4);
      String v = sp > 0 ? line.substring(sp + 1) : "";
      if      (k == "ssid")  cfg.ssid = v;
      else if (k == "wpass") cfg.wpass = v;
      else if (k == "mhost") cfg.mhost = v;
      else if (k == "mport") cfg.mport = v.toInt() > 0 ? v.toInt() : 1883;
      else if (k == "muser") cfg.muser = v;
      else if (k == "mpass") cfg.mpass = v;
      else if (k == "base")  cfg.base = v.length() ? v : "home";
      else { Serial.println("άγνωστο κλειδί"); line = ""; continue; }
      Serial.printf("ok %s\n", k.c_str());           // δεν ξανατυπώνουμε την τιμή (κωδικοί)
    } else if (line == "save") {
      cfg.verified = false;
      saveConfig();
      Serial.println("αποθηκεύτηκαν, restart");
      restartAt = millis() + 500;
    } else if (line == "show") {
      Serial.printf("id=%s ssid=%s mhost=%s mport=%u muser=%s base=%s pair=%s (οι κωδικοί δεν εμφανίζονται)\n",
                    devId.c_str(), cfg.ssid.c_str(), cfg.mhost.c_str(), cfg.mport,
                    cfg.muser.c_str(), cfg.base.c_str(), cfg.pair.c_str());
    } else if (line == "factory") {
      factoryReset();
    } else if (line == "help") {
      Serial.println("εντολές: set ssid|wpass|mhost|mport|muser|mpass|base <τιμή> · save · show · factory");
    }
    line = "";
  }
}

// ---------------------------------------------------------------------
//  ΕΠΑΝΑΦΟΡΑ ΕΡΓΟΣΤΑΣΙΟΥ
// ---------------------------------------------------------------------
//  Σβήνει: ρυθμίσεις WiFi/MQTT, το "ζευγάρι" Node A, το δίκτυο Zigbee,
//  και τους αισθητήρες από το Home Assistant. Μετά η πλακέτα ξεκινάει
//  σαν καινούρια, σε λειτουργία ρύθμισης.
void factoryReset() {
  Serial.println("[RESET] επαναφορά εργοστασίου");
  if (mqtt.connected()) {
    publishDiscovery(true);                              // σβήσε τους αισθητήρες από το HA
    mqtt.publish((cfg.base + "/nodeB/online").c_str(), "", true);
    mqtt.loop(); delay(300);
    mqtt.disconnect();
  }
  prefs.begin("cfg", false);
  prefs.clear();
  prefs.end();
  for (int i = 0; i < 6; i++) { writeRgb(255, 0, 0); delay(120); writeRgb(0, 0, 0); delay(120); }
#if USE_ZIGBEE
  if (zbOk) Zigbee.factoryReset();        // σβήνει το δίκτυο Zigbee και κάνει restart
#endif
  ESP.restart();
}

// Κουμπί BOOT πατημένο 5 s -> επαναφορά εργοστασίου.
void checkBootButton() {
  static uint32_t downAt = 0;
  if (digitalRead(BOOT_BTN) == LOW) {
    if (downAt == 0) downAt = millis();
    uint32_t held = millis() - downAt;
    if (held > 1000) writeRgb((held / 150) % 2 ? 255 : 0, 0, 0);   // κόκκινο που αναβοσβήνει = "κράτα το"
    if (held > 5000) factoryReset();
  } else if (downAt != 0) {
    downAt = 0;
    writeRgb(rgbR, rgbG, rgbB);           // ακυρώθηκε: γύρνα στο κανονικό χρώμα
  }
}

// =====================================================================
//  LoRa
// =====================================================================

// Διαβάζει έναν αριθμό από JSON χωρίς βιβλιοθήκη: βρίσκει το κλειδί και
// διαβάζει ό,τι ακολουθεί.  π.χ. jsonInt(msg, "\"raw\":", -1)
long jsonInt(const String& msg, const char* key, long def) {
  int i = msg.indexOf(key);
  return i >= 0 ? msg.substring(i + strlen(key)).toInt() : def;
}

// Το πεδίο "id":"A1B2" του πακέτου (κενό αν δεν υπάρχει).
String jsonId(const String& msg) {
  int i = msg.indexOf("\"id\":\"");
  if (i < 0) return "";
  int j = msg.indexOf('"', i + 6);
  return j > 0 ? msg.substring(i + 6, j) : "";
}

// Ξεκινάει (ή ΞΑΝΑξεκινάει) το SX1278 με τις ίδιες ρυθμίσεις με το Node A.
// Σε κάποιες πλακέτες τα καλώδια NSS και RST έχουν μπει ανάποδα
// (18 <-> 19). Αντί να ψάχνεις, δοκιμάζουμε και τους δύο τρόπους:
// όποιος απαντήσει, αυτός είναι.
bool beginLoRa() {
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    LoRa.end();                                           // (κλείνει και το SPI)
    SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_RST);  // ξανά, με τα δικά μας pins
    LoRa.setPins(LORA_RST, LORA_NSS, LORA_DIO0);          // ανάποδα
    if (!LoRa.begin(LORA_FREQ)) return false;
    static bool told = false;
    if (!told) { told = true; Serial.println("LoRa: τα NSS/RST είναι ανάποδα συνδεδεμένα (19/18) - προσαρμόστηκα"); }
  }
  LoRa.setSyncWord(LORA_SYNC);
  LoRa.setSpreadingFactor(7);    // ίδιο με το Node A (SF7 = γρήγορο, δες εκεί γιατί)
  LoRa.setSignalBandwidth(125E3);
  LoRa.enableCrc();
  return true;
}

// Πότε ήρθε το τελευταίο σωστό πακέτο LoRa (για τον "φύλακα" στο loop).
uint32_t lastLoRaRxAt = 0;

// Επεξεργασία ενός πακέτου που ήρθε από το Node A.
void handleLoRaPacket(const String& msg) {
  // ---- "Ζευγάρωμα": δεχόμαστε μόνο ΤΟ ΔΙΚΟ ΜΑΣ Node A ----
  // Κάθε Node A γράφει στα πακέτα το id του. Το πρώτο που θα ακούσουμε
  // το κρατάμε στη flash. Από εκεί και πέρα αγνοούμε κάθε άλλο, ώστε δύο
  // κιτ στο ίδιο εργαστήριο να μη μπερδεύονται. Σβήνεται με επαναφορά
  // εργοστασίου.
  String id = jsonId(msg);
  if (id.length()) {
    if (cfg.pair.length() == 0) {
      cfg.pair = id;
      saveConfig();
      Serial.printf("[LoRa] ζευγάρωσα με το Node A %s\n", id.c_str());
    } else if (id != cfg.pair) {
      Serial.printf("[LoRa] πακέτο από ξένο Node A (%s), αγνοείται\n", id.c_str());
      return;
    }
  }

  // ---- Πακέτο νερού: {"type":"water","id":"A1B2","raw":1234,"pct":30} ----
  if (msg.indexOf("\"water\"") >= 0) {
    waterRaw = jsonInt(msg, "\"raw\":", waterRaw);
    waterPct = jsonInt(msg, "\"pct\":", waterPct);

    char p[128];
    snprintf(p, sizeof(p),
      "{\"source\":\"LoRa\",\"sensor\":\"water\",\"raw\":%d,\"pct\":%d,\"rssi\":%d,\"snr\":%.1f}",
      waterRaw, waterPct, lastRssi, lastSnr);
    pub("lora/water", p);
  }
  // ---- Πακέτο κίνησης: {"type":"pir","id":"A1B2","m":1} ----
  //   m = 1 κίνηση, 0 ησυχία. Το Node A το στέλνει σε κάθε αλλαγή (δύο
  //   φορές) και κάθε 30 s. Ανάβουμε το LED "alarm" (GPIO 4) όσο υπάρχει
  //   κίνηση, και ενημερώνουμε το MQTT μόνο όταν αλλάξει κάτι.
  else if (msg.indexOf("\"pir\"") >= 0) {
    static bool first = true;
    bool m = jsonInt(msg, "\"m\":", 0) != 0;
    if (m == motionState && !first) return;               // τίποτα καινούριο
    first = false;
    motionState = m;
    digitalWrite(FLAME_OUT, motionState || flameState);
    char p[110];
    snprintf(p, sizeof(p),
      "{\"source\":\"LoRa\",\"sensor\":\"pir\",\"state\":\"%s\",\"rssi\":%d}",
      motionState ? "DETECTED" : "CLEAR", lastRssi);
    pub("lora/motion", p);
  }
  // ---- Πακέτο κουμπιού: {"type":"btn","id":"A1B2","n":123} ----
  //   n = αύξων αριθμός πατήματος
  // Κάθε πάτημα ΑΛΛΑΖΕΙ την τρέχουσα κατάσταση του LED (toggle). Έτσι το
  // κουμπί δουλεύει σωστά και όταν το LED το άναψες από το Home Assistant.
  // Στο LoRa δεν υπάρχει επιβεβαίωση παραλαβής, γι' αυτό το Node A στέλνει
  // κάθε πάτημα ΔΥΟ φορές. Αν έρθουν και τα δύο, το δεύτερο έχει το ίδιο n
  // και το αγνοούμε (αλλιώς το LED θα άλλαζε δύο φορές = καθόλου).
  else if (msg.indexOf("\"btn\"") >= 0) {
    static long lastN = -1;
    long n = jsonInt(msg, "\"n\":", -2);
    if (n >= 0 && n == lastN) return;                     // το αντίγραφο
    lastN = n;
    pubEvent("lora/button");                              // "πατήθηκε το κουμπί LoRa"
    loraLedState = !loraLedState;
    digitalWrite(LED_LORA, loraLedState);

    char p[96];
    snprintf(p, sizeof(p),
      "{\"source\":\"LoRa\",\"sensor\":\"button\",\"led\":\"%s\",\"rssi\":%d}",
      loraLedState ? "ON" : "OFF", lastRssi);
    pub("lora/led", p);
  }
  // ---- Άγνωστο πακέτο ----
  else {
    Serial.println("[LoRa] άγνωστο μήνυμα, αγνοείται");
  }
}

// =====================================================================
//  SETUP
// =====================================================================
void setup() {
  Serial.begin(115200);
  // ΣΗΜΑΝΤΙΚΟ: όταν η πλακέτα είναι σε υπολογιστή αλλά ΚΑΝΕΝΑ πρόγραμμα δεν
  // διαβάζει τη θύρα USB, κάθε Serial.print "πάγωνε" περιμένοντας κάποιον
  // να το διαβάσει. Στις μετρήσεις, 35 από 40 εντολές του Home Assistant
  // δεν εκτελούνταν μέσα σε 3 s! Με 0 ms αναμονή, αν δεν ακούει κανείς το
  // μήνυμα απλώς πετιέται και ο κόμβος συνεχίζει κανονικά.
  Serial.setTxTimeoutMs(0);

  // ------------------------------------------------------------------
  //  ΚΑΘΑΡΙΣΜΑ ΡΑΔΙΟΥ ΣΤΗΝ ΕΚΚΙΝΗΣΗ  (πολύ σημαντικό!)
  // ------------------------------------------------------------------
  //  Πρόβλημα που βρήκαμε στις δοκιμές: αφού τρέξει το Zigbee, ένα απλό
  //  restart (κουμπί RESET, upload, ESP.restart) ΔΕΝ μηδενίζει το ράδιο
  //  2.4 GHz. Στην επόμενη εκκίνηση το WiFi είναι "κουφό": η σάρωση
  //  βρίσκει 0 δίκτυα (reason 201), ενώ ο router είναι δίπλα. Μόνο το
  //  κόψιμο ρεύματος το διόρθωνε.
  //  Λύση: αν η εκκίνηση ΔΕΝ είναι από ρεύμα (POWERON) ούτε από deep
  //  sleep, κάνουμε ένα στιγμιαίο deep sleep 0.3 s. Το deep sleep σβήνει
  //  εντελώς το ράδιο, όπως το κόψιμο ρεύματος, και ξυπνάμε "καθαροί".
  esp_reset_reason_t why = esp_reset_reason();
  if (why != ESP_RST_POWERON && why != ESP_RST_DEEPSLEEP) {
    esp_sleep_enable_timer_wakeup(300000);   // 0.3 s σε μικροδευτερόλεπτα
    esp_deep_sleep_start();                  // δεν επιστρέφει: ξαναξεκινάει το setup()
  }
  delay(500);

  // ---- Ταυτότητα της συσκευής: τα 4 τελευταία ψηφία της MAC ----
  // Κάθε ESP32 έχει μοναδική διεύθυνση MAC από το εργοστάσιο. Τη
  // χρησιμοποιούμε για όνομα, ώστε δύο gateway να μην έχουν το ίδιο.
  uint64_t mac = ESP.getEfuseMac();
  char idbuf[5];
  snprintf(idbuf, sizeof(idbuf), "%02X%02X", (uint8_t)(mac >> 32), (uint8_t)(mac >> 40));
  devId  = idbuf;
  apName = "LoRaZigbee-" + devId;
  loadConfig();
  Serial.printf("\nLoRa Zigbee Gateway %s · έκδοση " FW_VERSION "\n", devId.c_str());

  // ---- Έξοδοι ----
  pinMode(LED_LORA,  OUTPUT);
  pinMode(LED_ZB,    OUTPUT);
  pinMode(FLAME_OUT, OUTPUT);
  pinMode(BOOT_BTN,  INPUT_PULLUP);

#if !RGB_IS_WS2812
  // PWM για κλασικό RGB: 5 kHz, 8-bit (0-255)
  ledcAttach(RGB_PIN,   5000, 8);
  ledcAttach(RGB_G_PIN, 5000, 8);
  ledcAttach(RGB_B_PIN, 5000, 8);
#endif
  writeRgb(0, 0, 0);

  // ---- Τεστ λυχνιών στην εκκίνηση ----
  // Ανάβει κάθε έξοδο για 0.4 s με τη σειρά, ώστε να ελέγχεις με το
  // μάτι την καλωδίωση: LED LoRa (GPIO 2) -> LED Zigbee (3) -> alarm (4)
  // -> RGB κόκκινο (5) -> πράσινο (6) -> μπλε (7). Αν κάποιο δεν ανάψει,
  // το καλώδιό του δεν είναι στο σωστό pin (ή είναι ανάποδα + / -).
  Serial.println("Τεστ λυχνιών: LoRa(2) Zigbee(3) alarm(4) R(5) G(6) B(7)");
  digitalWrite(LED_LORA, HIGH);  delay(400); digitalWrite(LED_LORA, LOW);
  digitalWrite(LED_ZB, HIGH);    delay(400); digitalWrite(LED_ZB, LOW);
  digitalWrite(FLAME_OUT, HIGH); delay(400); digitalWrite(FLAME_OUT, LOW);
  writeRgb(255, 0, 0); delay(400);
  writeRgb(0, 255, 0); delay(400);
  writeRgb(0, 0, 255); delay(400);
  writeRgb(0, 0, 0);

  // ---- LoRa (ίδιες ρυθμίσεις με το Node A) ----
  // Αν λείπει το SX1278 ΔΕΝ κολλάμε: συνεχίζουμε με WiFi/MQTT/Zigbee.
  loraOk = beginLoRa();
  if (!loraOk) Serial.println("LoRa init FAILED - έλεγξε την καλωδίωση (συνεχίζουμε χωρίς LoRa)");
  else         Serial.println("LoRa OK");

  // ---- Δεν υπάρχουν ρυθμίσεις; -> λειτουργία ρύθμισης ----
  if (!configured()) {
    startPortal();
    return;
  }

  // ---- WiFi ΠΡΙΝ το Zigbee ----
  // Ξεκινάμε πρώτα WiFi ώστε να έχει "κλειδώσει" κανάλι, και μετά
  // το Zigbee μοιράζεται το ράδιο μαζί του.
  bool wifiOk = connectWiFi();
  if (wifiOk && !cfg.verified) {
    cfg.verified = true;                 // οι ρυθμίσεις δουλεύουν: κράτα τες
    saveConfig();
  }
  if (!wifiOk && !cfg.verified) {
    // Νέες ρυθμίσεις που δεν συνδέθηκαν ΟΥΤΕ ΜΙΑ φορά: μάλλον λάθος
    // κωδικός. Γυρνάμε στη φόρμα για να τον διορθώσει ο χρήστης.
    // (Αν έχουν δουλέψει έστω μία φορά, ΔΕΝ ανοίγουμε φόρμα: απλώς
    // έπεσε ο router και ξαναδοκιμάζουμε μόνοι μας.)
    portalMsg = "Δεν μπόρεσα να συνδεθώ στο WiFi «" + esc(cfg.ssid) + "». Έλεγξε το όνομα και τον κωδικό.";
    startPortal();
    return;
  }
  mqtt.setServer(cfg.mhost.c_str(), cfg.mport);
  mqtt.setCallback(onMqttMessage);       // ποια συνάρτηση καλείται όταν έρθει εντολή
  net.setConnectionTimeout(700);         // πόσο περιμένουμε τον server να "σηκώσει" (αντί για 3 s)
  mqtt.setSocketTimeout(2);              // πόσο περιμένουμε απάντηση αν ο server σωπάσει (αντί για 15 s)
  mqtt.setBufferSize(1024);              // τα μηνύματα discovery είναι μεγάλα (~600 bytes)
  startWeb();                            // σελίδα κατάστασης στο http://<IP>/

#if USE_ZIGBEE
  // ---- Zigbee (End Device) ----
  zbRgb.setManufacturerAndModel("Thesis", "NodeB-Actuators");

  // Συνδέουμε κάθε endpoint με τη συνάρτηση που θα καλείται
  zbRgb.onLightChangeRgb(onRgbChange);
  zbLed.onLightChange(onLedZbChange);
  zbFlame.onLightChange(onFlameChange);

  Zigbee.addEndpoint(&zbRgb);
  Zigbee.addEndpoint(&zbLed);
  Zigbee.addEndpoint(&zbFlame);

  // ΣΥΝΥΠΑΡΞΗ WiFi + Zigbee: το ESP32-C6 έχει ΕΝΑ ράδιο 2.4 GHz.
  // Με αυτή την κλήση ο "διαιτητής" (coexistence) μοιράζει τον χρόνο
  // του ράδιου ανάμεσα στα δύο. Το WiFi πρέπει να έχει ήδη ξεκινήσει.
  // Η Espressif το υποστηρίζει για WiFi station + Zigbee End Device.
  esp_coex_wifi_i154_enable();

  // Αν το Node B είχε ήδη μπει σε δίκτυο και ο Node A είναι κλειστός,
  // το begin() αποτυγχάνει. ΔΕΝ κάνουμε restart (θα γινόταν ατέρμονο
  // loop): συνεχίζουμε με WiFi/MQTT/LoRa. Όταν ανάψει ο Node A, πάτα
  // RESET στο Node B για να ξαναμπεί στο Zigbee.
  zbOk = Zigbee.begin();          // χωρίς όρισμα = End Device

  // ΠΟΙΟΣ ΠΑΙΡΝΕΙ ΤΟ ΡΑΔΙΟ: WiFi και Zigbee το μοιράζονται, και ένας "διαιτητής"
  // αποφασίζει με βάση προτεραιότητες. Με τις προεπιλογές το Zigbee είναι χαμηλά,
  // και κάποιες εντολές του Node A έφταναν με καθυστέρηση 1-3 s (περίμεναν το
  // WiFi να ελευθερώσει το ράδιο). Ανεβάζουμε το Zigbee ένα σκαλί: οι εντολές
  // του είναι λίγες και μικρές, ενώ το MQTT αντέχει λίγα ms αναμονής.
  // ΠΕΙΡΑΜΑΤΙΚΟ, κλειστό: δεν προλάβαμε να μετρήσουμε αν βοηθάει ή αν χαλάει το
  // WiFi (ο MQTT server ήταν εκτός λειτουργίας εκείνη την ώρα). Για δοκιμή βάλε
  // ZB_PRIORITY_BOOST 1 και μέτρα και τα δύο: εντολές Zigbee ΚΑΙ εντολές MQTT.
#if ZB_PRIORITY_BOOST
  if (zbOk) {
    esp_ieee802154_coex_config_t coex = esp_ieee802154_get_coex_config();
    coex.txrx    = IEEE802154_MIDDLE;      // κανονική λήψη / αποστολή (προεπιλογή: LOW)
    coex.txrx_at = IEEE802154_HIGH;        // προγραμματισμένη αποστολή, π.χ. επιβεβαιώσεις
    esp_ieee802154_set_coex_config(coex);
  }
#endif
  if (!zbOk) {
    Serial.println("Zigbee δεν ξεκίνησε (είναι αναμμένο το Node A;) - συνεχίζουμε χωρίς Zigbee");
    return;
  }

  // Περιμένουμε το πολύ 10 s να μπει στο δίκτυο του Node A.
  // (Ο Node A πρέπει να έχει ανοίξει μέσα στα τελευταία 3 λεπτά.)
  // Αν δεν βρεθεί, ΣΥΝΕΧΙΖΟΥΜΕ: το Zigbee ψάχνει μόνο του στο
  // παρασκήνιο, ενώ το loop() ήδη ακούει LoRa.
  Serial.print("Σύνδεση στο Zigbee δίκτυο");
  uint32_t zbStart = millis();
  while (!Zigbee.connected() && millis() - zbStart < 10000) {
    Serial.print(".");
    delay(200);
  }
  if (Zigbee.connected()) Serial.println(" OK");
  else Serial.println(" όχι ακόμα (συνεχίζει στο παρασκήνιο, το LoRa δουλεύει)");
#else
  Serial.println("Zigbee ΑΠΕΝΕΡΓΟΠΟΙΗΜΕΝΟ (USE_ZIGBEE 0): μόνο LoRa -> MQTT");
#endif
}

// =====================================================================
//  LOOP
// =====================================================================
void loop() {
  // Πόσο κράτησε ο προηγούμενος γύρος; (για το διαγνωστικό "κολλήματος")
  static uint32_t loopStart = 0;
  uint32_t nowMs = millis();
  if (loopStart && nowMs - loopStart > loopMaxMs) loopMaxMs = nowMs - loopStart;
  loopStart = nowMs;

  // ----------------------------------------------------------------
  //  0. Πάντα: web server, εντολές από USB, κουμπί BOOT, restart
  // ----------------------------------------------------------------
  web.handleClient();
  handleSerial();
  checkBootButton();
  if (restartAt && millis() > restartAt) ESP.restart();

  // ----------------------------------------------------------------
  //  Λειτουργία ρύθμισης: μόνο η φόρμα, τίποτα άλλο
  // ----------------------------------------------------------------
  if (portalMode) {
    dns.processNextRequest();
    // Μπλε που αναβοσβήνει αργά = "περιμένω ρυθμίσεις"
    if (digitalRead(BOOT_BTN) == HIGH) writeRgb(0, 0, (millis() / 600) % 2 ? 60 : 0);
    delay(5);
    return;
  }

  // Μήνυμα μία φορά όταν το Zigbee συνδεθεί αργότερα (μετά το setup)
#if USE_ZIGBEE
  static bool zbWasConnected = false;
  if (zbOk && Zigbee.connected() && !zbWasConnected) {
    zbWasConnected = true;
    Serial.println("[Zigbee] συνδέθηκε στο δίκτυο του Node A");
    // Κανόνας του Zigbee: μια ΣΒΗΣΤΗ λάμπα αγνοεί τις εντολές χρώματος.
    // Μετά από κάθε restart το RGB endpoint ξεκινάει σβηστό, οπότε το
    // "ανάβουμε" εμείς (λογικά, με πλήρη φωτεινότητα) για να δέχεται
    // τα χρώματα από το ποτενσιόμετρο του Node A.
    zbRgb.setLightState(true);
    zbRgb.setLightLevel(255);
  }
#endif

  // ----------------------------------------------------------------
  //  1. Συντήρηση WiFi / MQTT (επανασύνδεση αν χαθούν)
  // ----------------------------------------------------------------
  static uint32_t lastWifiTry = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - lastWifiTry > 10000) {
    lastWifiTry = millis();
    WiFi.reconnect();
  }
  ensureMQTT();
  mqtt.loop();   // πρέπει να καλείται συχνά για να μένει ζωντανή η σύνδεση

  // ----------------------------------------------------------------
  //  2. LoRa: ήρθε πακέτο;
  // ----------------------------------------------------------------
  //  "Φύλακας" δέκτη: το Node A στέλνει νερό κάθε 5 s. Αν περάσουν 20 s
  //  χωρίς ΚΑΝΕΝΑ πακέτο, ή το Node A είναι κλειστό, ή ο δέκτης SX1278
  //  "κούφανε" (το είδαμε στις δοκιμές: έμενε κουφός μέχρι RESET). Και
  //  στις δύο περιπτώσεις δεν χάνουμε τίποτα αν τον ξαναξεκινήσουμε:
  //  παίρνει 10 ms. Έτσι η πλακέτα διορθώνεται μόνη της.
  if (millis() - lastLoRaRxAt > 20000) {
    static bool told = false;
    if (lastLoRaRxAt != 0 && !told) {
      told = true;
      Serial.println("[LoRa] καμία λήψη για 20 s - ξαναξεκινάω τον δέκτη (θα το κάνω σιωπηλά από εδώ και πέρα)");
    }
    lastLoRaRxAt = millis();
    LoRa.end();
    loraOk = beginLoRa();
  }
  int size = loraOk ? LoRa.parsePacket() : 0;   // 0 = τίποτα, >0 = μέγεθος πακέτου
  if (size > 0) {
    static String msg;                       // ο ίδιος χώρος για κάθε πακέτο (όχι νέα μνήμη κάθε φορά)
    static bool reserved = false;
    if (!reserved) { reserved = true; msg.reserve(160); }
    msg = "";
    while (LoRa.available()) { char ch = (char)LoRa.read(); if (msg.length() < 150) msg += ch; }
    lastRssi = LoRa.packetRssi();
    lastSnr  = LoRa.packetSnr();
    // Έλεγχος: τα δικά μας μηνύματα είναι JSON ({...}) και το RSSI είναι
    // ΠΑΝΤΑ αρνητικό. Αν όχι, το πακέτο είναι "σκουπίδια": συνήθως χαλαρό
    // καλώδιο SPI (MISO/MOSI/SCK/NSS) ή GND στο SX1278.
    bool valid = msg.length() >= 2 && msg[0] == '{' &&
                 msg[msg.length() - 1] == '}' && lastRssi < 0;
    if (!valid) {
      // Με RSSI κάτω από -110 dBm είναι απλώς θόρυβος ή ξένη εκπομπή στα 433 MHz
      // που ο δέκτης "νόμισε" για πακέτο (συμβαίνει πιο συχνά με SF7): αγνοείται
      // σιωπηλά. Με δυνατό σήμα και σκουπίδια μέσα, φταίνε μάλλον τα καλώδια.
      if (lastRssi > -110)
        Serial.printf("[LoRa] ΚΑΤΕΣΤΡΑΜΜΕΝΟ πακέτο (μήκος %d, RSSI %d) - έλεγξε τα καλώδια του SX1278\n",
                      msg.length(), lastRssi);
    } else {
      lastLoRaRxAt = millis();
      Serial.printf("[LoRa RX %d dBm, SNR %.1f] %s\n", lastRssi, lastSnr, msg.c_str());
      handleLoRaPacket(msg);
    }
  }

  // ----------------------------------------------------------------
  //  3. Zigbee: έγινε κάποια αλλαγή από τα callbacks; -> MQTT
  // ----------------------------------------------------------------
  // Επαναφορά της κατάστασης πριν την επανεκκίνηση (δες "ΜΝΗΜΗ" πιο πάνω).
  // Όσο μαζεύουμε τις παλιές τιμές ΔΕΝ δημοσιεύουμε τις "σβηστές" τιμές της
  // εκκίνησης, για να μη σβήσουμε αυτό που θέλουμε να διαβάσουμε.
  if (restoreUntil) {
    if (millis() < restoreUntil) return;
    restoreUntil = 0;
    mqtt.unsubscribe((cfg.base + "/lora/led").c_str());
    mqtt.unsubscribe((cfg.base + "/zigbee/led").c_str());
    mqtt.unsubscribe((cfg.base + "/rgb/state").c_str());
    zbBtnPressed = false;                 // ό,τι "πάτημα" είδαμε ως τώρα ήταν η εκκίνηση
    if (restLora >= 0) {
      String on = restLora ? "ON" : "OFF";
      onMqttMessage((char*)(cfg.base + "/cmd/lora_led").c_str(), (uint8_t*)on.c_str(), on.length());
    }
    if (restZb >= 0) {
      String on = restZb ? "ON" : "OFF";
      onMqttMessage((char*)(cfg.base + "/cmd/zb_led").c_str(), (uint8_t*)on.c_str(), on.length());
    }
    if (restRgb.length())
      onMqttMessage((char*)(cfg.base + "/cmd/rgb").c_str(), (uint8_t*)restRgb.c_str(), restRgb.length());
    Serial.println("[μνήμη] επαναφορά της κατάστασης πριν την επανεκκίνηση");
  }

  if (zbBtnPressed) {
    zbBtnPressed = false;
    pubEvent("zigbee/button");             // "πατήθηκε το κουμπί Zigbee"
  }
  if (zbLedDirty) {
    zbLedDirty = false;
    char p[80];
    snprintf(p, sizeof(p),
      "{\"source\":\"Zigbee\",\"sensor\":\"button\",\"led\":\"%s\"}",
      zbLedState ? "ON" : "OFF");
    pub("zigbee/led", p);
  }

  if (flameDirty) {
    flameDirty = false;
    char p[80];
    snprintf(p, sizeof(p),
      "{\"source\":\"Zigbee\",\"sensor\":\"flame\",\"state\":\"%s\"}",
      flameState ? "FIRE" : "OK");
    pub("zigbee/flame", p);
  }

  // Το Zigbee στέλνει το χρώμα σε ΔΥΟ κομμάτια (συντεταγμένες X και Y),
  // οπότε το callback καλείται 2 φορές: η πρώτη με "μισό" (παλιό) χρώμα.
  // Περιμένουμε 150 ms ησυχίας και κάνουμε ΕΝΑ publish με το τελικό.
  if (rgbDirty && millis() - rgbChangedAt >= 150) {
    rgbDirty = false;
    char p[100];
    snprintf(p, sizeof(p),
      "{\"source\":\"Zigbee\",\"sensor\":\"potentiometer\",\"r\":%u,\"g\":%u,\"b\":%u}",
      rgbR, rgbG, rgbB);
    pub("zigbee/rgb", p);

    // Και η κατάσταση της "λάμπας RGB" για το Home Assistant. Αν το χρώμα
    // ήρθε από το ποτενσιόμετρο (Zigbee), η λάμπα θεωρείται αναμμένη.
    if (rgbR || rgbG || rgbB) { rgbOn = true; rgbWantR = rgbR; rgbWantG = rgbG; rgbWantB = rgbB; }
    else rgbOn = false;
    snprintf(p, sizeof(p),
      "{\"state\":\"%s\",\"color_mode\":\"rgb\",\"color\":{\"r\":%u,\"g\":%u,\"b\":%u}}",
      rgbOn ? "ON" : "OFF", rgbWantR, rgbWantG, rgbWantB);
    pub("rgb/state", p);
  }

  // ----------------------------------------------------------------
  //  4. Συνολική κατάσταση κάθε 30 s, χωρισμένη ανά πρωτόκολλο
  // ----------------------------------------------------------------
  static uint32_t lastStatus = 0;
  if (millis() - lastStatus > 30000) {
    lastStatus = millis();
    // ESP.getFreeHeap()    = ελεύθερη μνήμη τώρα
    // ESP.getMinFreeHeap() = η χαμηλότερη που έφτασε ποτέ από την εκκίνηση.
    // Αν η δεύτερη πέφτει συνέχεια μέρα με τη μέρα, υπάρχει διαρροή μνήμης.
    char p[360];
    snprintf(p, sizeof(p),
      "{\"lora\":{\"water_pct\":%d,\"led\":\"%s\",\"motion\":\"%s\",\"rssi\":%d,\"snr\":%.1f},"
      "\"zigbee\":{\"flame\":\"%s\",\"led\":\"%s\",\"rgb\":[%u,%u,%u]},"
      "\"sys\":{\"heap\":%u,\"heap_min\":%u,\"loop_max_ms\":%u,\"uptime_s\":%u}}",
      waterPct, loraLedState ? "ON" : "OFF", motionState ? "DETECTED" : "CLEAR", lastRssi, lastSnr,
      flameState ? "FIRE" : "OK", zbLedState ? "ON" : "OFF", rgbR, rgbG, rgbB,
      (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(), (unsigned)loopMaxMs, (unsigned)(millis() / 1000));
    pub("status", p);
    loopMaxMs = 0;                          // νέα μέτρηση για το επόμενο μισό λεπτό
  }
}
