// TinyXML as far as the game's readers use it; the library itself is built from its own sources.
#ifndef MATCHING_TINYXML_MIN_H
#define MATCHING_TINYXML_MIN_H
#include "types.h"

enum TiXmlEncoding { TIXML_ENCODING_UNKNOWN, TIXML_ENCODING_UTF8, TIXML_ENCODING_LEGACY };
struct TiXmlStringRep { u32 size, capacity; char str[1]; };
struct TiXmlString {
    ~TiXmlString() { quit(); }
    void quit();
    TiXmlStringRep *rep;
};

class TiXmlElement;
class TiXmlNode {
public:
    enum { ELEMENT = 1 };
    const TiXmlNode *FirstChild(const char *value) const;
    const TiXmlNode *IterateChildren(const TiXmlNode *previous) const;
    TiXmlNode *FirstChild(const char *value)
    {
        return const_cast<TiXmlNode *>(((const TiXmlNode *)this)->FirstChild(value));
    }
    TiXmlNode *IterateChildren(TiXmlNode *previous)
    {
        return const_cast<TiXmlNode *>(((const TiXmlNode *)this)->IterateChildren(previous));
    }
    s32 Type() const { return type; }
    const char *Value() const { return value->str; }
    virtual ~TiXmlNode();
    u8 pad_4[0x14 - 4];
    s32 type;                           // 0x14
    u8 pad_18[0x20 - 0x18];
    TiXmlStringRep *value;              // 0x20
    u8 pad_24[0x2c - 0x24];
};
class TiXmlElement : public TiXmlNode {
public:
    const char *Attribute(const char *name) const;
    const char *Attribute(const char *name, s32 *value) const;
};
class TiXmlDocument : public TiXmlNode {
public:
    TiXmlDocument(const char *path);
    virtual ~TiXmlDocument() {}
    virtual void Print() const;         // not inline, so the vtable stays with the library
    bool LoadFile(TiXmlEncoding encoding);
    u8 pad_2c[0x34 - 0x2c];
    TiXmlString error_description;      // 0x34
    u8 pad_38[0x48 - 0x38];
};
#endif
