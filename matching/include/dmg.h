// EA's "more games" screens.
#import <UIKit/UIKit.h>
#import <SystemConfiguration/SystemConfiguration.h>
#import "eamtx.h"

@class DMGController;

typedef enum MTX_EventID { MTX_EVENT_NONE } MTX_EventID;
typedef void (*MTX_Handler)(MTX_EventID, void *);

@interface SBJSON : NSObject
- (id)objectWithString:(NSString *)string;
@end

extern float DMG_BUTTON_WIDTH, DMG_BUTTON_HEIGHT;
extern float DMG_MAIN_SCREEN_WIDTH, DMG_MAIN_SCREEN_HEIGHT;
extern float DMG_WEBVIEW_XPOS, DMG_WEBVIEW_YPOS, DMG_WEBVIEW_WIDTH, DMG_WEBVIEW_HEIGHT;

void MTX_PrintLog(NSString *text);
int MTX_PostEventsData();
int MTX_LogEAServer(int event, int a, NSString *b, int c, NSString *d, NSDate *date);
int MTX_RegisterHandler(MTX_Handler handler);
int MTX_UnregisterHandler(MTX_Handler handler);
void MTXDMG_LoginDone();
void MTXDMG_SaveData();
int MTXDMG_ExitMoreGames();

@interface DMGCatButton : NSObject {
    UIImage *m_RegImg, *m_SelImg;
    NSString *m_Title;
    BOOL m_bButPressed;
    UIImageView *myImgView;
    UILabel *myTitleLabel;
    int m_iBadges;
}
@property (nonatomic, retain) UIImage *m_RegImg;
@property (nonatomic, retain) UIImage *m_SelImg;
@property (nonatomic, retain) NSString *m_Title;
@property (nonatomic, assign) BOOL m_bButPressed;
@property (nonatomic, retain) UIImageView *myImgView;
@property (nonatomic, retain) UILabel *myTitleLabel;
@property (nonatomic, assign) int m_iBadges;
- (id)initWithTitle:(NSString *)title displayStr:(NSString *)text depressed:(BOOL)depressed;
- (void)renderAtPoint:(CGPoint)point parent:(UIView *)parent;
- (void)setButtonPressed:(BOOL)pressed;
@end

@interface DMGCatBar : UIView {
    DMGCatButton *buttonNew, *buttonHot, *buttonYou, *buttonAll, *buttonSoon;
    UIImageView *background;
    NSString *m_CurrCat;
    DMGController *parentController;
}
@property (nonatomic, retain) NSString *m_CurrCat;
- (id)initCatBar:(CGRect)frame :(DMGController *)controller;
- (void)unselectAll;
- (void)setCategory:(NSString *)category;
- (void)removeAllViews;
- (void)receiveTouchPoint:(CGPoint)point;
- (void)renderAtPoint:(CGPoint)point;
@end

@interface DMGNavBar : UIView {
    DMGController *parentController;
}
- (id)initNavBar:(DMGController *)controller;
- (void)backAction:(id)sender;
@end

@class DMGViewController;

@interface DMGController : NSObject {
    UIWindow *window;
    DMGViewController *dmgView;
    NSDictionary *strings;
    int mHardwareID, mProductID, mApplicationSellID;
    NSString *mLangCode, *mApplicationVersion, *mContext;
    NSURL *mTargetURL;
    BOOL exitedDMG;
    int mClientType, mGameId;
}
@property (nonatomic, retain) UIWindow *window;
@property (nonatomic, retain) DMGViewController *dmgView;
@property (nonatomic, assign) int mHardwareID;
@property (nonatomic, assign) int mProductID;
@property (nonatomic, assign) int mApplicationSellID;
@property (nonatomic, retain) NSString *mLangCode;
@property (nonatomic, retain) NSString *mApplicationVersion;
@property (nonatomic, retain) NSString *mContext;
@property (nonatomic, retain) NSURL *mTargetURL;
@property (nonatomic, assign) BOOL exitedDMG;
@property (nonatomic, assign) int mClientType;
@property (nonatomic, assign) int mGameId;
+ (NSString *)serverAddress;
- (void)logServer:(int)event :(int)a :(NSString *)b :(int)c :(NSString *)d;
- (NSString *)getNetworkConnectionType;
- (void)onPostEventsDone;
- (NSString *)getString:(NSString *)key;
- (id)getFileContents:(NSString *)path keyName:(NSString *)key;
- (void)showDictItems:(id)items;
- (void)loadJSONFiles;
- (void)loadWeb:(NSString *)category;
- (void)exitDMG;
- (void)refreshView;
- (void)enterDMG;
@end

@interface DMGViewController : UIViewController <UIWebViewDelegate, UIAlertViewDelegate> {
    UIWebView *mWebView;
    DMGController *dmgController;
    NSString *connectionType;
    BOOL showingError, showingLocalData, webLoadingStarted, landscapeMode;
    DMGCatBar *catBar;
    DMGNavBar *navBar;
    UIButton *backBt;
    UIActivityIndicatorView *indicator;
}
- (void)SaveImage:(NSString *)url :(NSString *)name;
- (NSString *)md5:(NSString *)string;
- (void)showAlert:(NSString *)title :(NSString *)message;
- (void)openTargetURL;
- (void)displayWebView:(NSString *)url;
- (void)displayWebViewFromData:(NSString *)html :(NSString *)path;
- (void)downloadPage;
- (void)backAction:(id)sender;
- (void)showBackButton;
- (void)initDMGView:(DMGController *)controller;
- (void)loadLocalPage;
- (void)calcViewFrames:(UIInterfaceOrientation)orientation;
@end

@interface DMGImageLoader : NSObject {
    NSMutableDictionary *cachedImagesList;
    NSTimer *cacheTimer;
    NSString *fileName, *prevFileName, *imgURL;
    BOOL exitLoader, requestStarted;
    NSMutableData *loadedData;
    int noOfAttempts;
    BOOL imgLoadingFinished;
}
@property (nonatomic, assign) BOOL imgLoadingFinished;
- (bool)downloadImage;
- (void)Run:(NSTimer *)timer;
- (void)addImage:(NSString *)url :(NSString *)name;
@end

@interface DMGLogin : NSObject {
    NSMutableData *goReceivedData;
}
- (NSString *)macAddress;
- (bool)loadLoginFlag;
- (void)saveLoginFlag;
- (void)sendLoginRequest:(int)gameId;
@end
