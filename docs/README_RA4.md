# 🟦 RA4 family: TrustZone guide

[← back to the main README](../README.md) · [RA6](README_RA6.md) · [RA8](README_RA8.md) · [Troubleshooting](TROUBLESHOOTING.md)

## 🧬 What RA4 TrustZone can do

| | RA4 |
|---|---|
| 🧠 CPU | Arm **Cortex-M33** with the Security Extension |
| 🛡️ Who decides Secure / Non-secure | **IDAU only** (Renesas hardware). The SAU has 0 regions; the demo sets `SAU->CTRL.ALLNS = 1` so the IDAU alone decides |
| 📍 Non-secure address | the **same** address as Secure (no alias) |
| 💾 Where the boundary lives | **option settings** inside the chip (flash), for Code Flash, Data Flash **and** SRAM. ⚡ **RA4E2 / RA4T1**: no DLM, so the boundary is a set of **registers written by test_s at every boot** |
| ✍️ How it is written | `rfp-cli` in **serial boot mode** only. SWD answers *"This device does not support Flash options"*. ⚡ RA4E2 / RA4T1: nothing to write, the demo does it |
| 🔁 How long it stays | across resets, power cycles and normal flashing |
| 🗺️ Regions in the demo | **Code Flash · Data Flash · SRAM** (3) |
| 📏 Granules | Code Flash 32 KB · NSC 1 KB · Data Flash 1 KB · SRAM 8 KB |
| 🔢 MCUs | 68 TrustZone parts in 7 groups |

### 🗺️ Default partition of each test board

🟩 Secure · 🟨 Non-secure callable (gateways) · 🟥 Non-secure. These are the MCU's `default_partition` (core_packages def): enter them in NECTO **MCU Settings → TrustZone**. Click a board to unfold it.

<details open>
<summary>🟦 ✅ <b>EK-RA4C1</b> · RA4C1 · R7FA4C1BD3CFP · rfp-cli <code>256,32,4,48,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 256 KB   NSC 32 KB   NS 224 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 4 KB     NSC –       NS 4 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 48 KB    NSC –       NS 48 KB
```

</details>

<details>
<summary>🟦 ✅ <b>FPB-RA4E1</b> · RA4E1 · R7FA4E10D2CFM · rfp-cli <code>256,32,4,64,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 256 KB   NSC 32 KB   NS 224 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 4 KB     NSC –       NS 4 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 64 KB    NSC –       NS 64 KB
```

</details>

<details>
<summary>🟦 ✅ <b>EK-RA4E2</b> · RA4E2 · R7FA4E2B93CFM · rfp-cli <code>64,32,2,16,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟨🟨🟨🟨🟥🟥🟥🟥🟥  S 64 KB    NSC 32 KB   NS 32 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 2 KB     NSC –       NS 2 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 16 KB    NSC –       NS 24 KB
```

</details>

<details>
<summary>🟦 🟡 <b>EK-RA4L1</b> · RA4L1 · R7FA4L1BD4CFP · rfp-cli <code>256,32,4,32,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 256 KB   NSC 32 KB   NS 224 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 4 KB     NSC –       NS 4 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 32 KB    NSC –       NS 32 KB
```

</details>

<details>
<summary>🟦 🟡 <b>EK-RA4M2</b> · RA4M2 · R7FA4M2AD3CFP · rfp-cli <code>256,32,4,64,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 256 KB   NSC 32 KB   NS 224 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 4 KB     NSC –       NS 4 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 64 KB    NSC –       NS 64 KB
```

</details>

<details>
<summary>🟦 🟡 <b>EK-RA4M3</b> · RA4M3 · R7FA4M3AF3CFB · rfp-cli <code>512,32,4,64,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 512 KB   NSC 32 KB   NS 480 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 4 KB     NSC –       NS 4 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 64 KB    NSC –       NS 64 KB
```

</details>

<details>
<summary>🟦 ✅ <b>FPB-RA4T1</b> · RA4T1 · R7FA4T1BB3CFM · rfp-cli <code>128,32,2,16,0</code></summary>

```text
Code Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟨🟨🟥🟥🟥🟥🟥🟥🟥🟥  S 128 KB   NSC 32 KB   NS 96 KB
Data Flash    🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 2 KB     NSC –       NS 2 KB
SRAM          🟩🟩🟩🟩🟩🟩🟩🟩🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥🟥  S 16 KB    NSC –       NS 24 KB
```

</details>

> [!NOTE]
> On RA4 the rfp-cli string counts Secure **without** NSC:
> `-fo boundary <Secure-only>,<NSC>,<Data S>,<SRAM S-only>,<SRAM NSC>`.
> NECTO's TrustZone tab shows Secure **with** NSC. Example: NECTO *Code Secure 288 KB (NSC 32 KB)* = rfp `256,32,…`.

---

## 🧪 Test boards: one per group

