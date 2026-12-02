# Preparing an installable release

## Current preparation status

This is a **source preview** with component reconstruction, not a universal
image ready to flash. The six GTK011 boots recorded on December 1, 2026 used
device-specific images and do not constitute a test of the public archive.

Raw evidence remains private because it contains device identities,
configurations and network information. Findings are summarized in the README
without publishing the underlying data.

## Work required for generic firmware

1. Integrate the complete target into the OpenWrt build: kernel, DTS, initramfs,
   modules, redistributable radio firmware and services. Pin the required feeds
   and options, then rebuild in a clean environment.
2. Read the target device's identity and calibrations on first boot without
   importing a donor's MAC addresses, SSH keys, Wi-Fi keys or node identity.
   The initial UART profile in this repository disables Ethernet for this reason.
3. Create a generic initial configuration, generate host keys locally and provide
   Wi-Fi setup for each installation. Supervision and upgrade tools must support
   these new identities.
4. Adapt and validate upgrade metadata, configuration preservation and the
   initial installation format for migration from Tenda firmware. The repository
   does not currently provide the complete upgrade tool or an image usable in LuCI.
5. Test a fresh image on hardware: UART/RAM boot, Ethernet, WPA2 association and
   traffic on the supported bands, link loss, restart, factory-data preservation,
   upgrades and recovery. Verify USB profiles 252/254 and the upper-band radio
   with DFS separately.
6. Check the licenses and corresponding sources for each added radio firmware
   file, and verify that the decompressed image and build metadata contain no
   personal data. Then publish checksums and results specific to that image.

Host component tests do not establish that these steps are complete.
GTK011 fixes the GTK selector lifetime and H2C mailbox checks; this alone does
not demonstrate that DHCP incidents or all observed connectivity losses have
been resolved.

## Repository privacy

The export uses an explicit selection of code and reconstructs patches from
public sources. Automated checks reject keys, personal paths, private IPv4
addresses and sensitive binary files, among other items. A review of identifiers
from the original network supplements these checks; pattern matching alone
cannot prove the absence of every possible secret.

Notices and contact information already present in upstream authors' licenses
are retained. No personal identity of the owner is added to new files. The
initial Git history and hosting account name are separate from the source
content prepared here.
