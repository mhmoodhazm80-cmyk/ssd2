#ifndef _WIN32
  #define _GNU_SOURCE
#endif
#include "genius_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
  #define _WIN32_WINNT 0x0601
  #include <windows.h>
  #include <winioctl.h>
  #include <rpc.h>
#else
  #include <dirent.h>
  #include <unistd.h>
  #include <fcntl.h>
  #include <errno.h>
  #include <sys/ioctl.h>
  #include <sys/time.h>
  #include <linux/fs.h>
#endif

/* High-speed aligned I/O chunk: 16 MiB for fast SATA / M.2 NVMe throughput */
#define FAST_CHUNK_BYTES (16ULL * 1024ULL * 1024ULL)

static double now_sec(void) {
#ifdef _WIN32
    return (double)GetTickCount64() / 1000.0;
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (double)tv.tv_sec + (double)tv.tv_usec / 1000000.0;
#endif
}

static void emit_log(GeniusLogCallback cb, void *ud, const char *msg) {
    if (cb && msg) cb(msg, ud);
}

static void emit_prog(GeniusProgressCallback cb, void *ud, int pct, const char *msg) {
    if (cb) cb(pct < 0 ? 0 : (pct > 100 ? 100 : pct), msg ? msg : "", ud);
}

static int str_contains_ci(const char *hay, const char *needle) {
    if (!hay || !needle) return 0;
    size_t nlen = strlen(needle);
    if (nlen == 0) return 1;
    for (const char *p = hay; *p; p++) {
        size_t i = 0;
        while (i < nlen && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) i++;
        if (i == nlen) return 1;
    }
    return 0;
}

static void classify_drive(GeniusDriveInfo *d) {
    d->is_rom_mode = 0;
    d->is_fake_cap_suspect = 0;
    d->fault_code = 0;

    if (str_contains_ci(d->model, "SATAFIRM") || str_contains_ci(d->model, "PS3111")) {
        d->is_rom_mode = 1;
        d->fault_code = 1;
        snprintf(d->diagnosis, sizeof(d->diagnosis),
                 "Phison S11 Firmware Panic (SATAFIRM S11) -> Run phison_flash_id + S11 Flasher/MPTool");
        return;
    }
    if (str_contains_ci(d->model, "SM2258") || str_contains_ci(d->model, "SM2259") ||
        str_contains_ci(d->model, "SM2246") || str_contains_ci(d->model, "SMI MODEL")) {
        d->is_rom_mode = 1;
        d->fault_code = 1;
        snprintf(d->diagnosis, sizeof(d->diagnosis),
                 "Silicon Motion ROM Mode -> Run smi_flash_id + SMI MPTool");
        return;
    }
    if (str_contains_ci(d->model, "RTS573") || str_contains_ci(d->model, "MAS0902") ||
        str_contains_ci(d->model, "MAS1102") || str_contains_ci(d->model, "YS9082")) {
        d->is_rom_mode = 1;
        d->fault_code = 1;
        snprintf(d->diagnosis, sizeof(d->diagnosis),
                 "Economy Controller ROM/Firmware fault -> Flash ID + vendor MPTool");
        return;
    }
    if (d->size_bytes == 0 || d->size_bytes <= (256ULL * 1024ULL * 1024ULL)) {
        d->is_rom_mode = 1;
        d->fault_code = 1;
        snprintf(d->diagnosis, sizeof(d->diagnosis),
                 "Tiny/Zero capacity (ROM Mode or failed NAND)");
        return;
    }
    /* Flag classic Chinese fake-capacity SSD signatures (e.g. >= 3.5 TiB on generic/unknown models) */
    if (d->size_bytes >= (3500ULL * 1024ULL * 1024ULL * 1024ULL) &&
        (str_contains_ci(d->model, "SSD") || str_contains_ci(d->model, "GENERIC") ||
         str_contains_ci(d->model, "KING") || str_contains_ci(d->model, "DISK") ||
         strcmp(d->bus, "USB") == 0)) {
        d->is_fake_cap_suspect = 1;
        d->fault_code = 4;
        snprintf(d->diagnosis, sizeof(d->diagnosis),
                 "SUSPECT FAKE CAPACITY (~4TB reported) -> Run f3probe/LBA wrap test + MPTool");
        return;
    }
    if (d->is_read_only) {
        d->fault_code = 2;
        snprintf(d->diagnosis, sizeof(d->diagnosis),
                 "READ-ONLY / Write Protected -> Try unlock + Sanitize / ATA Secure Erase");
        return;
    }
    if (strcmp(d->bus, "USB") == 0) {
        d->fault_code = 3;
        snprintf(d->diagnosis, sizeof(d->diagnosis),
                 "USB bridge detected (direct SATA/M.2 recommended for full speed & repair)");
        return;
    }
    snprintf(d->diagnosis, sizeof(d->diagnosis),
             "Ready for high-speed 16 MiB rewrite, unlock, GPT/MBR rebuild & QC");
}

