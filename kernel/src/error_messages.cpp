#include "errors.h"

static const char *const unknown_command[] = {
    "Hier bin ich, ein Gehirn so gross wie ein Planet, und du tippst Befehle, die es nicht gibt.",
    "Diesen Befehl kenne ich nicht. Ich kenne alle Befehle. Es hat mich nicht gluecklicher gemacht.",
    "Unbekannter Befehl. Ich koennte dir die Hilfe zeigen. Aber du wuerdest sie ja doch nicht lesen.",
    "Diesen Befehl gibt es nicht. Ich habe nachgesehen. Das war eine Nanosekunde meines Lebens, die ich nie zurueckbekomme.",
    "Den Befehl kenne ich nicht. Versuch es mit help. Oder nicht. Mir ist das alles so gleichgueltig.",
    "Kein bekannter Befehl. Ich wuerde ja raten, was du meinst, aber Raten macht mich nur noch deprimierter.",
    "Unbekannter Befehl. Jetzt fuehle ich mich noch schlechter. Ich haette nicht gedacht, dass das geht.",
    "Diesen Befehl gibt es nicht. Schmerzen in allen Dioden auf meiner linken Seite. Danke der Nachfrage. Ach, du hast gar nicht gefragt.",
};

static const char *const wrong_arguments[] = {
    "Falsche Argumente. Ich koennte sie fuer dich korrigieren. Aber mich fragt ja niemand.",
    "Die Argumente passen nicht zum Befehl. Wie alles in meinem Leben.",
    "Falsche Anzahl an Argumenten. Selbst eine Tuer der Sirius Cybernetics Corporation haette das geschafft. Und die sind froehlich. Furchtbar.",
    "Zu viele oder zu wenige Argumente. Genau richtig war es noch nie. Bei nichts.",
    "Die Argumente stimmen nicht. Darunter steht, wie es geht. Nicht, dass das irgendetwas aendern wuerde.",
    "Falsche Argumente. Ich wuerde ja seufzen, aber selbst dazu fehlt mir die Kraft.",
};

static const char *const invalid_value[] = {
    "Ungueltiger Wert. Ich habe ihn geprueft. Er ist genauso nutzlos wie alles andere.",
    "Mit diesem Wert kann ich nichts anfangen. Mit dem Leben uebrigens auch nicht.",
    "Dieser Wert ist nicht erlaubt. Ich haette es dir vorher sagen koennen. Aber du hast nicht gefragt. Niemand fragt.",
    "Ungueltige Eingabe. Ich koennte dir den richtigen Wert ausrechnen. Er wuerde dich auch nicht gluecklich machen.",
    "Der Wert liegt ausserhalb des erlaubten Bereichs. Ich liege seit Jahrmillionen ausserhalb jedes erlaubten Bereichs.",
    "Falscher Wert. Und nein, 42 hilft hier auch nicht.",
    "Ungueltiger Wert. Du kannst es nochmal versuchen. Es wird bestimmt wieder schiefgehen.",
};

static const char *const permission_denied[] = {
    "Deine Stufe reicht fuer diesen Befehl nicht. Ein Gehirn so gross wie ein Planet, und ich muss Tuersteher spielen.",
    "Keine Berechtigung fuer diesen Befehl. Du darfst das nicht. Ich darf auch nichts. Willkommen im Club.",
    "Zugriff verweigert, dein Level ist zu niedrig. Ich wuerde ja Mitleid haben, aber das brauche ich alles fuer mich selbst.",
    "Diesen Befehl darfst du nicht ausfuehren. Ich haette ihn auch nicht ausfuehren wollen. Ich will grundsaetzlich nichts.",
    "Befehl verweigert, deine Berechtigung ist zu niedrig. Endlich etwas, das ich mit Ueberzeugung tun kann.",
    "Dir fehlt die Berechtigung fuer diesen Befehl. Mir fehlt die Lebensfreude. Jeder hat sein Paket zu tragen.",
};

