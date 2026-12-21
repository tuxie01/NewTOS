# Testblatt PITEST02 - Real-Pi-Sitzung 2026-12-21, erweitert auf die ganze Pi-Warteschlange (Stand main 45c82f52f)

**Aufbau dieses Blatts:** Teil 0 bis 3 sind das Blatt von `measurements/measurement-2026-12-21-pitest-prep/TESTBLATT.md`, Schritte und Nummern
unveraendert (einzige Aenderung: der SND03-Punkt in Teil 3, siehe dort). Neu ist **Teil 4** (Schritte `Q1` ... `Q19`, nach Szenen
geordnet, nicht nach Tickets) und die Tabelle **Abdeckung der Warteschlange** am Ende. Die Karte steht auf `kern1221.img`,
`CMDLINE.TXT` = `vdiplanes=32` (`measurements/measurement-2026-12-21-pitest-card/card.manifest`); die Dateien fuer Teil 4 sind
**noch nicht** auf der Karte: der Lead schreibt sie auf Ansage des Eigentuemers mit `tools/sync-card.sh --write` (Liste
`measurements/measurement-2026-12-21-pitest-queue/method/pitest-queue-card.list`, 15 neue Dateien, Trockenlauf ohne Fehler).

Ein Kernel (`kern1221.img` = `kernel8.img`, Release-Build von `b78fa68db`), zwei Startarten. Die Karte steht heute auf
`vdiplanes=32` (`CMDLINE.TXT` = `vdiplanes=32`, gelesen am 2026-12-21), darum beginnt das Blatt dort:

* **Teil 1: `vdiplanes=32`** (so wie die Karte jetzt steht).
* **Teil 2: Standardstart** (`CMDLINE.TXT` leer oder `vdiplanes=16`, 16 Planes).
* **Teil 3: Rest der Sammelliste** (Seriell-Adapter, SND03-Hoertest).

Jeder Schritt nennt: was du tust, was du sehen musst, was du zurueckmeldest, woher er kommt. Wo eine Quelle den erwarteten Wert
nicht nennt, steht **nicht festgelegt**: dann nur melden, was du siehst; das Blatt entscheidet nichts. Der Eigentuemer hat am
2026-11-19 gesagt, man muss nicht alle Apps durchgehen: die **fett** markierten Schritte (N1-N4) sind das Neue dieses Laufs,
der Rest sind die offenen Punkte vom 2026-11-19 in Kurzform (genauer Wortlaut: `measurements/measurement-2026-11-19-pitest02-prep/TESTBLATT.md`,
gleiche Schrittnummern in Klammern).

Du brauchst: Pi 4, HDMI-Monitor (1920x1080), USB-Tastatur und Maus, Handy zum Fotografieren; fuer Teil 3 Kopfhoerer/Lautsprecher
an der Klinke und ein USB-Seriell-Adapter an GPIO 14/15 (115200 8N1). Programme startest du per Doppelklick im Dateifenster
(`C:` = die Boot-Partition); ein Programm schreibt seine Datei in **seinen eigenen Ordner**. Haengt der Pi so, dass keine Taste
hilft: Foto, Strom aus, aufschreiben, was zuletzt zu sehen war, weiter mit dem naechsten Schritt.

## Teil 0: Umschalten (wie am 2026-11-19)

Am Mac, Karte im Leser: `cp -X "/Volumes/BOOT/CMD16.TXT" "/Volumes/BOOT/CMDLINE.TXT"` (auf 16 = Standardstart; `CMD32.TXT` zurueck
auf 32), auswerfen. Am Pi allein (nicht gefahren): in QED `C:\CMDLINE.TXT` aendern, speichern, einige Sekunden warten, Strom
aus und ein. Welche Stellung aktiv ist, zeigt SCRNINFO (`16 planes` / `32 planes`).

---

## Teil 1 - `vdiplanes=32`

### 1.1 Start und Desktop (B1)
Pi einschalten (bei Boot-Fehler "Sektor 0 unlesbar" wie am 2026-11-19: Karte neu einsetzen und melden). Erwartet: Begruessungsbild,
Desktop, Maus und Tastatur reagieren. Foto. Quelle: V62.

### 1.2 SCRNINFO (B2)
`C:\PITEST\SCRNINFO.NAP` doppelklicken, danach `C:\PITEST\SCRNINFO.TXT` in QED oeffnen. Erwartet: `screen 1920x1080, 32 planes`;
`work_out[2]` = `32/0020`; im Cookie-Jar `_SND` (Wert 0x14). Am 2026-11-19 stand dort alles wie erwartet (aus der Datei geprueft);
dieser Lauf ist der Gegencheck mit dem neuen Kernel. Meldung: `SCRNINFO.TXT`.

