# Building the components

This repository rebuilds the port's components. It does not yet include a
pipeline that produces a complete generic image from a clean OpenWrt checkout.
Service controllers, initramfs assembly, upgrade metadata and generic
first-boot setup still need integration.

## Versions and dependencies

- Linux 6.18.55, big-endian MIPS architecture, RTL9607C port configuration.
- mac80211 backports 7.2 and their actual symbol files, `Module.symvers` or
  `Module.symvers.tmp`.
- A compatible OpenWrt MIPS 24kc / musl toolchain; reference builds use GCC 14.4.0.
- Python 3.10 or later, Git, make, Perl and a host C compiler.

Revisions and checksums are recorded in `sources.lock.json`. Changing the kernel,
its options or the backports requires renewed ABI and hardware validation.
Historical module checksums do not guarantee binary reproducibility: build
paths and debug information may differ.

## Reconstruct the PCIe sources

Obtain the public GP3000 repository revision specified in `sources.lock.json`.
The `rtl8192cd` subdirectory must contain that revision's original files.
Set `VENDOR_DRIVER` to this subdirectory, then run:

```sh
python3 scripts/prepare_pcie.py \
  --vendor-tree "$VENDOR_DRIVER" \
  --output /tmp/mw12-low5-source \
  --profile low5
```

The script checks every file in the imported baseline, applies the patch and
verifies each modified file. It leaves the input unchanged. With a complete
Git clone, the alternative `--vendor "$VENDOR_REPO"` reads the pinned commit
directly; a partial clone may need network access to fetch missing objects.

The `low5` profile contains the driver used for the lower 5 GHz band in the
reference images, including probe reporting. `high5` reconstructs a separate
profile for the upper band and its DFS constraints; including this profile
does not establish hardware validation of that variant.

## Compile

Set the following variables to your own dependencies: `KERNEL_DIR`,
`BACKPORTS_DIR`, `CROSS_COMPILE` and `STAGING_DIR`. `CROSS_COMPILE` is the
absolute toolchain prefix, ending in `mips-openwrt-linux-musl-`.
The kernel must be a **writable working copy** of an already compiled build
environment; Kbuild may regenerate files in that environment.

```sh
python3 scripts/build_modules.py \
  --kernel-dir "$KERNEL_DIR" \
  --backports-dir "$BACKPORTS_DIR" \
  --cross-compile "$CROSS_COMPILE" \
  --staging-dir "$STAGING_DIR" \
  --pcie-source /tmp/mw12-low5-source \
  --output /tmp/mw12-components-252 \
  --usb-block 252 -j 4
```

All output directories must be new, and Kbuild paths must contain no spaces.
`--usb-block 254` prepares the other USB transport profile by changing only
`writeN_block_size` in `8192f.c`. The core sources are identical.
Omit `--pcie-source` to build only the USB driver and board modules.

The command saves logs and a SHA256 inventory in its output directory.
It does not install modules or build installable firmware. Do not load an
isolated module into an image unless its kernel, symbols, calibrations and
supervision have been verified together.

## Tests and public source archive

```sh
python3 scripts/test_sources.py
python3 scripts/check_publication.py
python3 scripts/package_sources.py
```

The tests execute actual USB driver functions against mocks, including a
negative control for the GTK defect, 48 H2C mailbox cases, NOR boundaries and
callbacks, restart handling and synthetic factory-data conversion.
They do not replace device boot and radio tests.

The archive in `dist/` contains only the reviewed source files. Generated
modules, logs, backups and calibrations are excluded from this archive.
