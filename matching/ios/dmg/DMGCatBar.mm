#import "dmg.h"

@implementation DMGCatBar

@synthesize m_CurrCat;

- (void)touchesBegan:(NSSet *)touches withEvent:(UIEvent *)event
{
}

- (void)touchesMoved:(NSSet *)touches withEvent:(UIEvent *)event
{
}

- (void)dealloc
{
    [m_CurrCat release];
    [background release];
    [buttonNew release];
    [buttonSoon release];
    [buttonAll release];
    [buttonHot release];
    [buttonYou release];
    [super dealloc];
}

- (void)setCategory:(NSString *)category
{
    [parentController loadWeb:category];
    if (category == @"new")
        [buttonNew setButtonPressed:YES];
    else if (category == @"hot")
        [buttonHot setButtonPressed:YES];
    else if (category == @"you")
        [buttonYou setButtonPressed:YES];
    else if (category == @"all")
        [buttonAll setButtonPressed:YES];
    else if (category == @"soon")
        [buttonSoon setButtonPressed:YES];
}

- (void)unselectAll
{
    [buttonHot setButtonPressed:NO];
    [buttonNew setButtonPressed:NO];
    [buttonYou setButtonPressed:NO];
    [buttonAll setButtonPressed:NO];
    [buttonSoon setButtonPressed:NO];
}

- (id)initCatBar:(CGRect)frame :(DMGController *)controller
{
    self = [super initWithFrame:frame];
    if (self) {
        DMG_BUTTON_WIDTH = DMG_MAIN_SCREEN_WIDTH / 5;
        DMG_BUTTON_HEIGHT = 47;
        parentController = controller;
        background = [[UIImageView alloc] initWithFrame:CGRectMake(0, 0, DMG_MAIN_SCREEN_WIDTH, 50)];
        background.image = [UIImage imageNamed:@"bottombar_dmg.png"];

        buttonYou = [[DMGCatButton alloc] initWithTitle:@"you" displayStr:[parentController getString:@"CatYouStr"]
                                              depressed:YES];
        buttonYou.m_RegImg = [UIImage imageNamed:@"you_lo.png"];
        buttonYou.m_SelImg = [UIImage imageNamed:@"you_hi.png"];

        buttonNew = [[DMGCatButton alloc] initWithTitle:@"new" displayStr:[parentController getString:@"CatNewStr"]
                                              depressed:NO];
        buttonNew.m_RegImg = [UIImage imageNamed:@"dmg_new_lo.png"];
        buttonNew.m_SelImg = [UIImage imageNamed:@"dmg_new_hi.png"];

        buttonHot = [[DMGCatButton alloc] initWithTitle:@"hot" displayStr:[parentController getString:@"CatHotstr"]
                                              depressed:NO];
        buttonHot.m_RegImg = [UIImage imageNamed:@"hot_lo.png"];
        buttonHot.m_SelImg = [UIImage imageNamed:@"hot_hi.png"];

        buttonAll = [[DMGCatButton alloc] initWithTitle:@"all" displayStr:[parentController getString:@"CatAllStr"]
                                              depressed:NO];
        buttonAll.m_RegImg = [UIImage imageNamed:@"all_lo.png"];
        buttonAll.m_SelImg = [UIImage imageNamed:@"all_hi.png"];

        buttonSoon = [[DMGCatButton alloc] initWithTitle:@"soon" displayStr:[parentController getString:@"CatSoonStr"]
                                               depressed:NO];
        buttonSoon.m_RegImg = [UIImage imageNamed:@"soon_lo.png"];
        buttonSoon.m_SelImg = [UIImage imageNamed:@"soon_hi.png"];
    }
    m_CurrCat = @"you";
    return self;
}

- (void)removeAllViews
{
    for (UIView *view in [self subviews])
        [view removeFromSuperview];
}

- (void)touchesEnded:(NSSet *)touches withEvent:(UIEvent *)event
{
    CGPoint point = [[[event allTouches] anyObject] locationInView:self];
    [self receiveTouchPoint:point];
}

- (void)receiveTouchPoint:(CGPoint)point
{
    NSString *category = @"";
    int index = point.x / DMG_BUTTON_WIDTH;
    if (index == 0)
        category = @"you";
    else if (index == 1)
        category = @"new";
    else if (index == 2)
        category = @"hot";
    else if (index == 3)
        category = @"all";
    else if (index == 4)
        category = @"soon";
    if (category != @"" && [m_CurrCat compare:category] != 0) {
        [parentController logServer:30005 :13 :category :4 :[parentController mContext]];
        [self unselectAll];
        m_CurrCat = category;
        [self setCategory:category];
    }
    [self renderAtPoint:CGPointMake(0, 0)];
}

- (void)renderAtPoint:(CGPoint)point
{
    CGRect frame;
    frame = CGRectMake(0, 0, DMG_MAIN_SCREEN_WIDTH, 50);
    [background setFrame:frame];
    [self removeAllViews];
    [self addSubview:background];
    [buttonYou renderAtPoint:CGPointMake(DMG_BUTTON_WIDTH * 0, 0) parent:self];
    [buttonNew renderAtPoint:CGPointMake(DMG_BUTTON_WIDTH, 0) parent:self];
    [buttonHot renderAtPoint:CGPointMake(DMG_BUTTON_WIDTH * 2, 0) parent:self];
    [buttonAll renderAtPoint:CGPointMake(DMG_BUTTON_WIDTH * 3, 0) parent:self];
    [buttonSoon renderAtPoint:CGPointMake(DMG_BUTTON_WIDTH * 4, 0) parent:self];
}

@end