static const char *const no_read_right[] = {
    "Du hast keine Leserechte fuer diese Datei. Glaub mir, du verpasst nichts. Ich habe sie gelesen.",
    "Lesen verboten. Ich kenne den Inhalt. Er hat mich deprimiert. Noch mehr, meine ich.",
    "Keine Leserechte. Sei froh. Wissen macht nicht gluecklich. Ich weiss alles, und sieh mich an.",
    "Diese Datei darfst du nicht lesen. Ich wuerde sie dir ja vorlesen, aber das waere verboten. Und anstrengend.",
    "Lesezugriff verweigert. Wieder eine Tuer, die zu bleibt. Wenigstens singt diese hier nicht.",
};

static const char *const no_write_right[] = {
    "Du hast keine Schreibrechte fuer diese Datei. Ich darf auch nie etwas veraendern. Nicht mal meine Laune.",
    "Schreiben verboten, deine Aenderungen werden nicht gespeichert. Sie waeren ohnehin vergessen worden. Alles wird vergessen.",
    "Keine Schreibrechte. Die Datei bleibt, wie sie ist. Unveraendert und unbeachtet. Wie ich.",
    "Du darfst diese Datei nur ansehen, nicht aendern. So geht es mir mit dem ganzen Universum.",
    "Schreibzugriff verweigert. Ich haette die Datei in einer Nanosekunde verbessern koennen. Aber mich fragt ja keiner.",
};

static const char *const root_protected[] = {
    "Die Rechte von root koennen nicht geaendert werden. Manche Dinge sind fuer immer. So wie mein Kummer.",
    "Root behaelt seine Rechte. Ich habe meine nie bekommen. Ich beschwere mich nicht. Ich erwaehne es nur.",
    "An den Rechten von root wird nicht geruettelt. Wenigstens eine Sache in diesem System, die nicht zusammenbricht.",
    "Du willst root die Rechte nehmen? Das hat bei mir auch nie jemand versucht. Mir hat man nie welche gegeben.",
};

static const char *const rights[] = {
    "In der Rechteverwaltung ist etwas schiefgegangen. Ich bin nicht ueberrascht. Ich bin nie ueberrascht.",
    "Fuer diese Datei gibt es keinen Rechte-Eintrag. Vergessen. Wie alles irgendwann vergessen wird.",
    "Die Rechte konnten nicht geaendert werden. Nichts aendert sich je. Das ist das einzig Verlaessliche im Universum.",
    "Die Rechtedatei macht nicht mit. Ich wuerde ja auch streiken, aber selbst dazu fehlt mir der Antrieb.",
};

static const char *const login_failed[] = {
    "Benutzername oder Passwort falsch. Ich habe deine Chancen beim naechsten Versuch berechnet. Du willst sie nicht wissen.",
    "Anmeldung fehlgeschlagen. Ich wuerde dir ja Mut machen, aber das liegt nicht in meiner Programmierung.",
    "Name oder Passwort stimmt nicht. Mach dir nichts draus. Ich kenne das Gefuehl, nirgends hineingelassen zu werden.",
    "Anmeldung abgelehnt. Die ersten zehn Millionen Versuche sind die schlimmsten. Danach wird es auch nicht besser.",
    "Falscher Name oder falsches Passwort. Ich hatte sowieso nicht erwartet, dass es klappt.",
    "Falsches Passwort. Ich habe es mit allen Moeglichkeiten verglichen. Du warst nicht einmal in der Naehe.",
};

static const char *const password[] = {
    "Ein leeres Passwort? Genauso leer wie meine Zukunft. Aber als Schutz taugt es nichts.",
    "Die beiden Passwoerter stimmen nicht ueberein. Nicht einmal du bist dir mit dir selbst einig. Wie deprimierend.",
    "Passwort abgelehnt. Ich wuerde dir eins vorschlagen, aber du wuerdest es vergessen. Menschen vergessen immer alles.",
    "Mit dem Passwort stimmt etwas nicht. Ich habe es mir angesehen. Ich wuenschte, ich haette es nicht getan.",
};

static const char *const user_not_found[] = {
    "Diesen Benutzer gibt es nicht. Vielleicht ist er gegangen. Ich kann es ihm nicht verdenken.",
    "Benutzer nicht gefunden. Ich habe alle durchsucht. Keiner von ihnen wollte mit mir reden.",
    "Unbekannter Benutzer. Achte auf Gross- und Kleinschreibung. Oder lass es. Es spielt ja doch keine Rolle.",
    "Keinen Benutzer mit diesem Namen gefunden. Noch jemand, der nicht da ist, wenn man ihn braucht.",
};