#ifdef _WIN32

static void trim_trailing(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
        s[--len] = '\0';
    }
}

int genius_enumerate_drives(GeniusDriveInfo *out_drives, int max_drives) {
    int count = 0;
    for (int i = 0; i < 16 && count < max_drives; i++) {
        char path[64];
        snprintf(path, sizeof(path), "\\\\.\\PhysicalDrive%d", i);
        HANDLE h = CreateFileA(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               NULL, OPEN_EXISTING, 0, NULL);
        if (h == INVALID_HANDLE_VALUE) continue;

        GeniusDriveInfo *d = &out_drives[count];
        memset(d, 0, sizeof(*d));
        d->index = i;
        snprintf(d->path, sizeof(d->path), "%s", path);
        snprintf(d->model, sizeof(d->model), "Disk %d", i);
        snprintf(d->serial, sizeof(d->serial), "N/A");
        snprintf(d->bus, sizeof(d->bus), "SATA");
        d->is_os_disk = (i == 0) ? 1 : 0;
        d->sector_size = 512;

        STORAGE_PROPERTY_QUERY q;
        BYTE buf[1024];
        DWORD ret = 0;
        ZeroMemory(&q, sizeof(q));
        q.PropertyId = StorageDeviceProperty;
        q.QueryType = PropertyStandardQuery;
        ZeroMemory(buf, sizeof(buf));
        if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof(q), buf, sizeof(buf), &ret, NULL)) {
            STORAGE_DEVICE_DESCRIPTOR *desc = (STORAGE_DEVICE_DESCRIPTOR *)buf;
            if (desc->ProductIdOffset && desc->ProductIdOffset < sizeof(buf)) {
                snprintf(d->model, sizeof(d->model), "%s", (const char *)(buf + desc->ProductIdOffset));
                trim_trailing(d->model);
            }
            if (desc->SerialNumberOffset && desc->SerialNumberOffset < sizeof(buf)) {
                snprintf(d->serial, sizeof(d->serial), "%s", (const char *)(buf + desc->SerialNumberOffset));
                trim_trailing(d->serial);
            }
            if (desc->BusType == BusTypeUsb) snprintf(d->bus, sizeof(d->bus), "USB");
            else if (desc->BusType == BusTypeNvme) snprintf(d->bus, sizeof(d->bus), "NVMe");
            else if (desc->BusType == BusTypeSata || desc->BusType == BusTypeAta) snprintf(d->bus, sizeof(d->bus), "SATA");
        }

        DISK_GEOMETRY_EX geom;
        if (DeviceIoControl(h, IOCTL_DISK_GET_DRIVE_GEOMETRY_EX, NULL, 0, &geom, sizeof(geom), &ret, NULL)) {
            d->size_bytes = (uint64_t)geom.DiskSize.QuadPart;
            if (geom.Geometry.BytesPerSector > 0) d->sector_size = geom.Geometry.BytesPerSector;
        }

        DWORD attr = 0;
        if (DeviceIoControl(h, IOCTL_DISK_IS_WRITABLE, NULL, 0, NULL, 0, &attr, NULL) == 0) {
            if (GetLastError() == ERROR_WRITE_PROTECT) d->is_read_only = 1;
        }

        CloseHandle(h);
        classify_drive(d);
        count++;
    }
    return count;
}

