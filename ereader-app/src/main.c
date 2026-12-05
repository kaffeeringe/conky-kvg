#include <inkview.h>
#include <stdarg.h>

#include "kvg_json.h"

#define CONF_FILE GAMEPATH "/kvg-ereader.conf"
#define DEFAULT_STOP "2387"
#define DEFAULT_NAME "Hauptbahnhof"
#define API_BASE "https://kvg-internetservice-proxy.p.networkteam.com/internetservice/services/passageInfo/stopPassages/stop?stop="

#define DAY_START_H 6
#define DAY_END_H 22
#define REFRESH_MS 60000
#define FETCH_TIMEOUT_S 10

#define FONT_SIZE 26
#define TITLE_SIZE 30
#define MARGIN 20
#define ROW_H 36
#define FIRST_ROW_Y 130

static char stop_id[16] = DEFAULT_STOP;
static char stop_name[64] = DEFAULT_NAME;

static kvg_dep_t deps[KVG_MAX_DEPS];
static int dep_count = 0;
static char last_update[16] = "";

static ifont *font = NULL;
static ifont *font_title = NULL;

static void render(void);

#define DBG_LINES 6
static char dbg_ring[DBG_LINES][80];
static int dbg_n = 0;

static void dbg_log(const char *fmt, ...) {
    char msg[80];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    snprintf(dbg_ring[dbg_n % DBG_LINES], sizeof dbg_ring[0], "%s", msg);
    dbg_n++;
    FILE *f = fopen(FLASHDIR "/kvg-ereader.log", "a");
    if (f) {
        time_t now = time(NULL);
        char ts[32];
        strftime(ts, sizeof ts, "%H:%M:%S", localtime(&now));
        fprintf(f, "[%s] %s\n", ts, msg);
        fclose(f);
    }
}

static int in_active_window(void) {
    time_t now = time(NULL);
    int h = localtime(&now)->tm_hour;
    return h >= DAY_START_H && h < DAY_END_H;
}

static void load_conf(void) {
    FILE *f = fopen(CONF_FILE, "r");
    if (!f)
        return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "STOP=", 5) == 0) {
            line[strcspn(line, "\r\n")] = '\0';
            snprintf(stop_id, sizeof stop_id, "%s", line + 5);
        } else if (strncmp(line, "NAME=", 5) == 0) {
            line[strcspn(line, "\r\n")] = '\0';
            snprintf(stop_name, sizeof stop_name, "%s", line + 5);
        }
    }
    fclose(f);
}

static ifont *open_font_fallback(int size) {
    static const char *candidates[] = { "LiberationMono", "LiberationSans", "Droid Sans", "DejaVu Sans", NULL };
    for (int i = 0; candidates[i]; i++) {
        ifont *f = OpenFont(candidates[i], size, 1);
        if (f)
            return f;
    }
    return OpenFont(DEFAULTFONTM, size, 1);
}

static void fetch_and_update(void) {
    if (!in_active_window())
        return;
    char url[256];
    snprintf(url, sizeof url, API_BASE "%s&mode=departure", stop_id);
    int size = 0;
    dbg_log("fetch start %s", url);
    char *data = QuickDownload(url, &size, FETCH_TIMEOUT_S);
    if (!data) {
        dbg_log("fetch failed (no data)");
        return;
    }
    dbg_log("fetch ok, %d bytes", size);
    dep_count = kvg_parse_departures(data, deps, KVG_MAX_DEPS);
    dbg_log("parsed %d departures", dep_count);
    free(data);
    time_t now = time(NULL);
    strftime(last_update, sizeof last_update, "%H:%M", localtime(&now));
    render();
    FullUpdate();
}

static void on_timer(void) {
    dbg_log("timer fired, active=%d", in_active_window());
    fetch_and_update();
    SetWeakTimer("kvg", on_timer, REFRESH_MS);
}

static void render(void) {
    if (!font || !font_title)
        return;
    int w = ScreenWidth();
    int h = ScreenHeight();
    FillArea(0, 0, w, h, WHITE);

    SetFont(font_title, BLACK);
    DrawString(MARGIN, MARGIN + font_title->height, stop_name);

    char clock[16];
    time_t now = time(NULL);
    strftime(clock, sizeof clock, "%H:%M", localtime(&now));
    SetFont(font, BLACK);
    DrawStringR(w - MARGIN, MARGIN + font->height, clock);

    int y = FIRST_ROW_Y;
    SetFont(font, DGRAY);
    DrawString(MARGIN, y, "Linie");
    DrawString(90, y, "Ziel");
    DrawStringR(w - MARGIN, y, "Abfahrt");
    y += ROW_H;
    DrawLine(MARGIN, y - ROW_H / 2, w - MARGIN, y - ROW_H / 2, LGRAY);

    SetFont(font, BLACK);
    if (dep_count == 0) {
        DrawString(MARGIN, y, in_active_window() ? "Keine Abfahrten / offline" : "Ausserhalb 6-22 Uhr");
    }
    for (int i = 0; i < dep_count; i++) {
        DrawString(MARGIN, y, deps[i].line);
        DrawString(90, y, deps[i].direction);
        DrawStringR(w - MARGIN, y, deps[i].time);
        y += ROW_H;
        if (y > h - MARGIN - font->height)
            break;
    }

    if (last_update[0]) {
        SetFont(font, LGRAY);
        char footer[64];
        snprintf(footer, sizeof footer, "Stand: %s", last_update);
        DrawString(MARGIN, h - MARGIN - 2 * ROW_H, footer);
    }
    SetFont(font, LGRAY);
    for (int i = 0; i < DBG_LINES; i++) {
        int idx = dbg_n - DBG_LINES + i;
        if (idx >= 0)
            DrawString(MARGIN, h - MARGIN - (DBG_LINES - 1 - i) * 18, dbg_ring[idx % DBG_LINES]);
    }
}

static int main_handler(int type, int par1, int par2) {
    (void)par2;
    switch (type) {
    case EVT_INIT:
        dbg_log("EVT_INIT stop=%s name=%s", stop_id, stop_name);
        Message(ICON_INFORMATION, "KVG", "EVT_INIT", 2000);
        load_conf();
        font = open_font_fallback(FONT_SIZE);
        font_title = open_font_fallback(TITLE_SIZE);
        dbg_log("fonts: %p %p", (void *)font, (void *)font_title);
        SetWeakTimer("kvg", on_timer, 1000);
        break;
    case EVT_SHOW:
        dbg_log("EVT_SHOW");
        render();
        break;
    case EVT_KEYPRESS:
        dbg_log("EVT_KEYPRESS %d", par1);
        if (par1 == IV_KEY_BACK || par1 == IV_KEY_POWER)
            CloseApp();
        break;
    case EVT_EXIT:
        dbg_log("EVT_EXIT");
        ClearTimer(on_timer);
        if (font)
            CloseFont(font);
        if (font_title)
            CloseFont(font_title);
        break;
    }
    return 0;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    Message(ICON_INFORMATION, "KVG", "app gestartet (main)", 3000);
    InkViewMain(main_handler);
    return 0;
}
