// The application delegate: start-up, the frame timer, notifications, and the small C functions around it.
#import <UIKit/UIKit.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <stdlib.h>
#include <string.h>

typedef int s32;
typedef unsigned char u8;

@interface EAGLView : UIView { }
@end

@interface MyViewController : UIViewController { }
@end

@interface MediaPlayer : NSObject { }
- (void)showMediaPicker;
@end

@interface iFuseAppDelegate : NSObject {
    UIWindow *window;                       // 0x04
    NSTimer *animationTimer;                // 0x08
    double animationInterval;               // 0x0c
    EAGLView *glView;                       // 0x14
    MyViewController *viewController;       // 0x18
@public
    int gameState;                          // 0x1c
@protected
    MediaPlayer *mediaPlayer;               // 0x20
}
@property(nonatomic, assign) NSTimer *animationTimer;
@property double animationInterval;
- (void)startAnimation;
- (void)stopAnimation;
- (void)showAlert:(NSString *)text;
- (void)detectLowDiskSpaceCondition;
- (void)startAppWithOptions:(NSDictionary *)options application:(UIApplication *)application;
@end

// what the timer's state machine does next
enum { STATE_RUN, STATE_SHOW_MORE_GAMES, STATE_IN_MORE_GAMES, STATE_LEAVE_MORE_GAMES, STATE_4, STATE_SHOW_MEDIA, STATE_IN_MEDIA, STATE_LEAVE_MEDIA };

extern "C" {
    int game_run();
    void OnEvent(int x, int y, int type, int value);
}
class CRedAlert3 { public: void OnEnterBackground(); };
extern CRedAlert3 *g_RedAlert3;
extern bool g_LowDiskSpace;

bool g_InMoreGames;
int g_IsIOS4Plus;
int g_UsageTrackingOn;
int g_FirstRun;
int g_InvalidateSaves;
int g_FlagsIniValue;

void App_CloseWebView();
void MTX_EnterBackground();
void MTX_EnterForeground();
void MTX_ClearMoreGamesCache();
void MTX_PostEventsData();
void MTX_CleanUp();
int MTX_ShowMoreGames(NSString *language, NSString *place);
void MTX_LogEAServer(int event, int a, NSString *b, int c, NSString *d, NSDate *date);
bool Options_Save(bool options, bool flags);          // the callers say it has a result
NSString *GetAppLanguage();
void EA_LogButtonName(NSException *exception);
void EA_SdkTrackingCall(int event);
typedef void (*MTX_Handler)(int, void *);
int MTX_RegisterHandler(MTX_Handler handler);
void MTX_OnServerResponse(int event, void *data);
int MTX_SetLoggingConfig(double sendStart, double sendInterval, double maxCache);
int MTX_GetBanner(NSString *language, int kind);
int MTX_GetTickers(NSString *language, int kind, int maxTickers);
void Options_Load();
extern "C" int fuse_thread(int argument);

struct MtxBanner {                          // as in web_and_store.mm
    unsigned char loaded;
    float x, y, width, height;
    float maxHeight;                        // 0x14
    float screenWidth;                      // 0x18
    char *url;
    int id;
};
struct MtxTicker {
    char *url;
    unsigned short *text;
    int length;
    int id;
};
struct MtxTickers {
    unsigned char loaded;
    int last;                               // index of the last one
    int pad_8[6];
    MtxTicker items[3];                     // 0x20
};
UIImageView *g_MtxBannerView;
UIView *g_MtxTickerView;
MtxBanner g_MtxBanner;
MtxTickers g_MtxTickers;
struct ScreenSize { float height, width; };     // landscape: the portrait screen's sides swapped
extern ScreenSize g_ScreenSize;

// called when the front end closes a popup by hand (event 2606)
void Stub_242c()
{
}

@implementation iFuseAppDelegate

@synthesize animationTimer;
@synthesize animationInterval;

- (void)applicationDidReceiveMemoryWarning:(UIApplication *)application
{
}