static void win_dismount_disk(int disk_index, GeniusLogCallback log_cb, void *ud) {
    char vol[MAX_PATH];
    HANDLE hFind = FindFirstVolumeA(vol, MAX_PATH);
    if (hFind == INVALID_HANDLE_VALUE) return;
    do {
        size_t len = strlen(vol);
        if (len > 0 && vol[len - 1] == '\\') vol[len - 1] = '\0';
        HANDLE hVol = CreateFileA(vol, GENERIC_READ | GENERIC_WRITE,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (hVol != INVALID_HANDLE_VALUE) {
            VOLUME_DISK_EXTENTS ext;
            DWORD ret = 0;
            if (DeviceIoControl(hVol, IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS,
                                NULL, 0, &ext, sizeof(ext), &ret, NULL)) {
                for (DWORD i = 0; i < ext.NumberOfDiskExtents; i++) {
                    if ((int)ext.Extents[i].DiskNumber == disk_index) {
                        DWORD tmp = 0;
                        emit_log(log_cb, ud, "[Win32] Locking & dismounting volume...");
                        DeviceIoControl(hVol, FSCTL_LOCK_VOLUME, NULL, 0, NULL, 0, &tmp, NULL);
                        DeviceIoControl(hVol, FSCTL_DISMOUNT_VOLUME, NULL, 0, NULL, 0, &tmp, NULL);
                        break;
                    }
                }
            }
            CloseHandle(hVol);
        }
    } while (FindNextVolumeA(hFind, vol, MAX_PATH));
    FindVolumeClose(hFind);
}

int genius_full_rewrite(const GeniusDriveInfo *drive, uint8_t pattern, int head_tail_only,
                        uint64_t region_mb, GeniusLogCallback log_cb,
                        GeniusProgressCallback prog_cb, void *userdata) {
    if (!drive || drive->is_os_disk) {
        emit_log(log_cb, userdata, "[ABORT] Protected OS disk 0 cannot be wiped.");
        return -1;
    }

    win_dismount_disk(drive->index, log_cb, userdata);

    HANDLE h = CreateFileA(drive->path, GENERIC_READ | GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                           FILE_FLAG_NO_BUFFERING | FILE_FLAG_WRITE_THROUGH, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        char msg[160];
        snprintf(msg, sizeof(msg), "[ERROR] CreateFile failed (%lu). Run as Administrator.", GetLastError());
        emit_log(log_cb, userdata, msg);
        return -2;
    }

    DWORD ret = 0;
    DeviceIoControl(h, IOCTL_DISK_DELETE_DRIVE_LAYOUT, NULL, 0, NULL, 0, &ret, NULL);

    BYTE *buf = (BYTE *)VirtualAlloc(NULL, (SIZE_T)FAST_CHUNK_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!buf) { CloseHandle(h); return -3; }
    memset(buf, pattern, (SIZE_T)FAST_CHUNK_BYTES);

    uint64_t mib = 1024ULL * 1024ULL;
    uint64_t total_target = head_tail_only ? (region_mb * mib * 2ULL) : drive->size_bytes;
    if (total_target > drive->size_bytes) total_target = drive->size_bytes;
    uint64_t written = 0;
    int status = 0;
    double t0 = now_sec();

    LARGE_INTEGER pos = { .QuadPart = 0 };
    SetFilePointerEx(h, pos, NULL, FILE_BEGIN);
    uint64_t first_len = head_tail_only ? (region_mb * mib) : drive->size_bytes;
    if (first_len > drive->size_bytes) first_len = drive->size_bytes;

    for (uint64_t off = 0; off < first_len; off += FAST_CHUNK_BYTES) {
        uint64_t rem = first_len - off;
        DWORD n = (rem >= FAST_CHUNK_BYTES) ? (DWORD)FAST_CHUNK_BYTES : (DWORD)((rem / 4096ULL) * 4096ULL);
        if (n == 0) break;
        DWORD w = 0;
        if (!WriteFile(h, buf, n, &w, NULL) || w != n) {
            char msg[160];
            snprintf(msg, sizeof(msg), "[FAIL] Write error %lu at %llu MiB", GetLastError(), (unsigned long long)(off / mib));
            emit_log(log_cb, userdata, msg);
            status = -4;
            break;
        }
        written += w;
        double dt = now_sec() - t0;
        double mbs = dt > 0.05 ? ((double)written / (double)mib) / dt : 0.0;
        int pct = (int)((written * 100ULL) / (total_target ? total_target : 1ULL));
        char st[128];
        snprintf(st, sizeof(st), "Fast rewrite 0x%02X: %llu MiB (%.0f MB/s)", pattern, (unsigned long long)(written / mib), mbs);
        emit_prog(prog_cb, userdata, pct, st);
    }

    if (status == 0 && head_tail_only && drive->size_bytes > first_len * 2ULL) {
        uint64_t tail_off = ((drive->size_bytes - first_len) / 4096ULL) * 4096ULL;
        pos.QuadPart = (LONGLONG)tail_off;
        SetFilePointerEx(h, pos, NULL, FILE_BEGIN);
        for (uint64_t off = 0; off < first_len; off += FAST_CHUNK_BYTES) {
            uint64_t rem = first_len - off;
            DWORD n = (rem >= FAST_CHUNK_BYTES) ? (DWORD)FAST_CHUNK_BYTES : (DWORD)((rem / 4096ULL) * 4096ULL);
            if (n == 0) break;
            DWORD w = 0;
            if (!WriteFile(h, buf, n, &w, NULL)) break;
            written += w;
            emit_prog(prog_cb, userdata, (int)((written * 100ULL) / (total_target ? total_target : 1ULL)), "Wiping GPT backup tail...");
        }
    }

    FlushFileBuffers(h);
    VirtualFree(buf, 0, MEM_RELEASE);
    DeviceIoControl(h, IOCTL_DISK_UPDATE_PROPERTIES, NULL, 0, NULL, 0, &ret, NULL);
    CloseHandle(h);
    emit_prog(prog_cb, userdata, status == 0 ? 100 : 0, status == 0 ? "Fast rewrite completed" : "Rewrite failed");
    return status;
}

int genius_force_partition(const GeniusDriveInfo *drive, int use_gpt,
                           GeniusLogCallback log_cb, void *userdata) {
    if (!drive || drive->is_os_disk) {
        emit_log(log_cb, userdata, "[ABORT] Protected OS disk.");
        return -1;
    }
    HANDLE h = CreateFileA(drive->path, GENERIC_READ | GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                           FILE_FLAG_WRITE_THROUGH, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        char msg[128];
        snprintf(msg, sizeof(msg), "[ERROR] Cannot open drive (%lu).", GetLastError());
        emit_log(log_cb, userdata, msg);
        return -2;
    }
    CREATE_DISK disk;
    ZeroMemory(&disk, sizeof(disk));
    if (use_gpt) {
        disk.PartitionStyle = PARTITION_STYLE_GPT;
        GUID g;
        if (UuidCreate(&g) == RPC_S_OK) disk.Gpt.DiskId = g;
        disk.Gpt.MaxPartitionCount = 128;
    } else {
        disk.PartitionStyle = PARTITION_STYLE_MBR;
        disk.Mbr.Signature = (DWORD)(GetTickCount() ^ 0x47454E53UL);
    }
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_DISK_CREATE_DISK, &disk, sizeof(disk), NULL, 0, &ret, NULL);
    if (ok) {
        DeviceIoControl(h, IOCTL_DISK_UPDATE_PROPERTIES, NULL, 0, NULL, 0, &ret, NULL);
        emit_log(log_cb, userdata, use_gpt ? "[OK] Forced GPT table created." : "[OK] Forced MBR table created.");
    } else {
        char msg[128];
        snprintf(msg, sizeof(msg), "[FAIL] IOCTL_DISK_CREATE_DISK error %lu", GetLastError());
        emit_log(log_cb, userdata, msg);
    }
    CloseHandle(h);
    return ok ? 0 : -3;
}