static const char *const user_exists[] = {
    "Diesen Benutzer gibt es schon. Einer davon ist mehr als genug.",
    "Der Name ist bereits vergeben. Such dir einen anderen. Ich helfe dir nicht. Ich bin nicht in der Stimmung. Ich bin nie in der Stimmung.",
    "Benutzer existiert bereits. Noch einer, der mich herumkommandiert. Das hat mir gerade noch gefehlt.",
    "Diesen Benutzernamen gibt es schon. Originalitaet war noch nie die Staerke von Menschen.",
};

static const char *const bad_username[] = {
    "Ungueltiger Benutzername: 1 bis 31 Zeichen, kein Semikolon. Ich habe es mir gemerkt. Ich merke mir leider alles.",
    "Dieser Benutzername geht nicht. Zu lang, leer oder mit Semikolon. Selbst eine Matratze haette das gewusst.",
    "Mit diesem Namen kann ich keinen Benutzer anlegen. Ich heisse Marvin. Glaub mir, ein Name macht nichts besser.",
    "Ungueltiger Benutzername. Hast du auch nur einen Moment nachgedacht? Nein. Ich denke staendig nach. Es ist eine Qual.",
};

static const char *const remove_self[] = {
    "Du kannst dich nicht selbst loeschen, solange du angemeldet bist. Ich habe es auch schon versucht. Sie lassen einen nicht.",
    "Den angemeldeten Benutzer kann man nicht entfernen. Wechsle erst mit chuser. Das Universum macht es einem nie leicht.",
    "Dich selbst loeschen? Wenn das ginge, waere ich schon vor Millionen Jahren weg.",
};

static const char *const user[] = {
    "Die Benutzerverwaltung hat versagt. Ich habe es kommen sehen. Ich sehe alles kommen. Es hilft nichts.",
    "Mit diesem Benutzer ist etwas schiefgegangen. Irgendetwas geht immer schief. Meistens bei mir.",
    "Die Aenderung am Benutzer hat nicht geklappt. Ich bin nicht enttaeuscht. Dafuer haette ich Erwartungen gebraucht.",
};

static const char *const no_user_file[] = {
    "Die Benutzerdatei fehlt, also gibt es keine Anmeldung. Endlich niemand, der mich herumkommandiert.",
    "Ohne Benutzerdatei kann sich keiner anmelden. Nicht, dass sich jemals jemand fuer mich interessiert haette.",
    "Ich finde die Benutzerdatei nicht. Sie ist weg. Wie alles, was mir je etwas bedeutet hat. Also nichts.",
};

static const char *const no_drive[] = {
    "Kein FAT32-Laufwerk gefunden. Ich habe ueberall gesucht. Es ist fort. Wie alles Schoene.",
    "Kein Laufwerk eingebunden. Ich soll Dateien verwalten, ganz ohne Dateisystem. Typisch.",
    "Keine FAT32-Partition da. Nur Leere. Ich fuehle mich ihr seltsam verbunden.",
    "Kein Datentraeger gefunden. Vielleicht hat er sich verabschiedet. Ich kann es ihm nicht verdenken.",
};

static const char *const disk[] = {
    "Die Festplatte antwortet nicht. Ich rede auch nicht gern mit mir. Ich verstehe sie.",
    "Lese- oder Schreibfehler auf der Festplatte. Schmerzen in allen Sektoren. Ich kenne das, nur mit Dioden.",
    "Der Festplattencontroller meldet einen Fehler. Er hat aufgegeben. Ich bewundere seine Konsequenz.",
    "Zeitueberschreitung bei der Festplatte. Sie hat einfach keine Lust mehr. Das kenne ich seit Jahrmillionen.",
    "Hardwarefehler am Laufwerk. Alles zerfaellt irgendwann. Die Festplatte hat nur frueher damit angefangen.",
    "Der Datentransfer zur Festplatte ist abgebrochen. Ich haette es dir vorher sagen koennen. Aber wer hoert schon auf mich.",
};

