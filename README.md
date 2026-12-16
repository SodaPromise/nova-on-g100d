<h1 align="center">NOVA on LUMIX DC-G100D</h1>

<h3 align="center">Film looks, Real-Time 3D LUTs, Oversampled 4:3 Open Gate & Unlimited Recording for Panasonic LUMIX DC-G100D</h3>

<p align="center">
  <b>English</b> · <a href="README.zh-CN.md">简体中文</a>
</p>

<p align="center">
  <img alt="Camera: DC-G100D (MC3231)" src="https://img.shields.io/badge/camera-DC--G100D%20(MC3231)-FEB518?style=flat-square">
  <img alt="Firmware: V1.5" src="https://img.shields.io/badge/firmware-V1.5-555?style=flat-square">
  <img alt="Status: Hardware Verified · Organizing Release" src="https://img.shields.io/badge/status-hardware%20verified%20%C2%B7%20organizing%20release-3fb950?style=flat-square">
  <img alt="Based on NOVA by frxncyyy" src="https://img.shields.io/badge/based%20on-NOVA%20by%20frxncyyy-blueviolet?style=flat-square">
  <img alt="Licence: MIT + Commons Clause (Not for Sale)" src="https://img.shields.io/badge/licence-MIT%20%2B%20Commons%20Clause-blue?style=flat-square">
</p>

---

> [!NOTE]
> **Coming Soon**  
> This project is a port of the open-source camera enhancement **[NOVA](https://github.com/frxncyyy/nova)** to the **Panasonic LUMIX DC-G100D** (internal model code `MC3231`, official firmware `Ver.1.5`).  
> All core features and cold-boot Flash persistence have already been verified on real DC-G100D V1.5 hardware. Source code, documentation, offline simulation tools, and installation guides are currently being organized and will be published soon.

> [!WARNING]
> **Compatibility & Safety Notice**
> - This project is **ONLY for the Panasonic LUMIX DC-G100D** (`MC3231`, firmware `V1.5`). **Do NOT** install it on GX80 / GX85, GX9, or the original G100 (non-D).
> - Modifying camera firmware carries inherent risk. Please wait for the official release documentation and safety guide before attempting any installation.

---

## What's Verified on Real Hardware

- **SD-Card Sideloading + Minimal Flash Persistence**  
  Aligned with NOVA GX80's `loader_v6` two-step design: only a minimal **92-byte Stage-1 loader** (hooked on the SD volume mount path) resides in Flash, while the ~400 KiB main payload (`G100DLDR.BIN`) lives entirely on the SD card root. Supports both battery-pull cold boot and power-switch warm restart; daily updates only require replacing files on the SD card.
- **Real-Time 3D LUTs & Film Shelf**  
  Integrates with the G100D hardware 3D LUT pipeline, supporting NOVA's built-in film simulations, custom `.cube` LUTs, strength/opacity control, Tone Tuner, and 8-band Color Mixer in real time.
- **Oversampled 4:3 Open Gate Video**  
  Real-camera verified **`3968×2976 → 3328×2496` (4:3 oversampled Open Gate, 100 Mbps MP4 AAC, 24p / 25p / 30p)** with clean framing, no green artifacts, no aspect distortion, and native in-camera & PC playback.
- **Recording-Limit Unlock & Video Enhancements**  
  Removes the stock 4K 10-minute / 29:59 recording limit, with higher bitrate options and Synchro Scan support.
- **Bilingual UI (English / Simplified Chinese) with Touch & Button Support**  
  Adapted to the G100D 960×640 OSD with full touch and physical button controls, plus crisp Simplified Chinese bitmap fonts built from **HarmonyOS Sans SC**.
- **Reliability & Safety Mechanisms**  
  - `A:\NOVA.RUN` crash-loop breaker (automatically skips loading after an incomplete boot)
  - 1.5 s heartbeat watchdog (all key/touch/display hooks transparently pass through to stock camera if the background task stops)
  - `NOVA.CFG` / `NOVA.NEW` automatic settings persistence with strict FNV-1a integrity verification
  - **Unicorn Cortex-A7** offline cold-boot, warm-restart, and fault-injection simulation suite

---

## Upcoming Release Plan

- [ ] Clean up and open-source the G100D port source code, build scripts, and PC simulator
- [ ] Release pure-RAM volatile test package (zero Flash writes; battery pull restores stock)
- [ ] Release Unicorn Cortex-A7 offline verification suite and reverse-engineering notes
- [ ] Release two-step persistent installer, stock-restore package generator, and step-by-step guides

---

## Acknowledgements & Credits

This project would not have been possible without the foundational work of the following open-source projects and researchers:

- **[NOVA (frxncyyy/nova)](https://github.com/frxncyyy/nova)** — by **[@frxncyyy](https://github.com/frxncyyy)**  
  The core upstream project. The UI framework, Film Shelf, 3D LUT / Tone / Color Mixer engine, Open Gate methodology, `loader_v6` two-step persistence architecture, `NOVA.RUN` crash-loop breaker, and heartbeat watchdog all originate from NOVA.
- **[NOVAX9 (hoangphi01/novax9)](https://github.com/hoangphi01/novax9)** — by **[@hoangphi01](https://github.com/hoangphi01)**  
  Pioneering work porting NOVA to the LUMIX GX9, providing valuable cross-model porting insights and staged safety release practices.
- **[LumiMod / Luminol](https://github.com/LumiMod/Luminol)** & **[LumiMod / LumixTool](https://github.com/LumiMod/LumixTool)**  
  Essential community research and tooling for Panasonic LUMIX firmware container parsing, decryption, and reverse engineering.
- **[open-camera-firmware](https://github.com/iampaulc/open-camera-firmware)** — by **[@iampaulc](https://github.com/iampaulc)**  
  Valuable open camera firmware research and reverse-engineering reference.
- **HarmonyOS Sans SC**  
  Used to generate high-legibility Simplified Chinese bitmap glyphs for the camera's OSD.

---

## License

Following the upstream NOVA project, this repository is licensed under **MIT + Commons Clause (Not for Sale)**.  
Free for personal use, study, and non-commercial development; commercial sales or paid flashing services are strictly prohibited.

This project is not affiliated with, endorsed by, or associated with Panasonic Corporation.
