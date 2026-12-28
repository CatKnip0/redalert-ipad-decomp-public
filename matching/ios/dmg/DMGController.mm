#import "dmg.h"
#include <netinet/in.h>

UIInterfaceOrientation prevOrientation;

@implementation DMGController

@synthesize window;
@synthesize dmgView;
@synthesize mHardwareID;
@synthesize mProductID;
@synthesize mApplicationSellID;
@synthesize mLangCode;
@synthesize mApplicationVersion;
@synthesize mContext;
@synthesize mTargetURL;
@synthesize exitedDMG;
@synthesize mClientType;
@synthesize mGameId;

- (void)showDictItems:(id)items
{
}

- (void)dealloc
{
    if (mTargetURL) {
        [mTargetURL release];
        mTargetURL = nil;
    }
    if (mLangCode) {
        [mLangCode release];
        mLangCode = nil;
    }
    if (strings) {
        [strings release];
        strings = nil;
    }
    if (dmgView) {
        [dmgView release];
        dmgView = nil;
    }
    [super dealloc];
}

- (void)onPostEventsDone
{
    [dmgView openTargetURL];
}

- (NSString *)getString:(NSString *)key
{
    if (strings)
        return [strings valueForKey:key];
    return nil;
}

- (id)getFileContents:(NSString *)path keyName:(NSString *)key
{
    NSString *result = nil;
    SBJSON *parser = [[SBJSON alloc] init];
    NSString *text = [[NSString alloc] initWithContentsOfFile:path encoding:NSUnicodeStringEncoding error:nil];
    NSArray *list = [[parser objectWithString:text] valueForKey:key];
    for (int i = 0; i < [list count]; i++) {
        NSArray *values = [[list objectAtIndex:i] valueForKey:mLangCode];
        if (values) {
            result = [values objectAtIndex:0];
            break;
        }
    }
    if (!result) {
        for (int i = 0; i < [list count]; i++) {
            NSArray *values = [[list objectAtIndex:i] valueForKey:@"en"];
            if (values) {
                result = [values objectAtIndex:0];
                break;
            }
        }
    }
    [text release];
    [parser release];
    return result;
}

+ (NSString *)serverAddress
{
    NSString *address = [[[NSBundle mainBundle] infoDictionary] valueForKey:@"MGServerAddr"];
    if (!address)
        address = @"http://gamecloud.j2play.net";
    return address;
}

- (void)exitDMG
{
    exitedDMG = YES;
    [[dmgView view] removeFromSuperview];
    [window release];
    if (mClientType != 1)
        [[UIApplication sharedApplication] setStatusBarOrientation:prevOrientation];
}

- (void)refreshView
{
    [[dmgView view] removeFromSuperview];
    [window addSubview:[dmgView view]];
    [window makeKeyAndVisible];
    while (![window isKeyWindow])
        [window makeKeyWindow];
}

- (void)enterDMG
{
    [self loadJSONFiles];
    [dmgView initDMGView:self];
    [self refreshView];
    [self logServer:30001 :4 :mContext :0 :0];
}

- (id)init
{
    self = [super init];
    if (self) {
        prevOrientation = [[UIApplication sharedApplication] statusBarOrientation];
        CGRect bounds = [[UIScreen mainScreen] bounds];
        if (bounds.size.width > 512 && bounds.size.height > 512)
            mClientType = 1;
        dmgView = [[DMGViewController alloc] init];
        window = [[UIWindow alloc] initWithFrame:[[UIScreen mainScreen] bounds]];
        window.backgroundColor = [UIColor whiteColor];
    }
    return self;
}

- (void)loadWeb:(NSString *)category
{
    NSString *url = [NSString stringWithFormat:
        @"%@/j2play-iphone-gameframe/moregames.jsp?gameid=%d&gamelocale=%@&country=%@&udid=%@&sellid=%d&width=%.0f&height=%.0f&deviceId=%d",
        [DMGController serverAddress], mGameId, mLangCode, [[NSLocale currentLocale] objectForKey:NSLocaleCountryCode],
        [[UIDevice currentDevice] uniqueIdentifier], mApplicationSellID, DMG_MAIN_SCREEN_WIDTH, DMG_MAIN_SCREEN_HEIGHT,
        mHardwareID];
    if (mClientType != 1)
        url = [url stringByAppendingString:[NSString stringWithFormat:@"&cat=%@", category]];
    MTX_PrintLog([NSString stringWithFormat:@"DMG: Load Web: URL: %@", url]);
    [dmgView displayWebView:url];
}

- (void)loadJSONFiles
{
    NSString *bundle = [[NSBundle mainBundle] bundlePath];
    NSString *file = [bundle stringByAppendingString:@"/dmgconfig.plist"];
    NSDictionary *config = [[NSDictionary alloc] initWithContentsOfFile:file];
    if ([config count] == 0)
        NSLog(@"Error!!!!!!Default asset settings file not found: \"dmgconfig.plist\".");
    NSString *path = [bundle stringByAppendingString:
        [NSString stringWithFormat:@"/%@", [config valueForKey:@"StringsFile"]]];
    strings = [self getFileContents:path keyName:@"strings"];
    if ([strings count] == 0)
        NSLog(@"Error!!!!!!Error messages file or targeted language not found: %@", path);
    [strings retain];
    [config release];
}

- (NSString *)getNetworkConnectionType
{
    struct sockaddr_in address;
    bzero(&address, sizeof address);
    address.sin_len = sizeof address;
    address.sin_family = AF_INET;
    SCNetworkReachabilityRef reachability = SCNetworkReachabilityCreateWithAddress(NULL, (struct sockaddr *)&address);
    SCNetworkReachabilityFlags flags;
    BOOL got = SCNetworkReachabilityGetFlags(reachability, &flags);
    CFRelease(reachability);
    if (!got) {
        NSLog(@"Error. Could not recover network reachability flags");
        return @"N";
    }
    BOOL reachable = flags & kSCNetworkFlagsReachable;
    BOOL transient = flags & kSCNetworkFlagsTransientConnection;
    if (reachable && transient)
        return @"G";
    if (reachable && !transient)
        return @"W";
    return @"N";
}

- (void)logServer:(int)event :(int)a :(NSString *)b :(int)c :(NSString *)d
{
    MTX_LogEAServer(event, a, b, c, d, [NSDate date]);
}

@end
