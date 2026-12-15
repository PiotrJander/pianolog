// Optional names for takes, kept in one small text file on flash.
//
// One line per named take: "<day>/<base>\t<title>\n". <base> is the file name up to the first
// '_' (or ".mid"), e.g. "18-42-07", so a name survives closing, starring and the move to the
// card, all of which change the rest of the file name. The file is rewritten through a
// temporary file and a rename, which LittleFS does atomically, so a power cut leaves either
// the old or the new list.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "titles.h"

#ifdef TITLES_HOST
const char *titles_path = "titles_test.txt";
#define LOCK()   ((void)0)
#define UNLOCK() ((void)0)
#else
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "app.h"
const char *titles_path = PL_FLASH "/titles.txt";
static SemaphoreHandle_t s_mx;
#define LOCK()   xSemaphoreTake(s_mx, portMAX_DELAY)
#define UNLOCK() xSemaphoreGive(s_mx)
#endif

#define TITLES_MAX_FILE (24 * 1024)

void titles_init(void)
{
#ifndef TITLES_HOST
    if (!s_mx) s_mx = xSemaphoreCreateMutex();
#endif
}

static bool make_key(const char *day, const char *file, char *key, size_t cap)
{
    size_t bl = strcspn(file, "_");
    const char *dot = strstr(file, ".mid");
    if (dot && (size_t)(dot - file) < bl) bl = (size_t)(dot - file);
    if (bl == 0) return false;
    return snprintf(key, cap, "%s/%.*s", day, (int)bl, file) < (int)cap;
}

void titles_clean(const char *in, char *out, size_t cap)
{
    size_t o = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && o + 1 < cap; p++) {
        unsigned char c = *p;
        if (c < 0x20 || c == 0x7f) c = ' ';              // no tabs, newlines or controls
        if (c == ' ' && (o == 0 || out[o - 1] == ' ')) continue;   // trim and squeeze spaces
        out[o++] = (char)c;
    }
    while (o > 0 && out[o - 1] == ' ') o--;
    // If the cut landed inside a UTF-8 character, drop its leading bytes.
    size_t k = o;
    while (k > 0 && ((unsigned char)out[k - 1] & 0xC0) == 0x80) k--;
    if (k > 0 && ((unsigned char)out[k - 1] & 0x80)) {
        unsigned char lead = (unsigned char)out[k - 1];
        size_t need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
        if (o - (k - 1) < need) o = k - 1;
    }
    out[o] = 0;
}

void titles_json_escape(const char *in, char *out, size_t cap)
{
    size_t o = 0;
    for (; *in && o + 2 < cap; in++) {
        if (*in == '"' || *in == '\\') out[o++] = '\\';
        out[o++] = *in;
    }
    out[o] = 0;
}

static char *read_all(void)
{
    FILE *f = fopen(titles_path, "rb");
    if (!f) return NULL;
    char *buf = malloc(TITLES_MAX_FILE + 1);
    size_t n = buf ? fread(buf, 1, TITLES_MAX_FILE, f) : 0;
    fclose(f);
    if (buf) buf[n] = 0;
    return buf;
}

char *titles_load(void)
{
    LOCK();
    char *b = read_all();
    UNLOCK();
    return b;
}

bool titles_find(const char *all, const char *day, const char *file, char *out, size_t cap)
{
    out[0] = 0;
    char key[64];
    if (!all || !make_key(day, file, key, sizeof key)) return false;
    size_t kl = strlen(key);
    for (const char *line = all; *line;) {
        const char *nl = strchr(line, '\n');
        size_t ll = nl ? (size_t)(nl - line) : strlen(line);
        if (ll > kl && memcmp(line, key, kl) == 0 && line[kl] == '\t') {
            size_t tl = ll - kl - 1;
            if (tl >= cap) tl = cap - 1;
            memcpy(out, line + kl + 1, tl);
            out[tl] = 0;
            return true;
        }
        line += ll + (nl ? 1 : 0);
    }
    return false;
}

bool titles_set(const char *day, const char *file, const char *title)
{
    char key[64];
    if (!make_key(day, file, key, sizeof key)) return false;
    size_t kl = strlen(key);
    char tmp[128];
    snprintf(tmp, sizeof tmp, "%s.tmp", titles_path);

    LOCK();
    char *all = read_all();
    FILE *f = fopen(tmp, "wb");
    bool ok = f != NULL;
    size_t written = 0;
    if (ok && all) {
        for (const char *line = all; *line;) {
            const char *nl = strchr(line, '\n');
            size_t ll = nl ? (size_t)(nl - line) : strlen(line);
            bool same = ll > kl && memcmp(line, key, kl) == 0 && line[kl] == '\t';
            if (!same && ll > 0) {
                ok = ok && fwrite(line, 1, ll, f) == ll && fputc('\n', f) != EOF;
                written += ll + 1;
            }
            line += ll + (nl ? 1 : 0);
        }
    }
    if (ok && title[0]) {
        size_t add = kl + 1 + strlen(title) + 1;
        ok = written + add <= TITLES_MAX_FILE && fprintf(f, "%s\t%s\n", key, title) > 0;
    }
    if (f && fclose(f) != 0) ok = false;
    if (ok) {
        ok = rename(tmp, titles_path) == 0;     // replaces the old list in one step
    } else {
        remove(tmp);
    }
    UNLOCK();
    free(all);
    return ok;
}