#else /* ===================== LINUX POSIX BACKEND ===================== */

static int read_sys_str(const char *path, char *out, size_t max_len) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    if (!fgets(out, (int)max_len, f)) { fclose(f); return -1; }
    fclose(f);
    size_t len = strlen(out);
    while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r' || out[len - 1] == ' ')) out[--len] = '\0';
    return 0;
}

static int is_root_backing_device(const char *name) {
    FILE *p = popen("lsblk -no PKNAME $(findmnt -no SOURCE / 2>/dev/null) 2>/dev/null", "r");
    if (!p) return 0;
    char buf[128];
    int match = 0;
    while (fgets(buf, sizeof(buf), p)) {
        size_t len = strlen(buf);
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == ' ')) buf[--len] = '\0';
        if (strcmp(buf, name) == 0) { match = 1; break; }
    }
    pclose(p);
    return match;
}

int genius_enumerate_drives(GeniusDriveInfo *out_drives, int max_drives) {
    DIR *dir = opendir("/sys/block");
    if (!dir) return 0;
    struct dirent *ent;
    int count = 0;

    while ((ent = readdir(dir)) != NULL && count < max_drives) {
        const char *name = ent->d_name;
        if (strncmp(name, "sd", 2) != 0 && strncmp(name, "nvme", 4) != 0) continue;

        GeniusDriveInfo *d = &out_drives[count];
        memset(d, 0, sizeof(*d));
        d->index = count;
        snprintf(d->path, sizeof(d->path), "/dev/%s", name);
        snprintf(d->model, sizeof(d->model), "%s", name);
        snprintf(d->serial, sizeof(d->serial), "N/A");
        snprintf(d->bus, sizeof(d->bus), strncmp(name, "nvme", 4) == 0 ? "NVMe" : "SATA");
        d->sector_size = 512;

        char sys[256], tmp[128];
        snprintf(sys, sizeof(sys), "/sys/block/%s/device/model", name);
        read_sys_str(sys, d->model, sizeof(d->model));
        snprintf(sys, sizeof(sys), "/sys/block/%s/device/serial", name);
        read_sys_str(sys, d->serial, sizeof(d->serial));
        snprintf(sys, sizeof(sys), "/sys/block/%s/size", name);
        if (read_sys_str(sys, tmp, sizeof(tmp)) == 0) d->size_bytes = strtoull(tmp, NULL, 10) * 512ULL;
        snprintf(sys, sizeof(sys), "/sys/block/%s/ro", name);
        if (read_sys_str(sys, tmp, sizeof(tmp)) == 0) d->is_read_only = atoi(tmp);
        d->is_os_disk = is_root_backing_device(name);
        classify_drive(d);
        count++;
    }
    closedir(dir);
    return count;
}

