/* SPDX-License-Identifier: MPL-2.0
 * Two independent files, each with a previous version. Only in the normal
 * data window. 0xDB000 remains free; the panel starts at 0xDC000.
 * The companion can read snapshots but cannot modify them. */
static const plat_file_t stores_t[2] = {{0x97000u, 0xA8000u, 0x11000u}, {0xB9000u, 0xCA000u, 0x11000u}};
static uint32_t cp_crc(uint32_t c, const uint8_t *p, uint32_t n);
typedef struct {
    uint32_t magic, len, rate, adpcm;
    char name[48];
} SavedT;
static unsigned size_takt(const SavedT *h) {
    return sizeof *h + (h->adpcm ? (h->len + 1) / 2 : h->len * 2);
}
static int changed_t[LANES];
int app_file(uint32_t i, plat_file_info_t *f) {
    if (i > 1)
        return -1;
    int n = plat_file_size(stores_t + i);
    f->name = i ? "TAKT-BD.tkt" : "TAKT-AC.tkt";
    f->kind = PLAT_FK_SAMPLE;
    f->flags = PLAT_FF_READ;
    f->size = n > 0 ? (uint32_t)n : 0;
    f->room = 0x11000 - PLAT_FILE_HEAD;
    return 0;
}
int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n) {
    return i > 1 ? -1 : plat_file_read(stores_t + i, off, dst, n);
}
int app_file_busy(void) {
    return busy_t || tk.loading;
}
int app_file_begin(uint32_t i, uint32_t n) {
    (void)i;
    (void)n;
    return -1;
}
int app_file_write(uint32_t i, uint32_t off, const uint8_t *p, uint32_t n) {
    (void)i;
    (void)off;
    (void)p;
    (void)n;
    return -1;
}
int app_file_commit(uint32_t i, uint32_t n, uint32_t crc) {
    (void)i;
    (void)n;
    (void)crc;
    return -1;
}
int app_file_delete(uint32_t i) {
    (void)i;
    return -1;
}
/* IMA ADPCM, low nibble first. Reset predictor and index for each clip. */
typedef struct {
    int pred, index;
} PredictorT;
static const uint16_t step_t[89] = {
    7,    8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,   28,
    31,   34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,  118,
    130,  143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,  494,
    544,  598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878, 2066,
    2272, 2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845, 8630,
    9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static int ima_t(PredictorT *s, int code) {
    static const int8_t delta[] = {-1, -1, -1, -1, 2, 4, 6, 8};
    int step = step_t[s->index], d = (step >> 3) + ((code & 4) ? step : 0) + ((code & 2) ? step >> 1 : 0) +
                                     ((code & 1) ? step >> 2 : 0);
    s->pred = clamp(s->pred + ((code & 8) ? -d : d), -32768, 32767);
    s->index = clamp(s->index + delta[code & 7], 0, 88);
    return s->pred;
}
static int compress_t(PredictorT *s, int sample) {
    int d = sample - s->pred, code = d < 0 ? 8 : 0, step = step_t[s->index];
    if (d < 0)
        d = -d;
    for (int bit = 4; bit; bit >>= 1, step >>= 1)
        if (d >= step) {
            d -= step;
            code |= bit;
        }
    ima_t(s, code);
    return code;
}
// Store A+C and B+D at the same offsets as the previous A and B files.
// Each pair commits together. Keep the smaller clip in PCM if space permits.
#define PAIR_T 0x544B5302u
static int store_t(int base) {
    if (!changed_t[base] && !changed_t[base + 2])
        return 0;
    SavedT h[8] = {{0}};
    unsigned n = 0;
    for (int j = 0; j < 8; j++) {
        Clip *c = ramclip + base + 2 * j;
        h[j].magic = 0x544B5303u;
        h[j].len = c->len;
        h[j].rate = c->hz;
        cpy_t(h[j].name, c->name, 48);
        n += size_takt(h + j);
    }
    const plat_file_t *f = stores_t + base;
    while (n > 0x11000u - PLAT_FILE_HEAD) {
        unsigned largest = 0;
        int which = -1;
        for (int j = 0; j < 8; j++)
            if (!h[j].adpcm && h[j].len > largest) {
                largest = h[j].len;
                which = j;
            }
        if (which < 0)
            return -1;
        n -= size_takt(h + which);
        h[which].adpcm = 1;
        n += size_takt(h + which);
    }
    if (plat_file_begin(f, n) || plat_file_write(f, 0, h, sizeof h))
        return -1;
    unsigned crc = cp_crc(0, (const uint8_t *)h, sizeof h), off = sizeof h;
    for (int j = 0; j < 8; j++) {
        unsigned len = h[j].len, bytes = size_takt(h + j) - sizeof(SavedT);
        const int16_t *src = ramclip[base + j * 2].data;
        PredictorT state = {0, 0};
        for (unsigned pos = 0; pos < bytes;) {
            unsigned take = bytes - pos;
            if (take > sizeof raw_t)
                take = sizeof raw_t;
            const uint8_t *block = (const uint8_t *)src + pos;
            if (h[j].adpcm) {
                for (unsigned k = 0; k < take; k++) {
                    unsigned i = 2 * (pos + k);
                    int a = compress_t(&state, src[i]);
                    int b = i + 1 < len ? compress_t(&state, src[i + 1]) : 0;
                    raw_t[k] = (uint8_t)(a | b << 4);
                }
                block = raw_t;
            }
            crc = cp_crc(crc, block, take);
            if (plat_file_write(f, off, block, take))
                return -1;
            pos += take;
            off += take;
        }
    }
    if (off != n || plat_file_commit(f, n, crc))
        return -1;
    changed_t[base] = changed_t[base + 2] = 0;
    return 0;
}
// A valid platform header alone does not guarantee intact audio. Check
// the entire payload before choosing a generation, including on cold boot.
static const uint8_t *flash_audio(const plat_file_t *f, uint32_t at, int *size) {
    const uint8_t *h = plat_data(at);
    if (!h || le32_t(h) != 0x31464d46u || le32_t(h + 16) != cp_crc(0, h, 16))
        return 0;
    unsigned n = le32_t(h + 8);
    const uint8_t *p = plat_data(at + PLAT_FILE_HEAD);
    if (!p || n < sizeof(SavedT) || n > f->n - PLAT_FILE_HEAD || cp_crc(0, p, n) != le32_t(h + 12))
        return 0;
    *size = (int)n;
    return p;
}
static int decode_flash(int base, const uint8_t *p, unsigned bytes) {
    SavedT h[8];
    if (!p || bytes < sizeof(SavedT))
        return 0;
    __builtin_memcpy(h, p, sizeof(SavedT));
    int count = h[0].magic == 0x544B5301u ? 1 : h[0].magic == PAIR_T ? 2 : 8;
    if (bytes < count * sizeof(SavedT))
        return 0;
    __builtin_memcpy(h, p, count * sizeof(SavedT));
    unsigned n = 0, used[LANES] = {0};
    for (int j = 0; j < count; j++) {
        SavedT *a = h + j;
        if ((count == 8 && a->magic != 0x544B5303u) || (count == 2 && a->magic != PAIR_T) || a->adpcm > 1 ||
            a->len > PAIR28 ||
            (a->len && (a->len < 256 || a->rate < 1000 || a->rate > 96000)))
            return 0;
        if (count > 1) {
            used[LANE(base+2*j)]+=a->len;
            if (used[base]+used[base+2]>PAIR28) return 0;
        }
        n += size_takt(a);
    }
    if (bytes != n)
        return 0;
    if (count==1) used[base]=h[0].len/(h[0].len>CAP?2:1);
    split28[base]=divider28(used[base],used[base+2],share28(&rack_t,base));
    for (int i = 0; i < LANES; i++)
        used[i] = 0;
    p += count * sizeof(SavedT);
    for (int j = 0; j < count; j++) {
        SavedT *a = h + j;
        if (!a->len)
            continue;
        int s = base + j * 2, div = count==1 && a->len > CAP ? 2 : 1, acc = 0;
        PredictorT state = {0, 0};
        for (unsigned i = 0; i < a->len; i++) {
            acc += a->adpcm ? ima_t(&state, (p[i / 2] >> ((i & 1) * 4)) & 15) : (int16_t)le16_t(p + 2 * i);
            if ((i + 1) % div == 0) {
                lane28(LANE(s))[used[LANE(s)] + i / div] = (int16_t)(acc / div);
                acc = 0;
            }
        }
        ramclip[s].len = a->len / div;
        ramclip[s].data = lane28(LANE(s)) + used[LANE(s)];
        used[LANE(s)] += ramclip[s].len;
        ramclip[s].hz = (a->rate + div / 2) / div;
        cpy_t(ramclip[s].name, a->name, 48);
        p += size_takt(a) - sizeof(SavedT);
    }
    return 1;
}
static int clean34;
static void restore_t(int base) {
    const plat_file_t *f = stores_t + base;
    split28[base]=441*share28(&rack_t,base);
    for (int l = base; l < PADS; l += 2) {
        changed_t[LANE(l)] = clean34;
        ramclip[l] = (Clip){0};
    }
    if (clean34) return;
    const uint8_t *latest = plat_file_data(f);
    if (!latest)
        return;
    unsigned first = latest == plat_data(f->a + PLAT_FILE_HEAD) ? f->a : f->b;
    int size = 0;
    const uint8_t *p = flash_audio(f, first, &size);
    if (p && decode_flash(base, p, size))
        return;
    p = flash_audio(f, first == f->a ? f->b : f->a, &size);
    if (p && decode_flash(base, p, size)) {
        pr.recovered |= 1;
        changed_t[base] = 1;
    } else
        pr.recovered |= 2;
}
