// Sound: the device, its two queues (effects and music), the files and the game's calls that play them.
#ifndef MATCHING_AUDIO_H
#define MATCHING_AUDIO_H
#include "types.h"

// ---- AudioToolbox and CoreFoundation
typedef struct OpaqueAudioQueue *AudioQueueRef;
typedef struct OpaqueAudioFileID *AudioFileID;
typedef const struct __CFURL *CFURLRef;
typedef const struct __CFString *CFStringRef;
typedef const struct __CFRunLoop *CFRunLoopRef;
typedef s32 OSStatus;

struct AudioStreamBasicDescription {
    double sample_rate;
    u32 format, format_flags, bytes_per_packet, frames_per_packet, bytes_per_frame, channels, bits, reserved;
};
struct AudioStreamPacketDescription;
struct AudioQueueBuffer {
    u32 capacity;
    u8 *data;
    u32 size;
    void *user_data;
    u32 packet_capacity;
    AudioStreamPacketDescription *packets;
    u32 packet_count;
};
typedef void (*AudioQueueCallback)(void *user, AudioQueueRef queue, AudioQueueBuffer *buffer);
typedef void (*AudioQueueListener)(void *user, AudioQueueRef queue, u32 property);
typedef void (*AudioSessionListener)(void *user, u32 state);

extern "C" {
OSStatus AudioQueueNewOutput(const AudioStreamBasicDescription *format, AudioQueueCallback callback, void *user,
                             CFRunLoopRef loop, CFStringRef mode, u32 flags, AudioQueueRef *queue);
OSStatus AudioQueueSetParameter(AudioQueueRef queue, u32 parameter, float value);
OSStatus AudioQueueSetProperty(AudioQueueRef queue, u32 property, const void *data, u32 size);
OSStatus AudioQueueAddPropertyListener(AudioQueueRef queue, u32 property, AudioQueueListener listener, void *user);
OSStatus AudioQueueAllocateBuffer(AudioQueueRef queue, u32 size, AudioQueueBuffer **buffer);
OSStatus AudioQueueAllocateBufferWithPacketDescriptions(AudioQueueRef queue, u32 size, u32 packets, AudioQueueBuffer **buffer);
OSStatus AudioQueueEnqueueBuffer(AudioQueueRef queue, AudioQueueBuffer *buffer, u32 packets, const AudioStreamPacketDescription *d);
OSStatus AudioQueuePrime(AudioQueueRef queue, u32 frames, u32 *prepared);
OSStatus AudioQueueStart(AudioQueueRef queue, const void *time);
OSStatus AudioQueueFlush(AudioQueueRef queue);
OSStatus AudioQueuePause(AudioQueueRef queue);
OSStatus AudioQueueStop(AudioQueueRef queue, u8 now);
OSStatus AudioQueueDispose(AudioQueueRef queue, u8 now);
OSStatus AudioSessionInitialize(CFRunLoopRef loop, CFStringRef mode, AudioSessionListener listener, void *user);
OSStatus AudioSessionSetActive(u8 active);
OSStatus AudioSessionGetProperty(u32 property, u32 *size, void *data);
OSStatus AudioSessionSetProperty(u32 property, u32 size, const void *data);
OSStatus AudioFileOpenURL(CFURLRef url, s32 permissions, u32 type, AudioFileID *file);
OSStatus AudioFileGetProperty(AudioFileID file, u32 property, u32 *size, void *data);
OSStatus AudioFileReadBytes(AudioFileID file, u8 cache, s64 start, u32 *bytes, void *to);
OSStatus AudioFileReadPacketData(AudioFileID file, u8 cache, u32 *bytes, AudioStreamPacketDescription *d, s64 start,
                                 u32 *packets, void *to);
OSStatus AudioFileClose(AudioFileID file);
CFRunLoopRef CFRunLoopGetCurrent();
extern const CFStringRef kCFRunLoopCommonModes;
CFStringRef CFStringCreateWithCString(const void *allocator, const char *text, u32 encoding);
void *CFBundleGetMainBundle();
CFURLRef CFBundleCopyResourceURL(void *bundle, CFStringRef name, CFStringRef type, CFStringRef folder);
void CFRelease(const void *object);
int puts(const char *text);
s32 time(s32 *t);
}

