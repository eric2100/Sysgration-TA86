import unittest
from decode import decode


class DecoderTest(unittest.TestCase):
    def test_both_formats(self):
        for i, (code, psi) in enumerate(zip(["5D", "5F", "60", "61"], [33.7, 34.4, 34.8, 35.1]), 1):
            sensor = f"1A00{i}"
            beacon = "0067F911D996690800200C9A66" + sensor[1:] + "BF" + code + "9C"
            ascii_record = ("8A0F" + sensor[1:] + code + "3FA4").encode().hex() + "30980080"
            for raw in (beacon, ascii_record):
                self.assertEqual(decode(sensor, raw), (psi, 23))
                for bad in (raw[:-2], "00"*18, raw + "00"):
                    self.assertRaises(ValueError, decode, sensor, bad)
                self.assertRaises(ValueError, decode, "1FFFF", raw)

    def test_sentinels(self):
        prefix = "0067F911D996690800200C9A66A001"
        self.assertEqual(decode("1A001", prefix+"FF609C"), (34.8, None))
        self.assertRaises(ValueError, decode, "1A001", prefix+"BFFF9C")


if __name__ == "__main__":
    unittest.main()