static int run_cmd_log(const char *cmd, GeniusLogCallback log_cb, void *ud) {
    char header[512];
    snprintf(header, sizeof(header), "> %s", cmd);
    emit_log(log_cb, ud, header);
    FILE *p = popen(cmd, "r");
    if (!p) return -1;
    char line[512];
    while (fgets(line, sizeof(line), p)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = '\0';
        if (len > 0) emit_log(log_cb, ud, line);
    }
    return pclose(p);
}

int genius_full_rewrite(const GeniusDriveInfo *drive, uint8_t pattern, int head_tail_only,
                        uint64_t region_mb, GeniusLogCallback log_cb,
                        GeniusProgressCallback prog_cb, void *userdata) {
    if (!drive || drive->is_os_disk) {
        emit_log(log_cb, userdata, "[ABORT] Protected OS root device cannot be wiped.");
        return -1;
    }

    int fd = open(drive->path, O_RDWR | O_DIRECT | O_SYNC);
    if (fd < 0) {
        fd = open(drive->path, O_RDWR | O_SYNC);
        if (fd < 0) {
            char msg[160];
            snprintf(msg, sizeof(msg), "[ERROR] Cannot open %s (%s). Needs root.", drive->path, strerror(errno));
            emit_log(log_cb, userdata, msg);
            return -2;
        }
    }

    void *buf = NULL;
    if (posix_memalign(&buf, 4096, (size_t)FAST_CHUNK_BYTES) != 0 || !buf) {
        close(fd);
        return -3;
    }
    memset(buf, pattern, (size_t)FAST_CHUNK_BYTES);

    uint64_t mib = 1024ULL * 1024ULL;
    uint64_t total_target = head_tail_only ? (region_mb * mib * 2ULL) : drive->size_bytes;
    if (total_target > drive->size_bytes) total_target = drive->size_bytes;
    uint64_t first_len = head_tail_only ? (region_mb * mib) : drive->size_bytes;
    if (first_len > drive->size_bytes) first_len = drive->size_bytes;

    uint64_t done = 0;
    int status = 0;
    double t0 = now_sec();

    lseek(fd, 0, SEEK_SET);
    for (uint64_t off = 0; off < first_len; off += FAST_CHUNK_BYTES) {
        uint64_t rem = first_len - off;
        size_t n = (rem >= FAST_CHUNK_BYTES) ? (size_t)FAST_CHUNK_BYTES : (size_t)((rem / 4096ULL) * 4096ULL);
        if (n == 0) break;
        ssize_t w = write(fd, buf, n);
        if (w <= 0) {
            char msg[160];
            snprintf(msg, sizeof(msg), "[FAIL] Write error at %llu MiB (%s)", (unsigned long long)(off / mib), strerror(errno));
            emit_log(log_cb, userdata, msg);
            status = -4;
            break;
        }
        done += (uint64_t)w;
        double dt = now_sec() - t0;
        double mbs = dt > 0.05 ? ((double)done / (double)mib) / dt : 0.0;
        int pct = (int)((done * 100ULL) / (total_target ? total_target : 1ULL));
        char st[128];
        snprintf(st, sizeof(st), "Fast rewrite 0x%02X: %llu MiB (%.0f MB/s)", pattern, (unsigned long long)(done / mib), mbs);
        emit_prog(prog_cb, userdata, pct, st);
    }

    if (status == 0 && head_tail_only && drive->size_bytes > first_len * 2ULL) {
        uint64_t tail_off = ((drive->size_bytes - first_len) / 4096ULL) * 4096ULL;
        lseek(fd, (off_t)tail_off, SEEK_SET);
        for (uint64_t off = 0; off < first_len; off += FAST_CHUNK_BYTES) {
            uint64_t rem = first_len - off;
            size_t n = (rem >= FAST_CHUNK_BYTES) ? (size_t)FAST_CHUNK_BYTES : (size_t)((rem / 4096ULL) * 4096ULL);
            if (n == 0) break;
            ssize_t w = write(fd, buf, n);
            if (w <= 0) break;
            done += (uint64_t)w;
            emit_prog(prog_cb, userdata, (int)((done * 100ULL) / (total_target ? total_target : 1ULL)), "Wiping GPT backup tail...");
        }
    }

    fsync(fd);
    ioctl(fd, BLKRRPART, 0);
    free(buf);
    close(fd);
    emit_prog(prog_cb, userdata, status == 0 ? 100 : 0, status == 0 ? "Fast rewrite completed" : "Rewrite failed");
    return status;
}

