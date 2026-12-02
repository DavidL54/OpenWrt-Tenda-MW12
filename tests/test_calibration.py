# SPDX-License-Identifier: GPL-2.0-only
import importlib.util
from pathlib import Path
import struct
import unittest
import zlib

spec = importlib.util.spec_from_file_location('calibration', Path(__file__).resolve().parents[1] / 'scripts/extract_calibration.py')
cal = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cal)


def factory_fields():
    fields = {}
    for radio in range(3):
        prefix = f'HW_WLAN{radio}_'
        # Locally administered synthetic identities, never a device address.
        fields[prefix + 'WLAN_ADDR'] = '02000000000' + str(radio)
        for key, value in {'11N_XCAP': '30', '11N_THER': '25', '11N_THER_2': '26',
                           '11N_TSSI_ENABLE': '0', 'REG_DOMAIN': '3', '11N_PA_TYPE': '0'}.items():
            fields[prefix + key] = value
        if radio == 2:
            for key in ('CCK_A', 'CCK_B', 'HT40_1S_A', 'HT40_1S_B',
                        'DIFF_OFDM', 'DIFF_HT20', 'DIFF_HT40_2S'):
                fields[prefix + 'TX_POWER_' + key] = '20' * 13
        else:
            for chain in ('A', 'B'):
                fields[prefix + 'TX_POWER_5G_HT40_1S_' + chain] = '20' * 177
                fields[prefix + 'TX_POWER_TSSI_5G_HT40_1S_' + chain] = 'fe' * 177
                for width in ('20BW1S_OFDM1T', '40BW2S_20BW2S',
                              '80BW1S_160BW1S', '80BW2S_160BW2S'):
                    fields[prefix + 'TX_POWER_DIFF_5G_' + width + '_' + chain] = '12' * 14
    return fields


def cfg_blob(fields, extra=b''):
    data = bytearray(cal.CFG_SIZE)
    text = b'\0'.join((k + '=' + v).encode() for k, v in fields.items()) + b'\0' + extra
    data[8:8 + len(text)] = text
    struct.pack_into('>I', data, 0, zlib.crc32(data[8:]))
    return data


class CalibrationTests(unittest.TestCase):
    def test_roundtrip_crc_and_wire_layout(self):
        fields = factory_fields()
        data = cfg_blob(fields)
        self.assertEqual(cal.fields_from_backup(data), fields)
        blobs = cal.make_blobs(fields)
        self.assertEqual(len(blobs['tenda-mw12-8192fu-cal.bin']), 118)
        for port in (0, 1):
            blob = blobs[f'tenda-mw12-pcie{port}-cal.bin']
            self.assertEqual(len(blob), 2384)
            self.assertEqual(blob[:8], b'MW12PC01')
            self.assertEqual(blob[8:10], bytes([port, 3 if port == 0 else 2]))
            self.assertEqual(struct.unpack_from('>I', blob, 28)[0], zlib.crc32(blob[:28] + blob[32:]))
            self.assertEqual(blob[32 + 392:32 + 392 + 177], b'\xfe' * 177)

    def test_corruption_rejected(self):
        data = cfg_blob(factory_fields())
        data[100] ^= 1
        with self.assertRaises(ValueError):
            cal.fields_from_backup(data)

    def test_duplicate_rejected(self):
        with self.assertRaises(ValueError):
            cal.fields_from_backup(cfg_blob(factory_fields(), b'HW_WLAN0_11N_XCAP=30\0'))

    def test_ecc_tail_ignored(self):
        data = cfg_blob(factory_fields())
        data[0xf400:] = b'\xff' * 0xc00
        self.assertEqual(cal.fields_from_backup(data), factory_fields())

    def test_scalar_and_identity_rejected(self):
        for key, value in (('HW_WLAN2_11N_XCAP', '64'),
                           ('HW_WLAN1_WLAN_ADDR', '000000000000'),
                           ('HW_WLAN0_REG_DOMAIN', '0')):
            fields = factory_fields()
            fields[key] = value
            with self.assertRaises(ValueError):
                cal.make_blobs(fields)

    def test_decimal_difference_and_vendor_bound(self):
        data = cal.expand_difference('12' * 14)
        self.assertEqual(data[35:40], b'\x0c' * 5)
        self.assertEqual(data[169:], bytes(27))
        with self.assertRaises(ValueError):
            cal.expand_difference('ab' * 14)


if __name__ == '__main__':
    unittest.main()