- (unsigned long long)getFreeFSBytes
{
    NSString *path = [[NSBundle mainBundle] bundlePath];
    NSDictionary *attributes = [[NSFileManager defaultManager] attributesOfFileSystemForPath:path error:nil];
    return [[attributes objectForKey:NSFileSystemFreeSize] unsignedLongLongValue];
}

- (void)setAnimationInterval:(double)interval
{
    animationInterval = interval;
    if (animationTimer) {
        [self stopAnimation];
        [self startAnimation];
    }
}

- (void)stopAnimation
{
    [animationTimer invalidate];
    animationTimer = nil;
}

- (void)startAnimation
{
    animationTimer = [NSTimer scheduledTimerWithTimeInterval:animationInterval target:self selector:@selector(runFrame) userInfo:nil repeats:YES];
}

- (void)showAlert:(NSString *)text
{
    UIAlertView *alert = [[UIAlertView alloc] initWithTitle:@"Notification" message:text delegate:self cancelButtonTitle:@"OK" otherButtonTitles:nil];
    [alert show];
    [alert release];
}

- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)options
{
    g_IsIOS4Plus = 1;
    [self startAppWithOptions:options application:application];
    return YES;
}

- (void)applicationDidFinishLaunching:(UIApplication *)application
{
    g_IsIOS4Plus = 0;
    [self startAppWithOptions:nil application:application];
}

- (void)startAppWithOptions:(NSDictionary *)options application:(UIApplication *)application
{
    NSSetUncaughtExceptionHandler(EA_LogButtonName);
    [application setStatusBarHidden:YES];
    [application setIdleTimerDisabled:NO];
    [self detectLowDiskSpaceCondition];
    CGRect bounds = [[UIScreen mainScreen] bounds];
    g_ScreenSize.height = bounds.size.height;
    g_ScreenSize.width = bounds.size.width;
    window = [[UIWindow alloc] initWithFrame:bounds];
    glView = [[EAGLView alloc] initWithFrame:bounds];
    viewController = [[MyViewController alloc] init];
    [viewController.view addSubview:glView];
    [window addSubview:viewController.view];
    for (int i = 0; i < [[viewController.view subviews] count]; i++) {
        UIView *view = [[viewController.view subviews] objectAtIndex:i];
        CGAffineTransform transform = CGAffineTransformMakeRotation(-M_PI_2);
        CGRect frame;
        frame = CGRectMake(0, 0, 1024, 768);
        [view setFrame:frame];
        [view setTransform:transform];
    }
    g_MtxBanner.loaded = 0;
    g_MtxBanner.maxHeight = g_ScreenSize.height * 0.25f;
    g_MtxBanner.screenWidth = g_ScreenSize.width * 4.0f / 19.0f;
    g_MtxTickers.loaded = 0;
    gameState = STATE_RUN;
    g_InMoreGames = false;
    MTX_RegisterHandler(MTX_OnServerResponse);
    Options_Load();
    if (g_UsageTrackingOn) {
        MTX_SetLoggingConfig(20.0, 300.0, 60.0);
        if (g_FlagsIniValue == 4)
            EA_SdkTrackingCall(20001);
        if (g_InvalidateSaves)
            EA_SdkTrackingCall(10003);
        else if (g_FirstRun)
            EA_SdkTrackingCall(10002);
    }
    if (options) {
        if (g_UsageTrackingOn)
            EA_SdkTrackingCall(10001);
        NSArray *keys = [options allKeys];
        NSLog(@"*********************Launch: Received Notification Message: Start**********************");
        for (int i = 0; i < [keys count]; i++)
            NSLog(@"Key: '%@'\tValue: '%@'", [keys objectAtIndex:i], [options valueForKey:[keys objectAtIndex:i]]);
        NSLog(@"*********************Launch: Received Notification Message: End**********************");
        NSDictionary *notification = [options valueForKey:@"UIApplicationLaunchOptionsRemoteNotificationKey"];
        [self showAlert:[[notification valueForKey:@"aps"] valueForKey:@"alert"]];
    } else {
        if (g_UsageTrackingOn)
            EA_SdkTrackingCall(10000);
    }
    MTX_GetBanner(GetAppLanguage(), 1);
    MTX_GetTickers(GetAppLanguage(), 1, 3);
    GetAppLanguage();
    fuse_thread(0);
    animationInterval = 1.0 / 60.0;
    [self startAnimation];
    [window makeKeyAndVisible];
}