| Group | Board | MCU | Flash / SRAM / Data | 📐 Recommended rfp boundary | 🖥️ Display | Status |
|---|---|---|---|---|---|:-:|
| RA4C1 | **EK-RA4C1** | R7FA4C1BD3CFP | 512 KB / 96 KB / 8 KB | `256,32,4,48,0` | mikroBUS | ✅ |
| RA4E1 | **FPB-RA4E1** | R7FA4E10D2CFM | 512 KB / 128 KB / 8 KB | `256,32,4,64,0` | Arduino UNO Click Shield | ✅ |
| RA4E2 | **EK-RA4E2** | R7FA4E2B93CFM | 128 KB / 40 KB / 4 KB | `64,32,2,16,0` | mikroBUS | ✅ |
| RA4L1 | **EK-RA4L1** | R7FA4L1BD4CFP | 512 KB / 64 KB / 8 KB | `256,32,4,32,0` | mikroBUS | 🟡 |
| RA4M2 | **EK-RA4M2** | R7FA4M2AD3CFP | 512 KB / 128 KB / 8 KB | `256,32,4,64,0` | mikroBUS | 🟡 |
| RA4M3 | **EK-RA4M3** | R7FA4M3AF3CFB | 1 MB / 128 KB / 8 KB | `512,32,4,64,0` | mikroBUS | 🟡 |
| RA4T1 | **FPB-RA4T1** | R7FA4T1BB3CFM | 256 KB / 40 KB / 4 KB | `128,32,2,16,0` | Arduino UNO Click Shield | ✅ |

✅ tested on the board · 🟡 builds, not yet run end to end on the board

✅ **EK-RA4C1, FPB-RA4E1, EK-RA4E2, FPB-RA4T1** tested on the board (2026-11-19).
EK-RA4E2 and FPB-RA4T1 need no boot mode: their boundary is written at boot.

The recommended values are the `default_partition` stored in each MCU def
(core_packages): about half of every memory Secure, 32 KB NSC.

---

## ⚡ Step by step

1. **NECTO → MCU Settings → TrustZone**: enable it, enter the values from the
   table (Secure *including* NSC), **Save**, re-apply the setup, **Build**.
2. **Program the boundary once per board**, in **boot mode** (RA4 rejects it over SWD).
   > [!TIP]
   > ⚡ **RA4E2 and RA4T1: skip steps 2 and 3.** They have no DLM; their boot
   > firmware lists no flash options at all. test_s writes the boundary
   > registers at every boot (like FSP's `R_BSP_SecurityInit()`), and the
   > boot screen shows `BOUNDARY: SET AT BOOT`.


   🔌 unplug → 🔧 fit the **boot-mode (MD) jumper** → 🔌 plug in →
   ```bash
   rfp-cli -d RA -t jlink -if uart -fo boundary 256,32,4,64,0 -p    # your board's value from the table
   ```
   → 🔌 unplug → 🔧 **remove** the jumper → 🔌 plug in.
   > [!TIP]
   > If the J-Link 2-wire UART does not reach boot mode on your board, use the
   > MCU's own USB port: `rfp-cli -d RA -port /dev/ttyACM0 -fo boundary … -p` (Windows: `COM5`).
3. **Let NECTO skip its own rfp step** (it would fail over SWD and stop the
   flash): add `partition_hash` / `last_partition_hash` to the project config,
   see [Troubleshooting](TROUBLESHOOTING.md#commands-by-hand).
4. **Flash** `test_s`, then switch the active target to `test_ns` and flash it
   (**sector erase**, never chip erase).
5. ✅ The demo's boot screen says `CHIP BOUNDARY: MATCH`. If not, its
   **BOUNDARY != BUILD** page shows `NEED` (build) vs `HAVE` (chip).

> [!WARNING]
> A brand-new or fully erased chip is **all Secure**: there is no room for
> test_ns. The demo then shows 🟥 **CHIP IS ALL SECURE**. Step 2 fixes it, and
> the boundary then stays on the chip.

---

## 🔎 RA4-specific details

* 🧾 The demo reads the boundary from 5 read-only monitor registers:
  `CFSAMONA` (Code Secure end), `CFSAMONB` (Code NSC start), `DFSAMON`,
  `SSAMONA` (SRAM Secure end), `SSAMONB` (SRAM NSC start), at `0x400E0018…28`.
  These addresses are the same on every RA4/RA6 part.
* 🎯 Because NS and Secure share addresses, the Code Flash attack is
  `BLOCKED BY SAU/IDAU`: the Non-secure CPU cannot even form a Secure access.
  SRAM and Data Flash attacks run live and must fault or read back garbage.
* ⏱️ NECTO's own flash step does not work on RA4 yet: it tries rfp-cli over
  SWD and sends `Secure+NSC` in the first slot. Program the boundary in boot
  mode yourself (step 2) and let NECTO skip that step (step 3).
