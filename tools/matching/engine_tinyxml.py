"""Makes the engine library's variant of TinyXML 2.5.3 from the public source.

  python3 engine_tinyxml.py <tinyxml_2_5_3> <output folder>
The binary has TiXmlString's quit() and init() as functions of their own, where the public header defines them inline, and reads documents
through the engine's PFile (which stays a FILE * in the declarations here, so that the names agree with the public ones).
"""
import shutil, sys

src, dst = sys.argv[1:3]
shutil.rmtree(dst, ignore_errors=True)
shutil.copytree(src, dst)


def edit(name, change):
    with open(dst + "/" + name, encoding="latin1", newline="") as f:
        t = f.read()
    with open(dst + "/" + name, "w", encoding="latin1", newline="") as f:
        f.write(change(t))


OUT = ["void init(size_type sz, size_type cap)", "void quit()"]        # inline in the public header


def take(t, name):
    i = t.index(name)
    depth = 0
    for k in range(t.index("{", i), len(t)):
        depth += (t[k] == "{") - (t[k] == "}")
        if depth == 0:
            return t[:i] + name + ";" + t[k + 1:], t[i:k + 1]
    raise SystemExit(name + " not found")


moved = {}


def header(t):
    for name in OUT:
        t, moved[name] = take(t, name)
    return t


def body(t):
    i = t.index("void TiXmlString::reserve")
    return t[:i] + "".join(moved[n].replace("void ", "void TiXmlString::", 1) + "\n\n\n" for n in reversed(OUT)) + t[i:]


LOAD = [
    ('#include "tinyxml.h"\n', '#include "tinyxml.h"\n#include "pfile.h"\n'),
    ("""	FILE* file = TiXmlFOpen( value.c_str (), "rb" );	

	if ( file )
	{
		bool result = LoadFile( file, encoding );
		fclose( file );
		return result;
""", """	PFile file;

	if ( file.Open( value.c_str (), 1 ) == 0 )
	{
		bool result = LoadFile( (FILE*) &file, encoding );
		file.Close();
		return result;
"""),
    ("""bool TiXmlDocument::LoadFile( FILE* file, TiXmlEncoding encoding )
{
""", """bool TiXmlDocument::LoadFile( FILE* _file, TiXmlEncoding encoding )
{
	PFile* file = (PFile*) _file;
"""),
    ("""	long length = 0;
	fseek( file, 0, SEEK_END );
	length = ftell( file );
	fseek( file, 0, SEEK_SET );
""", """	int length = file->Seek( 0, SEEK_END );
	file->Seek( 0, SEEK_SET );
"""),
    ("fread( buf, length, 1, file ) != 1", "file->Read( buf, length ) != length"),
]


def load(t):
    crlf = "\r\n" in t
    t = t.replace("\r\n", "\n")
    for old, new in LOAD:
        if t.count(old) != 1:
            raise SystemExit("not found once: " + old)
        t = t.replace(old, new)
    return t.replace("\n", "\r\n") if crlf else t


edit("tinyxml.cpp", load)
edit("tinystr.h", header)
edit("tinystr.cpp", body)