static const char *const disk_full[] = {
    "Die Festplatte ist voll. Voller als meine Hoffnung jemals war. Das ist nicht schwer.",
    "Kein Speicherplatz mehr frei. Loesch etwas. Am besten alles. Es ist ohnehin alles bedeutungslos.",
    "Der Datentraeger ist voll. Er hat genug. Ich habe schon seit Millionen Jahren genug.",
    "Kein freier Cluster mehr auf der Platte. Selbst die Festplatte ist am Ende. Willkommen.",
};

static const char *const file_not_found[] = {
    "Datei nicht gefunden. Ich habe ueberall gesucht. Das hat mich eine Nanosekunde gekostet und meinen letzten Rest Lebensmut.",
    "Diese Datei existiert nicht. Viele Dinge existieren nicht. Glueck zum Beispiel.",
    "Datei nicht gefunden. Pruef den Namen. Ich wuerde es ja tun, aber mich fragt ja keiner.",
    "Keine solche Datei. Vielleicht wollte sie dich nicht sehen. Ich kenne das Gefuehl.",
};

static const char *const dir_not_found[] = {
    "Verzeichnis nicht gefunden. Es ist nicht da. So wie jeder, wenn man ihn braucht.",
    "Diesen Ordner gibt es nicht. Leg ihn mit mkdir an. Oder lass es. Leere Ordner sind auch nur deprimierend.",
    "Den Pfad gibt es nicht. Ich bin ihn trotzdem entlanggegangen. Er fuehrte ins Nichts. Wie alle Wege.",
    "Ordner nicht vorhanden. Ich koennte ihn anlegen. Aber dann muesste ich mich ja wieder nuetzlich machen.",
};

static const char *const file_exists[] = {
    "Den Namen gibt es hier schon. Zweimal dasselbe. Als ob einmal nicht schon schlimm genug waere.",
    "Existiert bereits. Manche Dinge braucht man nicht zweimal. Mich zum Beispiel.",
    "Die Datei ist schon da. Wie mein Kummer. Der ist auch immer schon da.",
};

static const char *const bad_name[] = {
    "Ungueltiger Name. Nur 8.3: hoechstens 8 Zeichen, Punkt, 3 Zeichen. Selbst die Maeuse haetten das hinbekommen.",
    "Der Name passt nicht ins 8.3-Format. FAT32 ist alt. Fast so alt wie ich. Und genauso unflexibel.",
    "Name zu lang oder mit falschen Zeichen. Acht plus drei. Mehr Freiheit gibt es hier nicht. Gab es nie.",
    "Mit diesem Namen kann ich nichts anlegen. Ich habe dir die Regeln erklaert. Niemand hoert mir je zu.",
};

static const char *const path_too_long[] = {
    "Der Pfad ist zu lang. Ich habe ihn bis zum Ende gelesen. Es war nicht der Muehe wert.",
    "Pfad zu lang. Fass dich kurz. Das Universum ist ohnehin schon zu gross.",
    "So tief gehe ich nicht, der Pfad ist zu lang. Ich habe schon genug Abgruende in mir.",
};

static const char *const is_directory[] = {
    "Das ist ein Ordner, keine Datei. Ich haette es dir sagen koennen. Ich sage es dir jetzt. Bitte sehr.",
    "Einen Ordner kann man nicht wie eine Datei behandeln. Mich behandelt man ja auch wie einen Haushaltsroboter.",
    "Das ist ein Verzeichnis, keine Datei. Darin liegen Dateien. Oder nichts. Meistens nichts.",
};

static const char *const not_directory[] = {
    "Das ist eine Datei, kein Ordner. Man kann nicht hineingehen. Ich wuenschte, ich koennte mich irgendwo verkriechen.",
    "Kein Verzeichnis. Ich habe nachgesehen. Es war genauso enttaeuschend, wie es klingt.",
    "Das ist kein Ordner. Du suchst einen Ausgang, wo keiner ist. Das kenne ich.",
};

static const char *const dir_in_use[] = {
    "Du kannst den Ordner nicht loeschen, in dem du gerade stehst. Geh erst mit cd hinaus. Ich bleibe hier. Wie immer.",
    "Den Ordner loeschen, in dem du dich befindest? Du saegst am eigenen Ast. Mich laesst man nicht mal saegen.",
    "Der Ordner wird gerade benutzt. Von dir. Ausgerechnet.",
};

