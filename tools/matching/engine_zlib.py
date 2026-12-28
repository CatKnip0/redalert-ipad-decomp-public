"""Makes the two variants of zlib in the game from the public sources.

  python3 engine_zlib.py <zlib-1.2.1> <engine output folder> <zlib-1.2.2> <game output folder>

The engine library (1.2.1) leaves out the texts for return codes (z_errmsg). ERR_RETURN is redefined in
include/zlib_engine.h; the one place that stores such a text by itself is edited here. It also leaves out
inflateSetDictionary, which would be the second caller of updatewindow: the compiler puts updatewindow into inflate only
because nothing else calls it.

The game's own copy (1.2.2) is one translation unit: it takes the address of zcalloc and zcfree directly. It was compiled
as C++ (its enumerations are compared as signed numbers), so its definitions need prototypes, which cpp() makes. Its
error texts are not there, its modes keep the numbers of a build with gzip, and inflateInit2_ answers a wrong version with -15, not with Z_VERSION_ERROR (-6).
"""
import re, shutil, sys

src, dst, game_src, game_dst = sys.argv[1:5]


def copy(a, b):
    shutil.rmtree(b, ignore_errors=True)
    shutil.copytree(a, b)


def edit(path, old, new):
    with open(path, encoding="latin1", newline="") as f:
        t = f.read()
    if t.count(old) != 1:
        raise SystemExit("%s: %r found %d times" % (path, old, t.count(old)))
    with open(path, "w", encoding="latin1", newline="") as f:
        f.write(t.replace(old, new))


def cpp(t):
    """Old C function definitions become prototypes, and no variable is called `this`."""
    def head(m):
        types = {}
        for d in re.sub(r"(?s)/\*.*?\*/", "", m.group(3)).split(";"):
            first, *more = [" ".join(x.split()) for x in d.split(",")]
            if first:
                types[re.search(r"\w+$", first).group()] = first
                for x in more:                                              # "Bytef *a, *b": the type without its star
                    types[re.search(r"\w+$", x).group()] = re.match(r"[\w ]+(?= )", first).group() + " " + x
        return "%s(%s)\n{" % (m.group(1), ", ".join(types[x.strip()] for x in m.group(2).split(",")))
    t = re.sub(r"(?m)^((?:[A-Za-z_][\w *]*?)\b\w+)\s*\(([\w, \n]+)\)\n((?:[ \t]*[A-Za-z_][^;{}()#]*;[^\n{}]*\n)+)\{", head, t)
    return re.sub(r"\bthis\b", "here", t)


copy(src, dst)
edit(dst + "/deflate.c", "strm->msg = (char*)ERR_MSG(Z_MEM_ERROR);", "")
edit(dst + "/inflate.c", "int ZEXPORT inflateSetDictionary(", "#if 0\nint ZEXPORT inflateSetDictionary(")
edit(dst + "/inflate.c", "local unsigned syncsearch(have, buf, len)", "#endif\nlocal unsigned syncsearch(have, buf, len)")

copy(game_src, game_dst)
edit(game_dst + "/inflate.c", "return Z_VERSION_ERROR;", "return -15;")
for name in ("inflate.c", "inffast.c"):                             # no error texts: msg is cleared instead
    path = game_dst + "/" + name
    with open(path, encoding="latin1", newline="") as f:
        t, n = re.subn(r'strm->msg = \(char \*\)"[^"]*";', "strm->msg = Z_NULL;", f.read())
    if not n:
        raise SystemExit(path + ": no error texts found")
    with open(path, "w", encoding="latin1", newline="") as f:
        f.write(t)
for name in ("inftrees.h", "inflate.h"):
    # these two headers are meant to be read once per file
    guard = name.replace(".", "_").upper() + "_ONCE"
    edit(game_dst + "/" + name, "/* " + name, "#ifndef %s\n#define %s\n/* %s" % (guard, guard, name))
    with open(game_dst + "/" + name, "a", encoding="latin1", newline="") as f:
        f.write("#endif\n")
path = game_dst + "/inflate.h"            # the modes of the gzip header are numbered although its code is left out
with open(path, encoding="latin1", newline="") as f:
    t, n = re.subn(r"(?s)#ifdef GUNZIP\r?\n(    (?:FLAGS|LENGTH).*?)#endif\r?\n", r"\1", f.read())
if n != 2:
    raise SystemExit(path + ": the gzip modes not found")
with open(path, "w", encoding="latin1", newline="") as f:
    f.write(t)
FILES = "inffast", "inftrees", "adler32", "inflate", "uncompr", "zutil"
for name in FILES:
    path = game_dst + "/" + name + ".c"
    with open(path, encoding="latin1", newline="") as f:
        t = cpp(f.read().replace("\r\n", "\n"))
    with open(path, "w", encoding="latin1", newline="") as f:
        f.write(t)
edit(game_dst + "/inflate.c", "strm->state = (voidpf)state;", "strm->state = (struct internal_state FAR *)state;")
edit(game_dst + "/inflate.c", "dest->state = (voidpf)copy;", "dest->state = (struct internal_state FAR *)copy;")
with open(game_dst + "/all.cpp", "w", newline="") as f:
    f.write('extern "C" {\n' + "".join('#include "%s.c"\n' % n for n in FILES) + "}\n")
