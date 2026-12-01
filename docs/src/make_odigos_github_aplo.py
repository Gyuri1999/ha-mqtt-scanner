# Φτιάχνει το odigos_github_vima_vima.html: ανέβασμα στο GitHub ΜΟΝΟ από την ιστοσελίδα,
# χωρίς εντολές, για αρχάριους, με πραγματικές εικόνες.
# Χρήση: python make_odigos_github_aplo.py
import os, re

HERE = os.path.dirname(os.path.abspath(__file__))
css = re.search(r"<style>.*?</style>", open(os.path.join(HERE, "odigos_github_windows.html"), encoding="utf-8").read(), re.S).group(0)
css = css.replace("</style>", """
.shot{margin:6pt 0 4pt;text-align:center;break-inside:avoid}
.shot img{width:78%;border:1px solid #9aa5b1;border-radius:5px}
.shot figcaption{font-size:8.5pt;color:#52606d;margin-top:2pt}
.n{display:inline-block;background:#d62828;color:#fff;border-radius:50%;width:13pt;height:13pt;line-height:13pt;text-align:center;font-size:8.5pt;font-weight:700}
</style>""")

N = lambda i: '<span class="n">%d</span>' % i
out = []
def add(s): out.append(s)
def shot(name, cap):
    add('<figure class="shot"><img src="../img/github/%s.jpg" alt="%s"><figcaption>%s</figcaption></figure>' % (name, cap, cap))

add("""<h1>GitHub βήμα-βήμα: ανεβάζω το έργο χωρίς καμία εντολή</h1>
<p class="sub">Οδηγός για κάποιον που δεν το έχει ξανακάνει ποτέ. Όλα γίνονται με το ποντίκι, μέσα από την ιστοσελίδα του GitHub. Κάθε βήμα έχει πραγματική εικόνα και κόκκινο νούμερο εκεί που πατάς.</p>

<div class="note"><b>Πώς να διαβάσεις τον οδηγό.</b> Κάνε τα βήματα με τη σειρά. Τα κόκκινα νούμερα %s %s %s στις εικόνες δείχνουν <b>πού πατάς και με ποια σειρά</b>. Στις εικόνες, εκεί που γράφει «εσύ» θα βλέπεις το δικό σου όνομα χρήστη, και πάνω δεξιά τη δική σου φωτογραφία.</div>

<h2>Λίγες λέξεις που θα συναντήσεις</h2>
<table>
<tr><th>Λέξη</th><th>Τι σημαίνει, απλά</th></tr>
<tr><td><b>GitHub</b></td><td>Μια ιστοσελίδα όπου ο κόσμος φυλάει και μοιράζεται αρχεία προγραμμάτων. Σκέψου το σαν ένα «ντουλάπι στο internet».</td></tr>
<tr><td><b>Λογαριασμός</b></td><td>Η «ταυτότητά» σου στο GitHub: ένα όνομα χρήστη και ένας κωδικός. Είναι δωρεάν.</td></tr>
<tr><td><b>Repository</b> (ή «repo»)</td><td>Ένα «συρτάρι» μέσα στο ντουλάπι σου, για ένα έργο. Θα φτιάξουμε ένα και θα βάλουμε μέσα τον φάκελο του έργου.</td></tr>
<tr><td><b>Public</b></td><td>«Δημόσιο»: το βλέπει όποιος έχει τη διεύθυνση. Το Home Assistant χρειάζεται να είναι δημόσιο για να κατεβάσει την εφαρμογή.</td></tr>
<tr><td><b>Upload</b></td><td>«Ανέβασμα»: στέλνω αρχεία από τον υπολογιστή μου στην ιστοσελίδα.</td></tr>
<tr><td><b>Commit</b></td><td>«Αποθήκευση» στο GitHub. Ό,τι ανεβάσεις δεν μένει αν δεν πατήσεις το πράσινο κουμπί Commit.</td></tr>
<tr><td><b>Σέρνω (drag)</b></td><td>Πατάω το αριστερό κουμπί του ποντικιού πάνω σε κάτι, <b>το κρατάω πατημένο</b>, μετακινώ το ποντίκι και αφήνω το κουμπί εκεί που θέλω.</td></tr>
</table>

<h2>Τι πρέπει να έχεις πριν ξεκινήσεις</h2>
<table>
<tr><th>Τι</th><th>Σχόλιο</th></tr>
<tr><td>Υπολογιστή με internet και browser <b>Chrome</b> ή <b>Edge</b></td><td>Με αυτούς δουλεύει σίγουρα το σύρσιμο ολόκληρων φακέλων.</td></tr>
<tr><td>Ένα <b>email</b> που μπορείς να ανοίξεις τώρα</td><td>Το GitHub θα σου στείλει έναν κωδικό επιβεβαίωσης.</td></tr>
<tr><td>Το αρχείο <code>ha_addon_mqtt_scanner.zip</code></td><td>Ο φάκελος του έργου, συμπιεσμένος. Σου τον δίνει ο υπεύθυνος (USB ή email).</td></tr>
</table>

<div class="warn"><b>Πριν ανεβάσεις οτιδήποτε:</b> ό,τι μπει σε δημόσιο repo το βλέπει όλος ο κόσμος. Ο φάκελος του έργου είναι ήδη «καθαρός»: στη θέση των κωδικών WiFi και MQTT γράφει <code>YOUR_WIFI</code>, <code>YOUR_PASS</code>, <code>YOUR_MQTT_PASSWORD</code>. <b>Μην τα αλλάξεις με πραγματικούς κωδικούς πριν το ανέβασμα.</b></div>
""" % (N(1), N(2), N(3)))