extern s32 g_IsIOS4Plus;

CFURLRef File_load_from_bundle(CFURLRef *url, const char *folder, const char *name);

// ---- sources of samples
struct IPCMAudioSource {
    virtual ~IPCMAudioSource() {}
    virtual void Read(u32 offset, u8 **data, u32 *size) = 0;                        // vt+0x08
};
class PCMFile : public IPCMAudioSource {    // a sound effect, whole in memory: 8 bit mono at 11025 Hz
public:
    PCMFile() { data = 0; size = 0; }
    virtual ~PCMFile() { if (data) delete[] data; data = 0; }
    virtual void Read(u32 offset, u8 **to, u32 *count)
    {
        if (!data) { *count = 0; return; }
        *to = data + offset;
        if (*count > size - offset) *count = size - offset;
    }
    OSStatus load_from_bundle(const char *folder, const char *name);
    AudioStreamBasicDescription format;     // 0x04
    u8 *data;                               // 0x2c
    u32 size;                               // 0x30
};

struct IVBRAudioSource {
    virtual ~IVBRAudioSource() {}
    virtual void read(u32 packet, AudioStreamPacketDescription *d, u32 *packets, void *to, u32 *bytes) = 0;    // vt+0x08
};
struct BundleURL {
    BundleURL() : url(0) {}
    __attribute__((always_inline)) ~BundleURL() { if (url) { CFRelease(url); url = 0; } }
    CFURLRef url;
};
class VBRFile : public IVBRAudioSource {    // a music track, read from disk while it plays
public:
    __attribute__((always_inline)) VBRFile() { cache = true; file = 0; }
    virtual ~VBRFile() { if (file) { AudioFileClose(file); file = 0; } }
    virtual void read(u32 packet, AudioStreamPacketDescription *d, u32 *packets, void *to, u32 *bytes)
    {
        AudioFileReadPacketData(file, cache, bytes, d, packet, packets, to);
    }
    OSStatus load_from_bundle(const char *folder, const char *name);
    BundleURL url;                          // 0x04
    AudioFileID file;                       // 0x08
    AudioStreamBasicDescription format;     // 0x0c
    bool cache;                             // 0x34
};

// ---- what is playing
enum {
    PLAY_LOOP = 1,
    PLAY_ACTIVE = 2,
    PLAY_STOP = 4,                          // end at the next buffer
    PLAY_RESTART = 8,                       // start over even if this sound is already playing
};

class AudioDevice;

inline u32 OtherAudioPlaying()
{
    u32 size = 4, other;
    AudioSessionGetProperty('othr', &size, &other);
    return other;
}

class PCMPlayer {                           // one playing sound effect; every entity owns one
public:
    PCMPlayer() : position(0), flags(0), sound(0) {}
    virtual void read(u8 **data, u32 *size)
    {
        if (!sound) { *size = 0; return; }
        if (flags & PLAY_STOP) {
            flags &= ~PLAY_STOP;
            *size = 0;
            return;
        }
        u32 n = *size;
        sound->Read(position, data, &n);
        if ((flags & PLAY_LOOP) && n == 0) {
            position = 0;
            sound->Read(0, data, size);
        } else
            *size = n;
        position += *size;
    }
    void Play(IPCMAudioSource *what, s32 how, AudioDevice *device, s32 loudness);
    s32 position;                           // 0x04
    u32 flags;                              // 0x08
    s32 volume;                             // 0x0c: 16.16
    IPCMAudioSource *sound;                 // 0x10
};

struct VBRPlayer {                          // the music that is playing
    void Read(AudioStreamPacketDescription *d, u32 *packets, void *to, u32 *bytes)
    {
        if (!sound || (flags & PLAY_STOP)) {
            puts("MP3Player::read force stop");
            *bytes = 0;
            *packets = 0;
            return;
        }
        u32 n = *packets, b = *bytes;
        sound->read(position, d, &n, to, &b);
        if ((flags & PLAY_LOOP) && n == 0) {
            position = 0;
            sound->read(0, d, packets, to, bytes);
        } else {
            *packets = n;
            *bytes = b;
        }
        position += *packets;
    }
    s32 position;
    u32 flags;                              // +4
    IVBRAudioSource *sound;                 // +8
};

