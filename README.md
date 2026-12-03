# 🔐 Renesas RA TrustZone demo

**One project. Two programs. Every TrustZone-capable Renesas RA family.**

This demo shows on a small display how Arm **TrustZone** splits one chip into
a 🟩 **Secure** world and a 🟥 **Non-secure** world, and proves that the
hardware really blocks the Non-secure side from reading or changing Secure data.

| | Family | CPU | Guide |
|:-:|---|---|---|
| 🟦 | **RA4** (RA4C1 · RA4E1 · RA4E2 · RA4L1 · RA4M2 · RA4M3 · RA4T1) | Cortex-M33 | [docs/README_RA4.md](docs/README_RA4.md) |
| 🟪 | **RA6** (RA6E1 · RA6E2 · RA6M4 · RA6M5 · RA6T2 · RA6T3) | Cortex-M33 | [docs/README_RA6.md](docs/README_RA6.md) |
| 🟧 | **RA8** (RA8D1 · RA8E1 · RA8E2 · RA8M1 · RA8T1) | Cortex-M85 | [docs/README_RA8.md](docs/README_RA8.md) |

---

## 🧠 TrustZone in one picture

```
            🟩 SECURE                🟨 NSC              🟥 NON-SECURE
        keys · boot · drivers       "the door"          the application
     ┌───────────────────────────┬──────────┬───────────────────────────────┐
     │          test_s           │ gateways │            test_ns            │
     └───────────────────────────┴──────────┴───────────────────────────────┘
                    ▲                  ▲                        │
                    │                  └──── ✅ allowed call ───┤
                    └────────────────── ❌ blocked by hardware ─┘
```

* 🟩 **Secure (S)**: only Secure code may touch it.
* 🟨 **Non-secure callable (NSC)**: a tiny window holding the *gateways*, the
  **only** doors from Non-secure into Secure code.
* 🟥 **Non-secure (NS)**: normal application memory.
* Where one ends and the next begins is the **boundary**, stored inside the chip.

---

## 🗺️ Every test board, partitioned

🟩 Secure · 🟨 Non-secure callable (gateways) · 🟥 Non-secure. These are the MCU's `default_partition` (core_packages def): enter them in NECTO **MCU Settings → TrustZone**. Click a board to unfold it.
Details per family: [RA4](docs/README_RA4.md) · [RA6](docs/README_RA6.md) · [RA8](docs/README_RA8.md).

✅ tested on the board · 🟡 builds, not yet run end to end on the board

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

<details>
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

<details>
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

---

## 🎬 What you will see

| | Screen | What it proves |
|:-:|---|---|
| 📖 | *What is TrustZone?* / *How this demo works* | the idea, in two screens |
| 🚀 | **TRUSTZONE DEMO**: MCU, board, `CHIP BOUNDARY: MATCH` | the chip is set up like the build |
| 🗺️ | **THIS CHIP'S PARTITION**: one 🟩🟨🟥 bar per memory | what NECTO configured |
| 👋 | **NON-SECURE ACTIVE**, `NSC CALL ALLOWED` | test_ns runs and used a gateway |
| 🔍 | **\<MEMORY\> TEST**: `EXP` = `ACT` | boundary register on the chip = build |
| 🗡️ | **\<MEMORY\> ACCESS**: `READ: PASS` `WRITE: PASS` | the attack on Secure data **failed** ✅ |
| 🏁 | **ACCESS TEST SUMMARY**: `ALL REGIONS: PASS` | status LED stays on |

> [!TIP]
> If something is not set up right, the demo **does not just stop**: it
> shows 🟥 red pages with the problem and ⬛ black pages with the fix, and blinks
> an error code. See [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md).

---

## ⚡ Quick start

**1. Configure:** NECTO → open the project, pick your board → **MCU Settings → TrustZone**
→ enable, set the partition (values in your family guide) → **Save** → **Build**.

**2. Program the boundary** into the chip, **once per board**:

| | How |
|---|---|
| 🟧 RA8 | automatic: NECTO runs `rfp-cli` over SWD when you flash (set *J-Link options → rfp-cli path*) |
| 🟦🟪 RA4 / RA6 | in **boot mode** with the boot jumper: `rfp-cli -d RA -t jlink -if uart -fo boundary <value> -p` |
| ⚡ RA4E2 · RA4T1 · RA6E2 · RA6T3 | nothing to do: these have no DLM, test_s writes the boundary at every boot |

**3. Flash both programs** from NECTO: `test_s` first, then `test_ns` (sector erase).

**4. Watch** the display. No display? Watch the LEDs: 💚 solid = all passed.

> [!TIP]
> You don't need to guess whether step 2 worked: if the chip's boundary does
> not match the build, the demo shows **BOUNDARY != BUILD** with the exact
> `rfp-cli` value it needs (`NEED`) and what the chip has (`HAVE`).
> All commands: [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md#commands-by-hand).

---

## 🗂️ What is where

```
CMakeLists.txt            📋 table of contents of the build
cmake/
  tz_options.cmake        🎛️ demo options (auto-advance, explainer, headless)
  tz_family.cmake         🧬 RA4/RA6 or RA8: CPU flags, linker-script checks
  tz_partition.cmake      📐 NECTO partition -> generated/tz_demo_config.h
  tz_secure_image.cmake   🟩 builds test_s  (+ secure.o gateway library)
  tz_nonsecure_image.cmake🟥 builds test_ns (links secure.o)
common/
  tz_gateway_api.h        🚪 the gateways: the contract between both worlds
test_s/src/               🟩 SECURE program
  main.c                     the boot story, top to bottom
  tz_family.h                every RA4/RA6 vs RA8 difference
  tz_regions.c               the chip's memory map (S / NSC / NS)
  tz_secure_init.c           SAU, SRAM boundaries, jump to Non-secure
  tz_preflight.c             setup checks + on-screen fixes
  tz_gateways.c              the functions test_ns may call
  tz_map_tests.c             memory-map screens + hardware checks
  tz_access_tests.c          the attacks and their verdicts
  tz_faults.c / tz_help.c    fault handlers, help pages
  tz_status.c                tz_demo_status / tz_demo_log for the debugger
  ui/                        display, LEDs + button, explainer screens
test_ns/src/              🟥 NON-SECURE program
  main.c                     the application story
  ns_probe.c                 one attack, survived safely
  ns_startup.c               tiny start-up (no clock set-up)
lib_ipsdisplay2/          🖥️ IPS Display 2 Click driver
docs/                     📚 family guides + troubleshooting
```

---

## 🧰 You need

* A board from your family guide (one tested board per family).
* 🖥️ **IPS Display 2 Click** on mikroBUS 1, or the Arduino UNO Click Shield on
  FPB boards. Without it the demo runs headless (LEDs + debugger).
* NECTO Studio with the current RA core, SEGGER J-Link and Renesas `rfp-cli`
  (Renesas Flash Programmer CLI).
