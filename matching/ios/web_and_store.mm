// The C functions the game calls for the system: web pages, the waiting box, the documents folder, the adverts.
#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import "eamtx.h"

@class EAGLView, MyViewController, MediaPlayer;

@interface iFuseAppDelegate : NSObject {
@public
    UIWindow *window;                       // 0x04
    NSTimer *animationTimer;                // 0x08
    double animationInterval;               // 0x0c
    EAGLView *glView;                       // 0x14
    UIViewController *viewController;       // 0x18
    int gameState;                          // 0x1c
    MediaPlayer *mediaPlayer;               // 0x20
}
@end

struct MtxBanner {
    unsigned char loaded;
    float x, y, width, height;              // 0x04
    float maxHeight;                        // 0x14
    float screenWidth;                      // 0x18
    char *url;                              // 0x1c
    int id;                                 // 0x20
};
struct MtxTicker {
    char *url;
    unsigned short *text;
    int length;
    int id;
};
struct MtxTickers {
    unsigned char shown;
    int last;                               // index of the last one
    int textX;
    int current;
    float x, y, width, height;              // 0x10
    MtxTicker items[1];                     // 0x20
};
struct ScreenSize { float height, width; };     // landscape: the portrait screen's sides swapped

extern MtxBanner g_MtxBanner;
extern MtxTickers g_MtxTickers;
extern UIImageView *g_MtxBannerView;
extern int g_UsageTrackingOn;
extern ScreenSize g_ScreenSize;
extern bool g_InMoreGames;
extern int g_StoreBadgesCount;

void MTX_GetMessage(NSString *language, int kind);
NSString *GetAppLanguage();

UIAlertView *g_WaitAlert;
UIView *g_WebViewBack, *g_WebViewBar;
UIWebView *g_WebView;
bool g_MtxTickerShown;

void OpenURL(const char *url)
{
    NSString *text = [NSString stringWithCString:url];
    [[UIApplication sharedApplication] openURL:[NSURL URLWithString:text]];
}

void App_ShowWaitAlert(NSString *message, BOOL dismiss)
{
    if (message) {
        if (g_WaitAlert) {
            [g_WaitAlert dismissWithClickedButtonIndex:0 animated:NO];
            [g_WaitAlert release];
        }
        g_WaitAlert = [[UIAlertView alloc] initWithFrame:CGRectMake(100, 75, 280, 170)];
        [g_WaitAlert setMessage:message];
        if (dismiss) {
            [g_WaitAlert addButtonWithTitle:[[NSBundle mainBundle] localizedStringForKey:@"Dismiss" value:@"" table:nil]];
            [g_WaitAlert setCancelButtonIndex:0];
        } else {
            UIActivityIndicatorView *spinner =
                [[UIActivityIndicatorView alloc] initWithActivityIndicatorStyle:UIActivityIndicatorViewStyleWhiteLarge];
            CGRect spinnerFrame;
            spinnerFrame = CGRectMake(115, 45, 50, 50);
            [spinner setFrame:spinnerFrame];
            [spinner startAnimating];
            [g_WaitAlert addSubview:spinner];
            [spinner startAnimating];
            [spinner release];
        }
        [g_WaitAlert show];
    } else {
        [g_WaitAlert dismissWithClickedButtonIndex:0 animated:NO];
        [g_WaitAlert removeFromSuperview];
        [g_WaitAlert release];
        g_WaitAlert = 0;
    }
}

void App_HideWaitAlert()
{
    App_ShowWaitAlert(0, NO);
}

void App_CloseWebView()
{
    if (g_WebView) {
        iFuseAppDelegate *app = (iFuseAppDelegate *)[[UIApplication sharedApplication] delegate];
        [g_WebViewBack removeFromSuperview];
        [g_WebViewBar removeFromSuperview];
        [g_WebView removeFromSuperview];
        [g_WebView stopLoading];
        [g_WebView release];
        for (UIView *view in app->window.subviews)
            [view removeFromSuperview];
        [app->window addSubview:(UIView *)app->viewController];
        app->gameState = 0;
        g_WebView = 0;
        g_MtxTickerShown = false;
    }
}

const char *GetDocumentsPath(const char *name)
{
    NSString *documents = [NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES) objectAtIndex:0];
    NSMutableString *path = [NSMutableString stringWithCapacity:1064];
    [path appendFormat:@"%@/%s", documents, name];
    return [path cString];
}

void MTX_ServerMessage()
{
    MTX_GetMessage(GetAppLanguage(), 4);
}