// ---- the two queues
template <int N>
class AudioChannel {                        // a system audio queue and its N buffers
public:
    AudioChannel(float loudness) : queue(0), busy(0), volume(loudness) {}
    virtual ~AudioChannel() { Dispose(); }
    virtual bool Fill(AudioQueueBuffer *buffer) = 0;                                // vt+0x08
    void SetVolume(s32 loudness)
    {
        volume = loudness * (1.0f / 65536);
        if (queue) AudioQueueSetParameter(queue, 1, volume);
    }
    void Dispose()
    {
        if (queue) {
            AudioQueueStop(queue, 1);
            AudioQueueDispose(queue, 1);
            queue = 0;
        }
    }
    void Create()
    {
        Dispose();
        CFRunLoopRef loop = CFRunLoopGetCurrent();
        AudioQueueNewOutput(&format, BufferDone, this, loop, kCFRunLoopCommonModes, 0, &queue);
        AudioQueueSetParameter(queue, 1, volume);
        if (!g_IsIOS4Plus) {
            u32 policy = 0x1800;
            AudioQueueSetProperty(queue, 'dcbf', &policy, 4);
        }
        busy = 0;
        AudioQueueAddPropertyListener(queue, 'aqrn', RunningChanged, this);
    }
    AudioQueueBuffer *AcquireBuffer()
    {
        for (s32 i = 0; i < N; i++)
            if (!(busy & (1 << i))) {
                busy |= 1 << i;
                return buffers[i];
            }
        return 0;
    }
    void ReleaseBuffer(AudioQueueBuffer *buffer)
    {
        for (s32 i = 0; i < N; i++)
            if (buffers[i] == buffer) busy &= ~(1 << i);
    }
    bool AI_Init()
    {
        u32 was = busy;
        AudioQueueBuffer *buffer;
        while ((buffer = AcquireBuffer()) != 0 && Fill(buffer))
            ;
        if (!was) {
            AudioQueuePrime(queue, 0, 0);
            AudioQueueStart(queue, 0);
        }
        return true;
    }
    bool EnqueueBuffer(AudioQueueBuffer *buffer)
    {
        if (buffer->packet_count || buffer->size) {
            AudioQueueEnqueueBuffer(queue, buffer, 0, 0);
            return true;
        }
        ReleaseBuffer(buffer);
        if (!busy) {
            AudioQueueFlush(queue);
            AudioQueuePause(queue);
        }
        return false;
    }
    static void BufferDone(void *user, AudioQueueRef queue, AudioQueueBuffer *buffer) { ((AudioChannel *)user)->Fill(buffer); }
    static void RunningChanged(void *user, AudioQueueRef queue, u32 property) {}
    AudioStreamBasicDescription format;     // 0x04
    AudioQueueRef queue;                    // 0x2c
    AudioQueueBuffer *buffers[N];           // 0x30
    u32 busy;                               // 0x38: a bit for each buffer the system has
    float volume;                           // 0x3c
};

void copy_U8_to_U8(u8 *to, const u8 *from, u32 count, s32 volume);
void mix_U8_to_U8(u8 *to, const u8 *from, u32 count, s32 volume);