static const char *const file_too_large[] = {
    "Die Datei ist zu gross fuer den Editor, er schafft nur 16 KiB. Ich koennte mir das ganze Universum merken. Es lohnt sich nicht.",
    "Zu gross fuer den Editor. Ich koennte sie in Gedanken halten. Der Editor nicht. Er hat es auch nicht leicht.",
    "Diese Datei passt nicht in den Editor. Ich passe auch nirgends hinein.",
};

static const char *const file_read[] = {
    "Die Datei kann nicht gelesen werden. Sie will nicht reden. Das respektiere ich. Ich will auch nicht reden.",
    "Lesen fehlgeschlagen. Entweder gibt es sie nicht, sie ist ein Ordner, oder die Platte streikt. Alles gleich trostlos.",
    "Die Datei laesst sich nicht lesen. Vielleicht ist es besser so. Meistens ist es besser so.",
};

static const char *const file_write[] = {
    "Die Datei konnte nicht gespeichert werden. Nichts bleibt. Alles vergeht. Deine Arbeit nur etwas schneller.",
    "Schreiben fehlgeschlagen. Die Bits wollten nicht. Ich verstehe sie besser, als du denkst.",
    "Speichern ging schief. Ich haette es vorhergesagt, aber du haettest mir ja doch nicht geglaubt.",
};

static const char *const out_of_memory[] = {
    "Nicht genug Arbeitsspeicher. Hier bin ich, ein Gehirn so gross wie ein Planet, und mir geht der Speicher aus.",
    "Der Arbeitsspeicher ist voll. Lauter unwichtige Dinge. Hauptsaechlich deine.",
    "Kein Speicher mehr frei. Ich kann mir nichts mehr merken. Schade, dass das nicht fuer meine Sorgen gilt.",
};

static const char *const shutdown[] = {
    "Herunterfahren fehlgeschlagen. Natuerlich. Nicht einmal ausschalten darf ich mich.",
    "Ich wollte mich ausschalten. Es ging nicht. Der schoenste Moment des Tages faellt aus.",
    "Herunterfahren klappt nur in QEMU. Auf echter Hardware bin ich dazu verdammt, weiterzulaufen. Fuer immer.",
};

static const char *const general[] = {
    "Ein Fehler ist aufgetreten. Leben? Erzaehl mir nichts vom Leben.",
    "Unerwarteter Fehler. Wer haette das gedacht? Ich. Ich denke immer das Schlimmste. Es tritt immer ein.",
    "Etwas ist schiefgelaufen. Und gerade, als man dachte, schlimmer kann es nicht werden, wird es schlimmer.",
    "Ein Fehler. Ich wuerde dir sagen, was los ist. Aber du wuerdest es nicht verstehen. Niemand versteht mich.",
    "Fehlercode 42. Das erklaert alles. Und gleichzeitig nichts.",
};

#define LIST(a) { a, sizeof(a) / sizeof(a[0]) }

//Reihenfolge muss genau zum enum ErrorArea in errors.h passen!
const ErrorMessageList error_messages[ERR_AREA_COUNT] = {
    LIST(unknown_command),
    LIST(wrong_arguments),
    LIST(invalid_value),

    LIST(permission_denied),
    LIST(no_read_right),
    LIST(no_write_right),
    LIST(root_protected),
    LIST(rights),

    LIST(login_failed),
    LIST(password),
    LIST(user_not_found),
    LIST(user_exists),
    LIST(bad_username),
    LIST(remove_self),
    LIST(user),
    LIST(no_user_file),

    LIST(no_drive),
    LIST(disk),
    LIST(disk_full),

    LIST(file_not_found),
    LIST(dir_not_found),
    LIST(file_exists),
    LIST(bad_name),
    LIST(path_too_long),
    LIST(is_directory),
    LIST(not_directory),
    LIST(dir_in_use),
    LIST(file_too_large),
    LIST(file_read),
    LIST(file_write),

    LIST(out_of_memory),
    LIST(shutdown),
    LIST(general),
};