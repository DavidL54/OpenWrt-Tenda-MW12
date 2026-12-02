# Factory data and calibrations

Each MW12 must use its own factory data. All three radios have device-specific
power settings, compensation parameters and MAC addresses. Calibration data
from another unit is not a suitable replacement.

The converter accepts a 16 MiB NOR backup or the 64 KiB CFG partition at
`0xfe0000`. It checks the vendor CRC32 after zeroing the ECC tail at
`0xf400–0xffff`, then selects only recognized RF fields. Passwords and other
Tenda firmware settings are not exported.

Place the backup in a private directory, set `BACKUP_FILE`, then run:

```sh
python3 scripts/extract_calibration.py \
  --backup "$BACKUP_FILE" \
  --output private/factory-calibration
```

The output directory must be new. The three files are created with mode `0600`
inside a directory with mode `0700`:

- `tenda-mw12-8192fu-cal.bin`: USB format `MW12RF01`, 118 bytes.
- `tenda-mw12-pcie0-cal.bin`: PCIe format `MW12PC01`, 2,384 bytes.
- `tenda-mw12-pcie1-cal.bin`: the same format, for the second PCIe port.

These files are private, ignored by Git and rejected by the publication check.
Do not attach them to an issue or a release.

The PCIe format reproduces the vendor's decimal-pair conversion of power
differences, its 177-byte output limit and the padding to 196 bytes expected
by the driver. Signed TSSI bytes are preserved. The converter rejects scalar
profiles outside the validated range: RFE3 on PCIe0, RFE2 on PCIe1, factory
domain 3 and PA type 0. Other hardware revisions require investigation before
any RF transmission.

Conversion does not load drivers, contact devices or verify RF behavior.
Automatic integration of this data during the public image's first boot
still needs implementation.
