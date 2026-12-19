import struct
import tempfile
import unittest
from pathlib import Path
from tinydb import TinyDB

class TinyDBTests(unittest.TestCase):
    def test_persistence_and_compaction(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "test.tdb"
            db = TinyDB(path)
            db.put("студент", "Анна;ИТ-31")
            db.put("empty", "")
            for i in range(100):
                db.put("version", str(i))
            self.assertEqual(TinyDB(path).get("version"), "99")
            self.assertEqual(TinyDB(path).get("студент"), "Анна;ИТ-31")
            self.assertEqual(db.get("empty"), "")
            self.assertFalse(db.delete("missing"))
            self.assertTrue(db.delete("version"))
            db = TinyDB(path)
            self.assertIsNone(db.get("version"))
            before = dict(db.items())
            size = path.stat().st_size
            db.compact()
            self.assertLess(path.stat().st_size, size)
            self.assertEqual(dict(TinyDB(path).items()), before)
            self.assertTrue(db.check())

    def test_invalid_files(self):
        cases = [b"WRONG123", b"TINYDB01x",
                 b"TINYDB01" + struct.pack("<IIB", 1, 5, 0) + b"kx",
                 b"TINYDB01" + struct.pack("<IIB", 1, 0, 2) + b"k",
                 b"TINYDB01" + struct.pack("<IIB", 0, 0, 0),
                 b"TINYDB01" + struct.pack("<IIB", 1000001, 0, 0)]
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad.tdb"
            for data in cases:
                with self.subTest(data=data):
                    path.write_bytes(data)
                    with self.assertRaises(ValueError):
                        TinyDB(path)
                    self.assertEqual(path.read_bytes(), data)

if __name__ == "__main__":
    unittest.main()
