// Follows the iPod player: while it plays, the game's own music is off.
#import <Foundation/Foundation.h>
#import <MediaPlayer/MediaPlayer.h>

class MP3Player {                           // VBRAudioChannel<2> in audio.h
public:
    void create();
    void Dispose();
    unsigned char pad_00[0x44];
};

class AudioDevice {                         // the full class is in audio.h, which declares its own system types
public:
    void SetMusic(int on) { music_enabled = on; }
    void *vtable;
    int music_enabled;                      // 0x04
    MP3Player music;                        // 0x08
    unsigned char pad_4c[0xd0 - 0x4c];
    void (*music_callback)(int enabled);    // 0xd0
};

@interface IPodWatcher : NSObject {
    AudioDevice *mDevice;
}
- (id)initWithAudioDevice:(AudioDevice *)device;
- (void)playbackStateDidChange:(NSNotification *)notification;
@end

@implementation IPodWatcher

- (id)initWithAudioDevice:(AudioDevice *)device
{
    self = [super init];
    if (self) {
        mDevice = device;
        [[MPMusicPlayerController iPodMusicPlayer] beginGeneratingPlaybackNotifications];
        [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(playbackStateDidChange:)
            name:MPMusicPlayerControllerPlaybackStateDidChangeNotification object:nil];
    }
    return self;
}

- (void)playbackStateDidChange:(NSNotification *)notification
{
    if ([[MPMusicPlayerController iPodMusicPlayer] playbackState] == MPMusicPlaybackStateStopped
        || [[MPMusicPlayerController iPodMusicPlayer] playbackState] == MPMusicPlaybackStatePaused) {
        mDevice->music.create();
        mDevice->music_enabled = 1;
        mDevice->music_callback(1);
    } else if ([[MPMusicPlayerController iPodMusicPlayer] playbackState] == MPMusicPlaybackStatePlaying) {
        mDevice->music.Dispose();
        mDevice->music_enabled = 0;
        mDevice->music_callback(0);
    }
}

@end
