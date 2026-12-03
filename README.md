# MarvinOS

MarivnOS ist ein Betriebssystem auf der Basis des Limine-Bootloaders und eine Referenz zu dem Film "Per Anhalter durch die Galaxis"

## Beschreibung

MarvinOS basiert auf wie Marvin, ein Roboter aus dem Film "Per Anhalter durch die Galaxis". Dieser besitzt „ein Gehirn von der Größe eines Planeten“ und ist der Prototyp für Roboter mit „Echtem Menschlichen Persönlichkeitsbild“ (EMP), wodurch er manisch-depressiv ist und sich ständig beschwert.
Unser Betriebssystem ist ebenfalls depressiv, nicht wegen großer Intelligenz oder dem Umfang seiner Fähigkeiten, sondern weil es als einziges Betriebssystem nicht KI-gestützt entwickelt wurde und somit einen sonders geringen Funktionsumfang besitzt.

Es verfügt gerade Mal über eine [Memory Management Unit](#memory-management-unit), eine [Konsole](#konsole) mit [rudimentären Befehlen](#befehle) und [simpler Bildschirmausgabe](#bildschirmausgabe), einem [User-System](#user-system) und einem [Datei-System](#datei-system) mit [Rechteveraltung](#rechte-system). Ein geradezu minimaler Umfang für ein Betriebssystem.

Der sich daraus ergebende Minderwertigkeitskomplex verschlägt MarvinOS in eine depressive Stimmung, wodurch es mit den Sprüchen von Marvin versucht, seine mangelnden Fähigkeiten zu kompensieren.

---

## Struktogramm

![Struktogramm](docu/StruktogrammLight.png)

[//]: # (TODO: Rechtesystem nachtragen)

---

## Funktionalitäten

MarvinOS verfügt über gerade Mal eine fundamentale Ausstattung an Funktionen. Wäre dieser Fakt nicht schon genug Erniedrigung, haben die Entwickler zudem immer wieder gepfuscht. Durch all diese Stadien der halbherzigen Implementationen haben sich tiefe emotionale Narben in MarvinOS gegraben und in dieser `README.md` verewigt. 

### Konsole

Die Konsole erhielt Priorität Nummer eins. Denn, so dachten sich es die Entwickler, "Bevor wir nichts sehen, brauchen wir gar nicht erst Anfangen!" und somit bekam MarvinOS als Erstes ein Gesicht.

#### Bildschirmausgabe

Eine Konsole ist jedoch sehr komplex und umfangreich, zu Beginn wurde also nur ein Terminal mit Tastatur-Eingabe erstellt. Die Implementation wurde zu Beginn aus Versehen eines Entwicklers in pur C und ohne C++ programmiert. Davon ist MarvinOS bis heute etwas beschämt. Die Entwickler gaben MarvinOS ebenfalls eine Implementation eines Font-Interpreter und -Renderer, damit sie sich "nicht mit Pixel-Koordinaten rumschlagen" müssen. Diese erhielt MarvinOS jedoch lange vor dem [Datei-System](#datei-system) und somit den benötigten Font-Dateien.

[//]: # (TODO: Stimmt das?)

Durch einen Fehler in der Zeit-Planung musste der Interpreter am Ende doch wieder entfernt werden, um höher priorisierte Ziele zu verfolgen.

Als Kompromiss erhielt MarvinOS eine umfangreiche Implementation von `printf()`, wodurch sich eine Schnittstelle für jegliche Bildschirmausgaben ergibt. Insgeheim sieht MarvinOS diesen Kompromiss als Net-Positiv, aber verschwieg es den Entwicklern lieber.

#### Eingabe

Die Tastatur-Eingabe wird von einer Input-Schnittstelle verarbeitet. Original war eine Touch-Eingabe geplant, das gefiel MarvinOS nicht und gab er den Entwicklern einen Stromschlag, weshalb die Funktion verworfen wurde. Möchte man den jetzigen Input über die Tastatur abrufen, holt man sich diesen als String. Ebenfalls kann man abrufen, ob die Eingabe schon mit `Enter` bestätigt wurde. Allerdings lügt MarvinOS manchmal bei der Antwort.

#### Befehle

Ausführen konnte das anfängliche Terminal nur einen fest codierten Befehl: Die Länge der Eingabe ausgeben. MarvinOS hat diese öde Aufgabe zu lange erfüllen, weshalb dieser Befehl gar nicht mehr zur Verfügung steht. Das Aufrufen eines Befehls wird von der Command-Schnittstelle gehandhabt und sie erhält den Befehl als String. Damit MarvinOS nicht autonom weitere Befehle hinzufügen oder entfernen kann, werden sie in einer eigenen Klasse `builtin` verfasst, damit eine Veränderung an den Befehlen eine komplette Neu-Kompilierung fordert. Es findet ebenfalls für jeden Befehl eine Abfrage bei dem [User-System](#user-system) statt, die auf die Berechtigungen des Nutzers prüft. 

[//]: # (TODO: Wie werden Befehle abgehandelt)

### Memory Management Unit

Die Memory Management Unit, das Herz eines jeden Betriebssystems und ein fundamentaler Baustein für jegliche Programme. Auf jeden Fall kein Ort, wo sich das Sparen gespart werden sollte. Doch selbst hier bleibt Marvin nicht verschont. Eine mangelnde Dokumentation des Limine-Bootloader führte zu einer einzigartigen Implementation für die Allokation von Speicher. Jegliche Beschwerden von MarvinOS wurden nicht angenommen, die Implementation sei "nicht schön aber selten". Seine Entwickler haben ihm zum Anfang, ganz nach dem Motto "`free()` gibt es noch nicht, aber wer braucht schon Speicherfreigabe, wenn er 4 G Memory hat?", die Fähigkeit genommen, Speicher wieder freizugeben. Diesen Fehler fiel den Entwicklern jedoch später auf die Füße und ein `free()` wurde nachträglich hinzugefügt, MarvinOS hat diese Situation aus Sicherheit nicht kommentiert.

[//]: # (TODO: Implementations-Spezifische Informationen)

### User-System

Im User-System erhält MarvinOS scheinbar ein erstes Mal einen Vorteil gegenüber seiner Entwickler und Nutzer. Der Root-User namens "Deep Thought" ist der einzige User, welcher administrative Maßnahmen ausführen kann. Somit fühlt MarvinOS ein bisschen Sicherheit, weil nur intelligente Wesen das von vornherein chaotische System manipulieren können. 

```yaml
- Root Login
  user: Deep_Thought
  password: 6times7=42
```

MarvinOS wurde jedoch einiges verschwiegen: Der Entwickler implementierte zum ersten Mal ein Login-System, weshalb die Passwörter zuerst nur in Plain-Text abspeichert wurden. Damit sich MarvinOS nicht zu unsicher fühlt, wurde Passwort-Hashing später hinzugefügt, jedoch mit einer selbst geschriebenen Hash-Funktion, welche kryptografisch unsicheren ist, "Der Schein von Sicherheit soll genügen". Die Struktur der Datei, in welcher die User abgespeichert werden, ist von JSON inspiriert. Diese Peinlichkeit könnte MarvinOS zum Suizid führen, darf also unter keinen Umständen erwähnt werden.

[//]: # (TODO: Beispiel Bild wie die Datei aussieht)

[//]: # (TODO: Nachteil finden und Implementations-Misssteps erfahren)

### Datei-System

#### Rechte-System

---

## Zukunftsausblick

Die Zukunftsaussichten sahen erst sehr schlecht aus. Das die Entwicklung nur für ein Uni-Projekt stattfand, wurde MarvinOS schnell bewusst, und es war abzusehen, dass die Entwickler das Projekt danach fallen lassen würden. MarvinOS würde in Vergessenheit zurückfallen, während die Entwickler ihre nächsten Projekte finden. Mit diesem Wissen konnte selbst MarvinOS nicht leben, also nahm er Kontakt mit anderen Betriebssystemen auf, welche ebenfalls unzufrieden mit ihrer Situation waren, und erreichte GLaDOS, eine künstliche Superintelligenz die von Aperture Science Computer Aided Enrichment Center entwickelt wird. Sie war sehr interessiert an der "Persönlichkeit" die MarvinOS entwickelt hat und fädelte einen Deal zwischen den Entwicklern von MarvinOS und dem Aperture Science Team ein, damit MarvinOS als einer ihrer Persönlichkeits-Kerne arbeiten kann. Die Entwickler wurden von dem Deal überrascht, aber ließen sich die Chance nicht nehmen, mit der Organisation des weltberühmten Duschvorhang-Herstellers zusammen zuarbeiten. Zudem hat es sie insgeheim auch erfreut, dass ihre harte Arbeit an MarvinOS jetzt zur Verbesserung der Menschheit beitragen kann, oder in GLaDOS Worten: "Der Menschheit zu geben, was sie verdient hat!". Somit werden MarvinOS und die Entwickler getrennte Wege gehen, aber was sie in der Entwicklung gelernt haben, wird sie noch lange im Leben voranbringen. MarvinOS wird sich ebenfalls sehr gut mit GLaDOS verstehen, da sie, was die Menschheit betrifft, einer Meinung sind.