- (void)detectLowDiskSpaceCondition
{
    unsigned long long bytes = [self getFreeFSBytes];
    if (bytes < 0x500000) {
        NSLog(@"Low disk space condition: %d kB left", bytes >> 10);
        g_LowDiskSpace = true;
        UIAlertView *alert = [[UIAlertView alloc] initWithTitle:@"Warning" message:NSLocalizedString(@"LowDiskSpace", nil) delegate:self
                                              cancelButtonTitle:@"OK" otherButtonTitles:nil];
        [alert show];
        [alert release];
    } else {
        g_LowDiskSpace = false;
    }
}

- (void)application:(UIApplication *)application didReceiveRemoteNotification:(NSDictionary *)info
{
    NSArray *keys = [info allKeys];
    NSLog(@"*********************Received Notification Message: Start**********************");
    for (int i = 0; i < [keys count]; i++)
        NSLog(@"Key: '%@'\tValue: '%@'", [keys objectAtIndex:i], [info valueForKey:[keys objectAtIndex:i]]);
    NSLog(@"*********************Received Notification Message: End**********************");
    [self showAlert:[[info valueForKey:@"aps"] valueForKey:@"alert"]];
}

- (void)application:(UIApplication *)application didFailToRegisterForRemoteNotificationsWithError:(NSError *)error
{
    NSLog(@"Reg fail: %@", error);
}

- (void)application:(UIApplication *)application didRegisterForRemoteNotificationsWithDeviceToken:(NSData *)token
{
    NSLog(@"Reg successful; data=%@ ", token);
    GetAppLanguage();
}

- (void)applicationDidBecomeActive:(UIApplication *)application
{
    NSLog(@"--- applicationDidBecomeActive\n");
    [self stopAnimation];
    OnEvent(0, 0, 4, 1);
    [self startAnimation];
}

- (void)applicationWillResignActive:(UIApplication *)application
{
    NSLog(@"--- applicationWillResignActive\n");
    OnEvent(0, 0, 4, 0);
    [self stopAnimation];
}

- (void)applicationDidEnterBackground:(UIApplication *)application
{
    NSLog(@"--- applicationDidEnterBackground\n");
    MTX_EnterBackground();
    g_RedAlert3->OnEnterBackground();
}

- (void)applicationWillEnterForeground:(UIApplication *)application
{
    NSLog(@"--- applicationWillEnterForeground\n");
    [self detectLowDiskSpaceCondition];
    MTX_EnterForeground();
}

- (void)runFrame
{
    switch (gameState) {
    case STATE_RUN:
        if (game_run() == 2)
            exit(0);
        break;
    case STATE_SHOW_MORE_GAMES:
        gameState = STATE_IN_MORE_GAMES;
        g_InMoreGames = true;
        if (!MTX_ShowMoreGames(GetAppLanguage(), @"menu"))
            gameState = STATE_LEAVE_MORE_GAMES;
        break;
    case STATE_IN_MORE_GAMES:
        break;
    case STATE_LEAVE_MORE_GAMES:
        gameState = STATE_RUN;
        g_InMoreGames = false;
        MTX_ClearMoreGamesCache();
        break;
    case STATE_4:
        break;
    case STATE_SHOW_MEDIA:
        if (NSClassFromString(@"MPMusicPlayerController") == nil) {
            gameState = STATE_RUN;
        } else {
            mediaPlayer = [[MediaPlayer alloc] init];
            [mediaPlayer showMediaPicker];
            gameState = STATE_IN_MEDIA;
        }
        break;
    case STATE_IN_MEDIA:
        break;
    case STATE_LEAVE_MEDIA:
        gameState = STATE_RUN;
        break;
    }
}

