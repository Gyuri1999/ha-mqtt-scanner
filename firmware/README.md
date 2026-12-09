# Κώδικας των δύο κόμβων (Arduino, ESP32-C6)

| | Node A: `node_a_sensors` | Node B: `node_b_gateway` |
|---|---|---|
| Ρόλος | Αισθητήρες και κουμπιά. Στέλνει με LoRa και Zigbee. Δεν έχει WiFi | Λαμβάνει LoRa και Zigbee, στέλνει στο MQTT με WiFi |
| Zigbee | Coordinator | End Device |

## Τι χρειάζεται

- Arduino IDE (ή VS Code με arduino-cli) και **esp32 by Espressif Systems 3.x** (δοκιμάστηκε με 3.3.10).
- Βιβλιοθήκες: **LoRa** (Sandeep Mistry) και **PubSubClient** (Nick O'Leary).

## Ρυθμίσεις πλακέτας (Tools)

| | Node A | Node B |
|---|---|---|
| Board | ESP32C6 Dev Module | ESP32C6 Dev Module |
| USB CDC On Boot | Enabled | Enabled |
| Zigbee mode | Zigbee ZCZR (coordinator/router) | Zigbee ED (end device) |
| Partition Scheme | Zigbee ZCZR 4MB with spiffs | **Custom** (χρησιμοποιεί το `partitions.csv` δίπλα στο `.ino`) |
| Erase All Flash | Μόνο όταν θες νέο δίκτυο Zigbee | Μόνο όταν θες νέο δίκτυο Zigbee |

## Ρυθμίσεις WiFi και MQTT: όχι μέσα στον κώδικα (έκδοση 2)

Το Node B δεν έχει πια WiFi και MQTT γραμμένα στον κώδικα. Στην πρώτη εκκίνηση βγάζει δικό του WiFi `LoRaZigbee-XXXX`. Συνδέεσαι με το κινητό, ανοίγει μια φόρμα (ή γράφεις `192.168.4.1`) και δίνεις WiFi και MQTT server. Οι ρυθμίσεις αποθηκεύονται στη μνήμη της πλακέτας.

| Θέλω να… | Πώς |
|---|---|
| δώσω ρυθμίσεις από το κινητό | WiFi `LoRaZigbee-XXXX` → φόρμα → Αποθήκευση |
| δώσω ρυθμίσεις από το USB | Serial Monitor (115200): `set ssid …`, `set wpass …`, `set mhost …`, `set muser …`, `set mpass …`, και στο τέλος `save`. Με `help` βλέπεις όλες τις εντολές |
| δω την κατάσταση | `http://<IP της πλακέτας>/` |
| αλλάξω ρυθμίσεις | `http://<IP της πλακέτας>/setup` |
| ξεκινήσω από την αρχή | κράτα το κουμπί **BOOT** 5 s (ή `factory` στο Serial Monitor) |

Μόλις συνδεθεί στον MQTT server, το Node B δηλώνει μόνο του τη συσκευή «LoRa Zigbee Gateway XXXX» και 18 οντότητες στο Home Assistant (MQTT Discovery). Τα κουμπιά του Node A εμφανίζονται ως γεγονότα (`home/lora/button`, `home/zigbee/button`), και υπάρχουν δύο κουμπιά μέσα στο Home Assistant που τα «πατάνε» (`home/cmd/lora_btn`, `home/cmd/zb_btn`). Τα δύο LED είναι διακόπτες και το RGB λάμπα με χρώμα: το Home Assistant γράφει `ON`/`OFF` στα `home/cmd/lora_led`, `home/cmd/zb_led` και JSON στο `home/cmd/rgb`, και το Node B τα εκτελεί. Το HTML των σελίδων είναι στο `node_b_gateway/portal.h`.

Έτοιμα μεταγλωττισμένα αρχεία για φόρτωμα από τον browser υπάρχουν στο `docs/install/`. Αναλυτικός οδηγός: `docs/odigos_etoimo_proion.pdf`.

## Ζευγάρωμα και αξιοπιστία

- Κάθε Node A γράφει στα πακέτα LoRa το αναγνωριστικό του (`"id":"XXXX"`, από τη MAC). Το Node B κρατάει το πρώτο που θα ακούσει και αγνοεί τα υπόλοιπα. Σβήνεται με επαναφορά εργοστασίου.
- Τα κουμπιά αλλάζουν (toggle) την τρέχουσα κατάσταση του LED, ώστε να δουλεύουν σωστά μαζί με τον έλεγχο από το Home Assistant. Το κουμπί LoRa στέλνει κάθε πάτημα δύο φορές με τον ίδιο αύξοντα αριθμό `"n"`, και το Node B αγνοεί το αντίγραφο.
- Μετά από επανεκκίνηση το Node B ξαναφέρνει μόνο του τα LED και το χρώμα RGB στην κατάσταση που είχαν: τη διαβάζει από τα retained μηνύματα του MQTT broker, χωρίς να γράφει στη flash.
- Αν το SX1278 κολλήσει, και οι δύο κόμβοι το ξαναξεκινούν μόνοι τους: το Node A όταν μια εκπομπή δεν τελειώνει σε 3 s, το Node B όταν δεν λάβει τίποτα για 20 s.

## Διακόπτες μέσα στον κώδικα

| Διακόπτης | Αρχείο | Τιμές |
|---|---|---|
| `USE_ZIGBEE` | Node B | `1` = LoRa + Zigbee (κανονικά). `0` = μόνο LoRa (τότε Zigbee mode = Disabled) |
| `USE_PIR` | Node A | `1` = στο GPIO 6 είναι ψηφιακός αισθητήρας κίνησης (PIR), η κίνηση στέλνεται με LoRa και εμφανίζεται στο Home Assistant ως «Κίνηση». `0` = αναλογικός flame sensor, όπως στην αρχική άσκηση (με Zigbee) |
| `LORA_FREQ`, `LORA_SYNC` | και τα δύο | Κανάλι 434,4 MHz και κωδικός δικτύου `0x5A`. Ίδια και στους δύο κόμβους. Άλλαξέ τα αν υπάρχει άλλο κιτ LoRa κοντά |
| `BTN_TO_GND` | Node A | `0` = κουμπιά Gravity (breadboard). `1` = κουμπιά προς GND, όπως στο PCB |
| `RGB_COMMON_ANODE` | Node B | `false` = RGB κοινής καθόδου. `true` = κοινής ανόδου |
| `LORA_NSS`, `LORA_RST` | και τα δύο | GPIO 18 και 19. Αν τα έχεις συνδέσει ανάποδα, ο κώδικας το βρίσκει μόνος του |

## Σειρά εκκίνησης

1. Ανέβασε και άναψε το **Node A**. Ανοίγει το δίκτυο Zigbee για 3 λεπτά.
2. Μέσα σε αυτά τα 3 λεπτά άναψε το **Node B**.
3. Αν το Node B δεν έχει ρυθμίσεις, αναβοσβήνει μπλε και περιμένει στο WiFi `LoRaZigbee-XXXX`. Αλλιώς στο Serial Monitor (115200) πρέπει να δεις: `LoRa OK`, `WiFi.... OK`, `MQTT connected`, `[Zigbee] συνδέθηκε στο δίκτυο του Node A`.

Αν αλλάξεις πλακέτα στο Node B: κράτα πατημένο το κουμπί Zigbee 3 s ενώ δίνεις ρεύμα στο Node A (reset δικτύου), και ανέβασε το Node B μία φορά με Erase All Flash.

Τα ευρήματα από τις δοκιμές (π.χ. γιατί το Node B κάνει ένα στιγμιαίο deep sleep στην εκκίνηση) είναι στο `docs/odigos_lora_zigbee_ha.pdf`, σελίδες 2–4.


## Ταχύτητα και μνήμη (έκδοση 2.4.0)

Τρία πράγματα που έκαναν τα κουμπιά να «κολλάνε», και πώς λύθηκαν:

| Πρόβλημα | Τι μετρήθηκε | Λύση |
|---|---|---|
| Πλακέτα σε USB χωρίς ανοιχτό Serial Monitor: κάθε `Serial.print` πάγωνε περιμένοντας αναγνώστη | 35 από 40 εντολές του Home Assistant δεν εκτελέστηκαν μέσα σε 3 s | `Serial.setTxTimeoutMs(0)` και στους δύο κόμβους. Μετά: 40 από 40, διάμεσος 113 ms |
| MQTT server εκτός λειτουργίας: κάθε προσπάθεια σύνδεσης πάγωνε τον κόμβο 3 s, κάθε 3 s | Το Node B έπιασε 2 από 9 πακέτα LoRa | Αναμονή το πολύ 0,7 s, και προσπάθειες όλο και πιο αραιά (3, 6, 12, 24, 30 s) |
| Νέα μνήμη (`String`) σε κάθε μήνυμα | — | Σταθεροί χώροι που ξαναχρησιμοποιούνται (`topicBuf`, `static String` με `reserve`) |

Το Node B στέλνει κάθε 30 s στο `<base>/status` ένα πεδίο `sys`, που φαίνεται και στο Home Assistant (Διαγνωστικά):

- `heap`: ελεύθερη μνήμη τώρα (περίπου 244.000 bytes).
- `heap_min`: η χαμηλότερη από την εκκίνηση. Αν πέφτει μέρα με τη μέρα, υπάρχει διαρροή.
- `loop_max_ms`: ο πιο αργός γύρος του `loop()` στο τελευταίο μισό λεπτό (κανονικά 6–13 ms).