steps = [
("Βήμα 1. Ανοίγω τον συμπιεσμένο φάκελο", [
 "<p>Το αρχείο <code>.zip</code> είναι ένας φάκελος «πακεταρισμένος». Πρέπει πρώτα να τον ξεπακετάρεις.</p>"
 "<table><tr><th>Σε Windows</th><th>Σε Mac</th></tr>"
 "<tr><td><ol><li>Βρες το <code>ha_addon_mqtt_scanner.zip</code> (συνήθως στον φάκελο <b>Λήψεις / Downloads</b>).</li>"
 "<li>Κάνε <b>δεξί κλικ</b> πάνω του.</li><li>Διάλεξε <b>Εξαγωγή όλων… (Extract All…)</b>.</li>"
 "<li>Πάτα <b>Εξαγωγή (Extract)</b>.</li></ol></td>"
 "<td><ol><li>Βρες το <code>ha_addon_mqtt_scanner.zip</code> (συνήθως στις <b>Λήψεις</b>).</li>"
 "<li>Κάνε <b>διπλό κλικ</b> πάνω του.</li><li>Δίπλα του εμφανίζεται ένας φάκελος με το ίδιο όνομα.</li></ol></td></tr></table>"
 "<p>Άνοιξε τον νέο φάκελο με διπλό κλικ. Πρέπει να βλέπεις μέσα: <code>docs</code>, <code>firmware</code>, <code>hardware</code>, <code>home_assistant</code>, <code>mqtt_scanner</code>, <code>README.md</code> και <code>repository.yaml</code>. <b>Άφησε αυτό το παράθυρο ανοιχτό</b>, θα το χρειαστείς στο Βήμα 8.</p>"
 "<p class='cap'>Αν μέσα βλέπεις μόνο έναν ακόμα φάκελο <code>ha_addon_mqtt_scanner</code>, άνοιξε κι αυτόν. Θέλουμε το παράθυρο που δείχνει το <code>repository.yaml</code>.</p>"]),
("Βήμα 2. Φτιάχνω λογαριασμό στο GitHub", [
 "<p class='cap'>Αν έχεις ήδη λογαριασμό, πήγαινε στο Βήμα 3.</p>"
 "<ol><li>Άνοιξε τον browser, κάνε κλικ στη γραμμή διεύθυνσης πάνω-πάνω, γράψε <code>github.com/login</code> και πάτα <b>Enter</b>.</li>"
 "<li>Κάτω από τα κουμπιά κάνε κλικ στο μπλε %s <b>Create an account</b>.</li>"
 "<li>Συμπλήρωσε με τη σειρά: το <b>email</b> σου, έναν <b>κωδικό</b> που θα θυμάσαι (τουλάχιστον 15 χαρακτήρες, ή 8 με έναν αριθμό και ένα μικρό γράμμα) και ένα <b>όνομα χρήστη</b> (username) με λατινικά γράμματα, χωρίς κενά, π.χ. <code>maria-p</code>.</li>"
 "<li>Αν σου δείξει ένα παζλ «επιβεβαίωσε ότι είσαι άνθρωπος», λύσε το.</li>"
 "<li>Άνοιξε το email σου, βρες το μήνυμα από το GitHub, και γράψε στη σελίδα τον κωδικό με τα ψηφία που σου έστειλε.</li></ol>"
 "<div class='note'><b>Σημείωσε κάπου το όνομα χρήστη σου.</b> Θα το χρειαστείς: η διεύθυνση του έργου σου θα είναι <code>github.com/ΤΟ-ΟΝΟΜΑ-ΣΟΥ/ha-mqtt-scanner</code>.</div>" % N(1),
 ("01_create_account", "Η σελίδα github.com/login. Το «Create an account» είναι κάτω-κάτω."),
 "<p class='cap'>Για τις οθόνες της εγγραφής δεν υπάρχουν εικόνες εδώ, γιατί το GitHub τις αλλάζει συχνά. Ακολούθησε ό,τι σου ζητάει η σελίδα.</p>"]),
("Βήμα 3. Συνδέομαι", [
 "<ol><li>Στη σελίδα <code>github.com/login</code> κάνε κλικ στο πρώτο κουτί %s και γράψε το όνομα χρήστη ή το email σου.</li>"
 "<li>Κάνε κλικ στο δεύτερο κουτί %s και γράψε τον κωδικό σου.</li>"
 "<li>Κάνε κλικ στο πράσινο κουμπί %s <b>Sign in</b>.</li></ol>"
 "<p class='cap'>Αν ζητήσει και έναν κωδικό επιβεβαίωσης, θα τον βρεις στο email σου.</p>" % (N(1), N(2), N(3)),
 ("02_sign_in", "Σύνδεση στο GitHub")]),
("Βήμα 4. Ζητάω νέο repository", [
 "<p>Μετά τη σύνδεση βλέπεις την αρχική σου σελίδα.</p>"
 "<ol><li>Πάνω δεξιά κάνε κλικ στο κουμπί με το %s <b>+</b>.</li>"
 "<li>Στο μενού που ανοίγει κάνε κλικ στο %s <b>New repository</b>.</li></ol>" % (N(1), N(2)),
 ("03_plus_menu", "Το κουμπί + και η επιλογή New repository")]),
("Βήμα 5. Συμπληρώνω τη φόρμα", [
 "<p>Ανοίγει η σελίδα «Create a new repository». Αλλάζεις <b>μόνο ένα</b> πράγμα και ελέγχεις δύο.</p>"
 "<ol><li>Κάνε κλικ στο κουτί %s <b>Repository name</b> και γράψε ακριβώς: <code>ha-mqtt-scanner</code><br>Μόνο μικρά λατινικά γράμματα και παύλες, χωρίς κενά.</li>"
 "<li>Έλεγξε ότι στο <b>Choose visibility</b> γράφει %s <b>Public</b>. Αν γράφει Private, κάνε κλικ πάνω του και διάλεξε Public.</li>"
 "<li>Έλεγξε ότι το <b>Add README</b> είναι %s <b>Off</b>. Ο φάκελός μας έχει ήδη δικό του README.</li></ol>"
 "<p>Τα υπόλοιπα (Description, .gitignore, license) τα αφήνεις όπως είναι.</p>" % (N(1), N(2), N(3)),
 ("04_new_form", "Η φόρμα: όνομα, Public, README Off")]),
("Βήμα 6. Πατάω Create repository", [
 "<ol><li>Κατέβα στο κάτω μέρος της σελίδας (γύρνα τη ροδέλα του ποντικιού προς τα εσένα).</li>"
 "<li>Κάνε κλικ στο πράσινο κουμπί %s <b>Create repository</b>.</li></ol>"
 "<p class='cap'>Αν κάτω από το όνομα βγει κόκκινο μήνυμα «already exists», έχεις ήδη repo με αυτό το όνομα. Γύρνα στην αρχική σου σελίδα και θα το βρεις στη λίστα αριστερά.</p>" % N(1),
 ("05_create_button", "Το κουμπί Create repository στο κάτω μέρος")]),
("Βήμα 7. Ανοίγω τη σελίδα ανεβάσματος", [
 "<p>Το repo φτιάχτηκε, αλλά είναι άδειο. Η σελίδα γράφει «Quick setup» και έχει πολλές γραμμές με εντολές. <b>Αγνόησέ τες όλες.</b></p>"
 "<ol><li>Στο πλαίσιο «Quick setup», στη γραμμή που αρχίζει με «Get started by…», κάνε κλικ στο μπλε <b>uploading an existing file</b>.</li></ol>"
 "<div class='note'><b>Αν το repo έχει ήδη αρχεία</b> (π.χ. ανεβάζεις για δεύτερη φορά), δεν θα δεις το «Quick setup». Τότε κάνε κλικ στο %s <b>Add file</b> και μετά στο %s <b>Upload files</b>, όπως στην εικόνα.</div>" % (N(1), N(2)),
 ("06_add_file", "Σε repo που έχει ήδη αρχεία: Add file και μετά Upload files")]),
("Βήμα 8. Σέρνω τα αρχεία μέσα", [
 "<p>Βλέπεις ένα μεγάλο κουτί που γράφει «Drag files here to add them to your repository».</p>"
 "<ol><li>Βάλε δίπλα-δίπλα τα δύο παράθυρα: τον browser και το παράθυρο του φακέλου από το Βήμα 1.</li>"
 "<li>Κάνε ένα κλικ μέσα στο παράθυρο του φακέλου και πάτα <b>Ctrl + A</b> (σε Mac: <b>Cmd + A</b>). Όλα τα αρχεία και οι φάκελοι γίνονται μπλε (επιλεγμένα).</li>"
 "<li><b>Σύρε τα</b> μέσα στο μεγάλο κουτί %s του browser και άφησε το κουμπί του ποντικιού.</li>"
 "<li>Περίμενε. Κάτω από το κουτί εμφανίζεται μια λίστα με τα ονόματα των αρχείων και μια μπάρα που γεμίζει. Όταν σταματήσει να κινείται, ανέβηκαν όλα (περίπου 1 λεπτό).</li>"
 "<li>Κάνε κλικ στο πράσινο κουμπί %s <b>Commit changes</b>. Χωρίς αυτό δεν αποθηκεύεται τίποτα.</li></ol>"
 "<div class='warn'><b>Σύρε τα περιεχόμενα, όχι τον ίδιο τον φάκελο.</b> Αν σύρεις ολόκληρο τον φάκελο <code>ha_addon_mqtt_scanner</code>, τα αρχεία θα μπουν ένα επίπεδο πιο μέσα και το Home Assistant δεν θα βρει την εφαρμογή.</div>"
 "<p class='cap'>Αν γράψει ότι τα αρχεία είναι πάρα πολλά (το όριο είναι 100 τη φορά), κάν' το σε δύο δόσεις: πρώτα σύρε μόνο τον φάκελο <code>docs</code> και πάτα Commit changes, μετά ξανά Add file → Upload files, σύρε όλα τα υπόλοιπα και πάτα πάλι Commit changes.</p>" % (N(1), N(2)),
 ("07_upload", "Η σελίδα ανεβάσματος: σέρνεις τα αρχεία στο κουτί και πατάς Commit changes")]),
("Βήμα 9. Ελέγχω ότι ανέβηκε σωστά", [
 "<p>Μετά από λίγα δευτερόλεπτα βλέπεις τη σελίδα του repo σου με τα αρχεία.</p>"
 "<p>Στη λίστα %s πρέπει να υπάρχουν <b>σε αυτό ακριβώς το επίπεδο</b>:</p>"
 "<ul><li>οι φάκελοι <code>docs</code>, <code>firmware</code>, <code>hardware</code>, <code>home_assistant</code>, <code>mqtt_scanner</code></li>"
 "<li>τα αρχεία <code>README.md</code> και <code>repository.yaml</code></li></ul>"
 "<p>Δίπλα στο όνομα του repo πρέπει να γράφει %s <b>Public</b>.</p>"
 "<p class='cap'>Τα αρχεία <code>.gitignore</code> και <code>.gitattributes</code> της εικόνας είναι «κρυφά» αρχεία. Αν δεν ανέβηκαν στο δικό σου, δεν πειράζει, δεν τα χρειάζεται το Home Assistant.</p>"
 "<div class='warn'><b>Αν αντί για αυτά βλέπεις μόνο έναν φάκελο <code>ha_addon_mqtt_scanner</code>,</b> έσυρες τον φάκελο και όχι τα περιεχόμενά του. Ο πιο απλός τρόπος να το διορθώσεις: σβήσε το repo (Settings → κάτω-κάτω → Delete this repository) και ξεκίνα από το Βήμα 4.</div>" % (N(1), N(2)),
 ("08_repo_done", "Το repo με τα αρχεία στο σωστό επίπεδο")]),
("Βήμα 10. Βάζω το δικό μου όνομα στο repository.yaml", [
 "<p>Μέσα στο αρχείο <code>repository.yaml</code> είναι γραμμένη η διεύθυνση του repo του αρχικού συγγραφέα. Πρέπει να γράφει τη δική σου.</p>"
 "<ol><li>Στη λίστα των αρχείων κάνε κλικ στο <code>repository.yaml</code>.</li>"
 "<li>Πάνω δεξιά από το κείμενο του αρχείου κάνε κλικ στο <b>μολυβάκι</b> (Edit this file).</li>"
 "<li>Στη γραμμή που αρχίζει με <code>url:</code> σβήσε το <code>Gyuri1999</code> και γράψε το δικό σου όνομα χρήστη. Μην αγγίξεις τίποτα άλλο.</li>"
 "<li>Πάνω δεξιά κάνε κλικ στο πράσινο <b>Commit changes…</b> και στο παραθυράκι που ανοίγει ξανά <b>Commit changes</b>.</li></ol>"
 "<pre>name: \"Thesis apps\"\nurl: \"https://github.com/ΤΟ-ΟΝΟΜΑ-ΣΟΥ/ha-mqtt-scanner\"\nmaintainer: \"Thesis\"</pre>"]),
("Βήμα 11. Κρατάω τη διεύθυνση του repo", [
 "<p>Η διεύθυνση του έργου σου είναι αυτή που γράφει η γραμμή διεύθυνσης του browser όταν είσαι στη σελίδα του repo:</p>"
 "<pre>https://github.com/ΤΟ-ΟΝΟΜΑ-ΣΟΥ/ha-mqtt-scanner</pre>"
 "<p>Γράψ' τη κάπου. Αυτήν θα δώσεις στο Home Assistant, στο Βήμα 7 του οδηγού <code>odigos_ha_vima_vima.pdf</code>.</p>"
 "<div class='ok'><b>Τελείωσες με το GitHub.</b> Συνέχισε με τον οδηγό του Home Assistant.</div>"]),
]
for title, parts in steps:
    add('<h2>%s</h2>' % title)
    for p in parts:
        if isinstance(p, tuple): shot(*p)
        else: add(p)


