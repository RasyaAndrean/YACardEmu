# Configuration reference

ArcadeCardEmu is configured via a single TOML file, `config/arcadecardemu.toml` by
default (override with `--config <path>`). On first run a commented default is written
automatically.

Every field is validated at startup. Invalid values do **not** silently fall back to a
default — they are reported with the full list of accepted values, and **all** problems
are reported in one pass so you can fix them together.

---

## `[general]`

| Key | Type | Default | Valid values | Notes |
|---|---|---|---|---|
| `port` | integer | `8080` | 1–65535 | Web UI / REST API port *(Phase 3)*. |
| `log_level` | string | `"info"` | `trace`, `debug`, `info`, `warn`, `error`, `critical`, `off` | Minimum level emitted. |
| `log_json` | bool | `false` | — | Emit one JSON object per log line (for monitoring pipelines). |
| `log_dir` | string | `"logs"` | any path | Daily-rotated log files are written here. Falls back to console-only if not writable. |

## `[hardware]`

| Key | Type | Default | Valid values | Notes |
|---|---|---|---|---|
| `reader_model` | string | `"auto"` | `auto`, `sanwa_crp1231br10`, `sanwa_crp1231lrnab`, `sanwa_crs31r10hs3`, `saxa_hw210`, `generic`, `virtual` | `auto` detects from the port *(Phase 2)*; `virtual` forces software emulation. |
| `serial_port` | string | `"auto"` | `auto`, `COM3`, `/dev/ttyUSB0`, … | `auto` scans available ports *(Phase 2)*. |
| `baud_rate` | integer | `0` | `0` or positive | `0` derives the rate from `reader_model`. |
| `parity` | string | `"auto"` | `auto`, `none`, `even`, `odd` | `auto` derives from `reader_model`. |
| `stop_bits` | integer | `1` | `1`, `2` | |
| `data_bits` | integer | `8` | `7`, `8` | |

### Known reader defaults *(applied in Phase 2)*

| Model | Baud | Parity | Used by |
|---|---|---|---|
| `sanwa_crp1231br10` | 9600 | even | SEGA NAOMI / Triforce / Hikaru |
| `sanwa_crp1231lrnab` | 9600 | none | Wangan MT 1-2, Mario Kart GP 1-2, iDOLM@STER |
| `sanwa_crs31r10hs3` | 38400 | even | Wangan MT 3 / 3DX / 3DX+ |
| `saxa_hw210` | TBD | TBD | (community-researched) |

## `[storage]`

| Key | Type | Default | Valid values | Notes |
|---|---|---|---|---|
| `cards_directory` | string | `"cards"` | non-empty path | Where card data lives. |
| `images_directory` | string | `"images"` | any path | Card artwork. |
| `backend` | string | `"filesystem"` | `filesystem`, `sqlite` | `sqlite` enables the database backend *(Phase 2)*. |

## `[virtual]`

| Key | Type | Default | Valid values | Notes |
|---|---|---|---|---|
| `enabled` | bool | `false` | — | Force Virtual Mode even if hardware is present. |
| `virtual_port_pair` | string | `"auto"` | `auto`, `"COM10,COM11"`, `"/tmp/ttyV0,/tmp/ttyV1"` | Virtual serial pair (com0com / socat) *(Phase 2)*. |
| `seed_demo_cards` | bool | `true` | — | Create demo cards on first run. |

---

## Example

```toml
[general]
port      = 8080
log_level = "info"

[hardware]
reader_model = "sanwa_crs31r10hs3"   # Wangan MT 3
serial_port  = "COM3"

[storage]
backend = "filesystem"

[virtual]
enabled = false
```

## Error codes

When config is wrong you'll see one of:

| Code | Meaning |
|---|---|
| `ERR_CONFIG_FILE_NOT_FOUND` | No file found — a default was written (not fatal). |
| `ERR_CONFIG_PARSE_ERROR` | The file is not valid TOML (line/column reported). |
| `ERR_CONFIG_VALIDATION_ERROR` | One or more fields have invalid values (all listed). |
| `ERR_CONFIG_WRITE_ERROR` | Could not write the default config (check permissions). |
