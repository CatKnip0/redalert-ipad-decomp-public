#import "dmg.h"
#include <CommonCrypto/CommonDigest.h>

extern NSString *mCachedHTMLData;
extern DMGImageLoader *gpImgLoader;
NSString *script;

@implementation DMGViewController

- (void)didRotateFromInterfaceOrientation:(UIInterfaceOrientation)orientation
{
}

- (void)viewDidUnload
{
}

- (void)touchesBegan:(NSSet *)touches withEvent:(UIEvent *)event
{
}

- (void)touchesEnded:(NSSet *)touches withEvent:(UIEvent *)event
{
}

- (void)touchesMoved:(NSSet *)touches withEvent:(UIEvent *)event
{
}

- (void)showAlert:(NSString *)title :(NSString *)message
{
    if ([dmgController mClientType] != 1)
        [[UIApplication sharedApplication] setStatusBarOrientation:UIInterfaceOrientationPortrait];
    UIAlertView *alert = [[UIAlertView alloc] initWithTitle:@"" message:message delegate:self
                                          cancelButtonTitle:[dmgController getString:@"AlertButStr"]
                                          otherButtonTitles:nil];
    [alert show];
    [alert release];
}

- (void)openTargetURL
{
    if (indicator)
        [indicator stopAnimating];
    if ([dmgController mTargetURL]) {
        [[UIApplication sharedApplication] openURL:[dmgController mTargetURL]];
        [[dmgController mTargetURL] release];
        [dmgController setMTargetURL:nil];
    }
}

- (void)willRotateToInterfaceOrientation:(UIInterfaceOrientation)orientation duration:(NSTimeInterval)duration
{
    [self calcViewFrames:orientation];
    if (mWebView) {
        switch (orientation) {
        case UIInterfaceOrientationPortrait:
            [mWebView stringByEvaluatingJavaScriptFromString:
                @"window.__defineGetter__('orientation',function(){return 0;});window.onorientationchange();"];
            break;
        case UIInterfaceOrientationLandscapeRight:
            [mWebView stringByEvaluatingJavaScriptFromString:
                @"window.__defineGetter__('orientation',function(){return 90;});window.onorientationchange();"];
            break;
        case UIInterfaceOrientationLandscapeLeft:
            [mWebView stringByEvaluatingJavaScriptFromString:
                @"window.__defineGetter__('orientation',function(){return -90;});window.onorientationchange();"];
            break;
        case UIInterfaceOrientationPortraitUpsideDown:
            [mWebView stringByEvaluatingJavaScriptFromString:
                @"window.__defineGetter__('orientation',function(){return 180;});window.onorientationchange();"];
            break;
        }
    }
}

- (BOOL)shouldAutorotateToInterfaceOrientation:(UIInterfaceOrientation)orientation
{
    if ([dmgController mClientType] == 1)
        return YES;
    return orientation == UIInterfaceOrientationPortrait;
}

- (void)downloadPage
{
    if (connectionType != @"N" && !showingLocalData) {
        NSString *page = [mWebView stringByEvaluatingJavaScriptFromString:@"document.documentElement.outerHTML"];
        if ([page rangeOfString:@"HTTP ERROR"].location != NSNotFound) {
            [self showAlert:[dmgController getString:@"AlertTitleStr"] :[dmgController getString:@"ServerErrMsg"]];
            [self loadLocalPage];
            [dmgController refreshView];
        } else {
            NSArray *parts = [page componentsSeparatedByString:@"background-image:url("];
            for (int i = 1; i < [parts count]; i++) {
                NSString *url = [parts objectAtIndex:i];
                NSRange range = [url rangeOfString:@")"];
                if (range.location != NSNotFound)
                    url = [url substringToIndex:range.location];
                range = [url rangeOfString:@"http"];
                if (range.location != NSNotFound) {
                    NSString *name = [self md5:url];
                    [self SaveImage:url :name];
                    url = [url stringByReplacingOccurrencesOfString:@"&" withString:@"&amp;"];
                    page = [page stringByReplacingOccurrencesOfString:url
                                                           withString:[NSString stringWithFormat:@"'images/%@'", name]];
                }
            }
            NSString *images = [mWebView stringByEvaluatingJavaScriptFromString:script];
            if (images) {
                NSArray *list = [images componentsSeparatedByString:@","];
                for (int i = 0; i < [list count]; i++) {
                    NSString *url = [list objectAtIndex:i];
                    NSString *name = [self md5:url];
                    [self SaveImage:url :name];
                    url = [url stringByReplacingOccurrencesOfString:@"&" withString:@"&amp;"];
                    page = [page stringByReplacingOccurrencesOfString:url
                                                           withString:[NSString stringWithFormat:@"images/%@", name]];
                }
            }
            if (mCachedHTMLData) {
                [mCachedHTMLData release];
                mCachedHTMLData = nil;
            }
            mCachedHTMLData = page;
            [page retain];
        }
    }
}