# ---------------------------------------------------------------------
#  Μέρος Β: το ίδιο με το Τερματικό (πραγματικές απαντήσεις από Mac)
# ---------------------------------------------------------------------
def term(lines):
    """lines: λίστα από (εντολή ή None, έξοδος). Η εντολή βγαίνει κίτρινη."""
    h = ['<div class="term"><div class="bar"><b>Τερματικό (Terminal)</b><span>zsh</span></div><pre>']
    for cmd, outp in lines:
        if cmd is not None:
            h.append('<span class="o">ha_addon_mqtt_scanner %</span> <span class="p">' + cmd.replace("<", "&lt;") + '</span>\n')
        if outp:
            h.append('<span class="o">' + outp.replace("<", "&lt;") + '</span>\n')
    h.append('</pre></div>')
    add("".join(h))

add("""<h2 class="pb">Μέρος Β. Το ίδιο, με το Τερματικό</h2>
<p>Αυτός είναι ο «κανονικός» τρόπος που χρησιμοποιούν οι προγραμματιστές. Γράφεις εντολές αντί να σέρνεις αρχεία. Είναι πιο γρήγορος όταν αλλάζεις συχνά το έργο. <b>Αν έκανες ήδη τα Βήματα 1 έως 11, δεν χρειάζεται να κάνεις και αυτό.</b></p>
<div class="note"><b>Πώς να το διαβάσεις.</b> Στα μπλε πλαίσια, με <span style="color:#8a6d00;font-weight:700">κίτρινο</span> είναι αυτό που γράφεις εσύ. Στο τέλος κάθε γραμμής πατάς <b>Enter</b>. Από κάτω είναι η απάντηση του υπολογιστή. Οι απαντήσεις είναι <b>πραγματικές</b>, από Mac, με αυτόν ακριβώς τον φάκελο· μόνο το όνομα χρήστη έχει αντικατασταθεί με <code>ΤΟ-ΟΝΟΜΑ-ΣΟΥ</code>. Οι αριθμοί (εκδόσεις, πλήθος αρχείων, κωδικοί σαν <code>ba5319e</code>) θα διαφέρουν λίγο στον δικό σου υπολογιστή.</div>
<p class="cap">Οι εντολές <code>git</code> και <code>gh</code> είναι ίδιες σε Mac και Windows. Για Windows (PowerShell, εγκατάσταση με winget) δες το <code>odigos_github_windows.pdf</code>.</p>

<h3>Β1. Ανοίγω το Τερματικό</h3>
<ol><li>Πάτα μαζί τα πλήκτρα <b>Cmd + Space</b>. Ανοίγει ένα κουτί αναζήτησης στη μέση της οθόνης.</li>
<li>Γράψε <code>Terminal</code> και πάτα <b>Enter</b>.</li>
<li>Ανοίγει ένα παράθυρο με μια γραμμή που τελειώνει σε <code>%</code>. Εκεί γράφεις.</li></ol>

<h3>Β2. Ελέγχω ότι υπάρχουν τα δύο εργαλεία</h3>""")
term([("git --version", "git version 2.54.0 (Apple Git-157)"),
      ("gh --version", "gh version 2.102.0 (2026-09-30)\nhttps://github.com/cli/cli/releases/tag/v2.102.0")])
