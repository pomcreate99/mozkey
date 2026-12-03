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