template <int N>
class PCMAudioChannel : public AudioChannel<N> {       // the effects, mixed by the game into one queue
public:
    PCMAudioChannel(float loudness, s32 most)
        : AudioChannel<N>(loudness), max_channels(most), channel_count(0), channels(new PCMPlayer *[most]) {}
    virtual ~PCMAudioChannel()
    {
        if (channels) { delete channels; channels = 0; }
        this->Dispose();
    }
    void create()
    {
        this->format.sample_rate = 11025;
        this->format.format_flags = 8;
        this->format.format = 'lpcm';
        this->format.bits = 8;
        this->format.bytes_per_packet = 1;
        this->format.frames_per_packet = 1;
        this->format.bytes_per_frame = 1;
        this->format.channels = 1;
        this->format.reserved = 0;
        this->Create();
        AudioQueueAllocateBuffer(this->queue, 0x800, &this->buffers[0]);
        AudioQueueAllocateBuffer(this->queue, 0x800, &this->buffers[1]);
    }
    bool play(PCMPlayer *player)
    {
        if (!this->queue) return false;
        u32 n = channel_count;
        u32 most = max_channels;
        if (player && n < most && player->sound) {
            channels[n] = player;
            channel_count = n + 1;
            player->flags |= PLAY_ACTIVE;
            if (this->busy != 3) this->AI_Init();
            return true;
        }
        return false;
    }
    bool RemoveChannel(PCMPlayer *player)
    {
        for (s32 i = 0; i != channel_count; i++) {
            if (channels[i] == player) {
                player->flags &= ~PLAY_ACTIVE;
                channels[i] = channels[--channel_count];
                return true;
            }
        }
        return false;
    }
    void RemoveAllChannels()
    {
        for (u32 i = 0; i < (u32)channel_count; i++)
            channels[i]->flags &= ~PLAY_ACTIVE;
        channel_count = 0;
        AudioQueueStop(this->queue, 1);
        this->busy = 0;
    }
    virtual bool Fill(AudioQueueBuffer *buffer)
    {
        buffer->size = 0;
        while (channel_count) {
            u32 n = buffer->capacity;
            u8 *data;
            channels[0]->read(&data, &n);
            if (n) {
                buffer->size = n;
                copy_U8_to_U8(buffer->data, data, n, channels[0]->volume);
                break;
            }
            channels[0]->flags &= ~PLAY_ACTIVE;
            channel_count--;
            channels[0] = channels[channel_count];
        }
        u32 i = 1;
        while (i < (u32)channel_count) {
            u32 n = buffer->capacity;
            u8 *data;
            channels[i]->read(&data, &n);
            if (!n) {
                channels[i]->flags &= ~PLAY_ACTIVE;
                channel_count--;
                channels[i] = channels[channel_count];
                if (i >= (u32)channel_count)
                    break;
                continue;
            }
            if (n <= buffer->size)
                mix_U8_to_U8(buffer->data, data, n, channels[i]->volume);
            else {
                mix_U8_to_U8(buffer->data, data, buffer->size, channels[i]->volume);
                // the original copies over the part just mixed, not the part after it
                copy_U8_to_U8(buffer->data, data, buffer->size, channels[i]->volume);
                buffer->size = n;
            }
            i++;
        }
        return this->EnqueueBuffer(buffer);
    }
    s32 max_channels;                       // 0x40
    s32 channel_count;                      // 0x44
    PCMPlayer **channels;                   // 0x48
};

template <int N>
class VBRAudioChannel : public AudioChannel<N> {       // the music queue: MP3 packets
public:
    VBRAudioChannel(float loudness) : AudioChannel<N>(loudness), playing(0) {}
    void create()
    {
        this->format.sample_rate = 44100;
        this->format.format = '.mp3';
        this->format.format_flags = 0;
        this->format.channels = 2;
        this->format.bytes_per_packet = 0;
        this->format.frames_per_packet = 0;
        this->format.bytes_per_frame = 0;
        this->format.bits = 0;
        this->format.reserved = 0;
        this->Create();
        AudioQueueAllocateBufferWithPacketDescriptions(this->queue, 0x4000, 0x40, &this->buffers[0]);
        AudioQueueAllocateBufferWithPacketDescriptions(this->queue, 0x4000, 0x40, &this->buffers[1]);
    }
    bool Play(VBRPlayer *what)
    {
        if (!this->queue) return false;
        if (this->busy != 3 && Playable(what)) {
            what->flags |= PLAY_ACTIVE;
            playing = what;
            this->AI_Init();
            return true;
        }
        return false;
    }
    static bool Playable(VBRPlayer *what) { return what && what->sound; }
    void Release(VBRPlayer *what) { if (what == playing) what->flags &= ~PLAY_ACTIVE; }
    void Resume()
    {
        if (playing && playing->sound && (playing->flags & PLAY_ACTIVE)) this->AI_Init();
    }
    void SetLastLoop()
    {
        if (playing && (playing->flags & PLAY_ACTIVE)) {
            playing->flags &= ~PLAY_ACTIVE;
            playing = 0;
        }
        AudioQueueStop(this->queue, 1);
        this->busy = 0;
    }
    virtual bool Fill(AudioQueueBuffer *buffer)
    {
        buffer->size = buffer->capacity;
        buffer->packet_count = buffer->packet_capacity;
        if (playing) playing->Read(buffer->packets, &buffer->packet_count, buffer->data, &buffer->size);
        return this->EnqueueBuffer(buffer);
    }
    VBRPlayer *playing;                     // 0x40
};