add("""<table><tr><th>Εντολή</th><th>Τι κάνει</th></tr>
<tr><td><code>git --version</code></td><td>Ρωτάει «υπάρχει το git και ποια έκδοση;». Το <b>git</b> είναι το πρόγραμμα που κρατάει το ιστορικό των αλλαγών.</td></tr>
<tr><td><code>gh --version</code></td><td>Το ίδιο για το <b>gh</b>, το πρόγραμμα που μιλάει με το GitHub.</td></tr></table>
<p class="cap">Αν κάποιο απαντήσει «command not found»: για το git γράψε <code>xcode-select --install</code>, για το gh γράψε <code>brew install gh</code> (θέλει το Homebrew, από το brew.sh).</p>

<h3>Β3. Συνδέω το Τερματικό με τον λογαριασμό μου</h3>
<p>Γίνεται μία φορά σε κάθε υπολογιστή. Γράψε <code>gh auth login</code> και σε κάθε ερώτηση πάτα Enter στην πρώτη επιλογή (GitHub.com, HTTPS, Yes, Login with a web browser). Θα ανοίξει ο browser και θα σου ζητήσει έναν κωδικό 8 χαρακτήρων που σου δείχνει το Τερματικό. Μετά έλεγξε:</p>""")
term([("gh auth status", "github.com\n  ✓ Logged in to github.com account ΤΟ-ΟΝΟΜΑ-ΣΟΥ (keyring)\n  - Active account: true\n  - Git operations protocol: https\n  - Token: gho_************************************")])
add("""<p>Το <code>✓ Logged in</code> σημαίνει ότι είσαι συνδεδεμένος.</p>

<h3>Β4. Πηγαίνω στον φάκελο του έργου</h3>""")
term([("cd ~/Downloads/ha_addon_mqtt_scanner", ""),
      ("ls", "README.md\ndocs\nfirmware\nhardware\nhome_assistant\nmqtt_scanner\nrepository.yaml")])
