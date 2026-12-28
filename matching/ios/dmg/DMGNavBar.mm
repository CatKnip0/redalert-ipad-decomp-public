#import "dmg.h"

@implementation DMGNavBar

- (void)touchesBegan:(NSSet *)touches withEvent:(UIEvent *)event
{
}

- (void)touchesEnded:(NSSet *)touches withEvent:(UIEvent *)event
{
}

- (void)touchesMoved:(NSSet *)touches withEvent:(UIEvent *)event
{
}

- (void)dealloc
{
    [super dealloc];
}

- (void)backAction:(id)sender
{
    MTXDMG_ExitMoreGames();
}

- (id)initNavBar:(DMGController *)controller
{
    float screenWidth = DMG_MAIN_SCREEN_WIDTH;
    float logoX = (screenWidth - 38) * 0.5f;
    float gamesX = logoX + 38 + 5;
    float moreW, moreX;
    NSString *title;
    parentController = controller;
    NSLog(@"DMG Language: '%@'", [parentController mLangCode]);
    if ([parentController mLangCode] && [[parentController mLangCode] isEqual:@"fr"]) {
        title = [NSString stringWithFormat:@"%@ %@ ", [parentController getString:@"MoreStr"],
                                           [parentController getString:@"GamesStr"]];
        CGSize size = [title sizeWithFont:[UIFont boldSystemFontOfSize:16]
                        constrainedToSize:CGSizeMake(DMG_MAIN_SCREEN_WIDTH - 5 - gamesX, 44)
                            lineBreakMode:UILineBreakModeWordWrap];
        moreW = size.width;
        moreX = (DMG_MAIN_SCREEN_WIDTH - moreW) * 0.5f;
        logoX = moreW + moreX;
    } else {
        moreX = 42;
        moreW = logoX - 5 - 42;
    }
    self = [super initWithFrame:CGRectMake(0, 0, DMG_MAIN_SCREEN_WIDTH, 44)];
    if (!self)
        return nil;

    UIImageView *bar = [[UIImageView alloc] initWithFrame:CGRectMake(0, 0, DMG_MAIN_SCREEN_WIDTH, 44)];
    bar.image = [UIImage imageNamed:@"topbar.png"];
    [self addSubview:bar];
    [bar release];

    UIButton *back = [[UIButton alloc] initWithFrame:CGRectMake(5, 6, 32, 32)];
    [back setBackgroundImage:[UIImage imageNamed:@"back_lo.png"] forState:UIControlStateNormal];
    [back setBackgroundImage:[UIImage imageNamed:@"back_hi.png"] forState:UIControlStateHighlighted];
    [back addTarget:[controller dmgView] action:@selector(backAction:) forControlEvents:UIControlEventTouchUpInside];
    [self addSubview:back];
    [back release];

    UIImageView *logo = [[UIImageView alloc] initWithFrame:CGRectMake(logoX, 12, 38, 20)];
    logo.image = [UIImage imageNamed:@"ealogo_dmg.png"];
    [self addSubview:logo];
    [logo release];

    UILabel *more = [[UILabel alloc] initWithFrame:CGRectMake(moreX, 14, moreW, 20)];
    if ([parentController mLangCode] && [[parentController mLangCode] isEqual:@"fr"])
        more.text = title;
    else
        more.text = [parentController getString:@"MoreStr"];
    more.backgroundColor = [UIColor clearColor];
    more.textColor = [UIColor whiteColor];
    more.textAlignment = UITextAlignmentRight;
    more.font = [UIFont boldSystemFontOfSize:16];
    [self addSubview:more];
    [more release];

    UILabel *games = [[UILabel alloc] initWithFrame:CGRectMake(gamesX, 14, screenWidth - 5 - gamesX, 20)];
    games.text = [parentController getString:@"GamesStr"];
    games.backgroundColor = [UIColor clearColor];
    games.textColor = [UIColor whiteColor];
    games.textAlignment = UITextAlignmentLeft;
    games.font = [UIFont boldSystemFontOfSize:16];
    BOOL french = [parentController mLangCode] && [[parentController mLangCode] isEqual:@"fr"];
    if (!french)
        [self addSubview:games];
    [games release];
    return self;
}

@end
