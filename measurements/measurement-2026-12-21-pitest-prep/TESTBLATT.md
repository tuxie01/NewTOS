# Testblatt PITEST02 - Real-Pi-Sitzung 2026-12-21 (Stand main b78fa68db)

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
* **SND03-Hoertest:** `measurements/measurement-2026-11-12-snd03/TESTBLATT.md`, Kernel `kerns03.img` (Wechsel nur am Mac und nur nach
  Absprache; der Lead entscheidet, ob der Ton vom 2026-11-18 ihn ersetzt). Die Karte hat `kerns03.img` weiter.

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
