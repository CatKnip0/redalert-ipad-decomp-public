// The screen on which the player picks music from the iPod library.
#import <UIKit/UIKit.h>
#import <MediaPlayer/MediaPlayer.h>

@class EAGLView, MyViewController, MediaPlayer;

@interface iFuseAppDelegate : NSObject {
@public
    UIWindow *window;                       // 0x04
    NSTimer *animationTimer;                // 0x08
    double animationInterval;               // 0x0c
    EAGLView *glView;                       // 0x14
    MyViewController *viewController;       // 0x18
    int gameState;                          // 0x1c
    MediaPlayer *mediaPlayer;               // 0x20
}
@end
#define DELEGATE ((iFuseAppDelegate *)[[UIApplication sharedApplication] delegate])
enum { STATE_LEAVE_MEDIA = 7 };

int g_MusicRestartFlag;                     // the music has to start again

@interface MediaPlayer : UIViewController <MPMediaPickerControllerDelegate> {
    MPMusicPlayerController *player;
}
- (void)showMediaPicker;
@end

@implementation MediaPlayer

- (void)didReceiveMemoryWarning
{
    [super didReceiveMemoryWarning];
}

- (void)mediaPickerDidCancel:(MPMediaPickerController *)picker
{
    [self dismissModalViewControllerAnimated:YES];
    g_MusicRestartFlag = 1;
    DELEGATE->gameState = STATE_LEAVE_MEDIA;
}

- (void)mediaPicker:(MPMediaPickerController *)picker didPickMediaItems:(MPMediaItemCollection *)items
{
    [player setQueueWithItemCollection:items];
    [player play];
    [self dismissModalViewControllerAnimated:YES];
    DELEGATE->gameState = STATE_LEAVE_MEDIA;
}

- (void)showMediaPicker
{
    MPMediaPickerController *picker = [[MPMediaPickerController alloc] initWithMediaTypes:MPMediaTypeMusic];
    [picker setDelegate:self];
    [picker setAllowsPickingMultipleItems:YES];
    [self presentModalViewController:picker animated:YES];
    [picker release];
}

- (void)loadView
{
    self.view = (UIView *)DELEGATE->glView;
}

- (id)init
{
    id me = [super init];
    if (me)
        player = [MPMusicPlayerController iPodMusicPlayer];
    return me;
}

@end
