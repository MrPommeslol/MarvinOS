#pragma once
#include <cstdint>
#include "../storrage/block_device.h"

class ahci_handler;

// ---------- Konstanten ----------
#define FAT32_EOC        0x0FFFFFF8   // FAT-Wert >= EOC: Ende der Cluster-Kette
#define FAT32_MASK       0x0FFFFFFF   // nur die unteren 28 Bit eines FAT-Eintrags zählen

#define ATTR_READ_ONLY   0x01
#define ATTR_HIDDEN      0x02
#define ATTR_SYSTEM      0x04
#define ATTR_VOLUME_ID   0x08
#define ATTR_DIRECTORY   0x10
#define ATTR_ARCHIVE     0x20
#define ATTR_LFN         0x0F         // Teil eines langen Dateinamens

// ---------- Strukturen auf der Platte (Byte für Byte, daher packed) ----------

// Bootsektor der Partition mit dem BIOS Parameter Block
struct __attribute__((packed)) fat32_bpb {
    uint8_t  jump[3];
    char     oem[8];
    uint16_t bytes_per_sector;     // Offset 11
    uint8_t  sectors_per_cluster;  // 13
    uint16_t reserved_sectors;     // 14
    uint8_t  num_fats;             // 16
    uint16_t root_entries;         // 17 (bei FAT32 immer 0)
    uint16_t total_sectors_16;     // 19
    uint8_t  media;                // 21
    uint16_t fat_size_16;          // 22 (bei FAT32 immer 0)
    uint16_t sectors_per_track;    // 24
    uint16_t heads;                // 26
    uint32_t hidden_sectors;       // 28
    uint32_t total_sectors_32;     // 32
    uint32_t fat_size_32;          // 36: Sektoren pro FAT-Kopie
    uint16_t ext_flags;            // 40
    uint16_t fs_version;           // 42
    uint32_t root_cluster;         // 44: erster Cluster des Wurzelverzeichnisses
    uint16_t fs_info_sector;       // 48
};

// Ein Verzeichniseintrag (32 Byte)
struct __attribute__((packed)) fat32_dirent {
    char     name[11];       // 8.3-Name, mit Leerzeichen aufgefüllt: "HELLO   TXT"
    uint8_t  attr;           // ATTR_*
    uint8_t  reserved;
    uint8_t  ctime_tenth;
    uint16_t ctime;
    uint16_t cdate;
    uint16_t adate;
    uint16_t cluster_high;   // obere 16 Bit des ersten Clusters
    uint16_t mtime;
    uint16_t mdate;
    uint16_t cluster_low;    // untere 16 Bit des ersten Clusters
    uint32_t size;           // Dateigröße in Byte
};

// ---------- Unsere Verwaltungsdaten für ein gemountetes Dateisystem ----------
struct fat32_fs {
    block_device dev;                 // Platte + lba_offset = Partitionsstart
    uint32_t     sectors_per_cluster;
    uint32_t     cluster_bytes;       // sectors_per_cluster * 512
    uint32_t     fat_start;           // erster Sektor der FAT (relativ zur Partition)
    uint32_t     data_start;          // erster Sektor des Datenbereichs
    uint32_t     root_cluster;
    uint8_t     *cluster_buffer;      // Puffer für genau einen Cluster
    // --- neu für das Schreiben ---
    uint32_t     num_fats;            // Anzahl FAT-Kopien (meist 2)
    uint32_t     fat_size;            // Sektoren pro FAT-Kopie
    uint32_t     total_clusters;      // Anzahl Cluster im Datenbereich
    uint32_t     fs_info_sector;      // Sektor der FSInfo-Struktur
    bool         fsinfo_invalidated;  // FSInfo schon als "unbekannt" markiert?
};

// Ergebnis der Schreibfunktionen
enum fat32_result {
    FAT32_OK,
    FAT32_NOT_FOUND,
    FAT32_EXISTS,
    FAT32_BAD_NAME,
    FAT32_NOT_A_DIR,
    FAT32_IS_A_DIR,
    FAT32_DISK_FULL,
    FAT32_IO_ERROR,
};

typedef bool (*fat32_dir_callback)(fat32_dirent *entry, void *ctx);

//das gemountete Dateisystem (nullptr, solange keins gefunden wurde)
extern fat32_fs *g_root_fs;

// ---------- Funktionen ----------
//alle Platten absuchen und die erste FAT32-Partition mounten
bool     fat32_mount_first_drive();
bool     fat32_mount(fat32_fs *fs, ahci_handler *handler, int port, uint64_t partition_start);
uint32_t fat32_cluster_to_lba(fat32_fs *fs, uint32_t cluster);

//FAT-Tabelle
uint32_t fat32_next_cluster(fat32_fs *fs, uint32_t cluster);

//Verzeichnisse und Dateien
uint32_t fat32_entry_cluster(const fat32_dirent *entry);
void     fat32_walk_dir(fat32_fs *fs, uint32_t dir_cluster, fat32_dir_callback fn, void *ctx);
bool     fat32_find(fat32_fs *fs, const char *path, fat32_dirent *out);
bool     fat32_find_dir(fat32_fs *fs, const char *path, uint32_t *out_cluster);
uint32_t fat32_read_file(fat32_fs *fs, const fat32_dirent *file, uint8_t *dest, uint32_t max);

//Hilfsfunktionen für Dateinamen
void     fat32_to_83(const char *in, char out[11]); //"hello.txt"   -> "HELLO   TXT"
void     fat32_format_83(const char name[11], char out[13]); //"HELLO   TXT" -> "HELLO.TXT"

//Schreiben auf Fat32
bool         fat32_is_valid_83(const char *name);
fat32_result fat32_create(fat32_fs *fs, const char *path, bool is_dir); //mk,mkdir
fat32_result fat32_remove_file(fat32_fs *fs, const char *path); //rm
fat32_result fat32_remove_dir(fat32_fs *fs, const char *path); //rmdir (samt Inhalt)
fat32_result fat32_write_file(fat32_fs *fs, const char *path, const uint8_t *data, uint32_t len);
const char  *fat32_strerror(fat32_result result);
char        *fat32_read_text(fat32_fs *fs, const char *path, uint32_t *out_len);  // nullptr = Fehler
void         fat32_free_text(char *text, uint32_t len);
fat32_result fat32_write_text(fat32_fs *fs, const char *path, const char *content);