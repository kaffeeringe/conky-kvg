# ereader-app – KVG-Abfahrten nativ auf dem PocketBook

Native inkview-App (`kvg-ereader.app`) für PocketBook-eReader (getestet mit SDK_481 / Touch 622, 600x800). Die App fragt per WLAN direkt die KVG-API ab und zeichnet die Abfahrten im DFI-Look auf das eInk-Display. **Aktiv zwischen 6:00 und 22:00 Uhr**, dazwischen 60-s-Timer im Leerlauf. Außerhalb des Zeitfensters wird nicht aktualisiert.

## Build

Voraussetzung: PocketBook-Cross-Toolchain (`arm-obreey-linux-gnueabi-gcc`) und SDK-Sysroot, z. B. aus [blchinezu/pocketbook-sdk](https://github.com/blchinezu/pocketbook-sdk) (`SDK_481/arm-obreey-linux-gnueabi/sysroot/usr/local`).

```bash
cd ereader-app
make                                    # baut kvg-ereader.app
make install DEST=/run/media/$USER/PB622   # Reader per USB mounten, dann kopieren
```

Auf dem Reader liegt die App danach unter `applications/kvg-ereader.app` und erscheint im Anwendungsmenü.

## Konfiguration

Haltestelle über `applications/kvg-ereader.conf` auf dem Reader (Default: Hbf `2387`):

```
STOP=3001
NAME=Hbf/Kaistraße
```

## Technik

- `src/main.c` – inkview-Eventloop (`InkViewMain`): `EVT_INIT` lädt Config/Fonts und startet den Timer, `EVT_SHOW` zeichnet, `EVT_KEYPRESS` (Zurück/Power) beendet. Abruf per `QuickDownload()` (libinkview), Neuzeichnen per `render()` + `FullUpdate()`.
- `src/kvg_json.c` – minimaler Extractor für `actual[]` (`patternText`, `direction`, `mixedTime` inkl. `%UNIT_MIN%`/`sofort`, `status=PLANNED` → Soll-Uhrzeit, Verspätung über `actualTime`).
- Zeitfenster und Intervall oben in `src/main.c` (`DAY_START_H`, `DAY_END_H`, `REFRESH_MS`).

## Hinweise

- WLAN muss auf dem Reader eingerichtet sein; die App nutzt die bestehende Verbindung (`QuickDownload` über die Firmware-Netzwerkschicht).
- eInk-Refresh: alle 60 s ein `FullUpdate` – stromsparend und flackerarm genug für eine Anzeige.
- Build auf dem Host schlägt fehl (ARM-only) – Syntax-Check siehe `make -n` bzw. Host-Test des Parsers in `src/kvg_json.c`.