add("""<table><tr><th>Εντολή</th><th>Τι κάνει</th></tr>
<tr><td><code>cd …</code></td><td>«Πήγαινε σε αυτόν τον φάκελο». Το <code>~/Downloads</code> είναι οι Λήψεις σου. Αν ο φάκελος είναι αλλού, γράψε <code>cd </code> (με κενό) και σύρε τον φάκελο μέσα στο παράθυρο του Τερματικού.</td></tr>
<tr><td><code>ls</code></td><td>«Δείξε μου τι έχει εδώ μέσα». Πρέπει να βλέπεις το <code>repository.yaml</code>. Αν όχι, είσαι σε λάθος φάκελο.</td></tr></table>

<h3>Β5. Κάνω τον φάκελο «repo» και ετοιμάζω τα αρχεία</h3>""")
term([("git init -b main", "Initialized empty Git repository in /Users/ΤΟ-ΟΝΟΜΑ-ΣΟΥ/Downloads/ha_addon_mqtt_scanner/.git/"),
      ("git add .", ""),
      ("git status --short", "A  .gitattributes\nA  .gitignore\nA  README.md\nA  docs/img/ha/01_login.jpg\nA  docs/img/ha/02_settings.jpg\n…  (72 γραμμές συνολικά, μία για κάθε αρχείο)")])