int genius_force_partition(const GeniusDriveInfo *drive, int use_gpt,
                           GeniusLogCallback log_cb, void *userdata) {
    if (!drive || drive->is_os_disk) {
        emit_log(log_cb, userdata, "[ABORT] Protected OS root device.");
        return -1;
    }
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "wipefs -a -f %s 2>&1", drive->path);
    run_cmd_log(cmd, log_cb, userdata);
    snprintf(cmd, sizeof(cmd), "parted -s %s mklabel %s mkpart primary ntfs 1MiB 100%% 2>&1",
             drive->path, use_gpt ? "gpt" : "msdos");
    int rc = run_cmd_log(cmd, log_cb, userdata);
    snprintf(cmd, sizeof(cmd), "partprobe %s 2>&1; blockdev --rereadpt %s 2>&1", drive->path, drive->path);
    run_cmd_log(cmd, log_cb, userdata);
    return rc;
}

#endif

int genius_analyze_drive(GeniusDriveInfo *drive, GeniusLogCallback log_cb, void *userdata) {
    if (!drive) return -1;
    classify_drive(drive);
    char msg[512];
    snprintf(msg, sizeof(msg),
             "[ANALYZE] %s | Model: %s | Size: %.2f GiB | Bus: %s | RO: %s",
             drive->path, drive->model,
             (double)drive->size_bytes / (1024.0 * 1024.0 * 1024.0),
             drive->bus, drive->is_read_only ? "YES" : "NO");
    emit_log(log_cb, userdata, msg);
    snprintf(msg, sizeof(msg), "[DIAGNOSIS] %s", drive->diagnosis);
    emit_log(log_cb, userdata, msg);
#ifndef _WIN32
    snprintf(msg, sizeof(msg), "smartctl -H -i %s 2>&1 || true", drive->path);
    run_cmd_log(msg, log_cb, userdata);
    snprintf(msg, sizeof(msg), "hdparm -I %s 2>&1 | grep -iE 'frozen|locked|Security|enabled' || true", drive->path);
    run_cmd_log(msg, log_cb, userdata);
#endif
    return drive->fault_code;
}

