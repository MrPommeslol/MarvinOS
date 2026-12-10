#include <cstdint>
#include "fat32.h"
#include "../storrage/block_device.h"
#include "../storrage/mbr.h"
#include "../ahci_device_handler/ahci_handler.h"
#include "../ahci_device_handler/ahci_device_manager.h"
#include "../memory_management/memory_management.h"
#include "../memory.hpp"
#include "../kprintf.h"

fat32_fs *g_root_fs = nullptr;

//-----------------------Bootsektor lesen und mounten

bool fat32_mount(fat32_fs *fs, ahci_handler *handler, int port, uint64_t partition_start) {
    fs->dev = { handler, port, partition_start };

    uint8_t sector[512];
    if (!block_read(&fs->dev, 0, 1, sector)) return false;

    fat32_bpb *bpb = (fat32_bpb *)sector;
    if (sector[510] != 0x55 || sector[511] != 0xAA)      return false; // kein Bootsektor
    if (bpb->bytes_per_sector != 512)                   return false; // nur 512 unterstützt
    if (bpb->fat_size_16 != 0 || bpb->fat_size_32 == 0) return false; // kein FAT32
    if (bpb->sectors_per_cluster == 0)                  return false;

    fs->sectors_per_cluster = bpb->sectors_per_cluster;
    fs->cluster_bytes       = bpb->sectors_per_cluster * 512;
    fs->fat_start           = bpb->reserved_sectors;
    fs->data_start          = bpb->reserved_sectors + bpb->num_fats * bpb->fat_size_32;
    fs->root_cluster        = bpb->root_cluster;
    uint32_t total_sectors  = bpb->total_sectors_32 ? bpb->total_sectors_32 : bpb->total_sectors_16;
    fs->num_fats            = bpb->num_fats;
    fs->fat_size            = bpb->fat_size_32;
    fs->total_clusters      = (total_sectors - fs->data_start) / fs->sectors_per_cluster;
    fs->fs_info_sector      = bpb->fs_info_sector;
    fs->fsinfo_invalidated  = false;

    fs->cluster_buffer = (uint8_t *)mem_management::malloc(fs->cluster_bytes);
    if (!fs->cluster_buffer) return false;

    kprintf("FAT32: %u Sektoren/Cluster, FAT ab %u, Daten ab %u, Root-Cluster %u\n",
            fs->sectors_per_cluster, fs->fat_start, fs->data_start, fs->root_cluster);
    return true;
}

// Cluster 2 ist der erste Cluster im Datenbereich
uint32_t fat32_cluster_to_lba(fat32_fs *fs, uint32_t cluster) {
    return fs->data_start + (cluster - 2) * fs->sectors_per_cluster;
}

// Geht alle Controller und Platten durch und mountet die erste FAT32-Partition
bool fat32_mount_first_drive() {
    if (!g_ahci_manager) return false;

    for (int c = 0; c < g_ahci_manager->get_number_of_ahci_devices(); c++) {
        ahci_handler *handler = g_ahci_manager->get_ahci_handler_by_id(c);
        if (!handler) continue;

        for (int p = 0; p < handler->get_number_of_ahci_ports(); p++) {
            block_device disk = { handler, p, 0 };          // ganze Platte, ab Sektor 0
            int64_t start = mbr_find_fat32(&disk);
            if (start < 0) continue;                        // keine FAT32-Partition

            fat32_fs *fs = (fat32_fs *)mem_management::malloc(sizeof(fat32_fs));
            if (!fs) return false;
            if (fat32_mount(fs, handler, p, (uint64_t)start)) {
                g_root_fs = fs;
                kprintf("FAT32 gemountet: Controller %u, Platte %u, Partition ab Sektor %u\n",
                        (unsigned int)c, (unsigned int)p, (unsigned int)start);
                return true;
            }
        }
    }
    return false;
}


//--------------------FAT-Tabelle lesen

static uint8_t  fat_cache[512];
static uint32_t fat_cache_sector = 0xFFFFFFFF;   // welcher FAT-Sektor gerade im Cache liegt

