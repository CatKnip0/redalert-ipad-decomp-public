#import "dmg.h"

@implementation DMGCatButton

@synthesize m_RegImg;
@synthesize m_SelImg;
@synthesize m_Title;
@synthesize m_bButPressed;
@synthesize myImgView;
@synthesize myTitleLabel;
@synthesize m_iBadges;

- (void)setButtonPressed:(BOOL)pressed
{
    m_bButPressed = pressed;
}

- (void)dealloc
{
    [m_SelImg release];
    [m_RegImg release];
    [myImgView release];
    [m_Title release];
    [myTitleLabel release];
    [super dealloc];
}

- (id)initWithTitle:(NSString *)title displayStr:(NSString *)text depressed:(BOOL)depressed
{
    self = [super init];
    if (self) {
        self.m_Title = title;
        self.m_bButPressed = depressed;
        myImgView = [[UIImageView alloc] initWithFrame:CGRectMake(0, 0, DMG_BUTTON_WIDTH, DMG_BUTTON_HEIGHT)];
        myTitleLabel = [[UILabel alloc] init];
        myTitleLabel.text = text;
        myTitleLabel.backgroundColor = [UIColor clearColor];
        myTitleLabel.textColor = [UIColor whiteColor];
        myTitleLabel.textAlignment = UITextAlignmentCenter;
        myTitleLabel.font = [UIFont systemFontOfSize:11];
        myTitleLabel.lineBreakMode = UILineBreakModeTailTruncation;
        myTitleLabel.numberOfLines = 2;
    }
    return self;
}

- (void)renderAtPoint:(CGPoint)point parent:(UIView *)parent
{
    if (self.m_bButPressed)
        myImgView.image = m_SelImg;
    else
        myImgView.image = m_RegImg;
    CGRect imageFrame;
    if (myImgView.image) {
        CGFloat x = point.x + (DMG_BUTTON_WIDTH - [myImgView image].size.width) * 0.5;
        CGFloat y = point.y + (DMG_BUTTON_HEIGHT - [myImgView image].size.height) * 0.5 + 2;
        CGFloat w = [myImgView image].size.width;
        CGFloat h = [myImgView image].size.height;
        imageFrame = CGRectMake(x, y, w, h);
        [myImgView setFrame:imageFrame];
    } else {
        CGRect frame = CGRectMake(point.x, point.y, DMG_BUTTON_WIDTH - 2, DMG_BUTTON_HEIGHT - 2);
        [myImgView setFrame:frame];
    }
    [parent addSubview:myImgView];
    CGRect labelFrame = CGRectMake(point.x, DMG_BUTTON_HEIGHT - 24 - 1, DMG_BUTTON_WIDTH, 26);
    [myTitleLabel setFrame:labelFrame];
    [parent addSubview:myTitleLabel];
}

@end