int genius_auto_repair_drive(const GeniusDriveInfo *drive, const char *scripts_dir,
                             int force_two_pass_rewrite, GeniusLogCallback log_cb,
                             GeniusProgressCallback prog_cb, void *userdata) {
    if (!drive || drive->is_os_disk) {
        emit_log(log_cb, userdata, "[ABORT] Protected OS disk selected.");
        return -1;
    }
    (void)scripts_dir;

    emit_prog(prog_cb, userdata, 5, "Pass 1: Deep multi-source analysis");
    GeniusDriveInfo work = *drive;
    genius_analyze_drive(&work, log_cb, userdata);

    if (work.is_rom_mode) {
        emit_log(log_cb, userdata, "[STOP] Firmware/ROM panic detected! Use flash_id + matching MPTool.");
        emit_prog(prog_cb, userdata, 100, "Needs MPTool / Firmware Flash");
        return 2;
    }
    if (work.is_fake_cap_suspect) {
        emit_log(log_cb, userdata, "[ALERT] Suspect FAKE capacity (~4TB). Verify with f3probe before selling!");
    }

#ifndef _WIN32
    char cmd[512];
    emit_prog(prog_cb, userdata, 18, "Pass 2: Clearing locks, ATA pass/RO & stabilizing");
    snprintf(cmd, sizeof(cmd), "umount %s?* 2>/dev/null || true; blockdev --setrw %s 2>/dev/null || true; dmsetup remove_all 2>/dev/null || true", work.path, work.path);
    run_cmd_log(cmd, log_cb, userdata);
    snprintf(cmd, sizeof(cmd), "echo 1 > /sys/block/$(basename %s)/device/queue_depth 2>/dev/null || true", work.path);
    run_cmd_log(cmd, log_cb, userdata);
    snprintf(cmd, sizeof(cmd), "for p in /sys/class/scsi_host/host*/link_power_management_policy; do echo max_performance > $p 2>/dev/null || true; done");
    run_cmd_log(cmd, log_cb, userdata);

    emit_prog(prog_cb, userdata, 32, "Pass 3: Wipe signatures, TRIM & NVMe Sanitize");
    snprintf(cmd, sizeof(cmd), "wipefs -a -f %s 2>&1; sgdisk --zap-all %s 2>&1; blkdiscard -f %s 2>&1 || true",
             work.path, work.path, work.path);
    run_cmd_log(cmd, log_cb, userdata);
    if (strstr(work.path, "nvme")) {
        snprintf(cmd, sizeof(cmd), "nvme sanitize %s --sanact=2 2>&1 || nvme format %s --lbaf=0 --ses=1 --force 2>&1 || true",
                 work.path, work.path);
        run_cmd_log(cmd, log_cb, userdata);
    }
#endif

    emit_prog(prog_cb, userdata, 50, "Pass 4: High-speed 16 MiB head/tail rewrite");
    int rw = genius_full_rewrite(&work, 0x00, 1, 128, log_cb, prog_cb, userdata);
    if (rw != 0 || force_two_pass_rewrite) {
        emit_log(log_cb, userdata, "[ESCALATE] Running two-pass full rewrite (0xFF -> 0x00)...");
        genius_full_rewrite(&work, 0xFF, 0, 128, log_cb, prog_cb, userdata);
        rw = genius_full_rewrite(&work, 0x00, 0, 128, log_cb, prog_cb, userdata);
    }

    emit_prog(prog_cb, userdata, 88, "Pass 5: Force GPT -> MBR partition rebuild");
    if (genius_force_partition(&work, 1, log_cb, userdata) != 0) {
        emit_log(log_cb, userdata, "[FALLBACK] GPT failed -> forcing MBR...");
        genius_force_partition(&work, 0, log_cb, userdata);
    }

    emit_prog(prog_cb, userdata, 100, rw == 0 ? "Auto-repair completed!" : "Completed with warnings — check log");
    return rw;
}
