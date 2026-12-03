# 🟧 RA8 family: TrustZone guide

[← back to the main README](../README.md) · [RA4](README_RA4.md) · [RA6](README_RA6.md) · [Troubleshooting](TROUBLESHOOTING.md)

## 🧬 What RA8 TrustZone can do

RA8 is the most capable family: a faster core, a full SAU, a Non-secure alias
for every memory, and boundaries that are partly set **at run time**.

| | RA8 |
|---|---|
| 🧠 CPU | Arm **Cortex-M85** (Armv8.1-M, Helium) with the Security Extension |
| 🛡️ Who decides Secure / Non-secure | **IDAU + SAU (8 regions)**. test_s programs the SAU at boot |
| 📍 Non-secure address | Secure address **+ 0x1000_0000** (e.g. flash `0x0210_0000` → `0x1210_0000`) |
| 💾 Code / Data Flash boundary | option settings, written by `rfp-cli` **over SWD**: no jumper ✨ |
| 🪞 Flash above the boundary | exists **only** at its Non-secure alias (`0x12…`); the Secure address faults |
| ⚡ SRAM boundary | **registers** (`SRAMSABAR0/1`), written by test_s at every boot |
| 💤 Standby SRAM boundary | register `STBRAMSABAR` (RA8D1 / RA8M1 / RA8T1 only) |
| 🚪 NSC window | SAU region 0, at the top of Secure flash (32 KB) |
| 🗺️ Regions in the demo | **Code Flash · Data Flash · SRAM0 · SRAM1 · Standby SRAM** (up to 5) |
| 📏 Granules | Code Flash 32 KB · Data Flash 1 KB · SRAM 8 KB |

### 🗺️ Default partition of each test board

🟩 Secure · 🟨 Non-secure callable (gateways) · 🟥 Non-secure. These are the MCU's `default_partition` (core_packages def): enter them in NECTO **MCU Settings → TrustZone**. Click a board to unfold it.

<details open>
<summary>🟧 ✅ <b>EK-RA8D1</b> · RA8D1 · R7FA8D1BHECBD · rfp-cli <code>1024,32,2,0,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 992 KB   NSC 32 KB   NS 992 KB
Data Flash    🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 2 KB     NSC –       NS 10 KB
SRAM0         🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩  S 384 KB   NSC –       NS –
SRAM1         🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S –        NSC –       NS 512 KB
Standby SRAM  🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩  S 1 KB     NSC –       NS –
```

</details>

<details>
<summary>🟧 ✅ <b>FPB-RA8E1</b> · RA8E1 · R7FA8E1AFDCFB · rfp-cli <code>512,32,2,0,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 480 KB   NSC 32 KB   NS 512 KB
Data Flash    🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 2 KB     NSC –       NS 10 KB
SRAM1         🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 256 KB   NSC –       NS 256 KB
```

</details>

<details>
<summary>🟧 🟡 <b>EK-RA8E2</b> · RA8E2 · R7FA8E2AFDCBD · rfp-cli <code>512,32,2,0,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 480 KB   NSC 32 KB   NS 512 KB
Data Flash    🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 2 KB     NSC –       NS 10 KB
SRAM0         🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩  S 128 KB   NSC –       NS –
SRAM1         🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 128 KB   NSC –       NS 384 KB
```

</details>

<details>
<summary>🟧 ✅ <b>EK-RA8M1</b> · RA8M1 · R7FA8M1AHECBD · rfp-cli <code>1024,32,2,0,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 992 KB   NSC 32 KB   NS 992 KB
Data Flash    🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 2 KB     NSC –       NS 10 KB
SRAM0         🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩  S 384 KB   NSC –       NS –
SRAM1         🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S –        NSC –       NS 512 KB
Standby SRAM  🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩  S 1 KB     NSC –       NS –
```

</details>

