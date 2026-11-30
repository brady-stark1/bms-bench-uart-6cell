# Six-cell bench dashboard

Run from the repository root with Python 3.10 or newer:

```sh
python3 -m pip install -r laptop/requirements.txt
python3 laptop/run.py --list-ports
python3 laptop/run.py --mode serial --port /dev/cu.usbserial-1110
```

Use your listed USB serial port. Open **http://127.0.0.1:8765**; leave Terminal
running and stop with Ctrl+C. `--http-port 8766` chooses an alternative port.
Serial mode is the default and requires a port; demo is explicit.

## Display behavior

- Six raw-voltage cards: green at/above 3.900 V, flashing red below 3.900 V.
- Strict threshold: 3.899 V triggers; 3.900 V does not. Recovery is immediate
  on the next raw reading. Reduced-motion preference uses solid red.
- N/A is unavailable, never zero. Disconnection, stale cell input (default
  3.5 s), malformed lines and browser connection failure remove the flash.
- The five-report moving average, min/max/median and spread chart use only
  complete ordered reports. Retained metrics are labeled historical during gaps.
- Firmware metadata beginning `# bench ` or `# bridge ` appears in Diagnostics
  and is logged separately. It does not interrupt a voltage report.

All settings are for bench display/monitoring; there is no hardware control.
The UART is receive-only at 115200 8N1, no flow control. Connect the existing
board TX to adapter RX and the common reference; adapter TX/RTS/DTR are unused.
Close other serial monitors before running. Disconnects are retried.

## Test the display without hardware

Replay this labeled synthetic example to see normal, low and recovered values:

```sh
python3 laptop/run.py --mode replay --replay laptop/examples/bench_low_voltage.csv
```

Cell 3 drops to 3.899 V and recovers to exactly 3.900 V. This is recorded
synthetic test data, not a board measurement. A separate relative-deviation
example remains available with `--mode demo`; it rises rather than dropping
below 3.9 V. Demo/replay never open serial and need no external packages.

## Logging and processing

Each session creates a unique folder under `laptop/logs/` with `readings.csv`
(every raw input line; diagnostics have parse_status=diagnostic), `samples.csv`
(complete valid raw/smoothed reports), `events.csv` (legacy relative-deviation
demo events), and `session.json` (mode and configuration snapshot). The red
below-3 V indicator is independent of the legacy relative-deviation events.
UTC timestamps are laptop reception times in live mode, not MCU timestamps.

The parser accepts `cell[1]=3.700 V` through cell 6, signed values and N/A.
Only ordered reports 1..6 feed the averages. Invalid/missing/out-of-order
reports and stale/disconnected input reset averaging and pending demo runs.
Replay files need `timestamp` with UTC offset and `raw_1_v` through `raw_6_v`.
Blank/N/A values are unavailable. Nonfinite values/backward times are rejected.
Previously smoothed columns are ignored; replay recomputes metrics.

```sh
python3 laptop/run.py --mode replay --replay /path/to/samples.csv --speed 5
python3 laptop/run.py --mode demo --headless --speed 100
```

Edit `laptop/config.json` and restart to change averaging, freshness, port or
legacy demo-deviation settings. `--config PATH` selects another file. The GUI's
strict 3.900 V raw-voltage threshold is fixed separately.

## Checks

```sh
python3 -m unittest discover -s laptop/tests -v
node laptop/tests/test_dashboard.cjs
```
