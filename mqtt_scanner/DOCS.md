# MQTT Scanner

Σκανάρει τα μηνύματα MQTT, δείχνει από πού ήρθε το καθένα (LoRa ή Zigbee) και φτιάχνει αυτόματα οντότητες στο Home Assistant.

## Ρυθμίσεις

| Ρύθμιση | Τι κάνει | Default |
|---|---|---|
| `topic` | Ποια topics να ακούει (`#` = όλα από κάτω). Πολλά χωρισμένα με κόμμα: `home/lora/#,home/zigbee/#` | `home/#` |
| `auto_discovery` | Να φτιάχνει μόνο του οντότητες μέσω MQTT Discovery | `true` |
| `discovery_prefix` | Το prefix που ακούει το Home Assistant | `homeassistant` |
| `auto_dashboard` | Αν είναι ενεργό, φτιάχνει μόνο του ένα dashboard με ό,τι βρει | `true` |
| `dashboard_title` | Ο τίτλος του dashboard στο πλάι | `Αισθητήρες MQTT` |

## Το αυτόματο dashboard

Λίγα δευτερόλεπτα αφού βρει τις πρώτες οντότητες, η εφαρμογή φτιάχνει ένα dashboard στο πλάι (διεύθυνση `/mqtt-scanner-auto`). Έχει μία ενότητα ανά πηγή (LoRa, Zigbee, Άλλα) και διαλέγει κάρτα ανάλογα με την τιμή: ρολόι για ποσοστά, πλακίδια για αριθμούς και καταστάσεις, δείγμα χρώματος για `r`/`g`/`b`, και γράφημα της τελευταίας ώρας.

Κάθε φορά που εμφανίζεται νέα οντότητα, το dashboard **ξαναγράφεται ολόκληρο**. Αν θέλεις να το αλλάξεις με το χέρι, φτιάξε δικό σου αντίγραφο ή κλείσε το `auto_dashboard`. Για να το σβήσεις: Settings → Dashboards.

## Χρήση

1. Start.
2. **Open Web UI**: live πίνακας με όλα τα topics, χωρισμένα σε LoRa και Zigbee.
3. Settings → Devices & services → MQTT: εμφανίζονται οι συσκευές **MQTT Scanner · LoRa** και **MQTT Scanner · Zigbee**.

Το **Log** δείχνει κάθε μήνυμα και κάθε νέα οντότητα που δημιουργείται.
