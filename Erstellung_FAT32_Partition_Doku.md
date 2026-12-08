# Prozess zum erstellen eines FAT-32 Images auf MacOS

~ Autor: Elias Niebergall

## 1. Erstellen einer IMG Datei der gesuchten Größe:

Um ausreichend Speicher für das IMG zu allokieren:

```sh
dd if=/dev/zero of=<gewuenschter-partitionsname>.img bs=1m count=<gewuenschte-groesse-in-mb>
```

Dieser Befehl allokiert den gewünschten Speicher:

 - ***if***: definiert das Input-File (dev/zero => leere Datei)
 - ***of***: definiert das Output-File
 - ***bs***: definiert die Block-Size (1m = 1MB)
 - ***count***: definiert die Block-Anzahl

## 2. Anbindung der Partition an das MacOS-System

um die Partition formatieren zu können, muss sie als Laufwerk an das MacOS-System angehangen werden:

```sh
hdiutil attach -imagekey diskimage-class=CRawDiskImage -nomount <partitionsname>.img
```

nun muss die ID der "Disk" ausgelesen werden:

```sh
hdiutil info
```

unter ```/dev/disk<diskID>``` kann die ID ausgelesen werden.

## 3. Erstellung einer FAT32 Partition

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


## 4. Entfernen / Auswerfen des betrefflichen Datenträgers aus dem System 

Zu letzt muss nur noch die disk aus dem System ausgeworfen werden

```sh
hdiutil detatch /dev/disk<diskID>
```