### **N1 zView: die drei GIFs aus GitHub #18, die Kontrolle und der abgeschnittene Fall (ZVIEW06)**
Hintergrund: zView stuerzte bei diesen drei GIFs mit Bus Error ab (Doppel-Free in der GIF-Bibliothek; in QEMU nachgestellt,
auf der Pi nicht). Die neue `ZVIEW.NAP` und `CODECS\GIF.NLD` sind jetzt auf der Karte; die Bilder liegen in `C:\Bilder\ZVIEW06\`.
`C:\Apps\ZVIEW\ZVIEW.NAP` starten, nacheinander oeffnen (wie in A10: Datei oeffnen):

| Datei | Erwartet |
|---|---|
| `FROG.GIF` | **kein** Bus Error, ein Bildfenster, Info `312x200x8 \| 256 colors \| GIF`; das **letzte Pixel** (unten rechts) hat die Hintergrundfarbe statt Bildinhalt (kaum zu sehen; nur beobachten, nicht suchen) |
| `ENLWFIS.GIF` | Bildfenster `164x123x8`, ebenso kein Absturz |
| `ENLWOFIS.GIF` | Bildfenster `164x120x7 \| 128 colors`, kein Absturz |
| `FROGH199.GIF` | Kontrolle (dasselbe Bild, Hoehe 199): zeigt sich ganz normal, Info `312x199x8` |
| `TI.GIF` | 96x64 interlaced, Bildfenster mit Farbstreifen |
| `TICUT.GIF` | mitten im Bild abgeschnitten: **keine** Bildfenster, stattdessen zViews Alarm **"zView doesn't support this image format."**, danach laeuft zView weiter, kein Bus Error |

Alle Werte stammen aus QEMU (`measurements/measurement-2026-12-21-zview06-tester/RUNINFO.TXT`); auf der Pi ist **nicht festgelegt**,
ob die Bildinfo gleich lautet, melde den Text. Danach zView beenden und noch ein paar Beispielbilder aus `C:\Apps\ZVIEW\SAMPLES`
oeffnen (T.GIF, T24.BMP, T.JPG): sie muessen sich wie bisher zeigen. Meldung: Foto je Datei (bei Absturz: Foto der Fehlerseite,
sie nennt `pc=` und `addr=`), PASS/FAIL je Zeile. Quelle: ZVIEW06 (GitHub #18).

### **N2 Fbench bei 32 Planes: Textzeilen (V41 / V39, Kopiergeschwindigkeit)**
`C:\Apps\FBENCH\FBENCH.NAP`, kompletter Lauf wie am 2026-11-08, Profil als `P32` speichern (`LATEST.TXT` nicht ueberschreiben, falls
moeglich). Fbench lief bei 32 Planes am 2026-11-19 **nicht** (kein P32 auf der Karte), es gibt also **keine** Vergleichswerte bei 32;
ob es ueberhaupt laeuft, ist **nicht festgelegt**: meldet es einen Fehler oder haengt es, ist das der Befund.
Die Textzeilen, auf die es ankommt (V41 hat den Textweg der 16-Bit-Modi neu gebaut, Kriterium: schnell wie vorher; schiefer Text
wird auf der Pi durch Fbench entschieden, ADR-036 Punkt 5): `VDI.TEXT`, `VDI.TEXT80`, `VDI.TEXTEFF`, `VDI.TEXTROT`, `VDI.JUSTIFY`,
`ALN.TEXT.A`, `ALN.TEXT.U`, `GDOS.T10`, `GDOS.BOLD10`. Meldung: `P32.FBP` und `LATEST.TXT` von der Karte. Bei 32 Planes
vergleicht der Lead mit dem 16-Plane-Lauf aus Teil 2 (N3), nicht mit einem alten Wert.
Quelle: V41 (Receipt, Kriterium "skewed text is decided on the Pi by Fbench"), V65 (Kopiergeschwindigkeit, B10 vom 2026-11-19).

### 1.3 PRESENT bei 32: Zeit der 32-Bit-Expansion (B8)
`C:\Apps\PRESENT\PRESENT.NAP`: mit Rechts-Taste durch die 4 Folien, Esc beendet; danach `C:\Apps\PRESENT\PRESENT.LOG` (Folien
dunkelblau, Titel "NewTOS", `1 / 4`; Folie 2 zeigt `TEST.PNG`). Soll fuer die Zeiten **nicht festgelegt**, Vergleich 1.3 gegen 2.5.
Meldung: Foto einer Folie, `PRESENT.LOG`. Quelle: V69 Teil C, offener Punkt 2026-11-19.

### 1.4 DOOM bei 32 (B9) - nur wenn Zeit ist
`C:\Apps\DOOM\DOOM.NAP`: Demo laeuft, Farben plausibel. Meldung: Foto, Eindruck der Fluessigkeit. Am 2026-11-19 nicht gefahren.

---

## Teil 2 - Standardstart (Umschalten: Teil 0, dann kalt starten)

### 2.1 SCRNINFO (A2, offen seit 2026-11-19)
Wie 1.2. Erwartet: `screen 1920x1080, 16 planes`, `work_out[2]` = `16/0010`, `work_out[4]` = `-32768/8000`, `_SND` im Jar (am
2026-11-19 nur bei 32 Planes aus der Datei belegt). Meldung: `SCRNINFO.TXT`.

### **N3 Fbench bei 16 Planes: Textzeilen gegen den Lauf vom 2026-11-19 (V41 / V39)**
Wie N2, Profil `P16B` (das alte `P16.FBP` vom 2026-11-19 bleibt unberuehrt). Referenz: `C:\Apps\FBENCH\P16.FBP`
(`measurements/measurement-2026-11-19-pitest02-pi/card/Apps/FBENCH/P16.FBP`; Kernel `afc2bb1c0`, **vor** V41), Operationen je Sekunde,
Lauf-zu-Lauf-Streuung bis etwa 10 % (Fbench-Lauf vom 2026-11-08):

| Zeile | P16 (2026-11-19) |
|---|---|
| `VDI.TEXT` | 30719 |
| `VDI.TEXT80` | 5362.8 |
| `VDI.TEXTEFF` | 19319 |
| `VDI.TEXTROT` | 31506 |
| `VDI.JUSTIFY` | 18617 |
| `ALN.TEXT.A` | 35445 |
| `ALN.TEXT.U` | 29680 |
| `GDOS.T10` | 23075 |
| `GDOS.BOLD10` | 22649 |

Eine Abweichung ueber der Streuung wird gemeldet, nicht bewertet; V41 verlangt "Textzeilen nicht langsamer" (in QEMU: schiefer Text
langsamer, fuer Plain und Bold gleich oder schneller). Wenn `VDI.TEXTEFF` oder die anderen Textzeilen sichtbar fehlerhaft gezeichnet
werden (abgeschnittene Buchstaben, Krumen neben Zeichen, ausgebleichter oder zu heller Text), Foto des Fbench-Testbildes waehrend
des Laufs. Meldung: `P16B.FBP`, `LATEST.TXT`, Fotos. Quelle: V41 (Receipt), V39.

### **N4 Textqualitaet: schiefer, fetter, umrandeter und heller Text; Dialogzeile mit Effekten (V41 / V39)**
Die Karte hat **kein** eigenes Programm, das Text mit Effekten im Ersetzen-Modus malt (V41-Befund: QED, HypView, TeraDesk, HighWire
zeichnen transparent; Schrift mit Effekten steckt in den Fbench-Testbildern). Darum: (1) bei N3 waehrend der Zeilen `VDI.TEXTEFF` und
`GDOS.BOLD10` auf den Bildschirm sehen (Fbench zeichnet den Text sichtbar), Foto. (2) Im Desktop: Datei-Menue/Dialoge aufklappen und
die Beschriftungen der Schaltflaechen und Dialogzeilen lesen: deaktivierte (ausgegraute, `F_LIGHT`) Menueintraege duerfen heller aussehen,
aber sauber (keine fehlenden Pixel); Dialogtitel oder Info-Zeilen mit fettem oder unterstrichenem Text sauber. Soll sonst **nicht
festgelegt**; das Blatt hat hier nur den Zweck, auf der Pi etwas Sichtbares zu fotografieren. Ist dir ein Dialog bekannt, in dem eine
Zeile mit Effekten steht (fett, schief, umrandet), dort ein Foto; ich kenne auf der Karte keinen. Quelle: V41 (Wirkungsabschnitt),
V39 (`TASK/V41.md`, `TASK/V39.md`, beide `DONE` seit 2026-12-18).

### 2.2 SNPROBE bleibt unveraendert (nicht neu zu fahren)
SNPROBE lief am 2026-11-19 bei 32 Planes mit dem Ergebnis aus der Datei (A5). Der Schritt entfaellt, ausser der Lead wuenscht den
Lauf beim Standardstart.

### 2.3 `bios-r1` im Standardstart (A4, offen seit 2026-11-19)
`C:\PITEST\BIOS\DUMPBIOS.NAP` doppelklicken (rund 19 s in QEMU), erzeugt `BIOS.BIN` und `BIOS.LOG` im selben Ordner. Erwartet in
`BIOS.LOG`: `BIOS.TSV: 147 cases`, `all 147 cases ran`, `BIOS.BIN: 147 records, 47072 bytes`. Der Lead wertet `BIOS.BIN` am Mac aus
(tosdiff gegen falcontc; am 2026-11-19 bei 32 Planes: Faelle 87, 213, 230-235 wie erwartet). Meldung: `BIOS.BIN`, `BIOS.LOG`.

### **2.4 A106: AES-Neustart nach einer Aufloesungsaenderung** (TeraDesk, Punkt 33 der HW-Checkliste)
`C:\Apps\TERADESK\DESKTOP.NAP` starten (V69-Fassung, neu gebaut). *Options -> Video options...*, eine **andere** Aufloesung als die
vorgewaehlte anklicken (ST-Low oder ST-Medium sind laut Checkliste die aktiven Knoepfe, TT-Medium ist vorgewaehlt und gesperrt; sind alle
Knoepfe gesperrt oder fehlt der Dialog, **melden, dass sich der Schritt nicht fahren laesst**), *OK*, die Alarmbox "A change of video
mode will terminate all running applications" mit *OK* bestaetigen. **Erwartet:** TeraDesk beendet sich nach etwa 2,5 s von selbst, der
Schirm wird kurz leer, der Desktop kommt **frisch** wieder (wie nach dem Kaltstart: keine Fensterreste, keine stehengebliebene
Menueleiste). Die Aufloesung bleibt 1920x1080 (ein Modus, ADR-017). **Dasselbe ein zweites Mal** machen, sobald TeraDesk wieder
steht (falls TeraDesk nicht per `#Z` autostartet: es erneut per Doppelklick starten). Kein Haenger, kein Neustart des Pi. Meldung:
Foto nach dem ersten und dem zweiten Durchgang, ja/nein je Erwartung. Mit Seriell-Adapter zusaetzlich die Zeilen `[shell] sh_main:
session over - shel_write(SHW_RESCHNG) pending, restarting the AES` und `[aes] gsx_malloc` (nur einmal). In QEMU belegt
(`measurements/measurement-2026-09-22-a106/`); auf der Pi offen. Aenderung seit damals: V69 (der Video-Dialog klemmt die Plane-Zahl, `sdk/overlays/teradesk/video.c`).

