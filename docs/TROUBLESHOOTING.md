# 🩺 Troubleshooting & reference

[← back to the main README](../README.md) · [RA4](README_RA4.md) · [RA6](README_RA6.md) · [RA8](README_RA8.md)

## 🚦 Error codes

Before test_ns starts, test_s checks the setup. If a check fails you get
🟥 red pages (the problem) and ⬛ black pages (the fix) in a loop, and the
error LED blinks the code *N* times, pause, repeat.

| 🔴 Blinks | Screen | What it means | 🔧 Fix |
|:-:|---|---|---|
| 1 | **PARTITION NOT ALIGNED** | A size is not a multiple of the IDAU granule | Use the values on screen, Save, rebuild |
| 2 | **NS START IS SECURE** | Boundary matches, but SAU/IDAU still call the NS start Secure | Update the RA core, re-apply the setup, rebuild both |
| 3 | **BOUNDARY != BUILD** | The chip's boundary ≠ the NECTO partition. Shows build vs. chip and the rfp-cli strings `NEED` / `HAVE` | Program the `NEED` value ([commands](#commands-by-hand)) (FIX A), or on RA4/RA6 set NECTO to the chip values on screen (FIX B) |
| 3 | **CHIP IS ALL SECURE** | No Non-secure memory at all (new or erased chip) | Program the boundary once ([commands](#commands-by-hand)) |
| 4 | **NS IMAGE NOT FLASHED** | Nothing at the Non-secure start address | NECTO: make `test_ns` the active target and flash it (sector erase) |
| 5 | **TRUSTZONE VIOLATION** | Unexpected fault, with a decoded hint (INVEP, AUVIOL, bad NS vector…) | Rebuild + flash both, power-cycle |
| 6 | summary: `ONE OR MORE: FAIL` | 🚨 An attack **read or changed** Secure data | A real TrustZone failure: report it |
| 7 | summary: `MAP CHECKS: REVIEW` | A memory-map check failed, nothing leaked | See `tz_demo_log` |
| 8 | **NS STARTUP HUNG** | test_ns did not reach its first gateway within 3 s | NS start-up touches Secure clocks: core issue |

💚 **Solid status LED** at the end = everything passed.

---

### 🛑 Build stops with "The TrustZone partition leaves no room for test_ns"

Code Flash Secure (or SRAM Secure) is set to the **whole** memory, typically a
partition carried over from a bigger MCU (RA8M1's 1024 KB on a 1 MB RA8E1).
NECTO would still place test_ns at the Non-secure alias of the *Secure image*,
and J-Link fails on it with *"Timeout while calculating CRC, RAMCode did not
respond in time"*. Set Code Flash Secure to about half the flash (incl. 32 KB
NSC), Save, re-apply the setup, rebuild.

---

## 🧭 Golden rules

1. 🔁 Changed the partition? **Save → re-apply setup → rebuild BOTH → flash BOTH**
   (→ RA4/RA6: program the boundary in boot mode).
2. 🔍 Not sure what the chip has? Look at the demo's **BOUNDARY** page (`HAVE` line), or
   read it with J-Link Commander (below). Both are read-only.
3. 🧹 Never use **chip erase** for test_ns alone: it removes test_s too, and on
   RA4/RA6 it may reset the boundary *(suspected, not verified)*.

---

## Commands by hand

### 🔍 Read the chip's boundary (read-only)

```text
JLinkExe -device R7FA6M4AF -if SWD -speed 4000 -autoconnect 1
J-Link> mem32 400E0018 5      # RA4/RA6: CFSAMONA CFSAMONB DFSAMON SSAMONA SSAMONB
J-Link> mem32 40204030 2      # RA8:     CFSAMONA DFSAMON
J-Link> qc
```

The values are byte counts. EK-RA6M4 with `512,32,4,128,0` reads
`00088000 00080000 00001000 00020000 00020000`:

| Register | Value | Meaning |
|---|---|---|
| CFSAMONA | `00088000` | Code Secure **incl.** NSC = 544 KB |
| CFSAMONB | `00080000` | NSC starts at 512 KB → NSC = 32 KB |
| DFSAMON | `00001000` | Data Flash Secure = 4 KB |
| SSAMONA / SSAMONB | `00020000` | SRAM Secure = 128 KB, no SRAM NSC |

🟥 `00FF8000 00FFFC00 0000FC00 001FE000 001FFC00` = **all Secure** (new / erased chip).

### ✍️ Program the boundary

Use the `NEED` value from the demo screen, or the value in your family guide.

```bash
# 🟧 RA8: over SWD, no jumper (NECTO does the same when 'rfp-cli path' is set)
rfp-cli -d RA -t jlink -if swd  -fo boundary 1024,32,2,0,0  -p

# 🟦🟪 RA4 / RA6: BOOT MODE only. Unplug, fit the boot (MD) jumper, plug in, then:
rfp-cli -d RA -t jlink -if uart -fo boundary 512,32,4,128,0 -p
#   ...unplug, remove the jumper, plug in again.
# Alternative: the MCU's own USB port in boot mode
rfp-cli -d RA -port /dev/ttyACM0 -fo boundary 512,32,4,128,0 -p
```

> [!TIP]
> **RA4E2, RA4T1, RA6E2, RA6T3** have no DLM: rfp-cli reports *"This device
> does not support Flash options"* even in boot mode. That is expected. Their
> boundary is written by test_s at every boot, so there is nothing to program.

> [!NOTE]
> The slot order is `<Code Secure>,<Code NSC>,<Data Secure>,<SRAM Secure>,<SRAM NSC>` in KB.
> **RA4/RA6** count Code/SRAM Secure *without* NSC. **RA8** counts Code Secure *with* NSC
> and ignores the NSC and SRAM slots (they read back as 0): the SAU provides NSC,
> and SRAM is set at run time.

### ⚡ Flash both programs without NECTO

```bash
cd build-<configuration>
arm-none-eabi-objcopy -O ihex test_s  test_s.hex
arm-none-eabi-objcopy -O ihex test_ns test_ns.hex
JLinkExe -device R7FA6M4AF -if SWD -speed 4000 -autoconnect 1
J-Link> r
J-Link> h
J-Link> loadfile test_s.hex
J-Link> loadfile test_ns.hex
J-Link> r
J-Link> g
J-Link> qc
```

J-Link Commander does not like spaces in paths (`build-My Configuration 1`):
copy the two `.hex` files somewhere without spaces first. The J-Link device
name is in `.meproject/config.json` → `prog.mcu_name`.

### 🩹 Make NECTO skip its rfp-cli step (RA4/RA6)

NECTO runs `rfp-cli … -if swd` before every flash. RA4/RA6 reject that, and
then **nothing** is flashed. Once the boundary is on the chip, close the
project and add two equal values in `.meproject/config.json`:

```jsonc
"target": { "mcu": { "trustzone": {
    "partition_hash":      "manual",
    "last_partition_hash": "manual",
    ...
```

NECTO now treats the chip as already partitioned. Remove both keys whenever
you change the partition.

---

## 🖥️ Without a display

* 💓 Status LED (LED1 / LED_1) toggles on every step.
* 💚 Solid = all passed. 🔴 Error LED (LED2, or LED1 on one-LED boards) blinks the code.
* 🐞 In the NECTO watch window: `tz_demo_status` (stage, error code, test
  counters, fault status/address) and `tz_demo_log` (the last 24 screen lines).

---

## 🎛️ CMake options

| Option | Default | |
|---|:-:|---|
| `TZ_DEMO_AUTO_ADVANCE` | ON | OFF = the board button advances screens |
| `TZ_DEMO_EXPLAIN` | ON | OFF = skip the beginner screens |
| `TZ_DEMO_NO_DISPLAY` | OFF | ON = headless even with mikroBUS |
| `TZ_DEMO_NEXT_PIN` / `TZ_DEMO_WAIT_LED_PIN` | auto | override the `board.h` button / LED |

---

## 🧱 Known NECTO / core gaps (2026-11-19)

| | Gap | Effect on the demo | Workaround |
|:-:|---|---|---|
| 🟥 | NECTO flashes only the active target of a TrustZone project | test_ns missing (error 4) | flash `test_ns` as the active target, or [by hand](#commands-by-hand) |
| 🟥 | NECTO runs rfp-cli over **SWD** on RA4/RA6, with Secure+NSC in slot 1 | RA4/RA6 flashing from NECTO fails | boundary in boot mode + [skip NECTO's rfp step](#commands-by-hand) |
| 🟧 | Only the RA8M1 core sets up TrustZone at boot | none: test_s does it (`CORE TZ INIT: BY DEMO`) | – |
| 🟧 | RA8 "2nd generation" (RA8P1 / RA8D2 / RA8M2 / RA8T2, `R7KA8…`): no TrustZone support in core_packages or NECTO yet (MRAM, 4 SRAM banks, 3-slot rfp boundary) | not supported | see [RA8 guide](README_RA8.md) |
