// The root view controller: which way the screen may be turned.
#import <UIKit/UIKit.h>

@interface MyViewController : UIViewController { }
@end

struct MtxBanner {                          // as in web_and_store.mm
    unsigned char loaded;
    float x, y, width, height;
};
extern MtxBanner g_MtxBanner;
extern UIImageView *g_MtxBannerView;

BOOL g_AutorotateAllowed;
BOOL g_RotationStarted;

void MTX_LogMessage(int event, int value, NSString *text);

@implementation MyViewController

- (BOOL)shouldAutorotateToInterfaceOrientation:(UIInterfaceOrientation)orientation
{
    if (orientation == UIInterfaceOrientationLandscapeRight || orientation == UIInterfaceOrientationLandscapeLeft) {
        if (g_AutorotateAllowed == YES)
            return YES;
    }
    return NO;
}

- (void)dealloc
{
    [super dealloc];
}

- (void)viewDidUnload
{
    [super viewDidUnload];
}

- (void)didReceiveMemoryWarning
{
    [super didReceiveMemoryWarning];
}

- (void)willRotateToInterfaceOrientation:(UIInterfaceOrientation)orientation duration:(NSTimeInterval)duration
{
    g_AutorotateAllowed = NO;
    NSString *name;
    switch (orientation) {
    case UIInterfaceOrientationPortrait:
        name = [NSString stringWithFormat:@"Portrait"];
        break;
    case UIInterfaceOrientationPortraitUpsideDown:
        name = [NSString stringWithFormat:@"PortraitUpsideDown"];
        break;
    case UIInterfaceOrientationLandscapeLeft:
        name = [NSString stringWithFormat:@"LandscapeLeft"];
        break;
    case UIInterfaceOrientationLandscapeRight:
        name = [NSString stringWithFormat:@"LandscapeRight"];
        break;
    default:
        name = [NSString stringWithFormat:@"UnknownOrientation"];
        break;
    }
    MTX_LogMessage(50017, 15, name);
    [super willRotateToInterfaceOrientation:orientation duration:0];
}

- (void)loadView
{
    CGRect bounds = [[UIScreen mainScreen] bounds];
    self.view = [[UIView alloc] initWithFrame:bounds];
}

- (void)didRotateFromInterfaceOrientation:(UIInterfaceOrientation)orientation
{
    if (g_RotationStarted == YES) {
        g_RotationStarted = NO;
        for (int i = 0; i < [[self.view subviews] count]; i++) {
            UIView *view = [[self.view subviews] objectAtIndex:i];
            CGAffineTransform transform = CGAffineTransformMakeRotation(-M_PI_2);
            CGRect frame;
            frame = CGRectMake(0, 0, 1024, 768);
            [view setFrame:frame];
            [view setTransform:transform];
        }
        if (g_MtxBannerView) {
            CGAffineTransform transform = CGAffineTransformMakeRotation(0);
            [g_MtxBannerView setTransform:transform];
            g_MtxBannerView.frame = CGRectMake(g_MtxBanner.x, g_MtxBanner.y, g_MtxBanner.width, g_MtxBanner.height);
        }
    }
    g_AutorotateAllowed = YES;
}

@end
