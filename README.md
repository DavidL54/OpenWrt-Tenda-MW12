# OpenWrt for Tenda Nova MW12

Experimental community port for the **Tenda Nova MW12**, targeting
`realtek/rtl960x`, with the **RTL9607C** SoC, Linux **6.18.55** and Wi-Fi backports **7.2**.

**Status as of December 2, 2026: sources prepared for publication. No generic
installable image is provided.** Internal GTK011 builds booted and passed
installation checks on six devices using customized images. This does not yet
validate firmware for direct use on another MW12. This repository is not an
official OpenWrt distribution.

These sources can be used to rebuild the radio components and board modules.
The complete process for building a generic image still needs integration and
testing. Device-specific images, flash backups and development network
configurations are excluded.

## Observed functionality

| Feature | Results in development images |
|---|---|
| Boot from NOR, UART console | Verified |
| Gigabit Ethernet, bridging and Internet access through an existing router | Verified |
| RTL8192FU 2.4 GHz Wi-Fi, WPA2 AP | Verified; USB driver includes the GTK011 fix |
| RTL8812FE 5 GHz Wi-Fi, AP and inter-node transport | Verified in customized profiles |
| Status LEDs, persistent configuration, controlled upgrades | Verified in device-specific images |
| Long-term GTK011 stability and DHCP incidents | Further validation needed; causality not established |
| Roaming, performance and recovery in all situations | Validation incomplete |
| Generic public image, installation through the Tenda interface, LuCI | Not provided by this repository |

Earlier laboratory throughput results are not a performance guarantee.
The `high5` radio profile is a separate experimental variant; the results from
the six GTK011 installations do not independently validate it.

## Contents

- `drivers/rtl8xxxu/`: complete GTK011 USB driver source, using the 252-byte
  transport profile; the module builder also supports the 254-byte profile.
- `patches/pcie/`: `low5` and `high5` profiles, reconstructed from the same public
  Realtek driver revision, with checksums for modified files.
- `drivers/board/`: NOR controller, writable-region policy, LEDs and native
  restart handler.
- `patches/kernel/` and `boot/`: PCIe PHY, Ethernet, DMA guard and decompression.
- `openwrt/`: initial UART board profile, retained as a starting point.
  Ethernet is disabled until the board's own identity is extracted; this
  profile is not the complete working GTK011 image.
- `scripts/` and `tests/`: source preparation, component compilation, private
  calibration conversion, tests and publication checks.
- `sources.lock.json`: upstream revisions and input checksums.

## Check and rebuild

Host tests use Python 3, Git and a C compiler:

```sh
python3 scripts/test_sources.py
python3 scripts/check_publication.py
```

Both USB profiles and both PCIe profiles have been rebuilt locally together
with the board modules. Host tests and publication checks pass.
The [validation report](docs/VALIDATION.json) describes their limitations.

Cross-compilation requires an OpenWrt environment already prepared for the
specified kernel and backports. It builds modules without loading them:
see the [build instructions](docs/BUILD.md).

Calibration files are generated locally from **the target MW12's own backup**,
in a private directory. They include device-specific MAC addresses and RF
settings: see [factory data](docs/CALIBRATION.md).

## Installation and publication

There is currently no public `.bin` file to install. Existing device-specific
images contain an identity, keys and configuration belonging to their device;
they must not be used on another MW12.

The plan for producing a generic image and its validation status are described
in [preparing an installable release](docs/RELEASE.md). Flash storage limitations
are described in the [hardware reference](docs/HARDWARE.md).

The repository is exported from an explicit selection of source files. Personal
network names, passwords, SSH keys, client identifiers, traffic logs, backups and
device-specific calibrations are excluded. Upstream author attribution is
retained as required by the respective licenses.

## License

The USB driver and components derived from Linux/OpenWrt retain their original
licenses, primarily **GPL-2.0-only**. New tools are also licensed under
GPL-2.0-only. The DTS retains its dual GPL-2.0-or-later / MIT license.
The notices in each file take precedence.

See [LICENSE](LICENSE), [LICENSES](LICENSES/) and [attribution notices](NOTICE).
