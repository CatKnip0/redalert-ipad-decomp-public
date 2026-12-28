#import "eamtx.h"

extern bool bRequiredToShowAlert;
extern UIAlertView *mIAMView;
extern EAMTX_UserInfo *mtxUserInfo;

@implementation EAMTX_Message

@synthesize delegate = mDelegate;
@synthesize messageId = mID;
@synthesize title = mTitle;
@synthesize message = mMessage;
@synthesize url = mURL;
@synthesize but1 = mBut1Title;
@synthesize but2 = mBut2Title;
@synthesize but3 = mBut3Title;

- (void)dealloc
{
    self.delegate = nil;
    self.messageId = nil;
    self.title = nil;
    self.message = nil;
    self.url = nil;
    self.but1 = nil;
    self.but2 = nil;
    self.but3 = nil;
    [super dealloc];
}

- (void)alertViewCancel:(UIAlertView *)alertView
{
}

- (void)alertView:(UIAlertView *)alertView didDismissWithButtonIndex:(NSInteger)buttonIndex
{
    NSString *button = [alertView buttonTitleAtIndex:buttonIndex];
    if (!bRequiredToShowAlert) {
        BOOL keep = NO;
        BOOL pressed = mBut2Title && mURL && [button isEqualToString:mBut2Title];
        if (pressed) {
            MTX_LogEAServer(30021, 18, [NSString stringWithFormat:@"%d", [self.messageId intValue]], 0, nil, [NSDate date]);
            [[UIApplication sharedApplication] openURL:[NSURL URLWithString:mURL]];
        } else {
            pressed = mBut1Title && [button isEqualToString:mBut1Title];
            if (pressed) {
                MTX_LogEAServer(30020, 18, [NSString stringWithFormat:@"%d", [self.messageId intValue]], 0, nil, [NSDate date]);
            } else {
                pressed = mBut3Title && [button isEqualToString:mBut3Title] && mtxUserInfo;
                if (pressed) {
                    keep = YES;
                    MTX_LogEAServer(30022, 18, [NSString stringWithFormat:@"%d", [self.messageId intValue]], 0, nil, [NSDate date]);
                }
            }
        }
        if ([mDelegate respondsToSelector:@selector(messageFinished:keep:)])
            [mDelegate messageFinished:self keep:keep];
    }
    [self release];
}


- (void)show
{
    MTX_LogEAServer(30019, 18, [NSString stringWithFormat:@"%d", [self.messageId intValue]], 0, nil, [NSDate date]);
    if (mIAMView) {
        [mIAMView release];
        mIAMView = nil;
    }
    if (mURL)
        mIAMView = [[UIAlertView alloc] initWithTitle:mTitle message:mMessage delegate:self
                                    cancelButtonTitle:mBut1Title otherButtonTitles:mBut2Title, nil];
    else
        mIAMView = [[UIAlertView alloc] initWithTitle:mTitle message:mMessage delegate:self
                                    cancelButtonTitle:mBut1Title otherButtonTitles:nil];
    [mIAMView show];
    [self retain];
}

- (void)encodeWithCoder:(NSCoder *)coder
{
    [coder encodeObject:self.messageId forKey:@"id"];
    [coder encodeObject:self.title forKey:@"title"];
    [coder encodeObject:self.message forKey:@"message"];
    [coder encodeObject:self.url forKey:@"url"];
    [coder encodeObject:self.but1 forKey:@"but1"];
    [coder encodeObject:self.but2 forKey:@"but2"];
    [coder encodeObject:self.but3 forKey:@"but3"];
}

- (id)initWithCoder:(NSCoder *)coder
{
    if ((self = [super init])) {
        self.messageId = [coder decodeObjectForKey:@"id"];
        self.title = [coder decodeObjectForKey:@"title"];
        self.message = [coder decodeObjectForKey:@"message"];
        self.url = [coder decodeObjectForKey:@"url"];
        self.but1 = [coder decodeObjectForKey:@"but1"];
        self.but2 = [coder decodeObjectForKey:@"but2"];
        self.but3 = [coder decodeObjectForKey:@"but3"];
    }
    return self;
}

@end
