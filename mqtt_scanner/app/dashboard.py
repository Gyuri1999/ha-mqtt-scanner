"""
=====================================================================
 dashboard.py — Φτιάχνει ΜΟΝΟ ΤΟΥ ένα dashboard στο Home Assistant
=====================================================================
 Τι κάνει:
   1. Παίρνει τη λίστα με τις οντότητες που "ανακοίνωσε" ο scanner.
   2. Ρωτάει το Home Assistant ποιο entity_id πήρε η καθεμία
      (π.χ. sensor.mqtt_scanner_lora_water_pct).
   3. Χτίζει ένα dashboard με μία ενότητα ανά πηγή (LoRa, Zigbee,
      Άλλο) και διαλέγει κάρτα ανάλογα με το είδος της τιμής:
        ποσοστό -> ρολόι (gauge)     αριθμός -> πλακίδιο + γράφημα
        ON/OFF, OK/FIRE -> πλακίδιο  r,g,b -> δείγμα χρώματος
   4. Το αποθηκεύει στο Home Assistant και το βάζει στο πλάι.

 Πώς μιλάει με το Home Assistant:
   Με WebSocket στο "ws://supervisor/core/websocket". Το Supervisor
   δίνει στην εφαρμογή ένα προσωρινό κλειδί (SUPERVISOR_TOKEN), αρκεί
   το config.yaml να έχει "homeassistant_api: true". Δεν γράφουμε
   πουθενά κωδικό.

 Το build_config() δεν χρειάζεται Home Assistant, άρα δοκιμάζεται
 και σε απλό υπολογιστή:  python3 dashboard.py
=====================================================================
"""

import json
import os

WS_URL = os.environ.get("HA_WS_URL", "ws://supervisor/core/websocket")
TOKEN = os.environ.get("SUPERVISOR_TOKEN", "")

# Το "όνομα" του dashboard στη διεύθυνση (πρέπει να έχει παύλα)
URL_PATH = "mqtt-scanner-auto"

# Σειρά και εικονίδιο κάθε πηγής
SOURCES = [
    ("LoRa", "mdi:radio-tower", "LoRa (433 MHz)"),
    ("Zigbee", "mdi:zigbee", "Zigbee (2.4 GHz)"),
]
OTHER = ("mdi:dots-horizontal-circle-outline", "Άλλα topics")

# Λέξη μέσα στο όνομα του πεδίου -> εικονίδιο
ICONS = [
    ("rssi", "mdi:wifi"), ("snr", "mdi:signal"), ("pct", "mdi:water-percent"),
    ("water", "mdi:water"), ("flame", "mdi:fire"), ("fire", "mdi:fire"),
    ("led", "mdi:led-on"), ("temp", "mdi:thermometer"), ("hum", "mdi:water-percent"),
    ("volt", "mdi:sine-wave"), ("current", "mdi:current-ac"), ("power", "mdi:flash"),
    ("energy", "mdi:lightning-bolt"), ("online", "mdi:lan-connect"), ("status", "mdi:lan-connect"),
    ("raw", "mdi:numeric"),
]
PERCENT_WORDS = ("pct", "percent", "humidity", "battery")


def icon_for(name):
    n = name.lower()
    for word, icon in ICONS:
        if word in n:
            return icon
    return "mdi:gauge"


def label_for(e):
    """'home/lora/water' + 'pct' -> 'water pct'.  Όταν το πεδίο δεν λέει
    κάτι παραπάνω ('led' + 'led', 'flame' + 'state') μένει μόνο το 'led'."""
    last = e["topic"].split("/")[-1]
    key = e.get("key")
    if not key or key == last or key in ("state", "value"):
        return last
    return f"{last} {key}"