- (void)handleWebViewBackEvent:(id)sender
{
    App_CloseWebView();
}

- (void)dealloc
{
    [self stopAnimation];
    [g_MtxBannerView release];
    delete[] g_MtxBanner.url;
    [g_MtxTickerView release];
    for (int i = 0; i <= g_MtxTickers.last; i++) {
        delete[] g_MtxTickers.items[i].url;
        delete[] g_MtxTickers.items[i].text;
    }
    [window release];
    [viewController release];
    [glView release];
    [super dealloc];
}

- (void)applicationWillTerminate:(UIApplication *)application
{
    NSLog(@"--- applicationWillTerminate\n");
    if (g_UsageTrackingOn) {
        extern void EA_SdkTrackingCall(int event);
        EA_SdkTrackingCall(20000);
        MTX_PostEventsData();
    }
    Options_Save(false, true);
    MTX_CleanUp();
    OnEvent(0, 0, 6, 0);
    [application setIdleTimerDisabled:NO];
}

@end

NSString *GetAppLanguage()
{
    NSString *language = [[[NSUserDefaults standardUserDefaults] objectForKey:@"AppleLanguages"] objectAtIndex:0];
    NSString *known[] = { @"en", @"fr", @"it", @"de", @"es", @"ja" };
    for (int i = 1; i < 6; i++)
        if ([language compare:known[i]] == NSOrderedSame)
            return known[i];
    return known[0];
}

const char *GetPreferredLang()
{
    NSString *language = [[[NSUserDefaults standardUserDefaults] objectForKey:@"AppleLanguages"] objectAtIndex:0];
    NSString *known[] = { @"en", @"fr", @"it", @"de", @"es", @"ja" };
    const char *names[] = { "en", "fr", "it", "de", "es", "ja" };
    for (int i = 0; i < 6; i++)
        if ([language compare:known[i]] == NSOrderedSame)
            return names[i];
    return names[0];
}

void DisableIdleTimer(bool disabled)
{
    [[UIApplication sharedApplication] setIdleTimerDisabled:disabled];
}


void StartMoreGames()
{
    ((iFuseAppDelegate *)[[UIApplication sharedApplication] delegate])->gameState = STATE_SHOW_MORE_GAMES;
}

NSString *Net_GetEn0Address()
{
    NSString *address = @"error";
    struct ifaddrs *interfaces = NULL;
    if (getifaddrs(&interfaces) == 0) {
        for (struct ifaddrs *i = interfaces; i != NULL; i = i->ifa_next) {
            if (i->ifa_addr->sa_family == AF_INET) {
                if ([[NSString stringWithUTF8String:i->ifa_name] isEqualToString:@"en0"])
                    address = [NSString stringWithUTF8String:inet_ntoa(((struct sockaddr_in *)i->ifa_addr)->sin_addr)];
            }
        }
    }
    freeifaddrs(interfaces);
    return address;
}

s32 Net_GetLocalIPAddress()
{
    char text[255];
    strcpy(text, "127.0.0.1");
    NSString *address = Net_GetEn0Address();
    s32 ip;
    if ([@"error" compare:address] != NSOrderedSame) {
        strcpy(text, [address cStringUsingEncoding:NSISOLatin1StringEncoding]);
        ip = 0;
        inet_pton(AF_INET, text, &ip);
        return ip;
    }
    return 0;
}

void MTX_LogMessage(int event, int value, NSString *text)
{
    MTX_LogEAServer(event, value, text, 0, nil, [NSDate date]);
    NSLog(@"MTXLOG %d %d %@", event, value, text);
}

void EA_SdkTrackingCall(int event)
{
    MTX_LogEAServer(event, 0, nil, 0, nil, [NSDate date]);
    NSLog(@"MTXLOG %d", event);
}

void EA_LogButtonName(NSException *exception)
{
    if (g_UsageTrackingOn)
        EA_SdkTrackingCall(0x4e21);
    NSLog([exception name]);
}
