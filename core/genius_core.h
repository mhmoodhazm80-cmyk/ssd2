#ifndef GENIUS_CORE_H
#define GENIUS_CORE_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GENIUS_MAX_DRIVES 32
#define GENIUS_MAX_STR    128

typedef struct {
    int      index;
    char     path[GENIUS_MAX_STR];
    char     model[GENIUS_MAX_STR];
    char     serial[GENIUS_MAX_STR];
    char     bus[32];
    uint64_t size_bytes;
    uint32_t sector_size;
    int      is_read_only;
    int      is_os_disk;
    int      is_rom_mode;
    int      is_fake_cap_suspect;
    int      fault_code;               /* 0=OK, 1=ROM, 2=READONLY, 3=USB, 4=FAKE_CAP, 5=PASS_LOCK */
    char     diagnosis[256];
} GeniusDriveInfo;

typedef void (*GeniusLogCallback)(const char *line, void *userdata);
typedef void (*GeniusProgressCallback)(int percent, const char *status, void *userdata);

int genius_enumerate_drives(GeniusDriveInfo *out_drives, int max_drives);
int genius_analyze_drive(GeniusDriveInfo *drive, GeniusLogCallback log_cb, void *userdata);
int genius_auto_repair_drive(
    const GeniusDriveInfo *drive,
    const char *scripts_dir,
    int force_two_pass_rewrite,
    GeniusLogCallback log_cb,
    GeniusProgressCallback prog_cb,
    void *userdata
);
int genius_full_rewrite(
    const GeniusDriveInfo *drive,
    uint8_t pattern,
    int head_tail_only,
    uint64_t region_mb,
    GeniusLogCallback log_cb,
    GeniusProgressCallback prog_cb,
    void *userdata
);
int genius_force_partition(
    const GeniusDriveInfo *drive,
    int use_gpt,
    GeniusLogCallback log_cb,
    void *userdata
);

#ifdef __cplusplus
}
#endif

#endif /* GENIUS_CORE_H */
