/* SPDX-License-Identifier: MPL-2.0
 * Depth-first FatFs cursor. No heap, recursion or fixed limit on the number of WAVs.
 * Read a bounded number of directory entries per frame. Suspend at page boundaries.
 * On backward jumps re-walk the tree, keeping the display and input responsive. */
#define MAXPATH_T 768
#define ROWS_T 32
#define DEPTH_T 24
// Exact UTF-8 paths, packed consecutively. Normal pages still have 32
// entries. Even a worst-case page always fits a complete 16-pad kit.
// All pages keep absolute file indices when long prefixes force a split.
static char paths28[16*MAXPATH_T] PLAT_SPARE;
static uint16_t offset28[ROWS_T+1];
_Static_assert(sizeof paths28<=65535,"path offsets");
static const char *row_t(int i) { return paths28+offset28[i]; }
static struct {
    uint32_t moved;
    // SEL commits a directory on release only if its selection is unchanged.
    int pendingDir;
    // Keep parent cursors across nested folders, independent of the recursive All WAV walker.
    unsigned parent[64], level, returnIndex;
    DIR stack[DEPTH_T + 1];
    unsigned ends[DEPTH_T + 1];
    int depth, active, folders, more, offset, skip, seek, partial;
    char base[MAXPATH_T], path[MAXPATH_T];
    uint8_t isdir[ROWS_T], pending_dir, refresh27;
} br;
static int len_t(const char *s) {
    int i = 0;
    while (s[i])
        ++i;
    return i;
}
static const char *leaf_t(const char *path) {
    const char *name = path;
    while (*path) {
        if (*path == '/')
            name = path + 1;
        path++;
    }
    return name;
}
static void display_name(char *dst, int room, const char *src) {
    // Use the display's Latin typeface. Paths passed to FatFs always retain the original UTF-8 bytes.
    static const char *const ru[] = {"A",  "B",  "V",  "G",   "D", "E", "Zh", "Z", "I",  "Y", "K",
                                     "L",  "M",  "N",  "O",   "P", "R", "S",  "T", "U",  "F", "Kh",
                                     "Ts", "Ch", "Sh", "Sch", "",  "Y", "'",  "E", "Yu", "Ya"};
    while (*src && room > 1) {
        unsigned c = (uint8_t)*src++;
        if (c < 128) {
            *dst++ = (char)c;
            room--;
            continue;
        }
        if ((c == 208 || c == 209) && (*src & 192) == 128) {
            c = ((c & 31) << 6) | (*src++ & 63);
            const char *t = c == 1025 || c == 1105   ? "Yo"
                            : c >= 1040 && c <= 1103 ? ru[(c - 1040) % 32]
                                                     : "?";
            int lower = c >= 1072;
            while (*t && room > 1) {
                *dst++ = lower && *t >= 'A' && *t <= 'Z' ? (char)(*t + 32) : *t;
                t++;
                room--;
            }
        } else {
            while ((*src & 192) == 128)
                src++;
            *dst++ = '?';
            room--;
        }
    }
    *dst = 0;
}
static int wavname_t(const char *s) {
    int i = len_t(s);
    return i > 4 && s[i - 4] == '.' && (s[i - 3] | 32) == 'w' && (s[i - 2] | 32) == 'a' &&
           (s[i - 1] | 32) == 'v';
}
static void arm_cue(void);
static void stop_cue(void);
static void browser_close(void) {
    if (br.pendingDir>0) br.pendingDir=0;
    region.active = tk.replace = 0;
    // The Lab owns its PCM in RAM. Hotplug only invalidates file-backed cues.
    if (!lab27.open) stop_cue();
    if (br.active)
        for (int j = br.depth; j >= 0; j--)
            f_closedir(&br.stack[j]);
    br.active = br.more = 0;
}
static void browser_begin(int offset, int seek) {
    br.refresh27=0;
    browser_close();
    br.moved = plat_ms();
    tk.file = tk.count = 0;
    tk.redraw = 1;
    br.depth = 0;
    br.skip = br.offset = offset;
    br.seek = seek;
    br.partial = 0;
    cpy_t(br.path, br.base, sizeof br.path);
    br.ends[0] = len_t(br.path);
    if (f_opendir(&br.stack[0], br.path) != FR_OK) {
        app_say("Folder error", "");
        return;
    }
    br.active = 1;
    if (tk.page==FILES) arm_cue();
}
static int seeking_t(void);
static void browser_mode(void) {
    // Search below this folder only. Keep the parent stack and the
    // absolute selection, even when it is on a later page.
    if (br.folders) {
        br.returnIndex=br.offset+(seeking_t() ? br.seek : tk.file);
        br.folders=0;
        browser_begin(0,0);
    } else {
        unsigned i=br.returnIndex;
        br.folders=1;
        browser_begin(i / ROWS_T * ROWS_T, i % ROWS_T);
    }
}
static void browser_up(void) {
    int n = (int)(leaf_t(br.base) - br.base);
    br.base[n > 1 ? n - 1 : 1] = 0;
    if (br.level)
        --br.level;
    unsigned i = br.level < 64 ? br.parent[br.level] : 0;
    browser_begin(i / ROWS_T * ROWS_T, i % ROWS_T);
}
static void browser_enter(void) {
    if (br.level < 64)
        br.parent[br.level] = br.offset + tk.file;
    br.level++;
    cpy_t(br.base, row_t(tk.file), sizeof br.base);
    browser_begin(0, 0);
}
static void browser_add(int dir) {
    if (br.skip) {
        br.skip--;
        return;
    }
    unsigned bytes=len_t(br.path)+1;
    if (tk.count==ROWS_T || offset28[tk.count]+bytes>sizeof paths28) {
        br.more = 1;
        br.pending_dir = dir;
        tk.redraw = 1;
        return;
    }
    br.isdir[tk.count] = (uint8_t)dir;
    __builtin_memcpy(paths28+offset28[tk.count],br.path,bytes);
    offset28[tk.count+1]=offset28[tk.count]+bytes;
    tk.count++;
    int next = clamp(br.seek, 0, tk.count - 1);
    if (tk.file != next)
        arm_cue();
    tk.file = next;
    tk.redraw = 1;
}
static int seeking_t(void) {
    return br.active && !br.more && (br.skip || br.seek >= tk.count);
}
static void browser_next(void) {
    br.offset += tk.count;
    br.seek -= tk.count;
    br.more = tk.count = 0;
    browser_add(br.pending_dir);
}
static void browser_move(int d) {
    br.pendingDir=0;
    if (!tk.connected || (!tk.count && !br.active))
        return;
    if ((!tk.file && !br.offset && d<0 && !seeking_t()) ||
        (!br.active && tk.file==tk.count-1 && d>0)) return;
    arm_cue();
    br.moved = plat_ms();
    // Accumulate turns even when the previous page is still being scanned.
    // The target may be many virtual pages away. Never discard overshoot
    // at a variable-length page boundary.
    int n = (seeking_t() ? br.seek : tk.file) + d;
    if (n < 0 && br.offset) {
        int absolute = br.offset + n;
        if (absolute < 0)
            absolute = 0;
        browser_begin(absolute / ROWS_T * ROWS_T, absolute % ROWS_T);
    } else {
        br.seek = clamp(n, 0, br.active ? 65535 : tk.count - 1);
        if (br.more && br.seek >= tk.count)
            browser_next();
        else if (tk.count)
            tk.file = clamp(br.seek, 0, tk.count - 1);
    }
}
static void browser_tick(void) {
    FILINFO f;
    uint32_t t = plat_ms();
    for (int k = 0; k < 16 && br.active && !br.more && plat_ms() - t < 6; k++) {
        int d = br.depth;
        FRESULT rc = f_readdir(&br.stack[d], &f);
        if (rc != FR_OK || !f.fname[0]) {
            if (rc != FR_OK)
                br.partial = 1;
            f_closedir(&br.stack[d]);
            if (d) {
                br.depth--;
                continue;
            }
            br.active = 0;
            tk.redraw = 1;
            if (br.partial)
                app_say("Some paths skipped", "");
            break;
        }
        if ((f.fattrib & (AM_HID | AM_SYS)) || f.fname[0] == '.')
            continue;
        int dir = (f.fattrib & AM_DIR) != 0;
        if (!dir && !wavname_t(f.fname))
            continue;
        int n = (int)br.ends[d];
        if (n > 1)
            br.path[n++] = '/';
        if (n + len_t(f.fname) >= MAXPATH_T) {
            br.partial = 1;
            continue;
        }
        cpy_t(br.path + n, f.fname, MAXPATH_T - n);
        if (dir && !br.folders) {
            if (d >= DEPTH_T || f_opendir(&br.stack[d + 1], br.path) != FR_OK) {
                br.partial = 1;
                continue;
            }
            // Ignore circular directory references on malformed FAT volumes.
            int loop = 0;
            for (int j = 0; j <= d; j++)
                if (br.stack[j].obj.sclust == br.stack[d + 1].obj.sclust)
                    loop = 1;
            if (loop) {
                f_closedir(&br.stack[d + 1]);
                br.partial = 1;
                continue;
            }
            br.ends[++br.depth] = len_t(br.path);
        } else {
            browser_add(dir);
            if (br.more && br.seek >= tk.count)
                browser_next();
        }
    }
}
static void scan_t(void) {
    pr.refresh = 2;
    browser_close();
    tk.count = tk.file = 0;
    tk.redraw = 1;
    br.level = 0;
    br.folders = 1;
    cpy_t(br.base, "/", sizeof br.base);
    if (plat_sd_start() != 0) {
        app_say("Check FAT32", "");
        return;
    }
    browser_begin(0, 0);
}
static void drive_poll_t(void) {
    if (!G(PORT))
        return;
    int ev = plat_usb_host_msg(), up = plat_drive_usb();
    if (up && (!tk.connected || ev == USBH_MSG_DRIVE)) {
        tk.connected = 1;
        scan_t();
    }
    if (!up && tk.connected) {
        browser_close();
        pr.refresh = 2;
        plat_sd_stop();
        tk.connected = tk.count = tk.file = 0;
        app_say("Drive removed", "");
    }
    if (up && !ear.playing && tk.page==FILES && !pr.open)
        browser_tick();
}
