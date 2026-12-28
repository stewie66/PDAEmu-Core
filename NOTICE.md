# NOTICE — third-party components

This is shortened from the notice in Psion Web Emulator by Joe Haines
(https://github.com/joehaines/psionEmulators), to list only the parts that PDAEmu
uses. PDAEmu's emulator core is a modified version of that project.

Joe Haines's original work is offered under the Psion Web Emulator License,
**except** for the components listed below, which remain governed by their own
licenses. When you reuse, modify, or redistribute any of these components, you
must honour the corresponding license.

No ROM images are included.

## Emulator core — WindEmu (Mozilla Public License 2.0)

Part of the ARM-based emulation core derives from **WindEmu** by Ash Wolf
("Treeki") — https://github.com/Treeki/WindEmu. The Psion-specific code is
copyright (c) 2019 Ash Wolf; `core/common.h` is copyright (c) 2013-2014 Jeffrey
Pfau. Both are licensed under the Mozilla Public License, v. 2.0
(http://mozilla.org/MPL/2.0/).

- Used essentially verbatim (MPL-2.0, original authors only): `core/common.h`,
  `core/wind_defs.h`.
- Derived and substantially modified (MPL-2.0, © Ash Wolf with modifications
  © Joe Haines): `core/arm710.{cpp,h}`, `core/windermere.{cpp,h}`,
  `core/etna.{cpp,h}`, `core/hardware.h`. All of these except `core/etna.cpp`
  were changed again for PDAEmu by Stewart Dunn.

Each such file carries its own MPL-2.0 header; consult the file for the precise
attribution. Per MPL-2.0, these files remain under the MPL regardless of any
other license here. Their source, as changed for PDAEmu, is at
https://github.com/stewie66/PDAEmu-Core.

## Device models — MAME (BSD-3-Clause)

Several CPU and ASIC models are ports of code from the **MAME** project and are
distributed under the BSD-3-Clause license, retaining their original
copyright-holders (incl. Nigel Barnes, Bryan McPhail, Aaron Giles, Sandro Ronco),
with adaptation by Joe Haines and Stewart Dunn. They are the NEC V30 core
(`core/v30*`), the HD6303 core (`core/hd6303.h`), the Psion ASICs and memory packs
(`core/psion_*`) and the Series 3 device model (`core/series3c.{cpp,h}`). See each
file's header for details.
