// =====================================================================
//  portal.h — Οι σελίδες που δείχνει το Node B στον browser
// =====================================================================
//  Το Node B έχει μέσα του έναν μικρό web server. Εδώ είναι το HTML
//  των σελίδων του. Οι λέξεις μέσα σε %...% (π.χ. %SSID%) είναι "κενά"
//  που γεμίζει ο κώδικας πριν στείλει τη σελίδα.
//
//  Το R"rawliteral( ... )rawliteral" είναι τρόπος της C++ να γράψεις
//  κείμενο πολλών γραμμών χωρίς να βάζεις \" και \n παντού.
//  Το PROGMEM κρατάει το κείμενο στη flash και όχι στη RAM.
// =====================================================================
#pragma once

// Κοινή αρχή όλων των σελίδων: τίτλος και εμφάνιση (CSS).
const char PAGE_HEAD[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="el"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LoRa Zigbee Gateway</title>
<style>
 body{font-family:-apple-system,Segoe UI,Roboto,Arial,sans-serif;margin:0;background:#f2f4f7;color:#1f2933}
 .box{max-width:460px;margin:0 auto;padding:16px}
 h1{font-size:20px;margin:8px 0 2px}
 .sub{color:#52606d;font-size:13px;margin:0 0 14px}
 .card{background:#fff;border-radius:10px;padding:14px 16px;margin:0 0 12px;box-shadow:0 1px 3px rgba(0,0,0,.12)}
 h2{font-size:15px;margin:0 0 10px;color:#2f6fb5}
 label{display:block;font-size:13px;font-weight:600;margin:10px 0 3px}
 input{width:100%;box-sizing:border-box;font-size:16px;padding:9px 10px;border:1px solid #9aa5b1;border-radius:6px}
 small{display:block;color:#52606d;font-size:12px;margin-top:3px}
 button,.btn{display:block;width:100%;box-sizing:border-box;text-align:center;text-decoration:none;font-size:16px;font-weight:600;padding:12px;border:0;border-radius:8px;background:#2f6fb5;color:#fff;margin-top:6px}
 .btn.gray{background:#e4e7eb;color:#1f2933}
 .err{background:#fde8e8;border-left:4px solid #c0392b;padding:9px 12px;border-radius:4px;margin:0 0 12px;font-size:14px}
 .ok{background:#e3f6ea;border-left:4px solid #2e9e5b;padding:9px 12px;border-radius:4px;margin:0 0 12px;font-size:14px}
 table{width:100%;border-collapse:collapse;font-size:14px}
 td{padding:5px 0;border-bottom:1px solid #eef2f7;vertical-align:top}
 td:first-child{color:#52606d;width:46%}
 .g{color:#2e9e5b;font-weight:600}.r{color:#c0392b;font-weight:600}
 .nets{font-size:13px;color:#52606d;margin-top:4px}
 .nets a{display:inline-block;margin:3px 6px 0 0;padding:2px 8px;background:#eef2f7;border-radius:10px;color:#1f2933;text-decoration:none}
</style></head><body><div class="box">
<h1>LoRa Zigbee Gateway</h1>
<p class="sub">Συσκευή %ID% · έκδοση %VER%</p>
)rawliteral";

// Η φόρμα ρυθμίσεων. Τη βλέπεις (α) στην πρώτη εκκίνηση, όταν η πλακέτα
// βγάζει δικό της WiFi, και (β) αργότερα στο http://<IP>/setup.
const char PAGE_FORM[] PROGMEM = R"rawliteral(
%MSG%
<form method="post" action="/save">
<div class="card"><h2>1. Το WiFi του σπιτιού</h2>
 <label for="s">Όνομα δικτύου (SSID)</label>
 <input id="s" name="ssid" value="%SSID%" maxlength="32" required autocapitalize="none" autocorrect="off">
 <div class="nets">%NETS%</div>
 <label for="p">Κωδικός WiFi</label>
 <input id="p" name="wpass" type="password" maxlength="63" placeholder="%WPH%">
 <small>Μόνο δίκτυα 2.4 GHz. Το ESP32-C6 δεν βλέπει τα 5 GHz.</small>
</div>
<div class="card"><h2>2. Ο MQTT server</h2>
 <label for="h">Διεύθυνση (IP του Home Assistant)</label>
 <input id="h" name="mhost" value="%MHOST%" maxlength="63" required placeholder="π.χ. 192.168.1.50" autocapitalize="none" autocorrect="off">
 <label for="o">Θύρα</label>
 <input id="o" name="mport" value="%MPORT%" inputmode="numeric" maxlength="5">
 <label for="u">Χρήστης MQTT</label>
 <input id="u" name="muser" value="%MUSER%" maxlength="32" autocapitalize="none" autocorrect="off">
 <label for="q">Κωδικός MQTT</label>
 <input id="q" name="mpass" type="password" maxlength="63" placeholder="%MPH%">
</div>
<div class="card"><h2>3. Προαιρετικά</h2>
 <label for="b">Βασικό topic</label>
 <input id="b" name="base" value="%BASE%" maxlength="24" autocapitalize="none" autocorrect="off">
 <small>Άφησέ το «home». Άλλαξέ το μόνο αν έχεις δύο gateway στον ίδιο MQTT server.</small>
</div>
<button type="submit">Αποθήκευση και επανεκκίνηση</button>
</form>
%BACK%
<script>
document.querySelectorAll('.nets a').forEach(function(a){a.onclick=function(e){
  e.preventDefault();document.getElementById('s').value=a.textContent;document.getElementById('p').focus();};});
</script>
</div></body></html>)rawliteral";

// Σελίδα "αποθηκεύτηκε".
const char PAGE_SAVED[] PROGMEM = R"rawliteral(
<div class="ok"><b>Αποθηκεύτηκε.</b> Η συσκευή κάνει επανεκκίνηση και συνδέεται στο δίκτυο «%SSID%».</div>
<div class="card"><h2>Τι γίνεται τώρα</h2>
<p style="font-size:14px;margin:0">1. Το WiFi «%AP%» θα εξαφανιστεί. Σύνδεσε ξανά το κινητό σου στο WiFi του σπιτιού.<br><br>
2. Σε περίπου μισό λεπτό, στο Home Assistant θα εμφανιστεί μόνη της η συσκευή <b>LoRa Zigbee Gateway %ID%</b>
(Settings → Devices &amp; services → MQTT).<br><br>
3. Αν το WiFi «%AP%» ξαναεμφανιστεί, ο κωδικός του WiFi ήταν λάθος. Συνδέσου πάλι και διόρθωσέ τον.</p></div>
</div></body></html>)rawliteral";

// Σελίδα κατάστασης (κανονική λειτουργία, http://<IP>/). Ανανεώνεται μόνη της.
const char PAGE_STATUS[] PROGMEM = R"rawliteral(
<div class="card"><h2>Κατάσταση</h2><table>
<tr><td>WiFi</td><td>%WIFI%</td></tr>
<tr><td>MQTT server</td><td>%MQTT%</td></tr>
<tr><td>LoRa (SX1278)</td><td>%LORA%</td></tr>
<tr><td>Zigbee</td><td>%ZB%</td></tr>
<tr><td>Ζευγάρι (Node A)</td><td>%PAIR%</td></tr>
<tr><td>Σε λειτουργία</td><td>%UP%</td></tr>
</table></div>
<div class="card"><h2>Τελευταίες τιμές</h2><table>
<tr><td>Νερό (LoRa)</td><td>%WATER%</td></tr>
<tr><td>LED LoRa</td><td>%LLED%</td></tr>
<tr><td>LED Zigbee</td><td>%ZLED%</td></tr>
<tr><td>Φλόγα (Zigbee)</td><td>%FLAME%</td></tr>
<tr><td>Χρώμα RGB (Zigbee)</td><td>%RGB%</td></tr>
</table></div>
<a class="btn gray" href="/setup">Αλλαγή ρυθμίσεων</a>
<p class="sub" style="margin-top:12px">Επαναφορά εργοστασίου: κράτα πατημένο το κουμπί BOOT της πλακέτας για 5 δευτερόλεπτα.</p>
<script>setTimeout(function(){location.reload();},5000);</script>
</div></body></html>)rawliteral";
