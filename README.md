# Six-cell UART bench voltage monitor

Members: Aagam Jain, Brady Stark

Standalone STM32F405RG voltage reader for one BQ79600 bridge and one BQ79616
measurement board, with **six active differential voltage channels**. This is
for powered resistor-ladder bench measurements. It does not run vehicle CAN,
SOC, current/temperature acquisition, cell balancing, or charge/discharge
control. The existing unused motherboard control outputs remain deasserted.

## Firmware and comparison with the 12-cell project

The wake, auto-address, ACTIVE_CELL configuration, continuous 26 Hz filtered
conversion, CRC validation, and descending register decoding follow the
12-cell project's implementation, with ACTIVE_CELL = 0 and an 18-byte
VCELL6..VCELL1 response. The ready/command/response sequencer is adapted from
its `bq79600_reader`, including 5 ms ready/transfer deadlines and communication
clear on failure. Bench transfers use bounded full-duplex polling rather than
FreeRTOS/DMA. Acquisition repeats with a 20 ms pause; UART reports the latest
result about once a second at **115200 8N1** on USART1 / PA9 (J5 TX).

A failed read produces N/A, retries startup after a second, and reports its
startup status, failing step, verified devices, sample/error counters and
reader error. Failed startup also probes bridge communication registers.
These diagnostic lines start with `# bench ` or `# bridge `; the laptop logs
and displays them without invalidating the six-cell report. Startup code was
already largely shared between the projects: this update does not establish
that the original N/A hardware symptom is fixed. The new diagnostics identify
which step to investigate during a physical test.

## Build and load

Import this directory as an existing project in STM32CubeIDE. The project name
is `bms_fsae`, also used by the 12-cell version: check **Properties → Resource →
Location** to ensure you are building this six-cell directory. If the other
project has that name, use a separate IDE workspace for this project.

Build Debug, then Debug As → STM32 C/C++ Application. Choose
`Debug/bms_fsae.elf` and Resume if stopped at main(). Rebuild after source changes.
This update has not been flashed to the connected board.

Alternatively, build from Terminal with the bundled IDE Arm toolchain:

```sh
python3 tools/build.py --configuration Debug --toolchain-bin /path/to/arm/tools/bin
```

The script outputs ELF/BIN/HEX and hashes in `.build/Debug/` (or Release).

## Open the GUI with real readings

Stop any old dashboard with Ctrl+C, then:

```sh
cd /Users/bradystark/Downloads/bms-bench-uart-6cell-main
python3 -m pip install -r laptop/requirements.txt
python3 laptop/run.py --list-ports
python3 laptop/run.py --mode serial --port /dev/cu.usbserial-1110
```

Use the USB serial port actually listed on your Mac. Close other serial monitors
using that port. Open **http://127.0.0.1:8765** and refresh the page after an
update. Keep Terminal running. Serial mode is now the default; demo input is
only generated when explicitly selected.

Each cell card shows its latest **raw voltage**. Below **3.900 V** it flashes
red with a LOW label; exactly 3.900 V does not trigger. The flash clears on the
next reading at or above 3.900 V. Smoothing does not delay the indication.
Missing/disconnected/stale data is gray and unavailable. Browser connection
failure removes the flashing indication. Reduced-motion settings show solid
red instead. This indication is a bench display setting, not a hardware action.

The table retains raw/smoothed voltages and median deviation; the metrics/chart
use complete accepted reports. Check the firmware diagnostics panel if values
remain N/A. CSV files are under `laptop/logs/`. See [laptop/README.md](laptop/README.md)
for replay, logging and tests.

## Verification

```sh
python3 tools/test-host.py
python3 -m unittest discover -s laptop/tests -v
node laptop/tests/test_dashboard.cjs
```

The C tests cover protocol/CRC, six-cell decoding/order, reader sequencing,
timeouts/transfer failures and N/A formatting. Python and JavaScript tests
cover threshold boundaries, unsmoothed response, recovery, unavailable/stale
readings, serial transport and diagnostics. A physical bench check is still
needed to confirm measurements on the board.
