// The C layer of the "more games" screens.
#import "dmg.h"

DMGImageLoader *gpImgLoader = nil;
DMGController *gpDMGController = nil;
DMGLogin *gpDMGLogin = nil;
NSString *mCachedHTMLData = nil;
MTX_Handler gpMTXDMG_EventCB = NULL;
bool bShowingMoreGames;

int MTXDMG_RegisterHandler(MTX_Handler handler)
{
    gpMTXDMG_EventCB = handler;
    return 1;
}

void MTXDMG_EnterForeground()
{
}

void MTXDMG_LoginDone()
{
    if (gpDMGLogin) {
        [gpDMGLogin release];
        gpDMGLogin = nil;
    }
}

void MTXDMG_SendLogin(unsigned long dmgId)
{
    gpDMGLogin = [[DMGLogin alloc] init];
    [gpDMGLogin sendLoginRequest:dmgId];
}

void MTXDMG_UpdateIds(unsigned long hwId, unsigned long prodId, unsigned long sellId, NSString *version,
                      unsigned long dmgId)
{
    if (gpDMGController) {
        gpDMGController.mHardwareID = hwId;
        gpDMGController.mProductID = prodId;
        gpDMGController.mGameId = dmgId;
        gpDMGController.mApplicationSellID = sellId;
        gpDMGController.mApplicationVersion = version;
        [gpDMGController enterDMG];
    }
}

void DMG_OnPostEventsDone(MTX_EventID event, void *data)
{
    if ((unsigned)event - 1 < 2)
        [gpDMGController onPostEventsDone];
}

void MTXDMG_StartUp()
{
    NSFileManager *files = [NSFileManager defaultManager];
    NSString *path = [NSString stringWithFormat:@"%@/cachedPage", NSTemporaryDirectory()];
    NSData *data = [files contentsAtPath:path];
    mCachedHTMLData = [NSKeyedUnarchiver unarchiveObjectWithData:data];
    [mCachedHTMLData retain];
}

void MTXDMG_SaveData()
{
    NSData *data = [NSKeyedArchiver archivedDataWithRootObject:mCachedHTMLData];
    NSFileManager *files = [NSFileManager defaultManager];
    NSString *path = [NSString stringWithFormat:@"%@/cachedPage", NSTemporaryDirectory()];
    if (data && [data length]) {
        if ([files createFileAtPath:path contents:data attributes:nil])
            NSLog(@"DMG Controller: Data Saved");
        else
            NSLog(@"DMG Controller: Data Saving Error");
    }
    if (gpDMGLogin)
        [gpDMGLogin saveLoginFlag];
}

void MTXDMG_CleanUp()
{
    if (gpImgLoader && [gpImgLoader imgLoadingFinished] && mCachedHTMLData) {
        MTXDMG_SaveData();
        [mCachedHTMLData release];
        mCachedHTMLData = nil;
    }
    [gpImgLoader release];
}

void MTXDMG_EnterBackground()
{
    if (gpImgLoader && [gpImgLoader imgLoadingFinished] && mCachedHTMLData)
        MTXDMG_SaveData();
}

int MTXDMG_ClearMoreGamesCache()
{
    NSData *data = [NSKeyedArchiver archivedDataWithRootObject:@""];
    NSFileManager *files = [NSFileManager defaultManager];
    NSString *path = [NSString stringWithFormat:@"%@/cachedPage", NSTemporaryDirectory()];
    if (data && [data length]) {
        if ([files createFileAtPath:path contents:data attributes:nil])
            NSLog(@"DMG Controller: Data Saved");
        else
            NSLog(@"DMG Controller: Data Saving Error");
    }
    [mCachedHTMLData release];
    mCachedHTMLData = nil;
    return 1;
}

int MTXDMG_ExitMoreGames()
{
    bShowingMoreGames = false;
    MTX_UnregisterHandler(DMG_OnPostEventsDone);
    if (gpDMGController) {
        [gpDMGController exitDMG];
        [gpDMGController release];
        gpDMGController = nil;
        if (gpMTXDMG_EventCB)
            gpMTXDMG_EventCB((MTX_EventID)31, 0);
        return 1;
    }
    return 0;
}

bool MTXDMG_EnterMoreGames(unsigned long hwId, unsigned long prodId, unsigned long sellId, NSString *lang,
                           NSString *version, unsigned long dmgId, NSString *context)
{
    bShowingMoreGames = true;
    MTX_RegisterHandler(DMG_OnPostEventsDone);
    if (!gpImgLoader)
        gpImgLoader = [[DMGImageLoader alloc] init];
    gpDMGController = [[DMGController alloc] init];
    if (!gpDMGController)
        return false;
    gpDMGController.mHardwareID = hwId;
    gpDMGController.mProductID = prodId;
    gpDMGController.mGameId = dmgId;
    gpDMGController.mApplicationSellID = sellId;
    gpDMGController.mLangCode = lang;
    gpDMGController.mApplicationVersion = version;
    gpDMGController.mContext = context;
    [gpDMGController enterDMG];
    return true;
}
