#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kvg_json.h"

/* Minimal extractor for the KVG passageInfo JSON: pulls patternText,
   direction, mixedTime, status, plannedTime and actualTime out of each
   entry of the "actual" array. Not a general JSON parser. */

static const char *find_key(const char *from, const char *to, const char *key) {
    char pat[32];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *p = from;
    while (p < to) {
        const char *hit = strstr(p, pat);
        if (!hit || hit >= to)
            return NULL;
        const char *c = hit + strlen(pat);
        while (c < to && (*c == ' ' || *c == '\t' || *c == '\n' || *c == '\r'))
            c++;
        if (c < to && *c == ':')
            return c + 1;
        p = hit + 1;
    }
    return NULL;
}

static int json_string(const char *from, const char *to, const char *key,
                       char *buf, int bufsize) {
    const char *v = find_key(from, to, key);
    if (!v)
        return 0;
    while (v < to && (*v == ' ' || *v == '\t' || *v == '\n' || *v == '\r'))
        v++;
    if (v >= to || *v != '"')
        return 0;
    v++;
    int n = 0;
    while (v < to && *v != '"' && n < bufsize - 1) {
        if (*v == '\\' && v + 1 < to)
            v++;
        buf[n++] = *v++;
    }
    buf[n] = '\0';
    return n > 0;
}

static void format_time(const char *mixed, const char *status,
                        const char *planned, const char *actual, char *out, int outsize) {
    if (strcmp(status, "PLANNED") == 0 && planned[0]) {
        snprintf(out, outsize, "%s", planned);
        return;
    }
    if (actual[0] && strcmp(actual, planned) != 0) {
        snprintf(out, outsize, "%s", actual);
        return;
    }
    const char *unit = strstr(mixed, "%UNIT_MIN%");
    if (unit) {
        int min = atoi(mixed);
        if (min <= 0)
            snprintf(out, outsize, "sofort");
        else
            snprintf(out, outsize, "%dmin", min);
    } else if (mixed[0]) {
        snprintf(out, outsize, "%s", mixed);
    } else {
        out[0] = '\0';
    }
}

int kvg_parse_departures(const char *json, kvg_dep_t *out, int max) {
    const char *actual = strstr(json, "\"actual\"");
    if (!actual)
        return 0;
    const char *arr = strchr(actual, '[');
    if (!arr)
        return 0;
    const char *end = json + strlen(json);
    int n = 0;
    const char *p = arr;
    while (n < max) {
        const char *pt = strstr(p, "\"patternText\"");
        if (!pt)
            break;
        const char *next = strstr(pt + 1, "\"patternText\"");
        const char *objend = next ? next : end;

        kvg_dep_t d;
        memset(&d, 0, sizeof d);
        char mixed[32] = "", status[16] = "", planned[16] = "", actualt[16] = "";
        json_string(pt, objend, "patternText", d.line, sizeof d.line);
        json_string(pt, objend, "direction", d.direction, sizeof d.direction);
        json_string(pt, objend, "mixedTime", mixed, sizeof mixed);
        json_string(pt, objend, "status", status, sizeof status);
        json_string(pt, objend, "plannedTime", planned, sizeof planned);
        json_string(pt, objend, "actualTime", actualt, sizeof actualt);
        format_time(mixed, status, planned, actualt, d.time, sizeof d.time);

        out[n++] = d;
        if (!next)
            break;
        p = next;
    }
    return n;
}
