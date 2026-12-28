"""Minimal 32-bit little-endian Mach-O reader (enough for the RA iPad armv7 executable)."""
import hashlib
import struct

EXPECTED_SHA1 = "1cfff70df841d78427f04b5d45e1a49b07a3b9c0"


class MachO:
    def __init__(self, path):
        self.data = open(path, "rb").read()
        d = self.data
        magic, self.cputype, self.cpusubtype, self.filetype, ncmds, _, self.flags = struct.unpack("<7I", d[:28])
        if magic != 0xFEEDFACE:
            raise ValueError("not a 32-bit little-endian Mach-O (fat binaries must be thinned to armv7 first)")
        self.segments = []   # (name, vmaddr, vmsize, fileoff, filesize)
        self.sections = []   # (segname, sectname, addr, size, offset)
        self.commands = []   # (cmd, raw bytes)
        off = 28
        for _ in range(ncmds):
            cmd, size = struct.unpack("<2I", d[off:off + 8])
            body = d[off:off + size]
            self.commands.append((cmd, body))
            if cmd == 0x1:  # LC_SEGMENT
                name = body[8:24].rstrip(b"\0").decode()
                vm, vs, fo, fs = struct.unpack("<4I", body[24:40])
                self.segments.append((name, vm, vs, fo, fs))
                nsect = struct.unpack("<I", body[48:52])[0]
                for j in range(nsect):
                    sb = body[56 + 68 * j:56 + 68 * (j + 1)]
                    sect = sb[0:16].rstrip(b"\0").decode()
                    seg = sb[16:32].rstrip(b"\0").decode()
                    addr, ssize, soff = struct.unpack("<3I", sb[32:44])
                    self.sections.append((seg, sect, addr, ssize, soff))
            off += size

    def symbols(self):
        """Defined symbols from LC_SYMTAB: {address (Thumb bit cleared): name}."""
        out = {}
        for cmd, body in self.commands:
            if cmd != 0x2:
                continue
            symoff, nsyms, stroff, strsize = struct.unpack("<4I", body[8:24])
            for i in range(nsyms):
                strx, ntype, nsect, ndesc, value = struct.unpack("<IBBhI", self.data[symoff + 12 * i:symoff + 12 * i + 12])
                if ntype & 0xE0 or (ntype & 0x0E) != 0x0E:  # skip stabs and undefined
                    continue
                e = self.data.index(b"\0", stroff + strx)
                out[value & ~1] = self.data[stroff + strx:e].decode("latin-1")
        return out

    def exports(self):
        """Symbols in the dyld export trie: {address (Thumb bit cleared): name}."""
        out = {}
        for cmd, body in self.commands:
            if cmd not in (0x22, 0x80000022):
                continue
            exp_off, exp_size = struct.unpack("<2I", body[40:48])
            trie = self.data[exp_off:exp_off + exp_size]

            def uleb(i):
                r = sh = 0
                while True:
                    b = trie[i]
                    i += 1
                    r |= (b & 0x7F) << sh
                    sh += 7
                    if b < 0x80:
                        return r, i
            todo = [(0, "")]
            while todo:
                node, prefix = todo.pop()
                size, i = uleb(node)
                if size:
                    flags, j = uleb(i)
                    addr, _ = uleb(j)
                    out[(addr + 0x1000) & ~1] = prefix  # offsets are from the Mach-O header (vm 0x1000)
                i += size
                n = trie[i]
                i += 1
                for _ in range(n):
                    e = trie.index(b"\0", i)
                    edge = trie[i:e].decode("latin-1")
                    child, i = uleb(e + 1)
                    todo.append((child, prefix + edge))
        return out

    def binds(self):
        """Non-lazy and weak dyld binds: {address: symbol name} (pure virtual slots, typeinfo vtables...)."""
        out = {}
        for cmd, body in self.commands:
            if cmd not in (0x22, 0x80000022):
                continue
            _, _, bind_off, bind_size, weak_off, weak_size = struct.unpack("<6I", body[8:32])
            for off, size in ((bind_off, bind_size), (weak_off, weak_size)):
                if size:
                    self._run_binds(self.data[off:off + size], out)
        return out

    def _run_binds(self, ops, out):
        segs = [s for s in self.segments]
        i, sym, seg, addr = 0, None, 0, 0

        def uleb():
            nonlocal i
            r = sh = 0
            while True:
                b = ops[i]
                i += 1
                r |= (b & 0x7F) << sh
                sh += 7
                if b < 0x80:
                    return r
        while i < len(ops):
            b = ops[i]
            i += 1
            op, imm = b & 0xF0, b & 0x0F
            if op == 0x00:  # DONE (also pads the stream)
                continue
            elif op in (0x10, 0x30):  # SET_DYLIB_ORDINAL_IMM / SPECIAL_IMM
                pass
            elif op == 0x20:  # SET_DYLIB_ORDINAL_ULEB
                uleb()
            elif op == 0x40:  # SET_SYMBOL_TRAILING_FLAGS_IMM
                e = ops.index(b"\0", i)
                sym = ops[i:e].decode("latin-1")
                i = e + 1
            elif op == 0x50:  # SET_TYPE_IMM
                pass
            elif op == 0x60:  # SET_ADDEND_SLEB
                while ops[i] & 0x80:
                    i += 1
                i += 1
            elif op == 0x70:  # SET_SEGMENT_AND_OFFSET_ULEB
                seg = imm
                addr = segs[seg][1] + uleb()
            elif op == 0x80:  # ADD_ADDR_ULEB
                addr = (addr + uleb()) & 0xFFFFFFFF
            elif op == 0x90:  # DO_BIND
                out[addr] = sym
                addr += 4
            elif op == 0xA0:  # DO_BIND_ADD_ADDR_ULEB
                out[addr] = sym
                addr = (addr + 4 + uleb()) & 0xFFFFFFFF
            elif op == 0xB0:  # DO_BIND_ADD_ADDR_IMM_SCALED
                out[addr] = sym
                addr += 4 + imm * 4
            elif op == 0xC0:  # DO_BIND_ULEB_TIMES_SKIPPING_ULEB
                count, skip = uleb(), uleb()
                for _ in range(count):
                    out[addr] = sym
                    addr += 4 + skip

    def sha1(self):
        return hashlib.sha1(self.data).hexdigest()

    def section(self, seg, sect):
        for s in self.sections:
            if s[0] == seg and s[1] == sect:
                return s
        return None

    def in_section(self, addr, seg, sect):
        s = self.section(seg, sect)
        return s is not None and s[2] <= addr < s[2] + s[3]

    def off(self, addr):
        for name, vm, vs, fo, fs in self.segments:
            if vm <= addr < vm + fs:
                return addr - vm + fo
        return None

    def u32(self, addr):
        o = self.off(addr)
        return None if o is None else struct.unpack("<I", self.data[o:o + 4])[0]

    def i32(self, addr):
        o = self.off(addr)
        return None if o is None else struct.unpack("<i", self.data[o:o + 4])[0]

    def cstr(self, addr):
        o = self.off(addr)
        if o is None:
            return None
        e = self.data.index(b"\0", o)
        return self.data[o:e].decode("latin-1")
