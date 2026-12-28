"""Reader for the game's PVFS archive format (data_ipad.vfs / data_iphone.vfs).

Layout (little-endian):
  0x00  char[4]  magic "FUFS"
  0x04  int32    flags; negative => names hashed case-insensitively
  0x08  uint32   entry count
  0x0C  entries[count] of {uint32 offset, uint32 name_hash, uint32 size},
        sorted by name_hash (PVFS::Find does a binary search)
File data follows the table, uncompressed and contiguous.
"""
import os
import struct


def find_vfs(app):
    """Return the archive in an app bundle (iPad: data_ipad.vfs, iPhone: data.vfs)."""
    for name in ("data_ipad.vfs", "data.vfs"):
        if os.path.exists(os.path.join(app, name)):
            return os.path.join(app, name)
    raise FileNotFoundError(f"no .vfs archive in {app}")


def read_vfs(path):
    with open(path, "rb") as f:
        data = f.read()
    magic, flags, count = struct.unpack_from("<4siI", data, 0)
    if magic != b"FUFS":
        raise ValueError(f"{path}: not a PVFS archive (magic {magic!r})")
    entries = [struct.unpack_from("<III", data, 12 + 12 * i) for i in range(count)]
    return data, entries, flags