- (void)loadView
{
    UIView *view = [[UIView alloc] initWithFrame:[[UIScreen mainScreen] bounds]];
    view.userInteractionEnabled = YES;
    self.view = view;
    self.view.autoresizingMask = UIViewAutoresizingFlexibleLeftMargin;
    [view release];
}

- (void)webViewDidFinishLoad:(UIWebView *)webView
{
    MTX_PrintLog([NSString stringWithFormat:@"DMG: DMG Load Finished111: %@", [NSDate date]]);
    if (![dmgController exitedDMG]) {
        [indicator stopAnimating];
        [self downloadPage];
    }
    MTX_PrintLog([NSString stringWithFormat:@"DMG: DMG Load Finished222: %@", [NSDate date]]);
}

- (void)webViewDidStartLoad:(UIWebView *)webView
{
    MTX_PrintLog([NSString stringWithFormat:@"DMG: DMG Load Started: %@", [NSDate date]]);
    webLoadingStarted = YES;
}

- (void)webView:(UIWebView *)webView didFailLoadWithError:(NSError *)error
{
    MTX_PrintLog([NSString stringWithFormat:@"DMG: Webview Load: Error: %@", error]);
    [self showAlert:[dmgController getString:@"AlertTitleStr"] :[dmgController getString:@"ServerErrMsg"]];
    [self loadLocalPage];
    [dmgController refreshView];
}

- (void)SaveImage:(NSString *)url :(NSString *)name
{
    if ([url rangeOfString:@"http"].length == 0)
        return;
    NSFileManager *files = [NSFileManager defaultManager];
    NSString *path = [NSString stringWithFormat:@"%@images/%@", NSTemporaryDirectory(), name];
    if (![files fileExistsAtPath:path]) {
        if (url) {
            if ([url characterAtIndex:0] == '\'' || [url characterAtIndex:0] == '"')
                url = [url substringFromIndex:1];
            if ([url characterAtIndex:[url length] - 1] == '\'' || [url characterAtIndex:[url length] - 1] == '"')
                url = [url substringToIndex:[url length] - 1];
        }
        [gpImgLoader addImage:url :name];
    }
}

- (void)loadLocalPage
{
    showingLocalData = YES;
    if ([dmgController mClientType] != 1)
        DMG_WEBVIEW_HEIGHT += 50;
    if (!mCachedHTMLData || [mCachedHTMLData length] == 0) {
        NSString *bundle = [[NSBundle mainBundle] bundlePath];
        NSString *path = [bundle stringByAppendingPathComponent:[dmgController getString:@"StaticPage"]];
        NSString *html = [NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil];
        [self displayWebViewFromData:html :[[NSBundle mainBundle] bundlePath]];
        MTX_PrintLog([NSString stringWithFormat:@"DMG: URL: %@", path]);
    } else {
        MTX_PrintLog([NSString stringWithFormat:@"DMG: Local Temp Dir: %@", NSTemporaryDirectory()]);
        [self displayWebViewFromData:mCachedHTMLData :NSTemporaryDirectory()];
    }
}

