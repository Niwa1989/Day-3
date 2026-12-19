from pathlib import Path
import struct
import os
import tempfile
MAGIC = b"TINYDB01"
HEADER_SIZE = len(MAGIC)
RECORD_HEADER = struct.Struct("<IIB")  # key size, value size, deleted flag
class TinyDB:
    def __init__(self, filename):
        self.path = Path(filename)
        self.index = {}  # key -> (value_offset, value_size)
        self._open_or_create()
        self._rebuild_index()
    def _open_or_create(self):
        if not self.path.exists() or self.path.stat().st_size == 0:
            with self.path.open("wb") as f:
                f.write(MAGIC)
                f.flush()
                os.fsync(f.fileno())
        with self.path.open("rb") as f:
            if f.read(HEADER_SIZE) != MAGIC:
                raise ValueError("Not a TinyDB file: bad magic header")
    def _rebuild_index(self):
        self.index.clear()
        with self.path.open("rb") as f:
            f.seek(HEADER_SIZE)
            while True:
                raw = f.read(RECORD_HEADER.size)
                if raw == b"":
                    break
                if len(raw) != RECORD_HEADER.size:
                    raise ValueError("Truncated record header")
                key_size, value_size, deleted = RECORD_HEADER.unpack(raw)
                if not 0 < key_size <= 1_000_000 or value_size > 64_000_000 or deleted not in (0, 1) or (deleted and value_size):
                    raise ValueError("Unreasonable record length")
                key_bytes = f.read(key_size)
                value_offset = f.tell()
                value_bytes = f.read(value_size)
                value_bytes.decode("utf-8")
                if len(key_bytes) != key_size or len(value_bytes) != value_size:
                    raise ValueError("Truncated record body")
                key = key_bytes.decode("utf-8")
                if deleted:
                    self.index.pop(key, None)
                else:
                    self.index[key] = (value_offset, value_size)
    def put(self, key, value):
        if not isinstance(key, str) or not key:
            raise ValueError("Key must be a non-empty string")
        if not isinstance(value, str):
            raise TypeError("Value must be a string")
        kb, vb = key.encode("utf-8"), value.encode("utf-8")
        if len(kb) > 1_000_000 or len(vb) > 64_000_000:
            raise ValueError("Record too large")
        with self.path.open("ab") as f:
            f.write(RECORD_HEADER.pack(len(kb), len(vb), 0))
            f.write(kb)
            value_offset = f.tell()
            f.write(vb)
            f.flush()
            os.fsync(f.fileno())
        self.index[key] = (value_offset, len(vb))
    def get(self, key):
        location = self.index.get(key)
        if location is None:
            return None
        offset, size = location
        with self.path.open("rb") as f:
            f.seek(offset)
            data = f.read(size)
        if len(data) != size:
            raise ValueError("Value is truncated")
        return data.decode("utf-8")
    def delete(self, key):
        if key not in self.index:
            return False
        kb = key.encode("utf-8")
        with self.path.open("ab") as f:
            f.write(RECORD_HEADER.pack(len(kb), 0, 1))
            f.write(kb)
            f.flush()
            os.fsync(f.fileno())
        del self.index[key]
        return True
    def items(self):
        for key in list(self.index):
            yield key, self.get(key)
    def compact(self):
        fd, temp_name = tempfile.mkstemp(dir=self.path.parent,
                                         prefix=self.path.name + ".")
        os.close(fd)
        temp_path = Path(temp_name)
        try:
            fresh = TinyDB.__new__(TinyDB)
            fresh.path = temp_path
            fresh.index = {}
            with temp_path.open("wb") as f:
                f.write(MAGIC)
            for key, value in self.items():
                fresh.put(key, value)
            os.replace(temp_path, self.path)
            self._rebuild_index()
        finally:
            if temp_path.exists():
                temp_path.unlink()
    def check(self):
        # Re-scan into a second index and compare with the live index.
        old = self.index.copy()
        try:
            self._rebuild_index()
            return old == self.index
        finally:
            self.index = old
def demo():
    db = TinyDB("students.tdb")
    db.put("student:101", "Anna;Group=IT-31")
    db.put("student:102", "Boris;Group=IT-31")
    db.put("student:101", "Anna;Group=IT-32")  # newer version wins
    print("101 =", db.get("student:101"))
    print("All records:")
    for key, value in db.items():
        print(key, "=>", value)
    print("Delete 102:", db.delete("student:102"))
    print("Check:", db.check())
    db.compact()
    print("After compaction:", list(db.items()))
if __name__ == "__main__":
    demo()