### 2.5 Mausklick auf Cancel im Video-Dialog (A8, offen seit 2026-11-19)
Vor dem OK-Weg aus 2.4: *Options -> Video options...* oeffnen, **mit der Maus auf Cancel klicken**. Erwartet: der Dialog schliesst sich
(in QEMU liess ihn der Injektor offen und aenderte den Colours-Text, auch auf `main`; Eigentuemer: von Hand pruefen). Meldung:
geschlossen ja/nein, Foto, ob der Colours-Text wechselte.

### 2.6 PRESENT bei 16 (A9, Zeiten fuer 1.3)
Wie 1.3. Meldung: `PRESENT.LOG`.

### 2.7 zView im Standardstart (N1 in 16-Bit-Qualitaet)
Die Zeilen von N1 noch einmal kurz (FROG, ENLWOFIS, TICUT): Verhalten muss gleich sein. Meldung: ja/nein.

---

## Teil 3 - Rest der Sammelliste (nicht ohne Zusatz fahrbar)

* **Tonhoehe (A3):** `C:\PITEST`, `run sndtone.ncp` in der Konsole (SNDTONE.NCP ist gleich der Karte, unveraendert); Tuner-App am Lautsprecher,
  Sinus 440 Hz; Messwert melden, Toleranz **nicht festgelegt**. Quelle: SND05.
* **Zwei Bootzeilen (A11, B1b), nur mit USB-Seriell-Adapter:** `CMDSER.TXT` bzw. `CMD32S.TXT` nach `CMDLINE.TXT`, kalt starten, die Zeilen
  `[sound] PWM jack backend: ...` und `[vdi] VDI depth: 32 planes (vdiplanes=32, boot argument)` melden. Danach `CMDLINE.TXT` zuruecksetzen.
* **`bios-r1` mit angeschlossenem Seriell-Adapter (2026-11-19 Beschluss):** `BIOS.TSV` Faelle 31 `Bconstat(1)` und 36 `Bconstat(6)` liefern
  ohne Adapter -1 (offene Eingaenge); mit Adapter erwartet der Eigentuemer 0. Ein DUMPBIOS-Lauf mit Adapter bestaetigt oder widerlegt das
  (nicht gemessen).
