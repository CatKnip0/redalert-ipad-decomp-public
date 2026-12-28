"""Filename hash used by the game's PVFS archive (reversed from PVFS::Hash)."""

M = 0xFFFFFFFF


def vfs_hash(name: str, case_insensitive: bool = True) -> int:
    b = name.encode("latin-1")
    if b[:1] in (b"/", b"\\"):
        b = b[1:]
    h = 0
    for c in b:
        if c == 0x5C:  # '\' -> '/'
            c = 0x2F
        elif case_insensitive and 0x61 <= c <= 0x7A:
            c -= 0x20
        h = (h * 67 + c - 0x71) & M
    return h