add("""<table><tr><th>Εντολή</th><th>Τι κάνει</th></tr>
<tr><td><code>git init -b main</code></td><td>Λέει στο git «από εδώ και πέρα παρακολούθησε αυτόν τον φάκελο». Γίνεται <b>μία φορά</b>. Φτιάχνει έναν κρυφό φάκελο <code>.git</code> για το ιστορικό.</td></tr>
<tr><td><code>git add .</code></td><td>«Βάλε <b>όλα</b> τα αρχεία στο καλάθι για αποθήκευση». Η τελεία σημαίνει «ό,τι υπάρχει εδώ». Δεν απαντάει τίποτα, είναι σωστό.</td></tr>
<tr><td><code>git status --short</code></td><td>«Δείξε μου τι έχει το καλάθι». Το <code>A</code> μπροστά σημαίνει «νέο αρχείο». <b>Ρίξε μια ματιά στη λίστα:</b> ό,τι βλέπεις εδώ θα γίνει δημόσιο.</td></tr></table>

<h3>Β6. Αποθηκεύω (commit)</h3>""")
term([('git commit -m "First upload"', "[main (root-commit) ba5319e] First upload\n 72 files changed, 9470 insertions(+)\n create mode 100644 .gitattributes\n create mode 100644 .gitignore\n create mode 100644 README.md\n …")])
add("""<table><tr><th>Κομμάτι</th><th>Τι κάνει</th></tr>
<tr><td><code>git commit</code></td><td>Βγάζει μια «φωτογραφία» του φακέλου όπως είναι τώρα και τη φυλάει στο ιστορικό. Ακόμα είναι μόνο στον υπολογιστή σου.</td></tr>
<tr><td><code>-m "First upload"</code></td><td>Ένα σύντομο μήνυμα για το τι άλλαξε. Γράψ' το στα αγγλικά, μέσα σε εισαγωγικά.</td></tr></table>
<p class="cap">Αν απαντήσει «Please tell me who you are», τρέξε μία φορά <code>git config --global user.name "Το Όνομά Σου"</code> και <code>git config --global user.email "το-email-σου"</code>, και ξαναδώσε το commit.</p>

<h3>Β7. Φτιάχνω το repo στο GitHub και ανεβάζω, με μία εντολή</h3>""")
term([("gh repo create ha-mqtt-scanner --public --source=. --remote=origin --push",
       "https://github.com/ΤΟ-ΟΝΟΜΑ-ΣΟΥ/ha-mqtt-scanner\nTo https://github.com/ΤΟ-ΟΝΟΜΑ-ΣΟΥ/ha-mqtt-scanner.git\n * [new branch]      HEAD -> main\nbranch 'main' set up to track 'origin/main'.")])
