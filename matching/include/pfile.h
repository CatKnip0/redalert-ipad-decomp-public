// PFile: the engine library's file.
#ifndef MATCHING_PFILE_H
#define MATCHING_PFILE_H
#include "types.h"

class PFile {                           // a file of the engine library
public:
    PFile();
    PFile(const char *name, s32 mode);
    virtual ~PFile();
    virtual bool IsOpen();                                                          // vt+0x08
    virtual s32 Read(void *to, s32 size);                                           // vt+0x0c
    virtual void Write(const void *from, s32 size);
    virtual s32 Seek(s32 offset, s32 from);                                         // vt+0x14
    virtual void v18(); virtual void v1c(); virtual u32 length();                   // vt+0x20
    s32 Open(const char *name, s32 mode);           // 0 when it opened
    void Close();
    u32 Size();
    static void Delete(const char *name, s32 where);
    u8 pad_4[8];
};
#endif
