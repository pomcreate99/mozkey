# Kanda

Personal-use Windows Japanese IME, forked from Mozkey (which is based on Mozc).

- Base: Mozkey fork. The conversion core (live conversion feel, Zenz correction, candidate quality, lightness) must not be regressed.
- Added layers, in order: (06) emoji / kaomoji / special characters + decoration sets with oshi-color templates, (02/03) diff highlighting + Tab fixing, (07) translation + paraphrase (read mode / write mode).
- Personal use first. License notes: Mozc BSD 3-Clause and bundled dictionary licenses apply; see LICENSE and bundled notices. The Zenz model license discrepancy (CC BY-SA 4.0 on the model page vs Apache-2.0 in bundled notices) is a known open item for any future distribution.

## P2: Kanda rebrand (2026-12-03)

- Display names changed from "Mozkey" to "Kanda": TSF IME display name
  (tip_resource.rc), GUI product name (gui/base/util.cc ProductName()),
  installer package name and messages (installer_oss_64bit.wxs), and the
  Win32 resource product name (mozc_win32_resource_template.rc).
- Release version bumped to 1.3.0 (src/version.bzl) so the Kanda build
  upgrades the 1.2.0 fork build in place.
- Product icons replaced with the Kanda "K" mark (blue rounded square):
  product_icon.ico, product_icon_langbar.ico, and the monochrome langbar
  variants. Icon source artwork: src/data/images/icon.svg.
- Deliberately unchanged for upgrade/data compatibility: UpgradeCode,
  TIP GUIDs, user data directory (<LocalAppDataLow>\Mozc), executable
  file names, install folder, and the MSI version mapping scheme.

## P3a: emoji / kaomoji / decoration candidates via external dictionary (2026-12-04)

- Ships a bundled seed dictionary (src/data/installer/kanda_seed_dictionary.tsv,
  installed next to mozc_server.exe) with Japan-centric emoji, kaomoji, symbol
  and decoration-set entries keyed by reading. ZWJ sequences and multi-codepoint
  kaomoji are stored as single string entries.
- engine.cc: when the user has never touched the external dictionary settings
  (config field unset), the engine falls back to two default sources: the
  bundled seed dictionary and a per-user dictionary
  (<user profile>\kanda_my_dictionary.tsv, created empty on first use).
  An explicit enable/disable choice in the settings dialog always wins.
- Candidates from these sources are inserted right after the native top
  candidate (the external dictionary rewriter's NO_TOP / NO_LEARNING
  semantics), so normal conversion ranking is not disturbed. Files are
  reloaded automatically when edited.
- Release version bumped to 1.4.0.
