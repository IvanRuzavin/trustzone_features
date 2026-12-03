# 🟪 RA6 family: TrustZone guide

[← back to the main README](../README.md) · [RA4](README_RA4.md) · [RA8](README_RA8.md) · [Troubleshooting](TROUBLESHOOTING.md)

## 🧬 What RA6 TrustZone can do

RA6 uses **the same TrustZone architecture as RA4**, at higher speed and with
more memory. Everything in the RA4 guide applies; the differences are sizes
and boards.

| | RA6 |
|---|---|
| 🧠 CPU | Arm **Cortex-M33** with the Security Extension |
| 🛡️ Who decides Secure / Non-secure | **IDAU only**. SAU has 0 regions; `ALLNS = 1` |
| 📍 Non-secure address | the **same** address as Secure (no alias) |
| 💾 Where the boundary lives | **option settings** in the chip: Code Flash, Data Flash, SRAM. ⚡ **RA6E2 / RA6T3**: no DLM, **registers written by test_s at every boot** |
| ✍️ How it is written | `rfp-cli` in **serial boot mode** only (not over SWD). ⚡ RA6E2 / RA6T3: nothing to write, the demo does it |
| 🗺️ Regions in the demo | **Code Flash · Data Flash · SRAM** (3) |
| 📏 Granules | Code Flash 32 KB · NSC 1 KB · Data Flash 1 KB · SRAM 8 KB |
| 🔢 MCUs | 99 TrustZone parts in 6 groups |
| ➕ Extra on bigger parts | OSPI / QSPI windows, up to 2 MB flash / 512 KB SRAM (RA6M5) |

### 🗺️ Default partition of each test board

🟩 Secure · 🟨 Non-secure callable (gateways) · 🟥 Non-secure. These are the MCU's `default_partition` (core_packages def): enter them in NECTO **MCU Settings → TrustZone**. Click a board to unfold it.

<details open>
<summary>🟪 ✅ <b>FPB-RA6E1</b> · RA6E1 · R7FA6E10F2CFP · rfp-cli <code>512,32,4,128,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 512 KB   NSC 32 KB   NS 480 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 4 KB     NSC –       NS 4 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 128 KB   NSC –       NS 128 KB
```

</details>

<details>
<summary>🟪 ✅ <b>EK-RA6E2</b> · RA6E2 · R7FA6E2BB3CFM · rfp-cli <code>128,32,2,16,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟨🟥🟥🟥🟥🟥🟥🟥🟥  S 128 KB   NSC 32 KB   NS 96 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 2 KB     NSC –       NS 2 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 16 KB    NSC –       NS 24 KB
```

</details>

<details>
<summary>🟪 ✅ <b>EK-RA6M4</b> · RA6M4 · R7FA6M4AF3CFB · rfp-cli <code>512,32,4,128,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 512 KB   NSC 32 KB   NS 480 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 4 KB     NSC –       NS 4 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 128 KB   NSC –       NS 128 KB
```

</details>

<details>
<summary>🟪 🟡 <b>EK-RA6M5</b> · RA6M5 · R7FA6M5BH3CFC · rfp-cli <code>1024,32,4,256,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 1024 KB  NSC 32 KB   NS 992 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 4 KB     NSC –       NS 4 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 256 KB   NSC –       NS 256 KB
```

</details>

<details>
<summary>🟪 ✅ <b>MCB-RA6T2</b> · RA6T2 · R7FA6T2BD3CFP · rfp-cli <code>256,32,8,32,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 256 KB   NSC 32 KB   NS 224 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 8 KB     NSC –       NS 8 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 32 KB    NSC –       NS 32 KB
```

</details>

<details>
<summary>🟪 ✅ <b>FPB-RA6T3</b> · RA6T3 · R7FA6T3BB3CFM · rfp-cli <code>128,32,2,16,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟨🟥🟥🟥🟥🟥🟥🟥🟥  S 128 KB   NSC 32 KB   NS 96 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 2 KB     NSC –       NS 2 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 16 KB    NSC –       NS 24 KB
```

