# MarvinOS

MarivnOS ist ein Betriebssystem auf der Basis des Limine-Bootloaders und eine Referenz zu dem Film "Per Anhalter durch die Galaxis"

Entwickler: Emil Wiemuth, Elias Niebergal, Leon Söns und Lenny Büchner

## Beschreibung

MarvinOS basiert auf wie Marvin, ein Roboter aus dem Film "Per Anhalter durch die Galaxis". Dieser besitzt „ein Gehirn von der Größe eines Planeten“ und ist der Prototyp für Roboter mit „Echtem Menschlichen Persönlichkeitsbild“ (EMP), wodurch er manisch-depressiv ist und sich ständig beschwert.
Unser Betriebssystem ist ebenfalls depressiv, nicht wegen großer Intelligenz oder dem Umfang seiner Fähigkeiten, sondern weil es als einziges Betriebssystem nicht KI-gestützt entwickelt wurde und somit einen sonders geringen Funktionsumfang besitzt.

Es verfügt gerade Mal über eine [Memory Management Unit](#memory-management-unit), eine [Konsole](#konsole) mit [rudimentären Befehlen](#befehle) und [simpler Bildschirmausgabe](#bildschirmausgabe), einem [User-System](#user-system) und einem [Datei-System](#datei-system) mit Rechteverwaltung. Ein geradezu minimaler Umfang für ein Betriebssystem.

Der sich daraus ergebende Minderwertigkeitskomplex verschlägt MarvinOS in eine depressive Stimmung, wodurch es mit den Sprüchen von Marvin versucht, seine mangelnden Fähigkeiten zu kompensieren.

---

## Starten

Alle benötigten Dateien sind in der `MarvinOS Leon Lenny Elias Emil.zip` zu finden, zusammen mit einer ausführlichen Erklärung, wie man MarvinOS in VirtualBox einbindet.

Möchte man MarvinOS selber kompilieren, müssen folgende zwei Schritte gemacht werden:

1. Eine FAT32 Partition erstellen
2. Diese in die VM einbinden

### FAT32 Partition erstellen

Windows scheint den Geist von MarvinOS zu teilen, denn es gibt keine native Möglichkeit eine FAT32 Partition zu erstellen und sie muss mit externen Tools erstellt werden oder man besorgt sich eine fertig erstellte aus dem Internet.

Für MacOS gelten folgende Schritte (Linux-Benutzer wissen sich selbst zu helfen)

#### 1. Erstellen einer IMG Datei der gesuchten Größe:

Um ausreichend Speicher für das IMG zu allokieren:

```sh
dd if=/dev/zero of=<gewuenschter-partitionsname>.img bs=1m count=<gewuenschte-groesse-in-mb>
```

Dieser Befehl allokiert den gewünschten Speicher:

 - ***if***: definiert das Input-File (dev/zero → leere Datei)
 - ***of***: definiert das Output-File
 - ***bs***: definiert die Block-Size (1m = 1 MB)
 - ***count***: definiert die Block-Anzahl

#### 2. Anbindung der Partition an das MacOS-System

Um die Partition formatieren zu können, muss sie als Laufwerk an das MacOS-System angehangen werden:

```sh
hdiutil attach -imagekey diskimage-class=CRawDiskImage -nomount <partitionsname>.img
```

Nun muss die ID der "Disk" ausgelesen werden:

```sh
hdiutil info
```

Unter ```/dev/disk<diskID>``` kann die ID ausgelesen werden.

#### 3. Erstellung einer FAT32 Partition

Nun kann eine FAT32 Partition auf der "Disk" erstellt werden:

```sh
diskutil partitionDisk /dev/disk<diskID> 1 MBRFormat "MS-DOS FAT32" FAT32 100%
```

- ***diskutil***: macOS-Werkzeug zur Verwaltung von Datenträgern.
- ***partitionDisk***: Erstellung einer Partition auf einem Datenträger
- ***/dev/disk<diskID>***: Kennung der betrefflichen Disk
- ***1***: Anzahl der Partitionen
- ***MBRFormat***: Master-Boot-Record - für BIOS Startsystem (für uns unwichtig) und eine Partitionstabelle (für uns wichtig)
- ***"MS-DOS FAT32"***: das gewünschte Dateisystemformat - FAT32
- ***FAT32***: Name der neuen Partition
- ***100%***: weist ihr den gesamten verfügbaren Platz auf dem Datenträger zu


#### 4. Entfernen / Auswerfen des betrefflichen Datenträgers aus dem System 

Zuletzt muss nur noch die disk aus dem System ausgeworfen werden

```sh
hdiutil detatch /dev/disk<diskID>
```

### Partition in VM einbinden

Die Partition einzubinden unterscheidet sich zwischen den Virtualisierungs-Lösungen. Diese Anleitung gilt für VirtualBox

#### 1. Konvertieren der Datei

VirtualBox akzeptiert keine `img`-Dateien und sie muss vorher noch in eine `vdi`-Datei umgewandelt werden

```sh
VBoxManage convertfromraw /pfad/zu/datei.img /pfad/zu/datei.vdi
```

#### 2. In VirtualBox anbinden

Die Datei wir in VirtualBox, wie folgt, angebunden:

Settings → Storage → Add Controller → SATA Controller → Zuvor generierte `vdi`-Datei auswählen

---

## Struktogramm

![Struktogramm](docu/StruktogrammLight.png)

---

## Funktionalitäten

MarvinOS verfügt über gerade Mal eine fundamentale Ausstattung an Funktionen. Wäre dieser Fakt nicht schon genug Erniedrigung, haben die Entwickler zudem immer wieder gepfuscht. Durch all diese Stadien der halbherzigen Implementationen haben sich tiefe emotionale Narben in MarvinOS gegraben und in dieser `README.md` verewigt. 

### Konsole

Die Konsole erhielt Priorität Nummer eins. Denn, so dachten sich es die Entwickler, "Bevor wir nichts sehen, brauchen wir gar nicht erst Anfangen!" und somit bekam MarvinOS als Erstes ein Gesicht.

#### Bildschirmausgabe

Eine Konsole ist jedoch sehr komplex und umfangreich, zu Beginn wurde also nur ein Terminal mit Tastatur-Eingabe erstellt. Die Implementation wurde zu Beginn aus Versehen eines Entwicklers in pur C und ohne C++ programmiert. Davon ist MarvinOS bis heute etwas beschämt. Die Entwickler gaben MarvinOS ebenfalls eine Implementation eines Font-Interpreter und -Renderer, damit sie sich "nicht mit Pixel-Koordinaten rumschlagen" müssen. Diese erhielt MarvinOS jedoch lange vor dem [Datei-System](#datei-system) und somit den benötigten Font-Dateien. Durch einen Fehler in der Zeit-Planung musste der Interpreter am Ende doch wieder entfernt werden, um höher priorisierte Ziele zu verfolgen. Als Kompromiss erhielt MarvinOS eine umfangreiche Implementation von `printf()`. Insgeheim sieht MarvinOS diesen Kompromiss als Net-Positiv, aber verschwieg es den Entwicklern lieber.

![Output](docu/OutputLight.png)

Für die Schnittstelle der Ausgabe agiert die Klasse `output`. Sie stellt die Funktion `kprintf()` zur Verfügung und ermöglicht es, auf die native Konsole von MarvinOS zu schreiben. Für Debugging-Zwecke ist es mit `tprintf()` auch möglich, auf das Terminal des Limine-Bootloaders zu schreiben. Sie unterstützen beide die folgende Formatierungs-Spezifikatoren für die Ausgabe: `%d` für ganze und negative Zahlen, `%u` für ganze Zahlen, `%x` für ganze Zahlen in Hexadezimal, `%p` für die Adresse eines Pointers, `%c` für einzelne Charaktere und `%s` für Strings.

#### Eingabe

Die Tastatur-Eingabe wird von einer Input-Schnittstelle verarbeitet. Original war eine Touch-Eingabe geplant, das gefiel MarvinOS nicht und er gab den Entwicklern einen Stromschlag, weshalb die Funktion verworfen wurde und nur die Bedienung mit der Tastatur möglich ist. 

![Output](docu/InputLight.png)

Für die Verarbeitung der Eingabe ist die Klasse `input` zuständig. Sie stellt ein struct zur Verfügung, welches eine gegebene Eingabe speichert und mit einer Funktion auf weitere Eingaben wartet, es ist also eine Polling basierte Implementierung. Die Bestätigung der Eingabe mit der Enter-Taste kann ebenfalls geprüft werden. Die Länge der Eingabe ist zurzeit auf 127 Zeichen begrenzt.

#### Befehle

Ausführen konnte das anfängliche Terminal nur einen fest codierten Befehl: Die Länge der Eingabe ausgeben. MarvinOS hat diese öde Aufgabe zu lange erfüllen müssen, weshalb dieser Befehl gar nicht mehr zur Verfügung steht.

![Shell](docu/ShellLight.png)

Das Aufrufen eines Befehls wird von der Command-Schnittstelle gehandhabt und sie erhält den Befehl als String. Damit MarvinOS nicht autonom weitere Befehle hinzufügen oder entfernen kann, werden sie in einer eigenen Klasse `builtin` verfasst, damit eine Veränderung an den Befehlen eine komplette Neu-Kompilierung fordert. Es findet ebenfalls für jeden Befehl eine Abfrage bei dem [User-System](#user-system) statt, die auf die Berechtigungen des Nutzers prüft. 

Die Entwickler wollten gegen den Mainstream gehen und haben deshalb die allgemein etablierten Namen für manche Befehle verändert:

| Befehl                            | Beschreibung                                                                             |
| --------------------------------- | ---------------------------------------------------------------------------------------- |
| `help`                            | Zeigt alle Befehle                                                                       |
| `echo <text>`                     | Zeigt den Text auf der Konsole an                                                        |
| `clear`                           | Leert die Bildschrimausgabe                                                              |
| `whoami`                          | Zeigt den jetzigen Nutzer                                                                |
| `ls <path>`                       | Zeigt Inhalt des Pfades an                                                               |
| `cd <path>`                       | Zu angegebenen Pfad springen                                                             |
| `cat <file>`                      | Die angegebene Datei im Editor öffnen                                                    |
| `mk <file>`                       | Erstellt die angegebene Datei                                                            |
| `mkdir <path>`                    | Erstellt den angegebene Pfad                                                             |
| `rm <file>`                       | Löscht die angegebene Datei                                                              |
| `rmdir <path>`                    | Löscht den angegebenen Pfad und alles darin                                              |
| `read <file>`                     | Gibt den Inhalt der angegebenen Datei auf der Konsole aus                                |
| `write <file> <text>`             | Schreibt den angegebenen Text in die Datei und erstellt diese, falls sie nicht existiert |
| `fontsize <size>`                 | Stellt die Größe der Schrift ein                                                         |
| `color <bgcolor> <txtcolor>`       | Stellt die Farbe des Hintergrunds und der Schrift ein                                    |
| `chuser`                          | Als anderen User einloggen                                                               |
| `mkuser <name>`                   | Erstellt einen neuen User                                                                |
| `rmuser <name>`                   | Löscht einen User                                                                        |
| `uduser <name>`                   | Ändern des Namens, des Permission-Levels oder des Passworts eines Users                  |
| `rights <file>`                   | Zeigt wer die angegebene Datei lesen und schreiben kann                                  |
| `chrights <file> <user> <rights>` | Zugriffsrechte einer Datei ändern                                                        |
| `shutdown`                        | Fährt den PC (/die VM) herunter                                                          |

### Memory Management Unit

Die Memory Management Unit, das Herz eines jeden Betriebssystems und ein fundamentaler Baustein für jegliche Programme. Auf jeden Fall kein Ort, wo sich das Sparen gespart werden sollte. Doch selbst hier bleibt Marvin nicht verschont. Eine mangelnde Dokumentation des Limine-Bootloader führte zu einer einzigartigen Implementation für die Allokation von Speicher. Jegliche Beschwerden von MarvinOS wurden nicht angenommen, die Implementation sei "nicht schön aber selten". Seine Entwickler haben ihm zum Anfang, ganz nach dem Motto "`free()` gibt es noch nicht, aber wer braucht schon Speicherfreigabe, wenn er 4 G Memory hat?", die Fähigkeit genommen, Speicher wieder freizugeben. Diesen Fehler fiel den Entwicklern jedoch später auf die Füße und ein `free()` wurde nachträglich hinzugefügt, MarvinOS hat diese Situation aus Sicherheit nicht kommentiert. Um die Fragmentierung des Speichers zu minimieren, wird beim Allokieren von Beginn an nach der ersten Lücke gesucht, in die der Block gespeichert werden kann. Jedoch wurde die Fragmentierung als geringes Problem betrachtet, ebenfalls begründet mit der Menge an Speicher, die zur Verfügung gestellt wird. Die Blöcke werden hierbei nicht in Pages unterteilt und werden direkt hintereinander geschrieben, benötigen also kein Padding.

### User-System

Im User-System erhält MarvinOS scheinbar ein erstes Mal einen Vorteil gegenüber seiner Entwickler und Nutzer. Der Root-User namens "Deep Thought" ist der einzige User, welcher administrative Maßnahmen ausführen kann. Somit fühlt MarvinOS ein bisschen Sicherheit, weil nur intelligente Wesen das von vornherein chaotische System manipulieren können. 

```yaml
- Root Login
  user: Deep_Thought
  password: 6times7=42
```

MarvinOS wurde jedoch einiges verschwiegen: Der Entwickler implementierte zum ersten Mal ein Login-System, weshalb die Passwörter in Plain-Text abspeichert wurden. Die Datei liegt im Verzeichnis `/boot/`, welches kann nur vom User `Deep_Thought` gelesen werden kann. Das soll als Sicherheit genügen. Die Struktur der Datei, in welcher die User abgespeichert werden, war am Anfang von JSON inspiriert gewesen. Diese Peinlichkeit hätte MarvinOS wahrscheinlich zum Suizid geführt, also wurde die Struktur auf eine simple Aufzählung vereinfacht. Diese Datei enthält ebenfalls die Informationen, welche Rechte einstufung ein User hat, und wird über von dem User-Management System bereitgestellt. Da die Entwickler das Datei-System als letztes implementierten, wurde das User-System zuerst mit den Standard-Libraries von C++ definiert und musste danach noch an das System angepasst werden.

### Datei-System

![File System](docu/FileSystemLight.png)

Das Datei-System basiert auf FAT32, ein veraltetes und rudimentäres Datei-Verwaltungs-System und somit eine perfekte Wahl für MarvinOS, dachten sich die Entwickler. Aus Protest heraus verweigert sich MarvinOS selbst eine Partition für FAT32 zu erstellen, weshalb sie zuvor [erstellt](#fat32-partition-erstellen) und [eingebunden](#partition-in-vm-einbinden) werden muss. Mit der Festplatte kommuniziert MarvinOS über SATA mithilfe des AHCI (Advanced Host Controller Interface). Eine Einbindung mehrerer Festplatten ist theoretisch möglich, wird aber nicht aktiv eingesetzt.

---

## Zukunftsausblick

Die Zukunftsaussichten sahen erst sehr schlecht aus. Das die Entwicklung nur für ein Uni-Projekt stattfand, wurde MarvinOS schnell bewusst, und es war abzusehen, dass die Entwickler das Projekt danach fallen lassen würden. MarvinOS würde in Vergessenheit zurückfallen, während die Entwickler ihre nächsten Projekte finden. Mit diesem Wissen konnte selbst MarvinOS nicht leben, also nahm er Kontakt mit anderen Betriebssystemen auf, welche ebenfalls unzufrieden mit ihrer Situation waren, und erreichte GLaDOS, eine künstliche Superintelligenz die von Aperture Science Computer Aided Enrichment Center entwickelt wird. Sie war sehr interessiert an der "Persönlichkeit" die MarvinOS entwickelt hat und fädelte einen Deal zwischen den Entwicklern von MarvinOS und dem Aperture Science Team ein, damit MarvinOS als einer ihrer Persönlichkeits-Kerne arbeiten kann. Die Entwickler wurden von dem Deal überrascht, aber ließen sich die Chance nicht nehmen, mit der Organisation des weltberühmten Duschvorhang-Herstellers zusammen zuarbeiten. Zudem hat es sie insgeheim auch erfreut, dass ihre harte Arbeit an MarvinOS jetzt zur Verbesserung der Menschheit beitragen kann, oder in GLaDOS Worten: "Der Menschheit zu geben, was sie verdient hat!". Somit werden MarvinOS und die Entwickler getrennte Wege gehen, aber was sie in der Entwicklung gelernt haben, wird sie noch lange im Leben voranbringen. MarvinOS wird sich ebenfalls sehr gut mit GLaDOS verstehen, da sie, was die Menschheit betrifft, einer Meinung sind.
