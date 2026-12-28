// The sound device. Nearly all of its functions are inline in audio.h and appear in this file's code.
#include "audio.h"

@interface IPodWatcher {
    Class isa;
}
+ (id)alloc;
- (id)initWithAudioDevice:(void *)device;
@end

void copy_U8_to_U8(u8 *to, const u8 *from, u32 count, s32 volume)
{
    for (u8 *end = to + count; to != end; to++)
        *to = (char)(((*from++ - 128) * (u32)volume) >> 16) - 128;
}

void mix_U8_to_U8(u8 *to, const u8 *from, u32 count, s32 volume)
{
    for (u8 *end = to + count; to != end; to++) {
        s32 sample = *to + (s8)(((*from++ - 128) * (u32)volume) >> 16);
        if (sample < 0) sample = 0;
        else if (sample > 254) sample = 255;
        *to = sample;
    }
}

AudioDevice *CreateAudio(float musicVolume, float sfxVolume)
{
    return new AudioDevice(musicVolume, sfxVolume);
}

s32 AudioDevice::init()
{
    AudioSessionInitialize(CFRunLoopGetCurrent(), kCFRunLoopCommonModes, interrupt_listener, this);
    u32 size = 4, other;
    AudioSessionGetProperty('othr', &size, &other);
    if (other) music_enabled = 0;
    else music_enabled = 1;
    u32 category = 'ambi';
    AudioSessionSetProperty('acat', 4, &category);
    if (music_enabled == 1) music.create();
    sfx.create();
    ipod_watcher = [[IPodWatcher alloc] initWithAudioDevice:this];
    return 0;
}

inline OSStatus PCMFile::load_from_bundle(const char *folder, const char *name)
{
    BundleURL url;
    File_load_from_bundle(&url.url, folder, name);
    AudioFileID file;
    OSStatus status = AudioFileOpenURL(url.url, 1, 0, &file);
    u32 n = sizeof(format);
    AudioFileGetProperty(file, 'dfmt', &n, &format);
    u64 bytes;
    n = sizeof(bytes);
    AudioFileGetProperty(file, 'bcnt', &n, &bytes);
    size = bytes;
    data = new u8[size];
    if (!data)
        size = 0;
    else
        status = AudioFileReadBytes(file, 0, 0, &size, data);
    AudioFileClose(file);
    return status;
}

inline OSStatus VBRFile::load_from_bundle(const char *folder, const char *name)
{
    if (file) {
        AudioFileClose(file);
        file = 0;
    }
    File_load_from_bundle(&url.url, folder, name);
    OSStatus status = AudioFileOpenURL(url.url, 1, 0, &file);
    u32 n = sizeof(format);
    AudioFileGetProperty(file, 'dfmt', &n, &format);
    return status;
}

CFURLRef File_load_from_bundle(CFURLRef *url, const char *folder, const char *name)
{
    if (*url) {
        CFRelease(*url);
        *url = 0;
    }
    CFStringRef in = CFStringCreateWithCString(0, folder, 0x600);
    CFStringRef file = CFStringCreateWithCString(0, name, 0x600);
    *url = CFBundleCopyResourceURL(CFBundleGetMainBundle(), file, 0, in);
    CFRelease(file);
    CFRelease(in);
    return *url;
}