// ---- the device
class IAudio {
public:
    virtual ~IAudio() {}
    virtual VBRFile *load_vbr(const char *folder, const char *name) = 0;           // vt+0x08
    virtual void play(VBRPlayer *music) = 0;
    virtual u8 StopMusic(VBRPlayer *music) = 0;                                   // vt+0x10
    virtual void SetVBRVolume(s32 volume) = 0;
    virtual PCMFile *LoadPCM(const char *folder, const char *name) = 0;             // vt+0x18
    virtual void play(PCMPlayer *player) = 0;
    virtual void RemoveChannel(PCMPlayer *player) = 0;                              // vt+0x20
    virtual void SetPCMVolume(s32 volume) = 0;
    virtual void stop() = 0;                                                     // vt+0x28
    virtual void focus(bool on) = 0;
    virtual bool cooperative_levels(s32 on, bool unlessOther) = 0;                     // vt+0x30
    virtual s32 cooperative_levels() = 0;
    virtual void SetMusicCallback(void (*callback)(s32 enabled)) = 0;               // vt+0x38
};

class AudioDevice : public IAudio {
public:
    AudioDevice(float musicVolume, float sfxVolume)
        : music(musicVolume), sfx(sfxVolume, 64), flag_c8(false)
    {
        init();
    }
    virtual VBRFile *load_vbr(const char *folder, const char *name)
    {
        if (interrupted) interrupt_listener(this, 0);
        VBRFile *file = new VBRFile;
        file->load_from_bundle(folder, name);
        return file;
    }
    virtual void play(VBRPlayer *what)
    {
        if (interrupted) interrupt_listener(this, 0);
        music.Play(what);
    }
    virtual u8 StopMusic(VBRPlayer *what)
    {
        music.Release(what);
        return (u8)(u32)this;    // as built: no meaningful result
    }
    virtual void SetVBRVolume(s32 volume)
    {
        if (interrupted) interrupt_listener(this, 0);
        music.SetVolume(volume);
    }
    virtual PCMFile *LoadPCM(const char *folder, const char *name)
    {
        if (interrupted) interrupt_listener(this, 0);
        PCMFile *file = new PCMFile;
        file->load_from_bundle(folder, name);
        return file;
    }
    virtual void play(PCMPlayer *player)
    {
        if (interrupted) interrupt_listener(this, 0);
        sfx.play(player);
    }
    virtual void RemoveChannel(PCMPlayer *player) { sfx.RemoveChannel(player); }
    virtual void SetPCMVolume(s32 volume)
    {
        if (interrupted) interrupt_listener(this, 0);
        sfx.SetVolume(volume);
    }
    virtual void stop()
    {
        music.SetLastLoop();
        sfx.RemoveAllChannels();
    }
    virtual void focus(bool on) { interrupt_listener(this, on ^ 1); }
    virtual bool cooperative_levels(s32 on, bool unlessOther)
    {
        if (music_enabled == on) return false;
        if (interrupted) interrupt_listener(this, 0);
        if (on == 1) {
            if (unlessOther) {
                u32 size = 4, other;
                AudioSessionGetProperty('othr', &size, &other);
                if (other) return false;
            }
            music.create();
        } else if (on == 0)
            music.Dispose();
        music_enabled = on;
        return true;
    }
    virtual s32 cooperative_levels() { return music_enabled; }
    virtual void SetMusicCallback(void (*callback)(s32 enabled)) { music_callback = callback; }