add("""<table><tr><th>Κομμάτι</th><th>Τι κάνει</th></tr>
<tr><td><code>gh repo create ha-mqtt-scanner</code></td><td>Φτιάχνει στο GitHub ένα repo με αυτό το όνομα (ό,τι κάνουν τα Βήματα 4 έως 6).</td></tr>
<tr><td><code>--public</code></td><td>Δημόσιο, για να μπορεί να το διαβάσει το Home Assistant.</td></tr>
<tr><td><code>--source=.</code></td><td>«Πάρε τα αρχεία από τον φάκελο όπου βρίσκομαι».</td></tr>
<tr><td><code>--remote=origin</code></td><td>«Θυμήσου τη διεύθυνση του GitHub με το όνομα origin», για να μην τη γράφεις κάθε φορά.</td></tr>
<tr><td><code>--push</code></td><td>«Ανέβασε αμέσως» (ό,τι κάνει το Βήμα 8).</td></tr></table>
<p>Η πρώτη γραμμή της απάντησης είναι η διεύθυνση του repo σου. Το <code>[new branch] HEAD -&gt; main</code> σημαίνει ότι τα αρχεία ανέβηκαν. Άνοιξε τη διεύθυνση στον browser και έλεγξε όπως στο Βήμα 9. Μετά κάνε το Βήμα 10 (το όνομά σου στο <code>repository.yaml</code>).</p>

<h3>Β8. Κάθε επόμενη αλλαγή: τρεις εντολές</h3>
<p>Άλλαξες ένα αρχείο στον υπολογιστή σου και θέλεις να ανέβει η αλλαγή:</p>""")
term([("git status", "On branch main\nChanges not staged for commit:\n  (use \"git add <file>...\" to update what will be committed)\n  (use \"git restore <file>...\" to discard changes in working directory)\n\tmodified:   README.md\n\nno changes added to commit (use \"git add\" and/or \"git commit -a\")"),
      ("git add .", ""),
      ('git commit -m "Update README"', "[main 2883486] Update README\n 1 file changed, 1 insertion(+)"),
      ("git push", "To https://github.com/ΤΟ-ΟΝΟΜΑ-ΣΟΥ/ha-mqtt-scanner.git\n   013416c..5ebe8b2  main -> main")])
add("""<table><tr><th>Εντολή</th><th>Τι κάνει</th></tr>
<tr><td><code>git status</code></td><td>«Τι άλλαξε από την τελευταία φορά;» Εδώ λέει ότι άλλαξε (<code>modified</code>) το README.md. Δεν αλλάζει τίποτα, μόνο δείχνει.</td></tr>
<tr><td><code>git add .</code></td><td>Βάζει τις αλλαγές στο καλάθι.</td></tr>
<tr><td><code>git commit -m "…"</code></td><td>Τις αποθηκεύει στο ιστορικό του υπολογιστή σου.</td></tr>
<tr><td><code>git push</code></td><td>Τις στέλνει στο GitHub. Το <code>main -&gt; main</code> στο τέλος σημαίνει ότι ανέβηκαν.</td></tr></table>
""")