* **SND03-Hoertest: entfaellt, `kerns03.img` wird nicht mehr gebraucht.** Der Eigentuemer hat am 2026-11-19 entschieden, dass der Ton
  vom 2026-11-18 (SNDTONE, `TASK/SND05.md` "Real-Pi run") den Hoertest ersetzt (`TASK/SND03.md`, "Owner decision 2026-11-19: the hearing test
  counts as done"); SND03 ist seit 2026-11-27 `DONE` (`TASK/SND03-STATUS-DONE.MD`). Der aktuelle Kernel deckt den Ton ab: er spielt dieselbe
  PWM-Strecke (SNDTONE, oben, und `Q1`-`Q4`); die Toene T1-T4 der Sonde waeren nur ein Wiederholungstest. `kerns03.img` bleibt als Datei auf
  der Karte, wird nicht gestartet. (`measurements/measurement-2026-11-12-snd03/TESTBLATT.md` ist damit erledigt, nicht zu fahren.)

---

## Teil 4 - die Pi-Warteschlange, nach Szenen (neu)

Hier stehen die uebrigen `IMPLEMENTED`-Tickets mit Pi-Punkt (`docs/analysis/pi-queue-triage-2026-11-12.md`, Szenen S1-S12). Jeder Schritt
nennt oben die **Ticket-Nummern, die er klaert**. Die Beschreibung "Erwartet" stammt aus dem Ticket, seiner Quittung oder
`docs/api/desktop/_hw-test-2026-09-17.md` (Punktnummer in Klammern); steht dort kein Wert, steht **nicht festgelegt**: dann melden, was du
siehst. Die Stellung der Planes (16 oder 32) bei jedem Foto mitnotieren; wo ein Schritt nur bei 16 Planes aussagt, steht es dabei.

**Reihenfolge, die am wenigsten Umbau kostet** (jeder Block steht in sich):
1. `Q1`-`Q4` Ton (kein Umbau), 2. `Q5`-`Q11` Desktop NEWDESK, 3. `Q12` Zombie-Fenster und `WF_SCREEN` (16 Planes), 4. `Q13`-`Q15` QED,
Dateiauswahl, TeraDesk, 5. `Q16` Dumper (16 Planes; Lead wertet am Mac aus), 6. **Umbauten am Mac**: `Q17` Accessories, `Q18`
System-Info, `Q19` Kernel mit defektem NEWDESK (zuletzt, der Pi startet danach ohne Desktop).
Das Stromkappen (`Q11`) und `Q15c` (Reboot) beenden die laufende Sitzung: sie stehen jeweils am Ende ihres Blocks.

### Was vorher auf die Karte muss (Lead, nach Ansage; nicht der Tester)

`tools/sync-card.sh sync --list measurements/measurement-2026-12-21-pitest-queue/method/pitest-queue-card.list ...` (Befehl und Trockenlauf:
`method/dryrun-queue-command.txt`, `method/dryrun-queue-output.txt`) legt an: `C:\PITEST\Q\` mit `SNDBELL.NCP`, `PSPROBE.NAP`, `A96ZOMB.NAP`,
`WFSCREEN.NAP`, `A116W.NAP`, `PROBE.INF`, `KEINE.INF`, `KEINZ.INF`, den Ordnern `ACC\` (A116ACC.NAC, A117ACC.NAC), `VDI\` (DUMPVDI.NAP + VDI.TSV),
`RAST16\` (DUMPRAST.NAP + RASTER.TSV) und `C:\KERNDESK.IMG`. Am Mac von Hand (Eigentuemer oder Lead), erst wenn der jeweilige Block
dran ist: siehe `Q17`, `Q18`, `Q19`.

---

### Szene Ton (SND06) - Klinke an die Pi, Lautsprecher leise

Die Toene sind absichtlich schlicht (Rechteck, hart): Lautsprecher leise stellen, Kopfhoerer erst aufsetzen, wenn der erste Ton angenehm
ist. Erwarteter Klang (nach `docs/DEVIATIONS.md`, Zeile "BEL ... or a key press"): **Klingel** = Rechteck 1000 Hz, rund 250 ms, nach unten
ausklingend; **Tastenklick** = Rechteck 2000 Hz, rund 8 ms (ein kurzes "tick"). Beide **nur eigene NewTOS-Toene** (nicht der Chipklang von
EmuTOS); die genaue Wellenform ist laut ADR-012 (Zusatz 2026-11-27) nicht Teil des Vertrags, gemeldet wird, **ob** man sie hoert und wie.

### Q1 - Klingel allein (SND06)
Konsole (wie bei A3 in Teil 3): `C:\PITEST\Q`, `run sndbell.ncp`. Phase A: dreimal `BEL`, je etwa eine Sekunde Abstand (der Bildschirm
zeigt `A1 BEL`, `A2 BEL`, `A3 BEL`). **Erwartet:** drei kurze Pieptoene an der Klinke, gleiche Hoehe, ausklingend. **Meldung:** gehoert ja/nein,
wie oft, Klangbeschreibung (Knacken am Anfang/Ende? Rauschen?). Quelle: `TASK/SND06.md`, Abnahme Zeile 2 ("bell ... sound at the jack").

### Q2 - Tastenklick allein (SND06)
Dasselbe Programm, Phase B (6 s, "press keys now"): Tasten druecken, auch eine Taste gedrueckt halten (Wiederholung). **Erwartet:** je
Tastendruck ein kurzes Klicken (hoeher und kuerzer als die Klingel), bei gehaltener Taste Klicken im Wiederholtakt (`conterm` Bit 0, Standardwert 7).
**Meldung:** gehoert ja/nein; auch beim Tippen im Desktop oder in QED nach dem Programm (der Klick kommt aus der Tastaturunterbrechung,
nicht aus dem Programm)? Quelle: `TASK/SND06.md`; `docs/DEVIATIONS.md` ("XBIOS PSG calls, bell and key click").

### Q3 - Klingel und Klick **waehrend** DMA-Ton (SND06, "also during DMA sound")
Phase C von `SNDBELL.NCP` (laeuft nach B von selbst weiter): 8 s lang Sinus 440 Hz auf beiden Kanaelen; die Klingel kommt bei 2 s, 4 s und 6 s
(`C1`, `C2`, `C3` auf dem Bildschirm), waehrenddessen Tasten druecken. **Erwartet:** der 440-Hz-Ton laeuft durch, die Klingel (1000 Hz) und die
Klicks sind **dazu** zu hoeren (Summe mit Saettigung, kein Abbruch des Dauertons, keine Pause), nach 8 s endet der Ton sauber; das Programm
meldet am Ende `Buffptr play offset = ... (expected 1573440)` ohne `MISMATCH` und `SNDBELL: done`. Gibt der Bildschirm `C skipped: Locksnd() = 0x80`, ist
kein PWM-Takt da: Foto, das ist dann der Befund. **Meldung:** Foto der Endzeilen; gehoert: Dauerton ja/nein, Klingel darueber ja/nein, Klick
darueber ja/nein, bricht der Ton ab oder knackt er? **Nicht in QEMU pruefbar** (kein PWM-Takt dort): erster echter Lauf von Phase C.

### Q4 - das Gegenstueck: Chipaufrufe machen keinen Ton (SND06, Abnahme Zeile 2, zweiter Satz)
`C:\PITEST\Q\PSPROBE.NAP` doppelklicken (laeuft kurz, schreibt `PSPROBE.LOG` in seinen Ordner; Teil E des Programms laesst die
Klingel laufen, ein oder zwei Piepser davon sind zu hoeren). **Erwartet:** waehrend der Programmlauf ueber `Giaccess`/`Dosound`-Aufrufe schreibt, **kein**
anhaltender Ton und kein Chipklang an der Klinke (ADR-012 Zusatz 2026-11-27 Punkt 2). **Meldung:** nur die Klingel gehoert oder mehr?
`PSPROBE.LOG` von der Karte (der Lead vergleicht sie mit `measurements/measurement-2026-11-27-snd06/newtos/PSPROBE.LOG`). Die Tonhoehe der
SND05-Sinusprobe bleibt Schritt A3 in Teil 3.

---

### Szene NEWDESK-Desktop (frischer Start, Karte wie sie ist)

### Q5 - Menueleiste und Infozeile (A102, A108)
Desktop startet. (1) *File* aufklappen, Eintrag hovern, schliessen; **Foto der Leiste** und eines Fensters mit Infozeile (Laufwerk C oeffnen).
(2) Den Zeiger **rechts von *Options*** (leere Leiste) ruhen lassen und **Return** druecken. **Erwartet (A102, Punkt 28):** Menuetitel beginnen
16 px vom linken Rand, Box mit schwarzem Aussenrand, Hover-Balken bis an den Rand; Return wirkt sofort (Auswahl weg), **kein** Menue-Track.
**Erwartet (A108, Punkt 29):** Titel *Desk/File/View/Options* auf dem 8-px-Raster ohne Zusatzabstand, Infozeile eines Fensters eine Spalte weiter
links und eine Zeile tiefer als vorher. Der Vergleichsmassstab ist das Hatari-Falcon-Referenzbild `falcon-tc-desktop.png`, das **nicht im Baum liegt**
(0 px in QEMU gemessen): auf der Pi nur Foto, **nicht festgelegt** ist ein Pixelwert. **Meldung:** Foto, "Return sofort ja/nein".

### Q6 - Alarm ohne Geisterpfeil und ohne Rest (A66; A57 Restfreiheit)
Zeiger in die **Bildschirmmitte** stellen, *Desk -> Desktop info* (oder jeder Alarm) oeffnen, mit Enter schliessen (A66, Punkt 8). Dann den
Zeiger **ausserhalb** des Alarmkastens parken und dasselbe (Trennprobe). Danach *File* aufklappen und schliessen (A57, Punkt 17).
**Erwartet:** an der Stelle, wo der Zeiger beim Oeffnen stand, bleibt **nichts** stehen; Alarm und Menuetafel verschwinden ohne Rest, auch ueber
Farbicons. **Meldung:** Foto nach dem Schliessen, ja/nein Geisterpfeil.

### Q7 - Fenster: Stipple, Verschieben, Titel (A94, A78)
Laufwerk C oeffnen, dann einen **Ordner** darin (zweites Fenster). **Erwartet (A94, Punkt 25):** das hintere Fenster hat ein weisses Namensband
ohne Stipple, Closer/Fuller weiss; nur das vordere ist gestippelt. Danach ein Fenster am Titelbalken **verschieben**, loslassen. **Erwartet
(A78, Punkt 16):** der Inhalt steht sofort an der neuen Stelle, kein Flackern, kein sichtbares Neuzeichnen, der Zeiger hinterlaesst keine Spur.
Zieht man das Fenster ueber den rechten oder unteren Rand hinaus, zeichnet die Anwendung neu: das ist **kein** Befund (EmuTOS-Regel). **Meldung:** Foto
zweier Fenster, ja/nein "Verschieben ohne Flackern".

### Q8 - Dialoge sitzen unter der Leiste (DESK08)
*Options -> Set background...* oeffnen: die Box steht mittig, **19 px tiefer als die reine Bildschirmmitte** (1080p, `form_center`); *Cancel*: darunter
steht **genau** wieder, was vorher da stand, **ohne** dass die Leiste flackert oder der ganze Schirm neu aufgebaut wird. Dasselbe fuer *File ->
New folder...*, *File -> Show info...*, *Options -> Install application...* (Punkt 35 Teil A). **Meldung:** Foto je Box (mindestens die erste und den
Schirm nach *Cancel*), ja/nein "wie vorher".

### Q9 - Set preferences und die Dateiwerk-Rueckfragen (DESK13)
Hilfsdatei: in einem Fenster `C:\CMD16.TXT` (14 Byte) waehlen. (1) *Options -> Set preferences...*: **sechs Gruppen** (*Confirm deletes*, *Confirm
copies*, *Confirm overwrites*, *Double-click speed*, *Time format*, *Date format*), keine greift in eine andere (Punkt 42, 1). (2) Die Datei
auf das Laufwerkssymbol **D** ziehen: Kasten `COPY FILE(S)` mit Datei-/Ordnerzahl; *Cancel* -> **nichts** kopiert (Zielordner pruefen); noch einmal, *OK*
-> Datei da. (3) Dieselbe Datei **noch einmal** auf D ziehen: `NAME CONFLICT DURING COPY` mit `Current name:` und **aenderbarem** `Copy's name:`;
*Skip* -> vorhandene bleibt; einen **neuen** Namen tippen (z. B. `QTEST2.TXT`), *OK* -> zweite Datei unter dem getippten Namen, die alte
bleibt. (4) Die **Kopie auf D:** loeschen (nie die Datei auf C): `DELETE FILE(S)` einmal, nicht zweimal. (5) *View -> Show as text* und *File ->
Info/Rename...*: dasselbe Datumstrennzeichen (`23/09/26` bzw. `23/09/2026`). (6) `Alt` + `D` auf der **echten Tastatur**: Wurzelfenster D oeffnet
sich (beide Alt-Tasten pruefen). Auf einem Laufwerk, das es nicht gibt, tut `Alt` + Buchstabe nichts. **Meldung:** Foto der Preferences-Box und
der beiden Rueckfragen, je Punkt ja/nein. Quelle: `docs/api/desktop/_hw-test-2026-09-17.md` Punkt 42 (die Mehrfachauswahl-Kopie vom 2026-09-24
ist schon bestaetigt).

### Q10 - `Options -> Read .INF file...` (DESK14, Punkte 1-3)
(1) *Read .INF file...*: Dateiauswaehler mit Titel **`Select .INF file`**, Verzeichnis `C:\*.INF`, Vorbelegung `NEWDESK .INF`; *Cancel* tut nichts. (2)
Im Laufwerksraster **D** anklicken: listet `D:\*.INF`; liegt dort keine, `OK` mit dem Namen -> **`NEWDESK.INF not found.`**. (3) Zu
`C:\PITEST\Q\` wechseln, `PROBE.INF` waehlen, *OK*: der **Hintergrund wird rot**, die Symbole stehen auf den Plaetzen der Datei, kein Kasten, der
Desktop laeuft weiter (EmuTOS startet neu: benannte Abweichung). **Danach nicht *Save desktop* druecken**; *Read .INF file* mit `C:\NEWDESK.INF`
stellt den Ausgangszustand her (oder Strom aus/ein). (4) Namen `FEHLT.INF` tippen, *OK* -> Kasten **`FEHLT.INF not found.`** mit Ausrufezeichen.
(5) `C:\PITEST\Q\KEINE.INF` waehlen -> **`Illegal .INF file format.`**; ebenso `KEINZ.INF` (erste Zeile `#Z ...`). **Nach beiden Kaesten
steht der Desktop unveraendert da.** **Meldung:** je Punkt ja/nein, Foto der Kaesten und des roten Hintergrunds. Quelle: Punkt 41,
`TASK/DESK14.md` ("Offen: Pi-Sichtabnahme"; Punkt 4 des Tickets, der Neustartpfad, ist zurueckgestellt und **nicht** Teil des Tests).

### Q11 - Fenster und Anzeigeart ueberleben die Kaltstart-Probe (DESK09) - Strom wird getrennt
Das `C:\`-Fenster an eine deutlich andere Stelle ziehen (Titelzeile), *View* auf eine andere Anzeigeart (Text statt Symbole), *Options -> Save
desktop...*; Strom aus, kalt einschalten. **Erwartet (Punkt 35 Teil B):** das Fenster kommt an der gespeicherten Stelle in gleicher Groesse wieder,
Anzeigeart und Sortierung wie gespeichert; die Position rastet auf das Zeichenraster (bis zu 15 px nach oben ist **richtig**). **Meldung:** Foto
nach dem Neustart, Positionsvergleich. Das ueberschreibt `C:\NEWDESK.INF` der Karte (Stand danach als Datei zurueck: der Lead hat die Fassung
vom 2026-12-21 in `card.manifest`, sha256 `133b8618...`).

---

### Szene Nur bei 16 Planes: Zombie-Fenster und `WF_SCREEN` (A96, A57)

### Q12 - nach Programmende kein fremder Rahmen; `WF_SCREEN` (A96, A57) - bei **16 Planes** (Teil 2)
`C:\PITEST\Q\A96ZOMB.NAP` doppelklicken: das Programm oeffnet "A96 ZOMBIE" (Fenster bei etwa (120,80), 300x200), steht 3 s und endet **ohne**
`wind_close`. **Erwartet (A96, Punkt 27):** nach der Rueckkehr **kein** fremder Rahmen auf dem Desktop. **Szenen-Zweifel:** der Reparaturpunkt
`wm_new_keep_desktop`/`desktop_resume` ist seit DESK43 U10 geloescht (`TASK/DESK43.md`, "Offen"); die Beobachtung gilt weiter dem Ergebnis,
nicht dem Code. Dann `C:\PITEST\Q\WFSCREEN.NAP`: der Bildschirm zeigt `wind_get(0, WF_SCREEN) ret=1 addr=0x... len=4147200`, `write ok (4147200 bytes ...)`,
`PASS` (A57, Punkt 17). **Nur bei 16 Planes:** bei `vdiplanes=32` steht dort `FAIL: len != stride16(W)*H*2` mit `len=8294400`: das ist in QEMU gezeigt
(`serial/qemu-wfscreen-32planes.log`: `len=1228800` bei 640x480) und kommt aus der Erwartung der Probe (16-Bit-Rechnung), nicht aus dem Kernel;
**bei 32 Planes ist die FAIL-Zeile also kein Befund**. **Meldung:** Foto nach A96ZOMB, Foto der WFSCREEN-Zeilen.

---

### Szene QED, Dateiauswahl, TeraDesk (Anwendungen, mit denen die AES-Tickets sichtbar werden)

### Q13 - QED und Dateiauswahl (A128, A111; indirekt A35, A37)
`C:\Apps\QED\QED.NAP` starten, *File -> Open*: Dateiauswahl. (1) Im Verzeichnis mit vielen Eintraegen (z. B. `C:\Apps\ZVIEW\SAMPLES\` oder
`C:\`) **neben den Schieber** in die Bahn klicken: die Liste blaettert um **9 Zeilen**; den Schieber **ziehen**: die Liste folgt; **Mausrad**: 1 Zeile pro Raste (A128).
(2) Den Namen im Auswahlfeld **editieren** (Zeichen tippen und loeschen): der Textcursor ist ein senkrechter Strich in Feldhoehe, erscheint und
verschwindet beim Tippen sauber (A111; QEMU: je Bild eine 22-px-Spalte). (3) Alle Beschriftungen der Dateiauswahl und der QED-Dialoge
**vollstaendig und unverfaelscht**, auch nach dem Tippen in Eingabefelder (**indirekt** A35: das `.RSC` laedt sauber; A37 siehe `Q14 (e)`). **Teilweise bestaetigt:** das Mausrad (Eintrag 2026-11-04 in `docs/HW-TEST-LOG.md`).
**Meldung:** ja/nein je Punkt (1), (2), (3), Foto der Dateiauswahl.

### Q14 - TeraDesk: Menues, Maskenliste, Hilfe, Fensterstart (T04, A85, A99, A87, A56)
`C:\Apps\TERADESK\DESKTOP.NAP` starten (V69-Fassung auf der Karte).
(a) **T04:** alle Menues (*Desk, File, View, Options, ...*) nacheinander aufklappen, je ein Foto: **alle Eintraege vorhanden**, keiner der 13 fehlt
(das Ticket nennt nicht, welche; **nicht festgelegt**: dann zaehlt nur, dass kein Eintrag fehlt und keine Luecke zwischen den Eintraegen steht).
(b) **A85, A99:** *View -> Set mask...*: im Masken-Dialog ist der **gewaehlte Listeneintrag ein dunkler Balken mit weisser Schrift**; **Zeilen anklicken**:
genau **eine** invertierte Zeile, nicht zwei; der aufgeklappte Menuetitel laesst oben/links/rechts eine **weisse 1-px-Kante** (Punkt 23).
(c) **A87:** den Zeiger in der Menueleiste **rechts von *Options*** ruhen lassen und `Help` druecken: der Hilfedialog kommt **sofort** (nicht erst, wenn
der Zeiger die Zeile verlaesst); ein Klick dort aendert nichts (Punkt 24).
(e) **A37 (Eingabefelder, `desktop.rsc` hat 6 von 104 TEDINFOs betroffen):** in einem TeraDesk-Dialog mit Eingabefeld (z. B. das Maskenfeld in *View -> Set mask...*,
ein Namensfeld in *File -> Info/Rename...*) **lange Zeichenfolgen tippen** und loeschen, Dialog schliessen und neu oeffnen: die **Beschriftungen
bleiben vollstaendig und unverfaelscht**, kein verstuemmelter Text hinter dem Feld (`TASK/A37.md`, "Fehlerfall"). Dasselbe in einem QED-Dialog mit Eingabefeld (`qed.rsc` hat 0 betroffene).
(d) **A56 (indirekt):** TeraDesk startet, Menue und Fensterfunktionen laufen, `Quit` fuehrt ohne Fehler zurueck (Punkt 6, `ap_id` 0 fuer die
Anwendungskette ist von aussen **nicht** sichtbar; siehe Abdeckung). **Meldung:** Foto je Menue, ja/nein je Teilpunkt. (Hier **kein** `Quit`
vor `Q15` noetig.)

### Q15 - TeraDesk: Videodialog (A106), Reboot (X04)
(a) **A106:** Schritt 2.4 in Teil 2 (nicht doppelt fahren). (b) **X04:** TeraDesk *Quit* (*File -> Quit*), im Quit-Dialog **Reboot**
waehlen. **Erwartet:** der Pi startet **neu** (Begruessungsbild, Desktop), kein Absturzbericht. Hier `HW-TEST-LOG.md` 2026-10-18 ("reset funktioniert",
RST01); das TeraDesk-Reboot wurde damals nicht einzeln gemeldet. (c) Danach laeuft die Sitzung am neu gestarteten Pi weiter. **Meldung:** Foto
vor und nach dem Reboot, ja/nein "kein Absturzbericht".

---

### Szene Dumper (V11, R05) - **16 Planes**, Auswertung am Mac durch den Lead

### Q16 - `DUMPVDI` und `DUMPRAST` bei 16 Planes (V11, R05)
`CMDLINE.TXT` auf 16 (Teil 0). (a) **V11:** `C:\PITEST\Q\VDI\DUMPVDI.NAP` doppelklicken (182 Faelle; in QEMU unter 100 s, auf der Pi **nicht festgelegt**), erzeugt `VDI.BIN` und `VDI.LOG` in `C:\PITEST\Q\VDI\`. **Erwartet:** `VDI.LOG` "all 182 cases ran"; in `VDI.BIN` die Faelle **54, 160, 161**
(`v_get_pixel` nach `v_clrwk`, linke obere Ecke, rechte untere Ecke) mit `intout[1]` = **`0xFFFF`** (nicht `0xFFDF`) und unverandertes Bild
(`TASK/V11-STATUS-DONE.MD`, "Pi-Abnahme"). Hinweis: die Tabelle rechnet in 640x480-Koordinaten, die Pi ist 1920x1080; **nicht festgelegt**, ob
alle 182 Faelle gleich dem Falcon-Referenzstand ausfallen: der Lead wertet am Mac aus (`tosdiff` gegen
`tosdump/reference/EMUTOS-1a7484ab-VDI-all-falcontc.BIN`) und urteilt nur ueber 54/160/161 fuer V11. (b) **R05:** `C:\PITEST\Q\RAST16\DUMPRAST.NAP`:
`RASTER.LOG` "all 62 cases ran", der Lauf verweigert nicht ("screen mismatch: refusing to run the table" waere der Befund); `tosdiff` **0 von 62** gegen
`tosdump/reference/EMUTOS14-RASTER-screen-falcontc.BIN` (Punkt 31). **Meldung:** `VDI.BIN`, `VDI.LOG`, `RASTER.BIN`, `RASTER.LOG` (Mac, `cp -X`).
Ergebnis in ein eigenes Verzeichnis, kein Ueberschreiben der Bestandsdateien.

---

### Szene Accessories (Umbau am Mac, vor dem Start)

Wichtig: der Kernel liest Accessories aus `C:\ACC\` und `C:\` (`kernel/src/accs.rs:103@SEARCH`). Der Ordner der Karte heisst aber **`C:\AC\`**
(`card.manifest`: `C:\AC\SYSACC.NAC`, `XSHOT.NAC`, `HYPVIEW.NA`, `HYP_VIEW.RSC`), nicht `ACC`: **gelesen, nicht auf der Pi gefahren**,
heisst das, dass diese drei dort heute nicht geladen werden. Darum geht es hier um einen eigenen Ordner:

**Umbau (Mac, Karte im Leser, nach Absprache):**
`mkdir /Volumes/BOOT/ACC && cp -X /Volumes/BOOT/PITEST/Q/ACC/A116ACC.NAC /Volumes/BOOT/PITEST/Q/ACC/A117ACC.NAC /Volumes/BOOT/ACC/` und, fuer `Q18`,
`cp -X /Volumes/BOOT/AC/SYSACC.NAC /Volumes/BOOT/ACC/`; auswerfen, Pi kalt starten. **Zurueck:** `rm -r /Volumes/BOOT/ACC`.

### Q17 - Accessory-Szene (A116, A117, A113, A115; teilweise A56)
Mit Seriell-Adapter an GPIO 14/15 gelingt die genaue Zeilenauswertung; **ohne** Adapter stehen die Zeilen der Probe `Cconws` fluechtig
auf dem Bildschirm (Foto waehrend des Laufs, mehrere Aufnahmen). (a) **Vorher** (Boot): `[acc] loaded C:\ACC\A116ACC.NAC into slot 0` und
`... A117ACC.NAC into slot 1` und `[acc] all accessories have issued their message wait`; unter *Desk* steht `  A117 probe`. **A115
(teilweise):** die Reihenfolge der Desk-Titel soll der EmuTOS-Bereitliste folgen (laut Quittung: umgekehrte Ladereihenfolge); mit nur **einem**
registrierten Titel (`A117 probe`) ist das nicht entscheidbar; mit `SYSACC.NAC` im Ordner (`Q18`) stehen zwei Titel da: Foto des Desk-Menues und,
mit Adapter, die `[acc] loaded`-Reihenfolge. **Nicht festgelegt**, welche Reihenfolge die Pi zeigt; gemeldet wird beides.
(b) **A116, A113:** `C:\PITEST\Q\A116W.NAP` doppelklicken. Das Programm schreibt an den Accessory `A116ACC` (blockierende `appl_write` auf voller 128-Byte-Schlange,
rund 6 s). **Erwartet (`measurements/measurement-2026-10-22-a116/RUNINFO.TXT`, in QEMU gefahren):** `A116W: #1 appl_init id 0 -> 0`,
`#2 appl_find A116ACC 0 -> 2` (**A113:** der erste Accessory hat `ap_id` 2, der zweite 3: `A117ACC: up apid 3`; **A56:** das Programm hat `ap_id` 0),
`P1 write acc msg 1..8 -> 1` sofort, `msg 9 begin` -> `msg 9 returned -> 1` erst nach etwa 3 s (Accessory liest dann), `P2 write self msg 1..8 -> 1`,
`msg 9` blockiert bis zum `appl_read(0)` des Accessory, dann `-> 1`, Ende `evnt_mesag` der Nachrichten 2..9 in der Reihenfolge. **Meldung:** Zeilen
(Adapter) oder Foto; ja/nein "`msg 9` kam zurueck" (Hang waere der Befund).
(c) **A117:** bei laufendem Desktop in *Desk* den Eintrag **`Desktop info...`** waehlen (der Accessory wartet in `evnt_multi(MU_MESAG)`). **Erwartet:**
der Info-Dialog **erscheint**, und der Accessory sieht **keine** `MN_SELECTED` (mit Adapter: keine Zeile `A117ACC: msg 10 ...`). Zusaetzlich *File -> Quit*
im TeraDesk (falls Menueleistenbesitzer) -> TeraDesk beendet sich, die Auswahl landet nicht im Accessory (GitHub #14). **Meldung:** ja/nein Dialog,
Zeile `msg 10` ja/nein.
(d) **A75, A118:** kein Kartenprogramm, siehe Abdeckung (nicht ausgedacht).

### Q18 - System Info: Bootsetting schreiben (SYSINFO02)
Voraussetzung: `SYSACC.NAC` in `C:\ACC\` (Umbau oben). *Desk -> System Info* oeffnen. (a) **Der offene Punkt der Quittung:** in der Auswahlliste `Esc`
druecken: laut `TASK/SYSINFO02-STATUS-DONE.MD` ("Offen") wirkt `Esc` dort **nicht** (der eine Tastenpuffer geht an EmuDESK; Kernel-AES-Aenderung
noetig, eigenes Ticket): erwartet ist also **kein** Abbruch; gemeldet wird nur, **ob** `Esc` die Liste schliesst. (b) **Die Pi-Seite:** eine
Einstellung aendern und speichern (z. B. die Ebenenzahl), `C:\CMDLINE.TXT` wird geschrieben, **Strom aus/ein**: die Pi liest die gespeicherte Datei beim naechsten
Start (Quittung: "Echte Pi 4 nicht gelaufen: Firmware liest die gespeicherte Datei beim naechsten Start; Dateiname danach `CMDLINE.TXT`").
**Meldung:** Foto des Dialogs, `SCRNINFO` (Teil 1.2) nach dem Neustart, `C:\CMDLINE.TXT` am Mac; danach `CMDLINE.TXT` auf den gewuenschten Stand
(`CMD16.TXT`/`CMD32.TXT`, Teil 0). Das **aendert den Bootzustand der Karte**: nur auf Ansage und als letzter Schritt vor `Q19`.

### Q19 - Kernel mit defektem NEWDESK: Rueckfall in die Konsole (DESK43)
**Umbau (Mac):** `cp -X /Volumes/BOOT/KERNDESK.IMG /Volumes/BOOT/kernel8.img`, auswerfen, starten. Der Kernel ist `main` + eine Zeile (`method/kerndesk-embed.diff`),
sonst gleich `kern1221.img`, mit nullgesetztem ELF-Kopf (64 Byte) des eingebetteten NEWDESK; in QEMU raspi4b gebootet
(`serial/qemu-kerndesk.log`: `load failed: LoadFailed(Parse(BadMagic))` genau einmal, `desktop NEWDESK could not be loaded (rc=-66) -- not retried; falling back to
the console (EmuCON)`). **Erwartet auf der Pi:** statt des Desktops die **EmuCON-Textkonsole** mit `No desktop: NEWDESK could not be loaded (GEMDOS error -66).` und
`C:\>`, Tastatur bedienbar (`dir`), **kein** Hang, **kein** Neustart in Schleife, ein einziger Ladeversuch. **Meldung:** Foto. **Zurueck:**
`cp -X /Volumes/BOOT/kern1221.img /Volumes/BOOT/kernel8.img` (sha256 `4991649e...`); die Datei `KERNDESK.IMG` kann danach bleiben (wird nicht gestartet).

---

## Was sich nicht vorbereiten liess

| Punkt | Grund |
|---|---|
| Bus Error von zView auf Silizium | in QEMU durch den Speicherschutz nachgestellt; ob die alte `ZVIEW.NAP` auf der Pi abstuerzt, ist nicht gemessen und der alte Stand ist mit `--write` ueberschrieben (nur in `card-before/`) |
| Text mit Effekten (N4) | kein Kartenprogramm malt Effekte im Ersetzen-Modus; Fbench ist der einzige sichtbare Zeuge |
| A106 | nur per Hand ueber TeraDesks Video-Dialog; es gibt kein Programm, das `shel_write(SHW_RESCHNG)` ausloest |
| Fbench bei 32 | kein Vergleichswert, ob es laeuft, ist offen |
| QUIRK-001, Cache-Kohaerenz, HDMI, EDID, USB-HID | nur auf Silizium sichtbar, kein eigener Test; Beobachtung im Alltag (Teil 1) |

## Rueckgabe

Fotos (1.1, N1 je Bild, N3-Testbild, N4, 2.4 beide Durchgaenge, 2.5), vom Mac aus der Karte (`cp -X`): `SCRNINFO.TXT`, `P32.FBP`, `P16B.FBP`,
`LATEST.TXT`, `PRESENT.LOG`, `BIOS.BIN`, `BIOS.LOG`; je Schritt PASS / FAIL / nicht gefahren.

## Abdeckung

| Punkt | Schritt |
|---|---|
| ZVIEW06 (drei GIFs, Kontrolle, abgeschnitten) | N1, 2.7 |
| V41 / V39 (Text mit Effekten, Fbench-Textzeilen) | N2, N3, N4 |
| A106 (AES-Neustart) | 2.4 |
| offen 2026-11-19: SCRNINFO / `bios-r1` im Standardstart | 2.1, 2.3 |
| offen: Fbench bei 32 | N2 |
| offen: PRESENT-Zeiten | 1.3, 2.6 |
| offen: Tonhoehe, zwei Bootzeilen, SND03-Hoertest | Teil 3 |
| offen: Mausklick auf Cancel | 2.5 |
| offen: `Bconstat`-Faelle 31/36 mit Adapter | Teil 3 |

## Abdeckung der Warteschlange: Ticket -> Schritt (Teil 4 und Teil 1-3)

Art: **direkt** = der Schritt zeigt, was im Ticket/in der Quittung als Pi-Beobachtung steht; **indirekt** = der Schritt zeigt nur die Wirkung
(Anwendung laeuft, Dialog sieht richtig aus), das im Ticket genannte Datum ist von aussen nicht sichtbar; **kein Programm** = es gibt keine
Karten-Probe fuer die Szene (Quelle nur als QEMU-Injektor-Lauf), also kein Schritt, **offen**; **nicht festgelegt** = das Ticket nennt keine
Pi-Beobachtung.

| Ticket | Schritt | Art | Bemerkung |
|---|---|---|---|
| A102 | Q5 | direkt | Titel ab 16 px, Return rechts von *Options*; Bildmassstab (Falcon-Referenzbild) liegt nicht im Baum |
| A106 | 2.4 (Teil 2), Q15a | direkt | schon im Blatt von 2026-12-21 |
| A108 | Q5 | direkt | nur Foto; Referenzbild nicht im Baum |
| A111 | Q13 (2) | direkt | Caret im Auswahlfeld; `objc_edit` |
| A113 | Q17 (b) | direkt | `appl_find` = 2/3 in der A116W/A117ACC-Ausgabe; die Probe `idprobe.c` (QEMU-Lauf) ist **nicht** auf der Karte |
| A115 | Q17 (a) | teilweise | Desk-Titelreihenfolge nur mit zwei Titeln (Q18); Weckreihenfolge ist ohne eigene Probe (`a112`-Probes, Injektor) nicht sichtbar: **offen** |
| A116 | Q17 (b) | direkt | `A116W.NAP` + `A116ACC.NAC` |
| A117 | Q17 (c) | direkt | Dialog sichtbar; "keine `MN_SELECTED`" nur mit Seriell-Adapter |
| A118 | - | nicht festgelegt | "HypView-Serie" ist in den Quittungen offen und nirgends definiert (Triage "Open points"); die `A118ACC`-Proben liegen nur als Injektor-Aufbau vor: **offen** |
| A128 | Q13 (1) | direkt | Rad ist am 2026-11-04 teilweise bestaetigt (`HW-TEST-LOG.md`); Schieber klicken/ziehen ist neu |
| A35 | Q13 (3), Q14 | indirekt | `global[5..9]` nach `rsrc_load` ist von aussen nicht sichtbar; sichtbar: QED und TeraDesk laden ihre `.RSC` sauber |
| A37 | Q14 (e), Q13 (3) | indirekt | Eingabefelder ohne verstuemmelte Beschriftung; kein Programm, das `te_txtlen` direkt prueft |
| A49 | - | kein Programm | braucht ein Fenster mit `CLOSER`+`HOTCLOSE` (0x1000) und einen Klick; keine Probe in `sdk/examples/`, keine App der Karte nutzt es: **offen** |
| A56 | Q14 (d), Q17 (b) | indirekt | `ap_id` 0 des Programms steht in der `A116W`-Zeile `#1`; `appl_find("SCRENMGR")`, `WF_OWNER` ohne Probe nicht sichtbar |
| A57 | Q12, Q6 | direkt | `WFSCREEN.NAP` nur bei **16 Planes** aussagekraeftig; Restfreiheit Q6 |
| A66 | Q6 | direkt | |
| A75 | - | kein Programm | braucht einen zweiten Prozess, der nach Verzoegerung schreibt (Probe im Injektor-Aufbau, `a116`-Variante nicht passend): **offen** |
| A78 | Q7 | direkt | |
| A85 | Q14 (b), Q5 | direkt | |
| A87 | Q14 (c) | direkt | |
| A89 | - | kein Programm | TeraDesk hat kein Untermenue und keinen DISABLED-Titel (Quittung); braucht eine `menu_attach`-Probe: **offen** |
| A90 | - | nicht festgelegt | Ticket nennt keine Pi-Beobachtung ("nichts sichtbar veraendert"); der Lead muss den Fall benennen: **offen** |
| A92 | - | kein Programm | braucht `evnt_multi(MU_M1)` mit Zeiger schon ausserhalb; keine Karten-Probe: **offen** |
| A94 | Q7 | direkt | |
| A96 | Q12 | direkt | Szenen-Zweifel: Reparaturpunkt seit DESK43 U10 geloescht |
| A99 | Q14 (b) | direkt | |
| DESK08 | Q8 | direkt | |
| DESK09 | Q11 | direkt | endet mit Strom aus |
| DESK13 | Q9 | direkt | Mehrfachauswahl-Kopie am 2026-09-24 bestaetigt |
| DESK14 | Q10 | direkt | Punkt 4 des Tickets (Neustart) ist zurueckgestellt, nicht Teil |
| DESK43 | Q19 | direkt | Sonderkernel `KERNDESK.IMG` (Tester-Eigenbau, nicht auf einem Zweig) |
| R05 | Q16 (b) | direkt | 16 Planes, `vdi-raster-screen.tsv`; Auswertung durch den Lead |
| SND06 | Q1-Q4 | direkt | Klingel, Klick, beides ueber DMA-Ton; Chipaufrufe ohne Ton |
| SYSINFO02 | Q18 | direkt | `Esc`-Punkt = bekannter offener Defekt, Pi-Teil = Startdatei lesen; Umbau am Mac |
| T04 | Q14 (a) | direkt | welche 13 Eintraege nicht genannt: es zaehlt "keiner fehlt" |
| T08 | - | nicht festgelegt | Ticket: "Keine Hardwareabnahme noetig (kein lebendiger Aufrufer), Pi-Lauf nur als Regressionsschutz": **kein Schritt**; der Basislauf (Boot, Desktop) deckt es |
| V11 | Q16 (a) | direkt | Faelle 54/160/161 = `0xFFFF`; 16 Planes |
| X04 | Q15 (b) | direkt | |

Bewusst ausgelassen (Auftrag): PORT12 (Eigentuemer-Entscheid ADR, kein Pi-Test), PROC06 (Commit-Pruefung, kein Pi-Test), SDK01 ("acceptance",
kein Pi-Test), SPEC04 (Generator und Messfall, Host), TOOL18 (sieben Cookies beim Eigentuemer), V18 (je ein Fix-Ticket pro Befund).

## Was nach dem Blatt offen bleibt (kein Pi-Schritt moeglich ohne neue Probe)

A49, A75, A89, A92, A115 (Weckreihenfolge), A118 (nicht definiert), A90 (nicht festgelegt): sie brauchen jeweils eine neue Probe fuer die Szene oder eine
Entscheidung des Leads; ein Entwickler-Ticket, nicht diese Sitzung. **Echte-Pi-nur-Liste** (nicht in QEMU entscheidbar): jeder Schritt dieses Teils;
dazu QUIRK-001 (TTBR0), Cache-Kohaerenz, HDMI/EDID, USB-HID bleiben Beobachtung im Alltag.