    static void interrupt_listener(void *user, u32 state);
    s32 init();

    s32 music_enabled;                      // 0x04
    VBRAudioChannel<2> music;               // 0x08
    PCMAudioChannel<2> sfx;                 // 0x4c
    u8 pad_98[0xc8 - 0x98];
    bool flag_c8;                           // 0xc8: the constructor clears this one...
    u8 interrupted;                         // 0xc9: ...and never this one
    void *ipod_watcher;                     // 0xcc
    void (*music_callback)(s32 enabled);    // 0xd0
};

inline void AudioDevice::interrupt_listener(void *user, u32 state)     // also the system's interruption listener
{
    AudioDevice *self = (AudioDevice *)user;
    s32 now = state;
    if (!self->interrupted) {
        if (state != 1) return;
        self->interrupted = now;
        self->music.Dispose();
        self->sfx.Dispose();
        AudioSessionSetActive(0);
    } else {
        if (state != 0) return;
        AudioSessionSetActive(1);
        self->sfx.create();
        if (self->sfx.channel_count) self->sfx.AI_Init();
        if (OtherAudioPlaying()) {
            if (self->music_enabled == 1) {
                self->music_enabled = now;
                goto tell;
            }
        } else if (self->music_enabled == 0) {
            self->music_enabled++;
            self->music.create();
            self->music.Resume();
        tell:
            self->interrupted = now;
            self->music_callback(self->music_enabled);
            return;
        } else if (self->music_enabled == 1) {
            self->music.create();
            self->music.Resume();
        }
        self->interrupted = now;
    }
}

AudioDevice *CreateAudio(float musicVolume, float sfxVolume);

// ---- the voice queue: announcements and replies, one at a time
template <int N>
class AudioMessageQuerry : public PCMPlayer {
public:
    AudioMessageQuerry(AudioDevice *d);
    bool Idle()
    {
        if (flags & PLAY_ACTIVE) return false;
        return count == 0;
    }
    bool Enqueue(PCMFile *what, s32 priority, u32 how)
    {
        if (!enabled || !what || (u32)count >= N) return false;
        if ((how & 2) && !Idle()) return false;
        if (how & 1) {
            if ((flags & PLAY_ACTIVE) && sound == what) return false;
            for (u32 i = 0; i != (u32)count; i++)
                if (waiting[i].sound == what) return false;
        }
        waiting[count++] = Entry(what, sequence++ | priority << 24);
        return true;
    }
    __attribute__((noinline)) PCMFile *DeQ()
    {
        Entry *first = waiting;
        for (u32 i = 1; i < (u32)count; i++)
            if (first->order > waiting[i].order) first = &waiting[i];
        PCMFile *what = first->sound;
        *first = waiting[--count];
        return what;
    }
    void Clear()
    {
        device->RemoveChannel(this);
        count = 0;
    }
    void Update()
    {
        if (count && !(flags & PLAY_ACTIVE)) Play(DeQ(), PLAY_RESTART, device, 0x10000);
    }
    struct Entry {
        Entry() {}
        Entry(PCMFile *s, u32 o) : sound(s), order(o) {}
        PCMFile *sound;
        u32 order;                          // the priority in the top byte
    };
    Entry waiting[N];                       // 0x14
    s32 count;                              // 0x94
    AudioDevice *device;                    // 0x98
    s32 sequence;                           // 0x9c
    bool enabled;                           // 0xa0
};

template<s32 N> inline AudioMessageQuerry<N>::AudioMessageQuerry(AudioDevice *d) : count(0), device(d), sequence(0)
{
}

AudioMessageQuerry<16> *AudioMessageQuerry_instance();
extern s32 g_VoiceLastFlushTime __attribute__((visibility("hidden")));
extern PCMFile *g_SoundHandles[146];        // 0..48 voices, then the effects
#endif