add("""<h2>Αργότερα, από την ιστοσελίδα: αλλάζω κάτι στο έργο</h2>
<table>
<tr><th>Θέλω να…</th><th>Πώς, από την ιστοσελίδα</th></tr>
<tr><td>διορθώσω μια λέξη ή μια γραμμή σε ένα αρχείο</td><td>Κάνε κλικ στο αρχείο → <b>μολυβάκι</b> → άλλαξε το κείμενο → <b>Commit changes…</b> → <b>Commit changes</b></td></tr>
<tr><td>αντικαταστήσω ένα αρχείο με νέα έκδοσή του</td><td>Μπες στον φάκελο όπου βρίσκεται → <b>Add file → Upload files</b> → σύρε το νέο αρχείο (με το <b>ίδιο όνομα</b>) → <b>Commit changes</b>. Το παλιό αντικαθίσταται.</td></tr>
<tr><td>να δει το Home Assistant ότι υπάρχει νέα έκδοση της εφαρμογής</td><td>Άνοιξε το <code>mqtt_scanner/config.yaml</code> με το μολυβάκι και μεγάλωσε τον αριθμό στη γραμμή <code>version:</code>, π.χ. από <code>"1.1.1"</code> σε <code>"1.1.2"</code>. Χωρίς αυτό το Home Assistant δεν δείχνει κουμπί Update.</td></tr>
<tr><td>σβήσω ένα αρχείο</td><td>Κάνε κλικ στο αρχείο → τρεις τελείες πάνω δεξιά → <b>Delete file</b> → <b>Commit changes</b></td></tr>
</table>

<h2>Αν κάτι δεν πάει καλά</h2>
<table>
<tr><th>Τι βλέπεις</th><th>Τι κάνεις</th></tr>
<tr><td>«Incorrect username or password»</td><td>Λάθος όνομα ή κωδικός. Πρόσεξε κεφαλαία/μικρά και αν το πληκτρολόγιο είναι στα ελληνικά. Αν τον ξέχασες: <b>Forgot password?</b></td></tr>
<tr><td>Δεν έρχεται το email με τον κωδικό</td><td>Κοίτα στα Ανεπιθύμητα (Spam). Περίμενε 2 με 3 λεπτά πριν ζητήσεις νέο.</td></tr>
<tr><td>Σέρνω τα αρχεία και δεν γίνεται τίποτα</td><td>Χρησιμοποίησε Chrome ή Edge. Αλλιώς κάνε κλικ στο μπλε <b>choose your files</b> μέσα στο κουτί και διάλεξε τα αρχεία από εκεί (έτσι όμως δεν ανεβαίνουν φάκελοι).</td></tr>
<tr><td>«Yowza, that's a lot of files»</td><td>Πάνω από 100 αρχεία τη φορά. Ανέβασε σε δύο δόσεις, όπως λέει το Βήμα 8.</td></tr>
<tr><td>Έκλεισα τη σελίδα πριν πατήσω Commit changes</td><td>Δεν αποθηκεύτηκε τίποτα. Ξανακάνε το Βήμα 7 και το Βήμα 8.</td></tr>
<tr><td>Το Home Assistant λέει ότι η διεύθυνση δεν είναι έγκυρο αποθετήριο</td><td>Τρία πράγματα να ελέγξεις: το repo είναι <b>Public</b>· το <code>repository.yaml</code> φαίνεται στο πρώτο επίπεδο (Βήμα 9)· η διεύθυνση δεν έχει κενό ή λάθος γράμμα.</td></tr>
<tr><td>Ανέβασα κατά λάθος πραγματικό κωδικό</td><td><b>Άλλαξε αμέσως αυτόν τον κωδικό</b> (στο router ή στο MQTT). Το να σβήσεις το αρχείο δεν αρκεί, γιατί το GitHub κρατάει το ιστορικό.</td></tr>
</table>

<p class="cap">Οι εικόνες είναι από το πραγματικό GitHub (Δεκέμβριος 2026). Η φωτογραφία προφίλ, το όνομα χρήστη και τα άλλα έργα του λογαριασμού έχουν κρυφτεί. Το GitHub αλλάζει συχνά την εμφάνισή του, οπότε κάποιο κουμπί μπορεί να είναι σε λίγο διαφορετική θέση. Για ανέβασμα με εντολές (git) δες το <code>odigos_github_windows.pdf</code>.</p>
""")

html = '<!doctype html><html lang="el"><head><meta charset="utf-8"><title>GitHub βήμα-βήμα</title>%s</head><body>\n%s\n</body></html>' % (css, "\n".join(out))
open(os.path.join(HERE, "odigos_github_vima_vima.html"), "w", encoding="utf-8").write(html)
print("ok", len(html))