- (void)backAction:(id)sender
{
    if (indicator)
        [indicator stopAnimating];
    if (webLoadingStarted)
        [mWebView stopLoading];
    for (UIView *view in self.view.subviews)
        [view removeFromSuperview];
    MTXDMG_ExitMoreGames();
}

- (BOOL)webView:(UIWebView *)webView shouldStartLoadWithRequest:(NSURLRequest *)request
 navigationType:(UIWebViewNavigationType)type
{
    MTX_PrintLog([NSString stringWithFormat:@"DMG: Load URL: %@", [[request URL] absoluteURL]]);
    if (type == UIWebViewNavigationTypeLinkClicked) {
        if ([[[request URL] absoluteString] rangeOfString:@"back()"].location != NSNotFound) {
            MTXDMG_ExitMoreGames();
            return NO;
        }
        NSString *query = [[request URL] query];
        MTX_PrintLog([NSString stringWithFormat:@"DMG: Query  : %@", query]);
        NSString *product = @"";
        NSString *category = @"";
        bool featured = false;
        int sidebar = 0;
        if (query) {
            NSArray *pairs = [query componentsSeparatedByString:@"&"];
            for (NSString *pair in pairs) {
                NSArray *parts = [pair componentsSeparatedByString:@"="];
                if (parts && [parts count] == 2) {
                    NSString *key = [parts objectAtIndex:0];
                    NSString *value = [parts objectAtIndex:1];
                    if ([key isEqualToString:@"p"])
                        product = value;
                    else if ([key isEqualToString:@"ft"])
                        featured = [value boolValue];
                    else if ([key isEqualToString:@"cat"])
                        category = value;
                    else if ([key isEqualToString:@"sb"])
                        sidebar = [value intValue];
                }
            }
        }
        MTX_PrintLog([NSString stringWithFormat:@"DMG: Product ID : %@", product]);
        MTX_PrintLog([NSString stringWithFormat:@"DMG: Featured   : %d", featured]);
        MTX_PrintLog([NSString stringWithFormat:@"DMG: Category   : %@", category]);
        MTX_PrintLog([NSString stringWithFormat:@"DMG: Sidebar   : %d", sidebar]);
        if ([dmgController mClientType] != 1)
            category = [catBar m_CurrCat];
        if (featured)
            [dmgController logServer:30017 :12 :product :13 :category];
        else if (sidebar > 0)
            [dmgController logServer:30018 :12 :product :15 :[NSString stringWithFormat:@"%d", sidebar]];
        else
            [dmgController logServer:30002 :12 :product :13 :category];
        MTX_PostEventsData();
        if (connectionType == @"N") {
            [self showAlert:[dmgController getString:@"AlertTitleStr"] :[dmgController getString:@"AlertMsgStr"]];
            return NO;
        }
        dmgController.mTargetURL = [[request URL] retain];
        if (indicator)
            [indicator startAnimating];
        if ([dmgController mTargetURL])
            [NSTimer scheduledTimerWithTimeInterval:3 target:self selector:@selector(openTargetURL) userInfo:nil
                                            repeats:NO];
        return NO;
    }
    if (type == UIWebViewNavigationTypeOther) {
        NSString *category;
        if ([dmgController mClientType] == 1)
            category = @"";
        else
            category = [catBar m_CurrCat];
        NSString *fragment = [[request URL] fragment];
        if ([fragment intValue] > 0)
            [dmgController logServer:30004 :12 :fragment :13 :category];
    }
    return YES;
}

- (void)dealloc
{
    if (backBt) {
        [backBt release];
        backBt = nil;
    }
    if (indicator) {
        [indicator release];
        indicator = nil;
    }
    if (mWebView) {
        [mWebView release];
        mWebView = nil;
    }
    if (navBar) {
        [navBar release];
        navBar = nil;
    }
    if (catBar) {
        [catBar release];
        catBar = nil;
    }
    [super dealloc];
}

- (void)didReceiveMemoryWarning
{
    [super didReceiveMemoryWarning];
}