# ---------------------------------------------------------------------
#  1. Χτίσιμο του dashboard (καθαρή συνάρτηση, χωρίς δίκτυο)
# ---------------------------------------------------------------------
def section_cards(title, icon, ents, history=True):
    """Οι κάρτες μίας ενότητας (μίας πηγής)."""
    cards = [{"type": "heading", "heading": title, "heading_style": "title", "icon": icon}]
    numeric = [e for e in ents if e["numeric"]]
    text = [e for e in ents if not e["numeric"]]

    # α) Ποσοστά -> ρολόι με χρώματα
    for e in numeric:
        if any(w in (e.get("key") or e["topic"]).lower() for w in PERCENT_WORDS):
            cards.append({
                "type": "gauge", "entity": e["entity_id"], "name": label_for(e),
                "min": 0, "max": 100, "needle": True,
                "severity": {"green": 0, "yellow": 50, "red": 80},
            })

    # β) r, g, b από το ίδιο topic -> δείγμα χρώματος
    by_topic = {}
    for e in numeric:
        by_topic.setdefault(e["topic"], {})[e.get("key")] = e["entity_id"]
    for topic, keys in by_topic.items():
        if {"r", "g", "b"} <= set(keys):
            r, g, b = keys["r"], keys["g"], keys["b"]
            tpl = ("{%% set r = states('%s')|int(0) %%}{%% set g = states('%s')|int(0) %%}"
                   "{%% set b = states('%s')|int(0) %%}"
                   "<font color=\"#{{ '%%02x%%02x%%02x' | format(r, g, b) }}\">██████████</font>"
                   "  R {{ r }} · G {{ g }} · B {{ b }}") % (r, g, b)
            cards.append({"type": "markdown", "title": f"Χρώμα ({topic.split('/')[-1]})", "content": tpl})

    # γ) Κείμενα (ON/OFF, OK/FIRE, online) και αριθμοί -> πλακίδια, δύο στη σειρά
    for e in text + numeric:
        cards.append({
            "type": "tile", "entity": e["entity_id"], "name": label_for(e),
            "icon": icon_for(label_for(e)), "grid_options": {"columns": 6},
        })

    # δ) Γράφημα της τελευταίας ώρας για τους αριθμούς (εκτός r/g/b)
    graph = [e["entity_id"] for e in numeric if e.get("key") not in ("r", "g", "b")][:6]
    if graph and history:                     # μόνο αν το HA κρατάει ιστορικό
        cards.append({"type": "history-graph", "title": "Τελευταία ώρα", "hours_to_show": 1,
                      "entities": [{"entity": x} for x in graph]})

    # ε) Από ποια topics ήρθαν
    tlist = sorted({e["topic"] for e in ents})
    cards.append({"type": "markdown",
                  "content": "**Topics:** " + ", ".join(f"`{t}`" for t in tlist)})
    return cards


def build_config(entities, title="Αισθητήρες MQTT", history=True):
    """entities: λίστα από dict {entity_id, source, topic, key, numeric}."""
    groups = {}
    for e in entities:
        groups.setdefault(e["source"], []).append(e)
    for g in groups.values():
        g.sort(key=lambda e: (e["topic"], e.get("key") or ""))

    sections = []
    for src, icon, heading in SOURCES:
        if src in groups:
            sections.append({"type": "grid", "cards": section_cards(heading, icon, groups.pop(src), history)})
    rest = [e for g in groups.values() for e in g]      # ό,τι δεν είναι LoRa/Zigbee
    if rest:
        sections.append({"type": "grid", "cards": section_cards(OTHER[1], OTHER[0], rest, history)})

    # Μικρά "σήματα" πάνω-πάνω: ένα για κάθε κείμενο LoRa/Zigbee (π.χ. φλόγα, LED)
    badges = [{"type": "entity", "entity": e["entity_id"], "name": f"{e['source']} · {label_for(e)}",
               "show_name": True}
              for e in entities if not e["numeric"] and e["source"] in ("LoRa", "Zigbee")][:6]

    return {"views": [{
        "title": title, "path": "live", "icon": "mdi:radar", "type": "sections",
        "max_columns": 3, "badges": badges, "sections": sections,
    }]}


# ---------------------------------------------------------------------
#  2. Επικοινωνία με το Home Assistant (WebSocket)
# ---------------------------------------------------------------------
class HA:
    """Ελάχιστος πελάτης για το WebSocket API του Home Assistant."""

    def __init__(self):
        import websocket                      # βιβλιοθήκη websocket-client
        self.ws = websocket.create_connection(WS_URL, timeout=20)
        self.n = 0
        self.ws.recv()                        # "auth_required"
        self.ws.send(json.dumps({"type": "auth", "access_token": TOKEN}))
        reply = json.loads(self.ws.recv())
        if reply.get("type") != "auth_ok":
            raise RuntimeError(f"το Home Assistant δεν δέχτηκε το κλειδί: {reply}")

    def call(self, type_, **data):
        self.n += 1
        self.ws.send(json.dumps({"id": self.n, "type": type_, **data}))
        while True:                           # αγνόησε ό,τι άλλο στείλει στο μεταξύ
            msg = json.loads(self.ws.recv())
            if msg.get("id") == self.n and msg.get("type") == "result":
                if not msg.get("success"):
                    raise RuntimeError(f"{type_}: {msg.get('error')}")
                return msg.get("result")

    def close(self):
        try:
            self.ws.close()
        except Exception:
            pass


