#ifndef KVG_JSON_H
#define KVG_JSON_H

#define KVG_MAX_DEPS 15

typedef struct {
    char line[8];
    char direction[48];
    char time[16];
} kvg_dep_t;

int kvg_parse_departures(const char *json, kvg_dep_t *out, int max);

#endif