void MTX_OnServerResponse(int event, void *data)
{
    iFuseAppDelegate *app = (iFuseAppDelegate *)[[UIApplication sharedApplication] delegate];
    switch (event) {
    case 19:
        if (data) {
            EAMTX_Banner *banner = (EAMTX_Banner *)data;
            NSLog(@"Banner received");
            int length = [banner.m_URL length];
            char *url = new char[length + 1];
            g_MtxBanner.url = url;
            memcpy(url, [banner.m_URL cString], length + 1);
            NSLog(@"Banner URl:%s", g_MtxBanner.url);
            if (g_MtxBannerView)
                [g_MtxBannerView release];
            UIImage *image = [UIImage imageWithData:banner.m_ImgData];
            if (image) {
                g_MtxBannerView = [[UIImageView alloc] initWithImage:image];
                g_MtxBannerView.center = CGPointMake([image size].width * 0.5f, [image size].height * 0.5f);
                CGAffineTransform transform;
                transform = CGAffineTransformMakeRotation(M_PI_2);
                [g_MtxBannerView setTransform:transform];
                float height = [g_MtxBannerView frame].size.height * g_MtxBanner.screenWidth / [g_MtxBannerView frame].size.width;
                g_MtxBanner.width = g_MtxBanner.screenWidth;
                g_MtxBanner.height = height;
                if (g_MtxBanner.height > g_MtxBanner.maxHeight) {
                    float width = [g_MtxBannerView frame].size.width * g_MtxBanner.maxHeight / [g_MtxBannerView frame].size.height;
                    g_MtxBanner.height = g_MtxBanner.maxHeight;
                    g_MtxBanner.width = width;
                }
                g_MtxBanner.x = g_ScreenSize.width * 14.0f / 19.0f - g_MtxBanner.width * 0.5f;
                g_MtxBanner.y = g_ScreenSize.height - 5.0f - g_MtxBanner.height;
                g_MtxBannerView.frame = CGRectMake(g_MtxBanner.x, g_MtxBanner.y, g_MtxBanner.width, g_MtxBanner.height);
                float width = g_MtxBanner.width;
                g_MtxBanner.width = g_MtxBanner.height;
                g_MtxBanner.height = width;
                float x = g_MtxBanner.x;
                g_MtxBanner.x = g_MtxBanner.y;
                g_MtxBanner.y = g_ScreenSize.width - width - x;
                g_MtxBanner.id = banner.m_iBannerId;
            }
            g_MtxBanner.loaded = 1;
        }
        break;
    case 20:
        NSLog(@"Banner error");
        break;
    case 21:
        NSLog(@"Banners received");
        break;
    case 22:
        NSLog(@"Banners error");
        break;
    case 23:
        if (data) {
            NSArray *list = (NSArray *)data;
            NSLog(@"Tickers count: %d", [list count]);
            g_MtxTickers.last = -1;
            for (int i = 0; i < [list count]; i++) {
                EAMTX_Ticker *ticker = [list objectAtIndex:i];
                if ([ticker.m_Type intValue] == 1) {
                    g_MtxTickers.last++;
                    int length = [ticker.m_Message length];
                    g_MtxTickers.items[g_MtxTickers.last].length = length + 1;
                    const char *chars = [ticker.m_Message cStringUsingEncoding:NSUTF16BigEndianStringEncoding];
                    g_MtxTickers.items[g_MtxTickers.last].text = new unsigned short[length + 1];
                    for (int j = 0; j < length; j++)
                        g_MtxTickers.items[g_MtxTickers.last].text[j] = (chars[j << 1] << 8) | (unsigned char)chars[(j << 1) + 1];
                    g_MtxTickers.items[g_MtxTickers.last].text[length] = 0;
                    NSLog(@"Ticker %d message:%@", g_MtxTickers.last + 1, ticker.m_Message);
                    const char *url = [ticker.m_URL cString];
                    g_MtxTickers.items[g_MtxTickers.last].url = new char[strlen(url) + 1];
                    memcpy(g_MtxTickers.items[g_MtxTickers.last].url, url, strlen(url) + 1);
                    NSLog(@"Ticker %d URL:%@", g_MtxTickers.last + 1, ticker.m_URL);
                    g_MtxTickers.items[g_MtxTickers.last].id = ticker.m_iTickerId;
                }
            }
            if (g_MtxTickers.last != -1) {
                g_MtxTickers.shown = 1;
                g_MtxTickers.x = 5.0f;
                g_MtxTickers.y = 0;
                g_MtxTickers.width = g_ScreenSize.height * 0.5f;
                g_MtxTickers.height = 20.0f;
                g_MtxTickers.current = 0;
                g_MtxTickers.textX = g_MtxTickers.width + g_MtxTickers.x;
            }
        }
        break;
    case 24:
        NSLog(@"Ticker error");
        break;
    case 29:
        if (data) {
            g_StoreBadgesCount = [(NSNumber *)data intValue];
            NSLog(@"Store Badges Count: %d", g_StoreBadgesCount);
        }
        break;
    case 30:
        NSLog(@"Badges error");
        break;
    case 31:
        app->gameState = 3;
        break;
    case 34:
    case 35:
        app->gameState = 0;
        g_InMoreGames = false;
        break;
    }
}

void MTX_OpenAd(int which)
{
    const char *url;
    if (which == -1) {
        if (g_UsageTrackingOn)
            MTX_LogEAServer(30011, 17, [NSString stringWithFormat:@"%d", g_MtxBanner.id], 0, nil, [NSDate date]);
        url = g_MtxBanner.url;
    } else {
        if (g_UsageTrackingOn)
            MTX_LogEAServer(30012, 16, [NSString stringWithFormat:@"%d", g_MtxTickers.items[which].id], 0, nil, [NSDate date]);
        url = g_MtxTickers.items[which].url;
    }
    if (url && *url)
        OpenURL(url);
}

void MtxTicker_SetVisible(bool visible)
{
    iFuseAppDelegate *app = (iFuseAppDelegate *)[[UIApplication sharedApplication] delegate];
    if (g_MtxBannerView && g_MtxTickerShown != visible) {
        g_MtxTickerShown = visible;
        if (visible) {
            [[app->viewController view] addSubview:g_MtxBannerView];
            if (g_MtxBannerView) {
                CGAffineTransform transform = CGAffineTransformMakeRotation(0);
                [g_MtxBannerView setTransform:transform];
                g_MtxBannerView.frame = CGRectMake(g_MtxBanner.x, g_MtxBanner.y, g_MtxBanner.width, g_MtxBanner.height);
            }
        } else {
            [g_MtxBannerView removeFromSuperview];
        }
    }
}