def sync(announced, title="Αισθητήρες MQTT", log=print):
    """announced: dict unique_id -> {source, topic, key, numeric}.
    Επιστρέφει πόσες οντότητες μπήκαν στο dashboard."""
    if not TOKEN:
        log("[dashboard] δεν υπάρχει SUPERVISOR_TOKEN (τρέχει εκτός Home Assistant;)")
        return 0
    ha = HA()
    try:
        # unique_id -> entity_id, από το μητρώο οντοτήτων του HA
        registry = ha.call("config/entity_registry/list")
        ids = {r["unique_id"]: r["entity_id"] for r in registry if r.get("platform") == "mqtt"}
        ents = [dict(info, entity_id=ids[uid]) for uid, info in announced.items() if uid in ids]
        if not ents:
            return 0

        # Φτιάξε το dashboard αν δεν υπάρχει ήδη
        boards = ha.call("lovelace/dashboards/list")
        if not any(b.get("url_path") == URL_PATH for b in boards):
            ha.call("lovelace/dashboards/create", url_path=URL_PATH, title=title,
                    icon="mdi:view-dashboard", show_in_sidebar=True, require_admin=False,
                    mode="storage")
            log(f"[dashboard] νέο dashboard '{title}' στο πλάι")

        # Το γράφημα "τελευταία ώρα" θέλει την ενσωμάτωση History του HA
        history = "history" in ha.call("get_config").get("components", [])
        ha.call("lovelace/config/save", url_path=URL_PATH,
                config=build_config(ents, title, history))
        return len(ents)
    finally:
        ha.close()


def cleanup(log=print):
    """Καλείται όταν η εφαρμογή σταματά. Σβήνει το dashboard και επιστρέφει
    τα unique_id όλων των οντοτήτων που έχει φτιάξει ο scanner (και σε
    παλιότερες εκκινήσεις), για να τις σβήσει ο scanner από το MQTT."""
    if not TOKEN:
        return []
    ha = HA()
    try:
        registry = ha.call("config/entity_registry/list")
        uids = [r["unique_id"] for r in registry
                if r.get("platform") == "mqtt" and str(r.get("unique_id", "")).startswith("mqtt_scanner_")]
        for b in ha.call("lovelace/dashboards/list"):
            if b.get("url_path") == URL_PATH:
                ha.call("lovelace/dashboards/delete", dashboard_id=b["id"])
                log("[dashboard] το dashboard σβήστηκε")
        return uids
    finally:
        ha.close()


# ---------------------------------------------------------------------
#  3. Δοκιμή χωρίς Home Assistant:  python3 dashboard.py
# ---------------------------------------------------------------------
if __name__ == "__main__":
    demo = [
        dict(entity_id="sensor.water_pct", source="LoRa", topic="home/lora/water", key="pct", numeric=True),
        dict(entity_id="sensor.water_rssi", source="LoRa", topic="home/lora/water", key="rssi", numeric=True),
        dict(entity_id="sensor.led_led", source="LoRa", topic="home/lora/led", key="led", numeric=False),
        dict(entity_id="sensor.flame_state", source="Zigbee", topic="home/zigbee/flame", key="state", numeric=False),
        dict(entity_id="sensor.rgb_r", source="Zigbee", topic="home/zigbee/rgb", key="r", numeric=True),
        dict(entity_id="sensor.rgb_g", source="Zigbee", topic="home/zigbee/rgb", key="g", numeric=True),
        dict(entity_id="sensor.rgb_b", source="Zigbee", topic="home/zigbee/rgb", key="b", numeric=True),
        dict(entity_id="sensor.online", source="Άλλο", topic="home/nodeB/online", key=None, numeric=False),
    ]
    print(json.dumps(build_config(demo), ensure_ascii=False, indent=1))
