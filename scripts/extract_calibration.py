#!/usr/bin/env python3
"""Convert a MW12's own factory CFG into private USB and PCIe RF files."""
import argparse
import os
from pathlib import Path
import re
import struct
import zlib

NOR_SIZE = 0x1000000
CFG_SIZE = 0x10000
CFG_OFFSET = 0xfe0000
DIFF_RANGES = ((35, 5), (40, 8), (48, 8), (56, 8), (64, 40), (104, 8),
               (112, 8), (120, 8), (128, 8), (136, 8), (144, 9), (153, 8),
               (161, 8), (179, 8))


def fields_from_backup(data):
    if len(data) == NOR_SIZE:
        data = data[CFG_OFFSET:CFG_OFFSET + CFG_SIZE]
    if len(data) != CFG_SIZE:
        raise ValueError('Expected a 16 MiB NOR backup or 64 KiB factory CFG')
    checked = bytearray(data)
    checked[0xf400:] = bytes(0xc00)
    stored, = struct.unpack_from('>I', checked)
    if not stored or zlib.crc32(checked[8:]) != stored:
        raise ValueError('Factory CFG CRC32 mismatch')
    pattern = rb'(HW_WLAN[012]_(?:TX_POWER[A-Z0-9_]*|11N_(?:THER(?:_2)?|XCAP|PA_TYPE|TSSI_ENABLE|TRSWPAPE_C9|TRSWPAPE_CC)|REG_DOMAIN|WLAN_ADDR))=([^\x00\r\n]*)'
    fields = {}
    for match in re.finditer(pattern, checked[8:0xf400]):
        key, value = (item.decode('ascii') for item in match.groups())
        if key in fields or not re.fullmatch('[0-9A-Fa-f]+', value):
            raise ValueError('Duplicate or malformed RF field')
        fields[key] = value
    return fields


def mac_address(value):
    mac = bytes.fromhex(value)
    if len(mac) != 6 or not any(mac) or mac[0] & 1:
        raise ValueError('Invalid factory unicast MAC')
    return mac


def expand_difference(value):
    if value is None:
        return bytes(196)
    if len(value) not in (26, 28) or not re.fullmatch('[0-9]+', value):
        raise ValueError('Expected decimal pairs in 5 GHz power differences')
    groups = [int(value[i:i + 2], 10) for i in range(0, len(value), 2)]
    groups += [0] * (14 - len(groups))
    expanded = bytearray(256)
    for group, (offset, count) in zip(groups, DIFF_RANGES):
        expanded[offset:offset + count] = bytes([group]) * count
    # Preserve the vendor's 177-byte output bound, including the final unused
    # group at offset 179. Base and signed TSSI bytes are not transformed.
    return bytes(expanded[:177]).ljust(196, b'\0')


def make_blobs(fields):
    prefix = 'HW_WLAN2_'
    xcap, thermal = (int(fields[prefix + suffix]) for suffix in ('11N_XCAP', '11N_THER'))
    if not (0 <= xcap < 64 and 0 <= thermal < 64):
        raise ValueError('Unsupported USB RF scalars')
    usb = bytearray(b'MW12RF01' + mac_address(fields[prefix + 'WLAN_ADDR']) +
                    bytes([xcap, thermal, 3, 13, 0, 0]))
    for suffix in ('TX_POWER_CCK_A', 'TX_POWER_CCK_B', 'TX_POWER_HT40_1S_A',
                   'TX_POWER_HT40_1S_B', 'TX_POWER_DIFF_OFDM',
                   'TX_POWER_DIFF_HT20', 'TX_POWER_DIFF_HT40_2S'):
        table = bytes.fromhex(fields[prefix + suffix])
        if len(table) not in (13, 14) or ('DIFF' not in suffix and
                                         not all(0 < item <= 63 for item in table)):
            raise ValueError('Unsupported USB RF table')
        usb.extend(table.ljust(14, b'\0'))
    blobs = {'tenda-mw12-8192fu-cal.bin': bytes(usb)}
    names = ['TX_POWER_5G_HT40_1S_A', 'TX_POWER_5G_HT40_1S_B',
             'TX_POWER_TSSI_5G_HT40_1S_A', 'TX_POWER_TSSI_5G_HT40_1S_B']
    for chain in ('A', 'B'):
        for width in ('20BW1S_OFDM1T', '40BW2S_20BW2S',
                      '80BW1S_160BW1S', '80BW2S_160BW2S'):
            names.append('TX_POWER_DIFF_5G_' + width + '_' + chain)
    for port in (0, 1):
        prefix = 'HW_WLAN' + str(port) + '_'
        scalars = [int(fields[prefix + suffix]) for suffix in
                   ('11N_XCAP', '11N_THER', '11N_THER_2', '11N_TSSI_ENABLE',
                    'REG_DOMAIN', '11N_PA_TYPE')]
        if not (all(0 <= n < 64 for n in scalars[:3]) and scalars[3] in (0, 1)
                and scalars[4] == 3 and scalars[5] == 0):
            raise ValueError('Factory profile differs from the validated PCIe layout')
        payload = bytearray()
        for suffix in names:
            value = fields.get(prefix + suffix)
            table = bytes.fromhex(value) if value is not None else b''
            if value is None and not (('TSSI' in suffix and port == 0) or
                                      ('80BW' in suffix and port == 1)):
                raise ValueError('Required factory RF table missing')
            if 'DIFF' in suffix:
                output = expand_difference(value)
            else:
                if len(table) not in (0, 177, 196) or ('TSSI' not in suffix and
                                                      any(n > 63 for n in table)):
                    raise ValueError('Unsupported PCIe RF table')
                output = table.ljust(196, b'\0')
            payload.extend(output)
        head = struct.pack('>8s8B6s2xI', b'MW12PC01', port, 3 if port == 0 else 2,
                           *scalars, mac_address(fields[prefix + 'WLAN_ADDR']), len(payload))
        blobs['tenda-mw12-pcie' + str(port) + '-cal.bin'] = (
            head + struct.pack('>I', zlib.crc32(head + payload)) + payload)
    return blobs


def extract(backup, output):
    blobs = make_blobs(fields_from_backup(backup.read_bytes()))
    output.mkdir(mode=0o700, parents=True, exist_ok=False)
    for name, data in blobs.items():
        fd = os.open(output / name, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
        with os.fdopen(fd, 'wb') as stream:
            stream.write(data)
    print('Three private calibration files generated. No device access.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--backup', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path, help='New private directory')
    args = parser.parse_args()
    try:
        extract(args.backup, args.output)
    except (ValueError, KeyError) as error:
        parser.exit(1, 'Calibration rejected: ' + str(error) + '\n')