uint32_t fat32_next_cluster(fat32_fs *fs, uint32_t cluster) {
    uint32_t byte_pos = cluster * 4;                 // jeder Eintrag ist 4 Byte groß
    uint32_t sector   = fs->fat_start + byte_pos / 512;
    uint32_t offset   = byte_pos % 512;

    if (sector != fat_cache_sector) {                // nur nachladen, wenn nötig
        if (!block_read(&fs->dev, sector, 1, fat_cache)) return FAT32_EOC;
        fat_cache_sector = sector;
    }

    uint32_t value;
    memcpy(&value, fat_cache + offset, 4);
    return value & FAT32_MASK;
}

//--------------------------Verzeichnisse, Pfade und Dateien

static char to_upper(char c) {
    return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

void fat32_to_83(const char *in, char out[11]) {
    for (int i = 0; i < 11; i++) out[i] = ' ';

    if (in[0] == '.' && (in[1] == '\0' || (in[1] == '.' && in[2] == '\0'))) {
        out[0] = '.';
        if (in[1] == '.') out[1] = '.';
        return;
    }

    int i = 0, o = 0;
    while (in[i] != '\0' && in[i] != '.' && o < 8) out[o++] = to_upper(in[i++]);
    while (in[i] != '\0' && in[i] != '.') i++;
    if (in[i] == '.') {
        i++;
        o = 8;
        while (in[i] != '\0' && o < 11) out[o++] = to_upper(in[i++]);
    }
}

void fat32_format_83(const char name[11], char out[13]) {
    int o = 0;
    for (int i = 0; i < 8 && name[i] != ' '; i++) out[o++] = name[i];
    if (name[8] != ' ') {
        out[o++] = '.';
        for (int i = 8; i < 11 && name[i] != ' '; i++) out[o++] = name[i];
    }
    out[o] = '\0';
}

uint32_t fat32_entry_cluster(const fat32_dirent *entry) {
    return ((uint32_t)entry->cluster_high << 16) | entry->cluster_low;
}

void fat32_walk_dir(fat32_fs *fs, uint32_t dir_cluster, fat32_dir_callback fn, void *ctx) {
    uint32_t entries_per_cluster = fs->cluster_bytes / sizeof(fat32_dirent);

    for (uint32_t c = dir_cluster; c >= 2 && c < FAT32_EOC; c = fat32_next_cluster(fs, c)) {
        if (!block_read(&fs->dev, fat32_cluster_to_lba(fs, c), fs->sectors_per_cluster, fs->cluster_buffer))
            return;

        fat32_dirent *entries = (fat32_dirent *)fs->cluster_buffer;
        for (uint32_t i = 0; i < entries_per_cluster; i++) {
            uint8_t first = (uint8_t)entries[i].name[0];
            if (first == 0x00) return;                         // Ende des Verzeichnisses
            if (first == 0xE5) continue;                       // gelöschter Eintrag
            if (entries[i].attr == ATTR_LFN) continue;         // langer Name: vorerst ignorieren
            if (entries[i].attr & ATTR_VOLUME_ID) continue;    // Datenträgername
            if (fn(&entries[i], ctx)) return;                  // Callback will abbrechen
        }
    }
}

struct find_ctx {
    char         name[11];
    bool         found;
    fat32_dirent result;
};

static bool match_name(fat32_dirent *entry, void *ctx) {
    find_ctx *f = (find_ctx *)ctx;
    if (memcmp(entry->name, f->name, 11) == 0) {
        f->result = *entry;
        f->found  = true;
        return true;
    }
    return false;
}

static const char *next_path_part(const char *p, char *part, int max) {
    while (*p == '/') p++;
    int n = 0;
    while (*p != '\0' && *p != '/') {
        if (n < max - 1) part[n++] = *p;
        p++;
    }
    part[n] = '\0';
    return p;
}

bool fat32_find(fat32_fs *fs, const char *path, fat32_dirent *out) {
    uint32_t dir = fs->root_cluster;
    const char *p = path;
    char part[64];
    bool found_any = false;

    while (true) {
        p = next_path_part(p, part, sizeof(part));
        if (part[0] == '\0') break;

        find_ctx ctx;
        fat32_to_83(part, ctx.name);
        ctx.found = false;
        fat32_walk_dir(fs, dir, match_name, &ctx);
        if (!ctx.found) return false;

        *out = ctx.result;
        found_any = true;

        const char *rest = p;
        while (*rest == '/') rest++;
        if (*rest != '\0' && !(ctx.result.attr & ATTR_DIRECTORY)) return false;

        dir = fat32_entry_cluster(&ctx.result);
        if (dir == 0) dir = fs->root_cluster;
    }
    return found_any;
}

bool fat32_find_dir(fat32_fs *fs, const char *path, uint32_t *out_cluster) {
    const char *p = path;
    while (*p == '/') p++;
    if (*p == '\0') { *out_cluster = fs->root_cluster; return true; }

    fat32_dirent entry;
    if (!fat32_find(fs, path, &entry))    return false;
    if (!(entry.attr & ATTR_DIRECTORY))   return false;

    uint32_t cluster = fat32_entry_cluster(&entry);
    *out_cluster = (cluster == 0) ? fs->root_cluster : cluster;
    return true;
}

uint32_t fat32_read_file(fat32_fs *fs, const fat32_dirent *file, uint8_t *dest, uint32_t max) {
    uint32_t remaining = file->size < max ? file->size : max;
    uint32_t done = 0;
    uint32_t c = fat32_entry_cluster(file);

    while (remaining > 0 && c >= 2 && c < FAT32_EOC) {
        if (!block_read(&fs->dev, fat32_cluster_to_lba(fs, c), fs->sectors_per_cluster, fs->cluster_buffer))
            break;
        uint32_t n = remaining < fs->cluster_bytes ? remaining : fs->cluster_bytes;
        memcpy(dest + done, fs->cluster_buffer, n);
        done      += n;
        remaining -= n;
        c = fat32_next_cluster(fs, c);
    }
    return done;
}

// ------------------------------- Nachbearbeiten!!! -----------------------------------

// Datum 01.01.2026 für neue Einträge, solange MarvinOS keine Uhr hat
// Format: Bits 15-9 Jahr seit 1980, Bits 8-5 Monat, Bits 4-0 Tag
#define FAT32_DEFAULT_DATE ((46 << 9) | (1 << 5) | 1)

// Wo ein Verzeichniseintrag auf der Platte steht
struct fat32_entry_pos {
    uint32_t cluster;   // Cluster des Verzeichnisses, in dem der Eintrag liegt
    uint32_t index;     // Nummer des Eintrags in diesem Cluster (0, 1, 2, ...)
};

static const uint8_t zero_sector[512] = {0};
static uint32_t alloc_hint = 2;   // ab hier wird nach freien Clustern gesucht

const char *fat32_strerror(fat32_result result) {
    switch (result) {
        case FAT32_OK:        return "ok";
        case FAT32_NOT_FOUND: return "not found";
        case FAT32_EXISTS:    return "already exists";
        case FAT32_BAD_NAME:  return "invalid name (8.3 only, e.g. TEST.TXT)";
        case FAT32_NOT_A_DIR: return "not a directory";
        case FAT32_IS_A_DIR:  return "is a directory";
        case FAT32_DISK_FULL: return "disk full";
        case FAT32_IO_ERROR:  return "disk read/write error";
    }
    return "unknown error";
}

static uint32_t str_len(const char *s) {
    uint32_t n = 0;
    while (s[n] != '\0') n++;
    return n;
}

// --- FAT-Eintrag schreiben: in ALLE FAT-Kopien, obere 4 Bit bleiben erhalten ---
static bool fat_set(fat32_fs *fs, uint32_t cluster, uint32_t value) {
    uint32_t byte_pos = cluster * 4;
    uint32_t rel      = byte_pos / 512;            // Sektor innerhalb der FAT
    uint32_t offset   = byte_pos % 512;
    uint32_t sector   = fs->fat_start + rel;       // Sektor in FAT-Kopie 0

    // fat_cache aus Schritt 4 benutzen, damit er aktuell bleibt
    if (sector != fat_cache_sector) {
        if (!block_read(&fs->dev, sector, 1, fat_cache)) return false;
        fat_cache_sector = sector;
    }

    uint32_t old_value;
    memcpy(&old_value, fat_cache + offset, 4);
    uint32_t new_value = (old_value & 0xF0000000) | (value & FAT32_MASK);
    memcpy(fat_cache + offset, &new_value, 4);

    for (uint32_t k = 0; k < fs->num_fats; k++) {
        if (!block_write(&fs->dev, fs->fat_start + k * fs->fat_size + rel, 1, fat_cache))
            return false;
    }
    return true;
}

// --- FSInfo als "unbekannt" markieren (einmal vor der ersten Änderung) ---
// Die FSInfo merkt sich die Anzahl freier Cluster. Statt sie mitzuzählen,
// setzen wir sie auf 0xFFFFFFFF = "unbekannt". Das ist laut Spezifikation erlaubt.
static void fsinfo_invalidate(fat32_fs *fs) {
    if (fs->fsinfo_invalidated) return;
    if (fs->fs_info_sector == 0 || fs->fs_info_sector == 0xFFFF) return;

    uint8_t sector[512];
    if (!block_read(&fs->dev, fs->fs_info_sector, 1, sector)) return;

    uint32_t sig_start, sig_middle;
    memcpy(&sig_start, sector, 4);
    memcpy(&sig_middle, sector + 484, 4);
    if (sig_start != 0x41615252 || sig_middle != 0x61417272) return;   // keine gültige FSInfo

    memset(sector + 488, 0xFF, 8);   // freie Cluster + nächster freier Cluster = unbekannt
    if (block_write(&fs->dev, fs->fs_info_sector, 1, sector))
        fs->fsinfo_invalidated = true;
}

// --- Freien Cluster suchen, als Ende der Kette markieren, optional mit Nullen füllen ---
static uint32_t alloc_cluster(fat32_fs *fs, bool zero_fill) {
    for (uint32_t i = 0; i < fs->total_clusters; i++) {
        uint32_t c = 2 + (alloc_hint - 2 + i) % fs->total_clusters;
        if (fat32_next_cluster(fs, c) != 0) continue;            // 0 = frei

        if (!fat_set(fs, c, 0x0FFFFFFF)) return 0;               // jetzt belegt, Ende der Kette
        alloc_hint = c + 1;
        if (alloc_hint >= fs->total_clusters + 2) alloc_hint = 2;

        if (zero_fill) {
            uint32_t lba = fat32_cluster_to_lba(fs, c);
            for (uint32_t s = 0; s < fs->sectors_per_cluster; s++)
                if (!block_write(&fs->dev, lba + s, 1, zero_sector)) return 0;
        }
        return c;
    }
    return 0;   // Platte voll
}

// --- Eine ganze Cluster-Kette freigeben ---
static void free_chain(fat32_fs *fs, uint32_t first) {
    uint32_t c = first;
    while (c >= 2 && c < FAT32_EOC) {
        uint32_t next = fat32_next_cluster(fs, c);
        fat_set(fs, c, 0);
        c = next;
    }
}

// --- Neuen Verzeichniseintrag im Speicher vorbereiten ---
static void make_entry(fat32_dirent *e, const char name83[11], uint8_t attr, uint32_t cluster, uint32_t size) {
    memset(e, 0, sizeof(fat32_dirent));
    memcpy(e->name, name83, 11);
    e->attr         = attr;
    e->cdate        = FAT32_DEFAULT_DATE;
    e->adate        = FAT32_DEFAULT_DATE;
    e->mdate        = FAT32_DEFAULT_DATE;
    e->cluster_high = (uint16_t)(cluster >> 16);
    e->cluster_low  = (uint16_t)(cluster & 0xFFFF);
    e->size         = size;
}

// --- Namen in einem Verzeichnis suchen und seine Position merken ---
static bool dir_lookup(fat32_fs *fs, uint32_t dir, const char name83[11],
                       fat32_dirent *out, fat32_entry_pos *pos) {
    uint32_t per_cluster = fs->cluster_bytes / sizeof(fat32_dirent);
    for (uint32_t c = dir; c >= 2 && c < FAT32_EOC; c = fat32_next_cluster(fs, c)) {
        if (!block_read(&fs->dev, fat32_cluster_to_lba(fs, c), fs->sectors_per_cluster, fs->cluster_buffer))
            return false;
        fat32_dirent *entries = (fat32_dirent *)fs->cluster_buffer;
        for (uint32_t i = 0; i < per_cluster; i++) {
            uint8_t first = (uint8_t)entries[i].name[0];
            if (first == 0x00) return false;                              // Ende
            if (first == 0xE5 || entries[i].attr == ATTR_LFN) continue;
            if (entries[i].attr & ATTR_VOLUME_ID) continue;
            if (memcmp(entries[i].name, name83, 11) == 0) {
                *out = entries[i];
                pos->cluster = c;
                pos->index   = i;
                return true;
            }
        }
    }
    return false;
}

// --- Einen Eintrag an seiner Position überschreiben (nur der betroffene Sektor) ---
static bool dir_write_entry(fat32_fs *fs, const fat32_entry_pos *pos, const fat32_dirent *entry) {
    uint32_t byte_pos = pos->index * sizeof(fat32_dirent);
    uint32_t lba      = fat32_cluster_to_lba(fs, pos->cluster) + byte_pos / 512;
    uint8_t sector[512];
    if (!block_read(&fs->dev, lba, 1, sector)) return false;
    memcpy(sector + byte_pos % 512, entry, sizeof(fat32_dirent));
    return block_write(&fs->dev, lba, 1, sector);
}

// --- Eintrag als gelöscht markieren (0xE5), dazugehörige lange Namen ebenfalls ---
static bool dir_delete_entry(fat32_fs *fs, const fat32_entry_pos *pos) {
    uint32_t lba = fat32_cluster_to_lba(fs, pos->cluster);
    if (!block_read(&fs->dev, lba, fs->sectors_per_cluster, fs->cluster_buffer)) return false;

    fat32_dirent *entries = (fat32_dirent *)fs->cluster_buffer;
    entries[pos->index].name[0] = (char)0xE5;
    // Lange Namen stehen direkt VOR dem kurzen Eintrag
    for (int i = (int)pos->index - 1; i >= 0; i--) {
        if (entries[i].attr != ATTR_LFN || (uint8_t)entries[i].name[0] == 0xE5) break;
        entries[i].name[0] = (char)0xE5;
    }
    return block_write(&fs->dev, lba, fs->sectors_per_cluster, fs->cluster_buffer);
}

// --- Freien Platz für einen neuen Eintrag finden; ist das Verzeichnis voll, wird es verlängert ---
static bool dir_find_free_slot(fat32_fs *fs, uint32_t dir, fat32_entry_pos *pos) {
    uint32_t per_cluster = fs->cluster_bytes / sizeof(fat32_dirent);
    uint32_t last = 0;
    for (uint32_t c = dir; c >= 2 && c < FAT32_EOC; c = fat32_next_cluster(fs, c)) {
        last = c;
        if (!block_read(&fs->dev, fat32_cluster_to_lba(fs, c), fs->sectors_per_cluster, fs->cluster_buffer))
            return false;
        fat32_dirent *entries = (fat32_dirent *)fs->cluster_buffer;
        for (uint32_t i = 0; i < per_cluster; i++) {
            uint8_t first = (uint8_t)entries[i].name[0];
            if (first == 0x00 || first == 0xE5) {
                pos->cluster = c;
                pos->index   = i;
                return true;
            }
        }
    }
    if (last == 0) return false;

    uint32_t extra = alloc_cluster(fs, true);       // neuer, leerer Cluster
    if (extra == 0) return false;
    if (!fat_set(fs, last, extra)) return false;     // an das Verzeichnis anhängen
    pos->cluster = extra;
    pos->index   = 0;
    return true;
}

// --- "/DOCS/NOTE.TXT" -> parent "/DOCS", name "NOTE.TXT" ---
static bool split_path(const char *path, char *parent, uint32_t parent_size, char *name, uint32_t name_size) {
    int len = (int)str_len(path);
    while (len > 1 && path[len - 1] == '/') len--;            // abschließende '/' ignorieren

    int slash = len - 1;
    while (slash >= 0 && path[slash] != '/') slash--;

    int name_len = len - slash - 1;
    if (name_len <= 0 || (uint32_t)name_len >= name_size) return false;
    memcpy(name, path + slash + 1, name_len);
    name[name_len] = '\0';

    int parent_len = (slash <= 0) ? slash + 1 : slash;       // "/NAME" -> "/", "NAME" -> ""
    if ((uint32_t)parent_len >= parent_size) return false;
    memcpy(parent, path, parent_len);
    parent[parent_len] = '\0';
    return true;
}

static bool is_dot_name(const char *name) {
    return name[0] == '.' && (name[1] == '\0' || (name[1] == '.' && name[2] == '\0'));
}

// --- Pfad -> Eintrag + Position + Cluster des übergeordneten Verzeichnisses ---
static fat32_result lookup_path(fat32_fs *fs, const char *path, fat32_dirent *out,
                                fat32_entry_pos *pos, uint32_t *parent_dir) {
    char parent[256], name[64];
    if (!split_path(path, parent, sizeof(parent), name, sizeof(name))) return FAT32_BAD_NAME;
    if (is_dot_name(name)) return FAT32_BAD_NAME;

    uint32_t dir;
    if (!fat32_find_dir(fs, parent, &dir)) return FAT32_NOT_FOUND;

    char name83[11];
    fat32_to_83(name, name83);
    if (!dir_lookup(fs, dir, name83, out, pos)) return FAT32_NOT_FOUND;
    if (parent_dir) *parent_dir = dir;
    return FAT32_OK;
}

// --- Ist der Name ein gültiger kurzer 8.3-Name? (max. 8 Zeichen + Punkt + max. 3 Zeichen) ---
bool fat32_is_valid_83(const char *name) {
    int base = 0, ext = 0;
    bool dot = false;
    for (const char *p = name; *p != '\0'; p++) {
        char c = *p;
        if (c == '.') {
            if (dot || base == 0) return false;
            dot = true;
            continue;
        }
        bool allowed = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                       (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!allowed) return false;
        if (dot) { if (++ext > 3) return false; }
        else     { if (++base > 8) return false; }
    }
    return base > 0 && !(dot && ext == 0);
}

// --- mk / mkdir: neue leere Datei oder neuen Ordner anlegen ---
fat32_result fat32_create(fat32_fs *fs, const char *path, bool is_dir) {
    char parent[256], name[64];
    if (!split_path(path, parent, sizeof(parent), name, sizeof(name))) return FAT32_BAD_NAME;
    if (!fat32_is_valid_83(name)) return FAT32_BAD_NAME;

    uint32_t parent_dir;
    if (!fat32_find_dir(fs, parent, &parent_dir)) return FAT32_NOT_FOUND;

    char name83[11];
    fat32_to_83(name, name83);
    fat32_dirent existing;
    fat32_entry_pos pos;
    if (dir_lookup(fs, parent_dir, name83, &existing, &pos)) return FAT32_EXISTS;

    fsinfo_invalidate(fs);

    uint32_t first_cluster = 0;            // leere Datei: kein Cluster
    if (is_dir) {
        // Ein Ordner bekommt sofort einen Cluster mit den Einträgen "." und ".."
        first_cluster = alloc_cluster(fs, true);
        if (first_cluster == 0) return FAT32_DISK_FULL;

        fat32_dirent dots[2];
        make_entry(&dots[0], ".          ", ATTR_DIRECTORY, first_cluster, 0);
        uint32_t parent_ref = (parent_dir == fs->root_cluster) ? 0 : parent_dir;  // Wurzel = 0
        make_entry(&dots[1], "..         ", ATTR_DIRECTORY, parent_ref, 0);

        uint8_t sector[512];
        memset(sector, 0, sizeof(sector));
        memcpy(sector, dots, sizeof(dots));
        if (!block_write(&fs->dev, fat32_cluster_to_lba(fs, first_cluster), 1, sector))
            return FAT32_IO_ERROR;
    }

    fat32_entry_pos slot;
    if (!dir_find_free_slot(fs, parent_dir, &slot)) {
        free_chain(fs, first_cluster);
        return FAT32_DISK_FULL;
    }

    fat32_dirent entry;
    make_entry(&entry, name83, is_dir ? ATTR_DIRECTORY : ATTR_ARCHIVE, first_cluster, 0);
    if (!dir_write_entry(fs, &slot, &entry)) return FAT32_IO_ERROR;
    return FAT32_OK;
}

// --- rm: Datei löschen ---
fat32_result fat32_remove_file(fat32_fs *fs, const char *path) {
    fat32_dirent entry;
    fat32_entry_pos pos;
    fat32_result r = lookup_path(fs, path, &entry, &pos, nullptr);
    if (r != FAT32_OK) return r;
    if (entry.attr & ATTR_DIRECTORY) return FAT32_IS_A_DIR;

    fsinfo_invalidate(fs);
    // Erst den Eintrag löschen, dann die Cluster freigeben:
    // Stürzt das System dazwischen ab, gehen nur Cluster verloren, es zeigt aber nichts auf Müll.
    if (!dir_delete_entry(fs, &pos)) return FAT32_IO_ERROR;
    free_chain(fs, fat32_entry_cluster(&entry));
    return FAT32_OK;
}

// Ersten Eintrag in 'dir' suchen, der nicht "." oder ".." ist
static bool dir_first_child(fat32_fs *fs, uint32_t dir, fat32_dirent *out, fat32_entry_pos *pos) {
    uint32_t per_cluster = fs->cluster_bytes / sizeof(fat32_dirent);
    for (uint32_t c = dir; c >= 2 && c < FAT32_EOC; c = fat32_next_cluster(fs, c)) {
        if (!block_read(&fs->dev, fat32_cluster_to_lba(fs, c), fs->sectors_per_cluster, fs->cluster_buffer))
            return false;
        fat32_dirent *entries = (fat32_dirent *)fs->cluster_buffer;
        for (uint32_t i = 0; i < per_cluster; i++) {
            uint8_t first = (uint8_t)entries[i].name[0];
            if (first == 0x00) return false;
            if (first == 0xE5 || entries[i].attr == ATTR_LFN) continue;
            if (entries[i].attr & ATTR_VOLUME_ID) continue;
            if (first == '.') continue;                    // "." und ".."
            *out = entries[i];
            pos->cluster = c;
            pos->index   = i;
            return true;
        }
    }
    return false;
}

// Alles in einem Ordner löschen (rekursiv), den Ordner selbst aber nicht
static fat32_result clear_dir(fat32_fs *fs, uint32_t dir, int depth) {
    if (depth > 32) return FAT32_IO_ERROR;                 // Schutz vor kaputten Schleifen
    fat32_dirent child;
    fat32_entry_pos pos;
    while (dir_first_child(fs, dir, &child, &pos)) {
        uint32_t child_cluster = fat32_entry_cluster(&child);
        if (child.attr & ATTR_DIRECTORY) {
            fat32_result r = clear_dir(fs, child_cluster, depth + 1);
            if (r != FAT32_OK) return r;
        }
        if (!dir_delete_entry(fs, &pos)) return FAT32_IO_ERROR;
        free_chain(fs, child_cluster);
    }
    return FAT32_OK;
}

// --- rmdir: Ordner samt Inhalt löschen ---
fat32_result fat32_remove_dir(fat32_fs *fs, const char *path) {
    fat32_dirent entry;
    fat32_entry_pos pos;
    fat32_result r = lookup_path(fs, path, &entry, &pos, nullptr);
    if (r != FAT32_OK) return r;
    if (!(entry.attr & ATTR_DIRECTORY)) return FAT32_NOT_A_DIR;

    uint32_t dir = fat32_entry_cluster(&entry);
    if (dir < 2 || dir == fs->root_cluster) return FAT32_BAD_NAME;   // Wurzel nie löschen

    fsinfo_invalidate(fs);
    r = clear_dir(fs, dir, 0);
    if (r != FAT32_OK) return r;
    if (!dir_delete_entry(fs, &pos)) return FAT32_IO_ERROR;
    free_chain(fs, dir);
    return FAT32_OK;
}

// --- Datei komplett neu schreiben (für den Editor) ---
fat32_result fat32_write_file(fat32_fs *fs, const char *path, const uint8_t *data, uint32_t len) {
    fat32_dirent entry;
    fat32_entry_pos pos;
    fat32_result r = lookup_path(fs, path, &entry, &pos, nullptr);
    if (r != FAT32_OK) return r;
    if (entry.attr & ATTR_DIRECTORY) return FAT32_IS_A_DIR;

    fsinfo_invalidate(fs);

    // 1. Neue Cluster-Kette anlegen und die Daten hineinschreiben
    uint32_t first = 0, prev = 0, done = 0;
    while (done < len) {
        uint32_t c = alloc_cluster(fs, false);
        if (c == 0) { free_chain(fs, first); return FAT32_DISK_FULL; }
        if (prev != 0) fat_set(fs, prev, c);       // an die Kette anhängen
        else           first = c;

        uint32_t n = (len - done < fs->cluster_bytes) ? len - done : fs->cluster_bytes;
        memset(fs->cluster_buffer, 0, fs->cluster_bytes);
        memcpy(fs->cluster_buffer, data + done, n);
        if (!block_write(&fs->dev, fat32_cluster_to_lba(fs, c), fs->sectors_per_cluster, fs->cluster_buffer)) {
            free_chain(fs, first);
            return FAT32_IO_ERROR;
        }
        done += n;
        prev  = c;
    }

    // 2. Verzeichniseintrag auf die neue Kette umbiegen
    uint32_t old_first = fat32_entry_cluster(&entry);
    entry.cluster_high = (uint16_t)(first >> 16);
    entry.cluster_low  = (uint16_t)(first & 0xFFFF);
    entry.size         = len;
    entry.mdate        = FAT32_DEFAULT_DATE;
    if (!dir_write_entry(fs, &pos, &entry)) return FAT32_IO_ERROR;

    // 3. Erst jetzt die alte Kette freigeben
    free_chain(fs, old_first);
    return FAT32_OK;
}

// Liest die ganze Datei in einen neuen Speicherbereich und hängt '\0' an.
// Rückgabe: Zeiger auf den Text (mit fat32_free_text freigeben) oder nullptr bei Fehler.
char *fat32_read_text(fat32_fs *fs, const char *path, uint32_t *out_len) {
    fat32_dirent file;
    if (!fat32_find(fs, path, &file)) return nullptr;            // gibt es nicht
    if (file.attr & ATTR_DIRECTORY)   return nullptr;            // ist ein Ordner

    char *text = (char *)mem_management::malloc(file.size + 1);  // +1 für '\0'
    if (!text) return nullptr;

    uint32_t n = fat32_read_file(fs, &file, (uint8_t *)text, file.size);
    if (n != file.size) {                                        // Lesefehler
        mem_management::memory_management_unit->free(text, file.size + 1);
        return nullptr;
    }
    text[n] = '\0';
    if (out_len) *out_len = n;
    return text;
}

// Gibt den Speicher von fat32_read_text wieder frei
void fat32_free_text(char *text, uint32_t len) {
    if (text) mem_management::memory_management_unit->free(text, len + 1);
}

// Schreibt 'content' in die Datei. Gibt es sie noch nicht, wird sie angelegt,
// sonst wird ihr alter Inhalt komplett ersetzt.
fat32_result fat32_write_text(fat32_fs *fs, const char *path, const char *content) {
    fat32_dirent existing;
    if (!fat32_find(fs, path, &existing)) {
        fat32_result r = fat32_create(fs, path, false);          // neu anlegen
        if (r != FAT32_OK) return r;
    } else if (existing.attr & ATTR_DIRECTORY) {
        return FAT32_IS_A_DIR;
    }
    return fat32_write_file(fs, path, (const uint8_t *)content, str_len(content));
}