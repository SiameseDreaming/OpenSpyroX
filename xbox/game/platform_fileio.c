/* Xbox_file: real, bounded read-only file I/O for open-spyro's wasm2c 'host'
 * import module. File handles match native host_io.c: indices 0..7, -1 for
 * failure.  This does NOT implement PlayStation CD semantics; those stay in
 * PsyZ's game module, which reads the BIN/CUE using these host functions.
 * The disc image is streamed from Xbox storage, never loaded as a whole.
 */
#ifdef XBOX_file_HOST_TEST
#include "tests08/mock_abi.h"
#else
#include "guest_module.h"
#include "memory_memory_adapter.h"
#endif
#include "file_fileio.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define MAX_OPEN_FILES 8
#define MAX_GUEST_PATH 240
#define MAX_GUEST_MODE 12
#define MAX_READ_ONCE (2u * 1024u * 1024u)

#include "platform_assets.inc"
static FILE *open_files[MAX_OPEN_FILES];
static char last_path[MAX_GUEST_PATH];
static char last_mode[MAX_GUEST_MODE];
static const char *last_operation = "none";
static int last_status;
static unsigned opened_count;
static unsigned read_bytes;

const char *xbox_file_last_path(void) { return last_path; }
const char *xbox_file_last_mode(void) { return last_mode; }
const char *xbox_file_last_operation(void) { return last_operation; }
int xbox_file_last_status(void) { return last_status; }
unsigned xbox_file_open_count(void) { return opened_count; }
unsigned xbox_file_read_bytes(void) { return read_bytes; }

/* Copy a NUL-terminated guest string without ever crossing a guest-region
 * boundary. All invalid/out-of-range strings are rejected, not read raw. */
static int guest_string(uint32_t addr, char *dst, unsigned capacity) {
    unsigned i;
    if (!addr || capacity < 2) return 0;
    for (i = 0; i < capacity; ++i) {
        const uint8_t *p;
        if (!xbox_memory_guest_valid((uint64_t)addr + i, 1)) return 0;
        p = xbox_memory_guest_checked((uint64_t)addr + i, 1);
        dst[i] = (char)*p;
        if (!dst[i]) return 1;
    }
    dst[capacity - 1] = '\0';
    return 0;
}

void xbox_file_close_all(void) {
    unsigned i;
    for (i = 0; i < MAX_OPEN_FILES; ++i) {
        if (open_files[i]) { detach_live(i,open_files[i]); if(open_files[i]!=session_live)fclose(open_files[i]); open_files[i] = NULL; }
    }
    release_pack_live();
}

uint32_t w2c_host_fopen(struct w2c_host *h, uint32_t path, uint32_t mode) {
    char candidate[MAX_GUEST_PATH];
    char flags[MAX_GUEST_MODE];
    unsigned i;
    FILE *f;
    (void)h;
    last_operation = "fopen";
    last_path[0] = '\0';
    last_mode[0] = '\0';
    last_status = -2;
    if (!guest_string(path, candidate, sizeof(candidate)) ||
        !guest_string(mode, flags, sizeof(flags))) return (uint32_t)-1;
    strcpy(last_path, candidate);
    strcpy(last_mode, flags);
    /* Disallow writes while the memory-card/save backend is unavailable. */
    if (strcmp(flags, "rb") != 0 && strcmp(flags, "r") != 0) return (uint32_t)-1;
    for (i = 0; i < MAX_OPEN_FILES; ++i) {
        if (open_files[i] != NULL) continue;
        f = resolve_live(candidate,flags);
        strcpy(last_path,candidate);
        if (!f) { last_status = -1; return (uint32_t)-1; }
        if(!attach_live(i,f,candidate)){fclose(f);last_status=-1;return (uint32_t)-1;}
        open_files[i] = f;
        ++opened_count;
        last_status = 0;
        return i;
    }
    last_status = -2; /* all handles occupied */
    return (uint32_t)-1;
}

uint32_t w2c_host_fclose(struct w2c_host *h, uint32_t handle) {
    int code;
    (void)h;
    last_operation = "fclose";
    last_status = -2;
    if (handle >= MAX_OPEN_FILES || !open_files[handle]) return (uint32_t)-1;
    detach_live(handle,open_files[handle]);
    code = open_files[handle]==session_live ? 0 : fclose(open_files[handle]);
    open_files[handle] = NULL;
    last_status = code ? -1 : 0;
    return (uint32_t)code;
}

uint32_t w2c_host_fread(struct w2c_host *h, uint32_t dst, uint32_t len, uint32_t handle) {
    void *out;
    size_t n;
    (void)h;
    last_operation = "fread";
    last_status = -2;
    if (handle >= MAX_OPEN_FILES || !open_files[handle]) return 0;
    if (!len) { last_status = 0; return 0; }
    if (len > MAX_READ_ONCE) return 0; /* fail closed on unexpectedly large read */
    if (!xbox_memory_guest_valid(dst, len)) return 0;
    out = xbox_memory_guest_checked(dst, len);
    n = cursors_live[handle].active ? read_live(open_files[handle],&cursors_live[handle],out,len)
                                  : fread(out, 1, len, open_files[handle]);
    read_bytes += (unsigned)n;
    last_status = ferror(open_files[handle]) ? -1 : 0;
    return (uint32_t)n;
}

uint32_t w2c_host_fseek(struct w2c_host *h, uint32_t handle, uint32_t offset, uint32_t whence) {
    int result;
    (void)h;
    last_operation = "fseek";
    last_status = -2;
    if (handle >= MAX_OPEN_FILES || !open_files[handle] || whence > 2) return (uint32_t)-1;
    result = cursors_live[handle].active ? seek_live(&cursors_live[handle],(int32_t)offset,whence)
                                       : fseek(open_files[handle], (long)(int32_t)offset, (int)whence);
    last_status = result ? -1 : 0;
    return (uint32_t)result;
}

uint32_t w2c_host_ftell(struct w2c_host *h, uint32_t handle) {
    long result;
    (void)h;
    last_operation = "ftell";
    last_status = -2;
    if (handle >= MAX_OPEN_FILES || !open_files[handle]) return (uint32_t)-1;
    result = cursors_live[handle].active ? (long)cursors_live[handle].pos : ftell(open_files[handle]);
    last_status = result < 0 ? -1 : 0;
    return (uint32_t)result;
}