<details>
<summary>🟧 ✅ <b>MCB-RA8T1</b> · RA8T1 · R7FA8T1AHECBD · rfp-cli <code>1024,32,2,0,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 992 KB   NSC 32 KB   NS 992 KB
Data Flash    🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 2 KB     NSC –       NS 10 KB
SRAM0         🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩  S 384 KB   NSC –       NS –
SRAM1         🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S –        NSC –       NS 512 KB
Standby SRAM  🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩  S 1 KB     NSC –       NS –
```

</details>

rfp-cli: `-fo boundary 1024,32,2,0,0`. On RA8 the first slot **includes** NSC.
The chip **ignores the NSC and SRAM slots** and reads them back as 0
(`1024,0,2,0,0`). NSC comes from the SAU, and SRAM is set at run time.

---

## 🧪 Test boards: one per group

| Group | Board | MCU | Flash / SRAM / Data | 📐 Recommended rfp boundary | 🖥️ Display | Status |
|---|---|---|---|---|---|:-:|
| RA8D1 | **EK-RA8D1** | R7FA8D1BHECBD | 2 MB / 896 KB / 12 KB | `1024,32,2,0,0` | mikroBUS | ✅ |
| RA8E1 | **FPB-RA8E1** | R7FA8E1AFDCFB | 1 MB / 512 KB / 12 KB | `512,32,2,0,0` | Arduino UNO Click Shield | ✅ |
| RA8E2 | **EK-RA8E2** | R7FA8E2AFDCBD | 1 MB / 640 KB / 12 KB | `512,32,2,0,0` | mikroBUS | 🟡 |
| RA8M1 | **EK-RA8M1** | R7FA8M1AHECBD | 2 MB / 896 KB / 12 KB | `1024,32,2,0,0` | mikroBUS | ✅ |
| RA8T1 | **MCB-RA8T1** | R7FA8T1AHECBD | 2 MB / 896 KB / 12 KB | `1024,32,2,0,0` | 💡 headless (LEDs) | ✅ |

✅ tested on the board · 🟡 builds, not yet run end to end on the board

✅ **EK-RA8D1, FPB-RA8E1, EK-RA8M1, MCB-RA8T1** were tested on the board
(2026-11-19, current sources). EK-RA8M1 run: 5/5 memory-map checks and 5/5
attacks blocked, `ALL REGIONS: PASS`. 🟡 **EK-RA8E2** builds but has not been
run on a board yet.

> [!NOTE]
> **🆕 RA8E1 / RA8E2** got TrustZone support in `core_packages` on 2026-11-19:
> MCU def `trustzone` block (incl. `default_partition` = `512,32,2,0,0`),
> TrustZone linker scripts (gcc + clang) and a `mcu.h` fix for Non-secure builds.
> FPB-RA8E1 is tested on the board; EK-RA8E2 is not yet.

> [!WARNING]
> **RA8 2nd generation** (RA8P1 · RA8D2 · RA8M2 · RA8T2, part numbers `R7KA8…`)
> has TrustZone in silicon but is **not supported** yet. These parts use
> **MRAM** instead of code flash, a SiP-flash monitor (`SFSAMON`) instead of
> Data Flash, **four** SRAM boundary registers, and rfp-cli's 3-slot boundary
> format. NECTO's TrustZone tab and partition step need support for that first.

### 🧩 How the RA8 parts differ inside

| | RA8D1 · RA8M1 · RA8T1 | RA8E2 | RA8E1 |
|---|---|---|---|
| SRAM start | `0x2200_0000` | `0x2204_0000` | `0x2206_0000` |
| SRAM0 bank (`SRAMSABAR0`) | 384 KB | 128 KB (upper part) | ❌ none |
| SRAM1 bank (`SRAMSABAR1`) | 512 KB | 512 KB | 512 KB |
| Standby SRAM (`STBRAMSABAR`) | ✅ 1 KB | ❌ | ❌ |
| Regions in the demo | 5 | 4 | 3 |

The demo takes the SRAM start from the NECTO partition and checks for
`STBRAMSABAR` in the MCU def, so regions that don't exist are skipped.

---

## ⚡ Step by step

1. **NECTO → MCU Settings → TrustZone** → values from the table → **Save** → **Build**.
2. **NECTO → J-Link options → rfp-cli path**: point it to `rfp-cli`. From now
   on NECTO writes the Code/Data Flash boundary **over SWD** before flashing:
   no jumper ✨. (By hand: `rfp-cli -d RA -t jlink -if swd -fo boundary 1024,32,2,0,0 -p`.)
3. **Flash** `test_s`, then switch the active target to `test_ns` and flash it
   (**sector erase**). NECTO currently flashes only the active target.
4. ✅ Boot screen: `CHIP BOUNDARY: MATCH` and `CORE TZ INIT: YES` / `BY DEMO`. 🎉

## 🔎 RA8-specific details

* 🛡️ **SAU set-up by test_s** (skipped if the core already did it; the boot
  screen shows `CORE TZ INIT: YES` or `BY DEMO`):

  | SAU region | Range | Meaning |
  |:-:|---|---|
  | 0 | top 32 KB of Secure flash | 🟨 NSC: the gateways |
  | 1 | `0x1000_0000 – 0x1FFF_FFFF` | 🟥 NS code aliases |
  | 2 | `0x3000_0000 – 0x3FFF_FFFF` | 🟥 NS SRAM / Data Flash aliases |
  | 3 | `0x5000_0000 – 0xDFFF_FFFF` | 🟥 NS peripherals / external memory |
  | 4 | top of Secure SRAM (optional) | 🟨 SRAM NSC, if configured |

* 🎯 Thanks to the alias, the attacks on RA8 run **live**: test_ns really
  issues the access to `0x3xxx_xxxx` / `0x1xxx_xxxx` and the hardware answers
  with a SecureFault or BusFault. The screen shows which one (`SECUREFAULT:
  CAUGHT`), and test_s repairs test_ns's stack so it carries on.
* 🎛️ **MCB-RA8T1** is headless: 💚 solid LED = pass, 🔴 N blinks = error N.