</details>

NECTO: *Code Secure 544 KB, of which NSC 32 KB · Data Secure 4 KB · SRAM Secure 128 KB*
→ rfp-cli `-fo boundary 512,32,4,128,0`.

---

## 🧪 Test boards: one per group

| Group | Board | MCU | Flash / SRAM / Data | 📐 Recommended rfp boundary | 🖥️ Display | Status |
|---|---|---|---|---|---|:-:|
| RA6E1 | **FPB-RA6E1** | R7FA6E10F2CFP | 1 MB / 256 KB / 8 KB | `512,32,4,128,0` | Arduino UNO Click Shield | ✅ |
| RA6E2 | **EK-RA6E2** | R7FA6E2BB3CFM | 256 KB / 40 KB / 4 KB | `128,32,2,16,0` | mikroBUS | ✅ |
| RA6M4 | **EK-RA6M4** | R7FA6M4AF3CFB | 1 MB / 256 KB / 8 KB | `512,32,4,128,0` | mikroBUS | ✅ |
| RA6M5 | **EK-RA6M5** | R7FA6M5BH3CFC | 2 MB / 512 KB / 8 KB | `1024,32,4,256,0` | mikroBUS | 🟡 |
| RA6T2 | **MCB-RA6T2** | R7FA6T2BD3CFP | 512 KB / 64 KB / 16 KB | `256,32,8,32,0` | 💡 headless (LEDs) | ✅ |
| RA6T3 | **FPB-RA6T3** | R7FA6T3BB3CFM | 256 KB / 40 KB / 4 KB | `128,32,2,16,0` | Arduino UNO Click Shield | ✅ |

✅ tested on the board · 🟡 builds, not yet run end to end on the board

✅ **FPB-RA6E1, EK-RA6E2, EK-RA6M4, MCB-RA6T2, FPB-RA6T3** tested on the board (2026-11-19).
EK-RA6E2 and FPB-RA6T3 need no boot mode: their boundary is written at boot.

---

## ⚡ Step by step

Same as [RA4](README_RA4.md#-step-by-step):

1. **NECTO → MCU Settings → TrustZone** → values from the table → **Save** → **Build**.
2. 🔧 Boot jumper on → `rfp-cli -d RA -t jlink -if uart -fo boundary 512,32,4,128,0 -p`
   (your board's value) → 🔧 jumper off → power-cycle. **Once per board.**
3. Let NECTO skip its rfp step ([how](TROUBLESHOOTING.md#commands-by-hand)).

   ⚡ **RA6E2 and RA6T3: skip steps 2 and 3**. No DLM, so test_s writes the
   boundary at every boot (same as the ✅ tested EK-RA4E2).
4. Flash `test_s`, then `test_ns` (sector erase) → watch the display.

> [!WARNING]
> **EK-RA6M4 that "doesn't want to work"?** Look at the demo screen (or read
> the chip with J-Link, see [Troubleshooting](TROUBLESHOOTING.md#commands-by-hand)).
> If every register shows its maximum (Code Secure 16352 KB), the chip is
> **all Secure**, so test_ns has nowhere to run. Program the boundary once (step 2).
> Suspected (not verified yet): a NECTO **chip erase** may reset the boundary.

---

## 🔎 RA6-specific details

* 🎛️ **MCB-RA6T2** has no mikroBUS and no display. Read the result from the
  LEDs (💚 solid = pass, 🔴 N blinks = error N) or add `tz_demo_status` /
  `tz_demo_log` to the NECTO watch window.
* 🔌 **FPB boards** have no mikroBUS: put the IPS Display 2 Click on the
  **Arduino UNO Click Shield**. NECTO's board setup already selects the shield,
  so `MIKROBUS_1` exists and the display is used automatically.
* 🧾 Boundary monitors, rfp-cli slot order and the all-Secure state work
  exactly as described in the [RA4 guide](README_RA4.md#-ra4-specific-details).
