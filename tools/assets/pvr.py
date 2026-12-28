"""PowerVR textures (.pvr, header version 2) -> Pillow images."""
import struct

import texture2ddecoder
from PIL import Image

# PVR v2 pixel types used by this game.
PVR_RGBA4444, PVR_RGBA5551, PVR_RGBA8888, PVR_RGB565, PVR_PVRTC2, PVR_PVRTC4 = 0x10, 0x11, 0x12, 0x13, 0x18, 0x19


def _unpack16(raw, w, h, kind):
    px = struct.unpack(f"<{w * h}H", raw[: w * h * 2])
    out = bytearray(w * h * 4)
    for i, v in enumerate(px):
        if kind == PVR_RGBA4444:
            r, g, b, a = (v >> 12) & 15, (v >> 8) & 15, (v >> 4) & 15, v & 15
            out[i * 4:i * 4 + 4] = bytes((r * 17, g * 17, b * 17, a * 17))
        elif kind == PVR_RGBA5551:
            r, g, b, a = (v >> 11) & 31, (v >> 6) & 31, (v >> 1) & 31, v & 1
            out[i * 4:i * 4 + 4] = bytes((r * 255 // 31, g * 255 // 31, b * 255 // 31, a * 255))
        else:  # RGB565
            r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
            out[i * 4:i * 4 + 4] = bytes((r * 255 // 31, g * 255 // 63, b * 255 // 31, 255))
    return Image.frombytes("RGBA", (w, h), bytes(out))


def pvr_to_image(blob):
    hs, hgt, w, mips, flags, size, bpp = struct.unpack_from("<7I", blob, 0)
    kind = flags & 0xFF
    raw = blob[hs:]
    if kind in (PVR_PVRTC2, PVR_PVRTC4):
        if texture2ddecoder is None:
            return None
        bgra = texture2ddecoder.decode_pvrtc(raw, w, hgt, kind == PVR_PVRTC2)
        img = Image.frombytes("RGBA", (w, hgt), bgra, "raw", "BGRA")
    elif kind == PVR_RGBA8888:
        img = Image.frombytes("RGBA", (w, hgt), raw[: w * hgt * 4])
    elif kind in (PVR_RGBA4444, PVR_RGBA5551, PVR_RGB565):
        img = _unpack16(raw, w, hgt, kind)
    else:
        return None
    if flags & 0x10000:  # vertically flipped
        img = img.transpose(Image.FLIP_TOP_BOTTOM)
    return img
