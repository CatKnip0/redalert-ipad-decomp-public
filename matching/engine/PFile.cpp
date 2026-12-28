#include "pstreams.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

PStream *PFile_OpenVFS(PFile *file, const char *name, s32 mode);

enum { READ = 1, WRITE = 2, TRUNCATE = 4, CREATE = 8, EXCLUSIVE = 16 };

static inline void ForwardSlashes(char *name)
{
    char *p = PStrChr(name, '\\');
    if (p)
        for (; *p; p++)
            if (*p == '\\')
                *p = '/';
}

void PFile::Close()
{
    if (file != -1) {
        close(file);
        file = -1;
    }
    if (packed) {
        delete packed;
        packed = 0;
    }
}

PFile::~PFile()
{
    Close();
}

s32 PFile::Open(const char *name, s32 mode)
{
    char path[512], other[512];
    if (packed)
        return -1;
    if (file != -1)
        return -1;
    s32 how;
    if ((mode & (READ | WRITE)) == (READ | WRITE))
        how = O_RDWR;
    else if (!(mode & READ) && (mode & WRITE))
        how = O_WRONLY;
    else
        how = O_RDONLY;
    if (mode & CREATE)
        how |= O_CREAT;
    if (mode & EXCLUSIVE)
        how |= O_EXCL;
    if (mode & TRUNCATE)
        how |= O_TRUNC;

    bool inFolder = false;
    const char *folder;
    if (*name != '/') {
        if (mode & (WRITE | TRUNCATE | CREATE)) {
            folder = getenv("FUSEAPP_SAVEPATH");
            mkdir(folder, 0777);
        } else
            folder = getenv("FUSEAPPPATH");
        if (folder) {
            sprintf(path, "%s%s", folder, name);
            inFolder = true;
        } else
            sprintf(path, "%s", name);
    } else
        sprintf(path, "%s", name);
    ForwardSlashes(path);

    s32 opened;
    if (mode & CREATE)
        opened = open(path, how, 0644);
    else
        opened = open(path, how);
    if (opened < 0) {
        if (mode & (WRITE | TRUNCATE | CREATE))
            return -1;
        if (inFolder) {
            sprintf(path, "%s", name);
            ForwardSlashes(path);
        }
        packed = PFile_OpenVFS(this, path, mode);
        if (packed)
            return 0;
        if (!inFolder)
            goto fail;
        folder = getenv("FUSEAPP_SAVEPATH");
        if (!folder)
            return -1;
        sprintf(other, "%s%s", folder, path);
        opened = open(other, how);
        if (opened < 0)
            goto fail;
    }
    file = opened;
    return 0;
fail:
    return -1;
}

s32 PFile::Read(void *to, s32 size)
{
    if (packed)
        return packed->Read(to, size);
    return read(file, to, size);
}

s32 PFile::Write(const void *from, s32 size)
{
    if (packed)
        return packed->Write(from, size);
    return write(file, from, size);
}

s32 PFile::Seek(long offset, s32 from)
{
    if (packed)
        return packed->Seek(offset, from);
    if (from != 2)
        if (from != 1)
            from = 0;
    return lseek(file, offset, from);
}

s32 PFile::Size() const
{
    if (packed)
        return packed->Size();
    struct stat about;
    if (fstat(file, &about))
        return -1;
    return about.st_size;
}

bool PFile::IsOpen() const
{
    if (packed)
        return packed->IsOpen();
    return file != -1;
}

s32 PFile::Delete(const char *name, s32 mode)
{
    char path[256];
    if (*name != '/')
        sprintf(path, "%s%s", getenv("FUSEAPP_SAVEPATH"), name);
    else
        sprintf(path, "%s", name);
    ForwardSlashes(path);
    if (remove(path))
        return -1;
    return 0;
}

PFile::PFile() : file(-1), packed(0)
{
}

PFile::PFile(const char *name, s32 mode) : file(-1), packed(0)
{
    Open(name, mode);
}