- (NSString *)md5:(NSString *)string
{
    const char *text = [string UTF8String];
    unsigned char d[16];
    CC_MD5(text, strlen(text), d);
    return [NSString stringWithFormat:@"%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X", d[0], d[1],
                     d[2], d[3], d[4], d[5], d[6], d[7], d[8], d[9], d[10], d[11], d[12], d[13], d[14], d[15]];
}

- (void)calcViewFrames:(UIInterfaceOrientation)orientation
{
    CGRect bounds = [[UIScreen mainScreen] bounds];
    landscapeMode = UIInterfaceOrientationIsLandscape(orientation);
    if (landscapeMode && [dmgController mClientType] == 1) {
        DMG_MAIN_SCREEN_HEIGHT = bounds.size.width;
        DMG_MAIN_SCREEN_WIDTH = bounds.size.height;
    } else {
        landscapeMode = NO;
        DMG_MAIN_SCREEN_WIDTH = bounds.size.width;
        DMG_MAIN_SCREEN_HEIGHT = bounds.size.height;
    }
    if ([dmgController mClientType] == 1) {
        DMG_WEBVIEW_XPOS = 0;
        DMG_WEBVIEW_YPOS = 0;
        DMG_WEBVIEW_WIDTH = DMG_MAIN_SCREEN_WIDTH;
        DMG_WEBVIEW_HEIGHT = DMG_MAIN_SCREEN_HEIGHT;
    } else {
        DMG_WEBVIEW_XPOS = 0;
        DMG_WEBVIEW_YPOS = 45;
        DMG_WEBVIEW_WIDTH = DMG_MAIN_SCREEN_WIDTH;
        DMG_WEBVIEW_HEIGHT = DMG_MAIN_SCREEN_HEIGHT - 44 - 50 - 2;
    }
    if (connectionType == @"N" && [dmgController mClientType] != 1)
        DMG_WEBVIEW_HEIGHT += 50;
    if (navBar) {
        [navBar removeFromSuperview];
        [navBar release];
        navBar = nil;
        navBar = [[DMGNavBar alloc] initNavBar:dmgController];
        [[self view] addSubview:navBar];
    }
    if (catBar) {
        [catBar removeFromSuperview];
        [catBar release];
        catBar = nil;
        catBar = [[DMGCatBar alloc] initCatBar:CGRectMake(0, DMG_MAIN_SCREEN_HEIGHT - 50, DMG_MAIN_SCREEN_WIDTH, 50)
                                             :dmgController];
        [[self view] addSubview:catBar];
        [catBar renderAtPoint:CGPointMake(0, 0)];
    }
    if (mWebView)
        mWebView.frame = CGRectMake(DMG_WEBVIEW_XPOS, DMG_WEBVIEW_YPOS, DMG_WEBVIEW_WIDTH,
                                    DMG_WEBVIEW_HEIGHT);
}

- (void)displayWebView:(NSString *)url
{
    NSURLRequest *request = [[NSURLRequest alloc] initWithURL:[NSURL URLWithString:url]];
    if (mWebView) {
        [mWebView removeFromSuperview];
        [mWebView release];
        mWebView = nil;
    }
    mWebView = [[UIWebView alloc] initWithFrame:CGRectMake(DMG_WEBVIEW_XPOS, DMG_WEBVIEW_YPOS, DMG_WEBVIEW_WIDTH,
                                                           DMG_WEBVIEW_HEIGHT)];
    [mWebView setDelegate:self];
    mWebView.backgroundColor = [UIColor blackColor];
    [mWebView loadRequest:request];
    [[self view] addSubview:mWebView];
    [request release];
    if (indicator) {
        [indicator stopAnimating];
        [indicator release];
        indicator = nil;
    }
    indicator = [[UIActivityIndicatorView alloc] initWithActivityIndicatorStyle:UIActivityIndicatorViewStyleWhiteLarge];
    [indicator setAutoresizingMask:UIViewAutoresizingFlexibleLeftMargin | UIViewAutoresizingFlexibleRightMargin |
                                   UIViewAutoresizingFlexibleTopMargin | UIViewAutoresizingFlexibleBottomMargin];
    if (landscapeMode)
        [indicator setFrame:CGRectMake((DMG_WEBVIEW_HEIGHT - 60) * 0.5f + DMG_WEBVIEW_XPOS,
                                       (DMG_WEBVIEW_WIDTH - 60) * 0.5f + DMG_WEBVIEW_YPOS, 60, 60)];
    else
        [indicator setFrame:CGRectMake((DMG_WEBVIEW_WIDTH - 60) * 0.5f + DMG_WEBVIEW_XPOS,
                                       (DMG_WEBVIEW_HEIGHT - 60) * 0.5f + DMG_WEBVIEW_YPOS, 60, 60)];
    [[self view] addSubview:indicator];
    [indicator startAnimating];
    [self showBackButton];
}

- (void)displayWebViewFromData:(NSString *)html :(NSString *)path
{
    if (mWebView) {
        [mWebView removeFromSuperview];
        [mWebView release];
        mWebView = nil;
    }
    mWebView = [[UIWebView alloc] initWithFrame:CGRectMake(DMG_WEBVIEW_XPOS, DMG_WEBVIEW_YPOS, DMG_WEBVIEW_WIDTH,
                                                           DMG_WEBVIEW_HEIGHT)];
    [mWebView setDelegate:self];
    mWebView.backgroundColor = [UIColor blackColor];
    [mWebView loadHTMLString:html baseURL:[NSURL fileURLWithPath:path]];
    [[self view] addSubview:mWebView];
    [self showBackButton];
}

- (void)showBackButton
{
    if ([dmgController mClientType] == 1) {
        if (backBt) {
            [backBt removeFromSuperview];
            [backBt release];
        }
        UIImage *image = [UIImage imageNamed:@"back_lo.png"];
        if (image) {
            backBt = [[UIButton alloc] initWithFrame:CGRectMake(5, 30, image.size.width, image.size.height)];
            [backBt setBackgroundImage:image forState:UIControlStateNormal];
            [backBt setBackgroundImage:[UIImage imageNamed:@"back_hi.png"] forState:UIControlStateHighlighted];
            [backBt addTarget:self action:@selector(backAction:) forControlEvents:UIControlEventTouchUpInside];
            [[self view] addSubview:backBt];
        }
    }
}

- (void)initDMGView:(DMGController *)controller
{
    navBar = nil;
    catBar = nil;
    dmgController = controller;
    CGRect bounds = [[UIScreen mainScreen] bounds];
    [self calcViewFrames:(UIInterfaceOrientation)[[UIDevice currentDevice] orientation]];
    UIView *view = [self view];
    [view setMultipleTouchEnabled:NO];
    MTX_PrintLog([NSString stringWithFormat:@"DMG: Frame Width: %f :: Frame Height: %f", bounds.size.width,
                                            bounds.size.height]);
    if ([dmgController mClientType] != 1) {
        navBar = [[DMGNavBar alloc] initNavBar:dmgController];
        [view addSubview:navBar];
    }
    [dmgController setMTargetURL:nil];
    if ([[[[NSBundle mainBundle] infoDictionary] valueForKey:@"WiFiOffHack"] boolValue])
        connectionType = @"N";
    else
        connectionType = [dmgController getNetworkConnectionType];
    if (connectionType == @"N") {
        [self showAlert:[dmgController getString:@"AlertTitleStr"] :[dmgController getString:@"AlertMsgStr"]];
        [self loadLocalPage];
    } else {
        showingLocalData = NO;
        if ([dmgController mClientType] != 1) {
            catBar = [[DMGCatBar alloc]
                initCatBar:CGRectMake(0, DMG_MAIN_SCREEN_HEIGHT - 50, DMG_MAIN_SCREEN_WIDTH, 50)
                          :dmgController];
            [view addSubview:catBar];
            [catBar renderAtPoint:CGPointMake(0, 0)];
            [dmgController loadWeb:[catBar m_CurrCat]];
        } else {
            [dmgController loadWeb:@""];
        }
    }
    [self showBackButton];
    [dmgController setExitedDMG:NO];
    webLoadingStarted = NO;
}

@end
