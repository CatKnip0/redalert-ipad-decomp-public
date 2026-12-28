// The C layer of the message and tracking library.
#import <SystemConfiguration/SystemConfiguration.h>
#include <netinet/in.h>
#include <sys/sysctl.h>
#include <unistd.h>
#import "eamtx.h"

enum MTX_EventID { MTX_EVENT_NONE };
typedef void (*MTX_Handler)(MTX_EventID, void *);

@interface SBJSON : NSObject
- (id)objectWithString:(NSString *)string;
- (NSString *)stringWithObject:(id)object;
@end

void MTXDMG_RegisterHandler(MTX_Handler handler);
void MTXDMG_EnterMoreGames(unsigned long hwId, unsigned long prodId, unsigned long sellId, NSString *a, NSString *version,
                           unsigned long dmgId, NSString *b);
void MTXDMG_UpdateIds(unsigned long hwId, unsigned long prodId, unsigned long sellId, NSString *version, unsigned long dmgId);
void MTXDMG_SendLogin(unsigned long dmgId);
void MTXDMG_StartUp();
void MTXDMG_CleanUp();
void MTXDMG_EnterForeground();
void MTXDMG_EnterBackground();
void MTXDMG_ClearMoreGamesCache();
void MTX_Events_Send(MTX_EventID event, void *data);

extern bool bShowingMoreGames;

NSMutableArray *m_Callbacks;
UIAlertView *mIAMView;
bool bAppMinimized;
NSString *postingKeys;
EAMTX_Controller *mtxController;
EAMTX_UserInfo *mtxUserInfo;
EAMTX_Network *mtxNetwork;
int iNetworkState;
NSString *connectionType;
NSString *emptyStr;
NSString *searchStr;
NSString *eventsData;
NSString *serverAddr;
NSString *trackingAddr;
NSString *sessionId;
int stepNum;
int eventsToPost;
int lastEventTypeId;
NSMutableArray *eventsOrder;
int m_iBannerType;
int m_iTickerType;
int m_iMaxTickers;
int m_iMessageType;
EAMTX_Banner *m_CurrBanner;
EAMTX_Banner *m_MainBanner;
EAMTX_Ticker *m_CurrTicker;
NSMutableArray *m_TickersList;
NSString *tempDevToken;
NSString *tickersLangCode;
NSString *bannerLangCode;
int interruptscount;
int pCount;
int jCount;
bool m_bDebugEnabled;
bool m_bForcePosting;
NSString *m_URLScheme;
bool m_RefreshEventFilters = YES;

void PRINT_LOG(NSString *text);

EAMTX_Ticker *GetTickerObj(NSDictionary *dict)
{
    if (m_CurrTicker)
        [m_CurrTicker release];
    m_CurrTicker = [[EAMTX_Ticker alloc] init];
    m_CurrTicker.m_iTickerId = [[dict valueForKey:@"tickerId"] intValue];
    m_CurrTicker.m_Title = [dict valueForKey:@"title"];
    m_CurrTicker.m_URL = [dict valueForKey:@"url"];
    m_CurrTicker.m_Type = [dict valueForKey:@"type"];
    m_CurrTicker.m_Message = [dict valueForKey:@"message"];
    return m_CurrTicker;
}

NSMutableArray *GetTickerList(NSDictionary *dict)
{
    m_TickersList = [[NSMutableArray alloc] init];
    NSArray *tickers = [dict valueForKey:@"tickers"];
    for (int i = 0; i < [tickers count]; i++)
        [m_TickersList addObject:GetTickerObj([tickers objectAtIndex:i])];
    return m_TickersList;
}

EAMTX_Banner *GetBannerObj(NSDictionary *dict)
{
    if (m_CurrBanner)
        [m_CurrBanner release];
    m_CurrBanner = [[EAMTX_Banner alloc] init];
    m_CurrBanner.m_iBannerId = [[dict valueForKey:@"bannerId"] intValue];
    m_CurrBanner.m_Title = [dict valueForKey:@"title"];
    m_CurrBanner.m_URL = [dict valueForKey:@"url"];
    m_CurrBanner.m_Type = [dict valueForKey:@"type"];
    m_CurrBanner.m_ImgData = [mtxController base64DataFromString:[dict valueForKey:@"image"]];
    return m_CurrBanner;
}

NSString *GetUTCDateINStringFormat(NSDate *date)
{
    if (!date)
        return emptyStr;
    NSTimeZone *utc = [NSTimeZone timeZoneWithName:@"UTC"];
    NSTimeZone *local = [NSTimeZone localTimeZone];
    int offset = [utc secondsFromGMT] - [local secondsFromGMT];
    NSDate *shifted = [date addTimeInterval:offset];
    NSDateFormatter *formatter = [[NSDateFormatter alloc] init];
    [formatter setDateFormat:@"YYYYMMdd_HHmmss"];
    NSString *text = [formatter stringFromDate:shifted];
    [formatter release];
    return text;
}

NSString *removeSpaces(NSString *text)
{
    text = [text stringByReplacingOccurrencesOfString:@" " withString:@""];
    text = [text stringByReplacingOccurrencesOfString:@"<" withString:@""];
    return [text stringByReplacingOccurrencesOfString:@">" withString:@""];
}

NSString *CheckNullString(NSObject *object)
{
    if (object)
        return [NSString stringWithFormat:@"%@", object];
    if (!emptyStr)
        emptyStr = @"";
    return emptyStr;
}

void CheckMTXNetwork()
{
    if (!mtxNetwork)
        mtxNetwork = [[EAMTX_Network alloc] init];
}

void CheckMTXUserInfo()
{
    if (!mtxUserInfo) {
        mtxUserInfo = [[EAMTX_UserInfo alloc] init];
        mtxUserInfo.m_iEAUID = -1;
    }
}

NSData *PrepareProductsData()
{
    NSMutableArray *array = [[NSMutableArray alloc] init];
    CheckMTXUserInfo();
    [array addObject:mtxUserInfo];
    NSData *data = [NSKeyedArchiver archivedDataWithRootObject:array];
    [array release];
    return [data retain];
}

void logPurgeEvent()
{
    int count = [[[mtxUserInfo m_EventsCounter] objectForKey:[NSString stringWithFormat:@"%d", 70000]] intValue];
    if (count == 0) {
        NSMutableDictionary *event = [[NSMutableDictionary alloc] init];
        [event setObject:[NSString stringWithFormat:@"%d", 70000] forKey:@"eventType"];
        [event setObject:[NSString stringWithFormat:@"%d", ++stepNum] forKey:@"step"];
        [event setObject:sessionId forKey:@"session"];
        [event setObject:[NSString stringWithFormat:@"%d", 5] forKey:@"eventKeyType01"];
        [event setObject:[NSString stringWithFormat:@"%d", 1] forKey:@"eventValue01"];
        [event setObject:@"" forKey:@"eventKeyType02"];
        [event setObject:@"" forKey:@"eventValue02"];
        [event setObject:GetUTCDateINStringFormat([NSDate date]) forKey:@"timestamp"];
        int n = [[[mtxUserInfo m_EventsCounter] objectForKey:[NSString stringWithFormat:@"%d", 70000]] intValue] + 1;
        [[mtxUserInfo m_EventsCounter] setObject:[NSString stringWithFormat:@"%d", n]
                                          forKey:[NSString stringWithFormat:@"%d", 70000]];
        NSString *key = [NSString stringWithFormat:@"%d-%d", 70000, n];
        [[mtxUserInfo m_TrackingData] setObject:event forKey:key];
        [event release];
    } else {
        NSMutableDictionary *event = [[mtxUserInfo m_TrackingData]
            objectForKey:[NSString stringWithFormat:@"%d-%d", 70000, count]];
        int value = [[event objectForKey:@"eventValue01"] intValue];
        [event setObject:[NSString stringWithFormat:@"%d", value + 1] forKey:@"eventValue01"];
        [event setObject:GetUTCDateINStringFormat([NSDate date]) forKey:@"timestamp"];
    }
}

void addEventToArray(int type, NSMutableDictionary *event)
{
    if ([eventsOrder indexOfObject:[NSString stringWithFormat:@"%d", type]] == NSNotFound) {
        [eventsOrder addObject:[NSString stringWithFormat:@"%d", type]];
        [[mtxUserInfo m_EventsCounter] setObject:[NSString stringWithFormat:@"%d", 0]
                                          forKey:[NSString stringWithFormat:@"%d", type]];
    }
    if ([[mtxUserInfo m_TrackingData] count] >= [mtxController dMaxEventsCache]) {
        for (int i = [eventsOrder count] - 1; i >= 0; i--) {
            int other = [[eventsOrder objectAtIndex:i] intValue];
            int count = [[[mtxUserInfo m_EventsCounter] objectForKey:[NSString stringWithFormat:@"%d", other]] intValue];
            if (count > 0) {
                [[mtxUserInfo m_TrackingData] removeObjectForKey:[NSString stringWithFormat:@"%d-%d", other, count]];
                [[mtxUserInfo m_EventsCounter] setObject:[NSString stringWithFormat:@"%d", count - 1]
                                                  forKey:[eventsOrder objectAtIndex:i]];
                logPurgeEvent();
                int n = [[[mtxUserInfo m_EventsCounter] objectForKey:[NSString stringWithFormat:@"%d", type]] intValue] + 1;
                [[mtxUserInfo m_EventsCounter] setObject:[NSString stringWithFormat:@"%d", n]
                                                  forKey:[NSString stringWithFormat:@"%d", type]];
                [[mtxUserInfo m_TrackingData] setObject:event forKey:[NSString stringWithFormat:@"%d-%d", type, n]];
                break;
            }
            if (type == other) {
                logPurgeEvent();
                break;
            }
        }
    } else {
        int n = [[[mtxUserInfo m_EventsCounter] objectForKey:[NSString stringWithFormat:@"%d", type]] intValue] + 1;
        [[mtxUserInfo m_EventsCounter] setObject:[NSString stringWithFormat:@"%d", n]
                                          forKey:[NSString stringWithFormat:@"%d", type]];
        [[mtxUserInfo m_TrackingData] setObject:event forKey:[NSString stringWithFormat:@"%d-%d", type, n]];
    }
}

void fillEventsCounterDefaults()
{
    mtxUserInfo.m_EventsCounter = [[NSMutableDictionary alloc] init];
    for (int i = 0; i < [eventsOrder count]; i++)
        [[mtxUserInfo m_EventsCounter] setObject:[NSString stringWithFormat:@"%d", 0]
                                          forKey:[eventsOrder objectAtIndex:i]];
}

void setEventsPriority()
{
    eventsOrder = [[NSMutableArray alloc] init];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 70000]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 30004]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 10000]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 10001]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 10002]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 10003]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 30000]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 30001]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 50001]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 50002]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 50003]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 60001]];
    [eventsOrder addObject:[NSString stringWithFormat:@"%d", 60002]];
}

bool AllowEvent(int type)
{
    if ([mtxUserInfo m_bUserLoggingDisabled] || [mtxUserInfo m_bAppLoggingDisabled])
        return false;
    if (mtxUserInfo && [mtxUserInfo m_DisabledEvents])
        return ![[mtxUserInfo m_DisabledEvents] containsObject:[NSNumber numberWithInt:type]];
    return true;
}

void MTX_CancelNetworkRequest()
{
    if (mtxNetwork)
        [mtxNetwork CancelRequest];
}

int MTX_PostEventsData()
{
    if (mtxController)
        mtxController.bForcePostEventsData = YES;
    m_bForcePosting = YES;
    if (connectionType == @"W")
        eventsToPost = 200;
    else if (connectionType == @"G")
        eventsToPost = 200;
    else
        eventsToPost = 100;
    return 1;
}

void MTX_ClearMoreGamesCache()
{
    MTXDMG_ClearMoreGamesCache();
}

void PRINT_LOG(NSString *text)
{
    if (m_bDebugEnabled)
        NSLog(@"%@", text);
}

int GetPFlagCount()
{
    pCount = 0;
    if ((int)getgid() <= 10) {
        PRINT_LOG(@"Application is not running under root.");
        pCount++;
    }
    BOOL missing;
    if (![[NSFileManager defaultManager]
            fileExistsAtPath:[NSString stringWithFormat:@"%@/_CodeSignature", [[NSBundle mainBundle] bundlePath]]]) {
        PRINT_LOG(@"_CodeSignature file not found.");
        missing = YES;
    } else
        missing = NO;
    if (![[NSFileManager defaultManager]
            fileExistsAtPath:[NSString stringWithFormat:@"%@/CodeResources", [[NSBundle mainBundle] bundlePath]]]) {
        PRINT_LOG(@"CodeResources file not found.");
        missing = YES;
    }
    if (![[NSFileManager defaultManager] fileExistsAtPath:[[NSBundle mainBundle] bundlePath]]) {
        PRINT_LOG(@"ResourceRules.plist file not found.");
        missing = YES;
    }
    if (missing)
        pCount += 2;

    NSString *infoPath = [NSString stringWithFormat:@"%@/%Info.plist", [[NSBundle mainBundle] bundlePath]];
    NSString *appPath = [NSString stringWithFormat:@"%@/%@", [[NSBundle mainBundle] bundlePath],
                                  [[[NSBundle mainBundle] infoDictionary] valueForKey:@"CFBundleExecutable"]];
    NSDate *infoDate = [[[NSFileManager defaultManager] attributesOfItemAtPath:infoPath error:nil] fileModificationDate];
    NSDate *appDate = [[[NSFileManager defaultManager] attributesOfItemAtPath:appPath error:nil] fileModificationDate];
    NSDate *pkgDate = [[[NSFileManager defaultManager]
        attributesOfItemAtPath:[[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:@"PkgInfo"]
                         error:nil] fileModificationDate];
    BOOL mismatch = NO;
    if (fabs([infoDate timeIntervalSinceReferenceDate] - [pkgDate timeIntervalSinceReferenceDate]) > 600.0) {
        PRINT_LOG(@"Mismatch Info.plist modified date and PkgInfo modified date.");
        mismatch = YES;
    }
    if (fabs([appDate timeIntervalSinceReferenceDate] - [pkgDate timeIntervalSinceReferenceDate]) > 600.0) {
        PRINT_LOG(@"Mismatch AppName modified date and PkgInfo modified date.");
        mismatch = YES;
    }
    if (mismatch)
        pCount += 4;

    NSString *key = [[NSString alloc] initWithFormat:@"%@%@%@%@%@", @"Si", @"gne", @"rIde", @"ntity", @""];
    if ([[[NSBundle mainBundle] infoDictionary] valueForKey:key]) {
        PRINT_LOG(@"Signer Identity found in plist.");
        pCount += 16;
    }
    return pCount;
}

int GetJFlagCount()
{
    jCount = 0;
    if (GetPFlagCount() > 0)
        jCount++;
    NSString *path = @"/Applications/Cydia.app";
    if ([[NSFileManager defaultManager] fileExistsAtPath:path]) {
        PRINT_LOG(@"Handset is jail broken.");
        jCount += 2;
    }
    return jCount;
}

NSString *GetEventsData()
{
    [mtxController InsertEvents:[[mtxUserInfo m_TrackingData] allValues]];
    [[mtxUserInfo m_TrackingData] removeAllObjects];
    NSMutableDictionary *data = [[NSMutableDictionary alloc] init];
    [data setObject:[NSString stringWithFormat:@"%d", [mtxUserInfo m_iEAUID]] forKey:@"uid"];
    [data setObject:[NSString stringWithFormat:@"%d", [mtxUserInfo m_iAppSellId]] forKey:@"sellId"];
    [data setObject:GetUTCDateINStringFormat([NSDate date]) forKey:@"now_timestamp"];
    [data setObject:[[NSTimeZone localTimeZone] abbreviation] forKey:@"timezone"];
    [data setObject:connectionType forKey:@"networkAccess"];
    [data setObject:[mtxUserInfo m_AppVersion] forKey:@"buildId"];
    [data setObject:[NSString stringWithFormat:@"%d", [mtxUserInfo m_iHWID]] forKey:@"hwId"];
    [data setObject:[[UIDevice currentDevice] systemVersion] forKey:@"firmwareVer"];
    [data setObject:[NSString stringWithFormat:@"%d", GetJFlagCount()] forKey:@"jflag"];
    [data setObject:[NSString stringWithFormat:@"%d", pCount] forKey:@"pflag"];
    NSArray *events = [mtxController SelectEvents:eventsToPost];
    if (events && [events count]) {
        [data setObject:events forKey:@"events"];
        eventsToPost = [events count];
        [events release];
    }
    SBJSON *json = [[SBJSON alloc] init];
    NSString *text = [json stringWithObject:data];
    [json release];
    [data removeAllObjects];
    [data release];
    PRINT_LOG([NSString stringWithFormat:@"Events Data: %@", text]);
    return text;
}

void MTX_PrintLog(NSString *text)
{
    PRINT_LOG(text);
}

int MTX_UnregisterHandler(MTX_Handler handler)
{
    NSValue *value = [NSValue valueWithPointer:(void *)handler];
    if (!m_Callbacks || ![m_Callbacks containsObject:value]) {
        NSLog(@"Warning!!!!!! Call back event handler not registered.");
        return 0;
    }
    [m_Callbacks removeObject:value];
    return 1;
}

int MTX_RegisterHandler(MTX_Handler handler)
{
    if (!m_Callbacks)
        m_Callbacks = [[NSMutableArray alloc] init];
    NSValue *value = [NSValue valueWithPointer:(void *)handler];
    if (!handler || [m_Callbacks containsObject:value]) {
        NSLog(@"Warning!!!!!! Call back event handler is already registered.");
        return 0;
    }
    [m_Callbacks addObject:value];
    return 1;
}

void LoadProductsData()
{
    PRINT_LOG(@"Loading products data...");
    NSFileManager *manager = [NSFileManager defaultManager];
    NSString *path = [NSString stringWithFormat:@"%@/ipsptracking", NSTemporaryDirectory()];
    NSData *data = [manager contentsAtPath:path];
    if (data) {
        NSArray *array = [NSKeyedUnarchiver unarchiveObjectWithData:data];
        if (array && [array count]) {
            mtxUserInfo = [array objectAtIndex:0];
            [mtxUserInfo retain];
        }
    }
}

void SaveProductsData()
{
    PRINT_LOG(@"Saving Products Data... Start");
    NSData *data = PrepareProductsData();
    NSFileManager *manager = [NSFileManager defaultManager];
    NSString *path = [NSString stringWithFormat:@"%@/ipsptracking", NSTemporaryDirectory()];
    if (data && [data length]) {
        if ([manager createFileAtPath:path contents:data attributes:nil])
            PRINT_LOG(@"Data Saved");
        else
            PRINT_LOG(@"Data Saving Error");
    }
    PRINT_LOG(@"Saving Products Data... Done");
    [data release];
}

int MTX_CleanUp()
{
    MTX_CancelNetworkRequest();
    SaveProductsData();
    mtxController.iCurrState = 4;
    if (mIAMView && [mIAMView isVisible])
        [mIAMView dismissWithClickedButtonIndex:0 animated:NO];
    MTXDMG_CleanUp();
    [mtxController release];
    [mtxUserInfo release];
    [mtxNetwork release];
    if (eventsOrder) {
        [eventsOrder removeAllObjects];
        [eventsOrder release];
    }
    if (bannerLangCode)
        [bannerLangCode release];
    if (tickersLangCode)
        [tickersLangCode release];
    if (postingKeys)
        [postingKeys release];
    [emptyStr release];
    [searchStr release];
    [sessionId release];
    [serverAddr release];
    [trackingAddr release];
    [m_Callbacks release];
    m_Callbacks = nil;
    return 1;
}

void MTX_Events_Send(MTX_EventID event, void *data)
{
    if (!m_Callbacks)
        NSLog(@"Warning!!!!!! Please register call back event handler.");
    else
        for (NSValue *value in m_Callbacks)
            ((MTX_Handler)[value pointerValue])(event, data);
}

void MTX_DMGEventHandler(MTX_EventID event, void *data)
{
    if (event == 31)
        MTX_Events_Send(event, data);
}

void NetworkHandler_ErrorCallBack()
{
    switch (iNetworkState) {
    case 1:
        if (m_bForcePosting) {
            MTX_Events_Send((MTX_EventID)34, 0);
            m_bForcePosting = NO;
        }
        break;
    case 3:
    case 5:
        if ([mtxController iReturnState] == 9 || [mtxController iReturnState] == 10)
            MTX_Events_Send((MTX_EventID)34, 0);
        break;
    }
    mtxController.bRequestInPending = NO;
}

int NetworkHandler_CallBack(NSString *response, int status)
{
    PRINT_LOG(@"Response Received");
    SBJSON *json = [[SBJSON alloc] init];
    NSDictionary *dict = [json objectWithString:response];
    [json release];
    int result = [[dict valueForKey:@"resultCode"] doubleValue];
    PRINT_LOG([NSString stringWithFormat:@"Result Code: %d", result]);
    switch (iNetworkState) {
    case 1:
        if (result >= 0) {
            if (m_bForcePosting)
                MTX_Events_Send((MTX_EventID)1, 0);
            [mtxController DeleteEvents:eventsToPost];
        } else {
            if (m_bForcePosting)
                MTX_Events_Send((MTX_EventID)2, [NSString stringWithFormat:@"%d", result]);
        }
        m_bForcePosting = NO;
        break;
    case 7:
        if (result >= 0) {
            mtxUserInfo.m_bAppLoggingDisabled = [[dict valueForKey:@"appDisabled"] intValue] != 0;
            NSArray *disabled = [dict valueForKey:@"eventsDisabled"];
            [[mtxUserInfo m_DisabledEvents] removeAllObjects];
            if (disabled && [disabled count])
                [[mtxUserInfo m_DisabledEvents] addObjectsFromArray:disabled];
            if (m_bDebugEnabled) {
                PRINT_LOG([NSString stringWithFormat:@"Received Sell ID Status; Logging Disabled: %d",
                                                     [mtxUserInfo m_bAppLoggingDisabled]]);
                for (id item in mtxUserInfo.m_DisabledEvents)
                    PRINT_LOG([NSString stringWithFormat:@"    Disabled Event: %@", item]);
            }
        }
        break;
    case 5:
        if (result >= 0) {
            mtxUserInfo.m_iHWID = [[dict valueForKey:@"hwId"] intValue];
            mtxUserInfo.m_iDMGId = [[dict valueForKey:@"DMGId"] intValue];
            mtxUserInfo.m_iBundleId = [[dict valueForKey:@"bundleId"] intValue];
            mtxUserInfo.m_iAppSellId = [[dict valueForKey:@"sellId"] intValue];
            mtxUserInfo.m_iAppProdId = [[dict valueForKey:@"productId"] intValue];
            MTXDMG_SendLogin([mtxUserInfo m_iDMGId]);
            if (bShowingMoreGames)
                MTXDMG_UpdateIds([mtxUserInfo m_iHWID], [mtxUserInfo m_iAppProdId], [mtxUserInfo m_iAppSellId],
                                 [mtxUserInfo m_AppVersion], [mtxUserInfo m_iDMGId]);
        }
        break;
    case 3:
        if (result >= 0) {
            if ([mtxUserInfo m_iEAUID] == -1)
                mtxUserInfo.m_iEAUID = [[dict valueForKey:@"uid"] intValue];
            [mtxController addState:[mtxController iReturnState]];
            mtxController.iReturnState = 0;
            PRINT_LOG([NSString stringWithFormat:@"EA User ID: %d", [mtxUserInfo m_iEAUID]]);
        } else {
            if ([mtxController iReturnState] == 9)
                MTX_Events_Send((MTX_EventID)20, [NSString stringWithFormat:@"%d", result]);
            else if ([mtxController iReturnState] == 10)
                MTX_Events_Send((MTX_EventID)24, [NSString stringWithFormat:@"%d", result]);
        }
        break;
    case 9:
        if (result >= 0) {
            m_MainBanner = GetBannerObj(dict);
            MTX_Events_Send((MTX_EventID)19, m_MainBanner);
        } else {
            if (bannerLangCode)
                [bannerLangCode release];
            bannerLangCode = nil;
            MTX_Events_Send((MTX_EventID)20, [NSString stringWithFormat:@"%d", result]);
        }
        break;
    case 10:
        if (result >= 0)
            MTX_Events_Send((MTX_EventID)23, GetTickerList(dict));
        else {
            if (tickersLangCode)
                [tickersLangCode release];
            tickersLangCode = nil;
            MTX_Events_Send((MTX_EventID)24, [NSString stringWithFormat:@"%d", result]);
        }
        break;
    case 11:
        if (result >= 0) {
            if (dict) {
                EAMTX_Message *message = [[[EAMTX_Message alloc] init] autorelease];
                message.messageId = [dict valueForKey:@"messageId"];
                message.title = [dict valueForKey:@"title"];
                message.message = [dict valueForKey:@"message"];
                message.url = [dict valueForKey:@"url"];
                if (![message url] || ![[message url] length]) {
                    message.but2 = nil;
                    if ([[mtxUserInfo m_LangCode] isEqualToString:@"fr"])
                        message.but1 = @"ANNULER";
                    else if ([[mtxUserInfo m_LangCode] isEqualToString:@"it"])
                        message.but1 = @"ANNULLA";
                    else if ([[mtxUserInfo m_LangCode] isEqualToString:@"de"])
                        message.but1 = @"ABBRECHEN";
                    else if ([[mtxUserInfo m_LangCode] isEqualToString:@"es"])
                        message.but1 = @"CANCELAR";
                    else if ([[mtxUserInfo m_LangCode] isEqualToString:@"ja"])
                        message.but1 = @"キャンセル";
                    else if ([[mtxUserInfo m_LangCode] isEqualToString:@"zh"])
                        message.but1 = @"取消";
                    else if ([[mtxUserInfo m_LangCode] isEqualToString:@"ko"])
                        message.but1 = @"취소";
                    else
                        message.but1 = @"Cancel";
                } else {
                    // The answers for "ja" and "ko" are the wrong way round in the game.
                    if ([[mtxUserInfo m_LangCode] isEqualToString:@"fr"]) {
                        message.but1 = @"Non, merci";
                        message.but2 = @"Oui";
                    } else if ([[mtxUserInfo m_LangCode] isEqualToString:@"it"]) {
                        message.but1 = @"No, grazie";
                        message.but2 = @"Sì";
                    } else if ([[mtxUserInfo m_LangCode] isEqualToString:@"de"]) {
                        message.but1 = @"Nein, danke";
                        message.but2 = @"Ja";
                    } else if ([[mtxUserInfo m_LangCode] isEqualToString:@"es"]) {
                        message.but1 = @"No, gracias";
                        message.but2 = @"Sí";
                    } else if ([[mtxUserInfo m_LangCode] isEqualToString:@"ja"]) {
                        message.but1 = @"아니요";
                        message.but2 = @"예";
                    } else if ([[mtxUserInfo m_LangCode] isEqualToString:@"zh"]) {
                        message.but1 = @"否,谢谢";
                        message.but2 = @"是";
                    } else if ([[mtxUserInfo m_LangCode] isEqualToString:@"ko"]) {
                        message.but1 = @"いいえ";
                        message.but2 = @"はい";
                    } else {
                        message.but1 = @"No, Thanks";
                        message.but2 = @"YES";
                    }
                }
                [mtxUserInfo addMessage:message];
            }
            MTX_Events_Send((MTX_EventID)25, 0);
        } else
            MTX_Events_Send((MTX_EventID)26, [NSString stringWithFormat:@"%d", result]);
        [mtxUserInfo showMessages];
        break;
    }
    PRINT_LOG([NSString stringWithFormat:@"End of CallBack"]);
    mtxController.bRequestInPending = NO;
    return 0;
}

NSString *GetHardwareVersion()
{
    size_t size;
    sysctlbyname("hw.machine", NULL, &size, NULL, 0);
    char *machine = (char *)malloc(size);
    sysctlbyname("hw.machine", machine, &size, NULL, 0);
    NSString *version = [NSString stringWithCString:machine encoding:NSUTF8StringEncoding];
    PRINT_LOG([NSString stringWithFormat:@"Phone Version: %@", version]);
    free(machine);
    return version;
}

void CheckMTXController()
{
    if (!mtxController) {
        mtxController = [[EAMTX_Controller alloc] init];
        [mtxController Start];
        PRINT_LOG([NSString stringWithFormat:@"Phone Model: %@", GetHardwareVersion()]);
        PRINT_LOG([NSString stringWithFormat:@"Phone Name: %@", [[UIDevice currentDevice] name]]);
        PRINT_LOG([NSString stringWithFormat:@"Phone System Name: %@", [[UIDevice currentDevice] systemName]]);
        if (!serverAddr) {
            NSString *environment = [[[NSBundle mainBundle] infoDictionary] valueForKey:@"ServerEnvironment"];
            if (!environment) {
                NSLog(@"WARNING: ServerEnvironment is not specified in the info.plist file. SDK is connecting to live server.");
                environment = @"live";
            }
            if ([environment compare:@"dev"] == NSOrderedSame) {
                serverAddr = @"http://synergy-dev.eamobile.com:8079";
                trackingAddr = @"http://sy-tr-dev.eamobile.com:8079";
            } else if ([environment compare:@"int"] == NSOrderedSame) {
                serverAddr = @"http://synergy-int.eamobile.com:8081";
                trackingAddr = @"http://sy-tr-int.eamobile.com:8081";
            } else if ([environment compare:@"stage"] == NSOrderedSame) {
                serverAddr = @"https://synergy-stage.eamobile.com";
                trackingAddr = @"http://sy-tr-stage.eamobile.com";
            } else {
                serverAddr = @"https://synergy.eamobile.com";
                trackingAddr = @"http://sy-tr.eamobile.com";
            }
            NSNumber *debug = [[[NSBundle mainBundle] infoDictionary] valueForKey:@"DebugEnabled"];
            if (debug && [debug boolValue]) {
                m_bDebugEnabled = YES;
                NSLog(@"WARNING: Debug is enabled.");
            } else
                m_bDebugEnabled = NO;
        }
        NSArray *types = [[[NSBundle mainBundle] infoDictionary] valueForKey:@"CFBundleURLTypes"];
        if (types && [types count]) {
            NSArray *schemes = [[types objectAtIndex:0] valueForKey:@"CFBundleURLSchemes"];
            if (schemes && [schemes count]) {
                m_URLScheme = [[schemes objectAtIndex:0] retain];
                PRINT_LOG([NSString stringWithFormat:@"URL Scheme: %@", m_URLScheme]);
            } else
                NSLog(@"WARNING: URL Schemes is not specified in the info.plist file. Browser can't launch the application.");
            NSString *name = [[types objectAtIndex:0] valueForKey:@"CFBundleURLName"];
            // As the game: the warning comes when there is a name.
            if (name && [name length]) {
                PRINT_LOG([NSString stringWithFormat:@"URL Name: %@", name]);
                NSLog(@"WARNING: URL Name is not specified in the info.plist file. Browser can't launch the application.");
            }
        } else
            NSLog(@"WARNING: URL Types are not specified in the info.plist file. Browser can't launch the application.");
        MTXDMG_StartUp();
        if (![mtxController isHWIDReqInQ])
            [mtxController addState:5];
    } else if (![mtxController bProcessStarted])
        [mtxController StartTimer];
}

void MTX_ShowMoreGames(NSString *a, NSString *b)
{
    MTXDMG_RegisterHandler(MTX_DMGEventHandler);
    CheckMTXController();
    CheckMTXUserInfo();
    MTXDMG_EnterMoreGames([mtxUserInfo m_iHWID], [mtxUserInfo m_iAppProdId], [mtxUserInfo m_iAppSellId], a,
                          [mtxUserInfo m_AppVersion], [mtxUserInfo m_iDMGId], b);
}

void PrepareAndQueueRequest()
{
    NSString *url;
    NSString *common;
    PRINT_LOG([NSString stringWithFormat:@"Preparing Request: %d", [mtxController iCurrState]]);
    NSString *excluded = [[mtxUserInfo m_ExcludedMessageIds] componentsJoinedByString:@","];
    if (mtxUserInfo) {
        if (![mtxUserInfo m_AppVersion] || ![[mtxUserInfo m_AppVersion] length])
            mtxUserInfo.m_AppVersion = [[[NSBundle mainBundle] infoDictionary] valueForKey:@"CFBundleVersion"];
    }
    switch ([mtxController iCurrState]) {
    case 1:
        eventsData = GetEventsData();
        [eventsData retain];
        url = [NSString stringWithFormat:@"%@/tracking/api/core/logEvent", trackingAddr];
        PRINT_LOG([NSString stringWithFormat:@"-- Logging to server: %@", eventsData]);
        break;
    case 7:
        common = [NSString stringWithFormat:@"hwId=%d&apiVer=%@", [mtxUserInfo m_iHardwareId],
                      [NSString stringWithCString:"1.0.0" encoding:NSASCIIStringEncoding]];
        url = [NSString stringWithFormat:@"%@/tracking/api/core/getSellIdStatus?%@&sellId=%d", trackingAddr,
                   common, [mtxUserInfo m_iAppSellId]];
        break;
    case 5:
        common = [NSString stringWithFormat:@"apiVer=%@",
                      [NSString stringWithCString:"1.1.3" encoding:NSASCIIStringEncoding]];
        url = [NSString stringWithFormat:@"%@/director/api/iphone/getIdByBundle?%@&deviceString=%@&bundleId=%@",
                   serverAddr,
                   common, GetHardwareVersion(), [[[NSBundle mainBundle] infoDictionary] valueForKey:@"CFBundleIdentifier"]];
        break;
    case 3:
        common = [NSString stringWithFormat:@"hwId=%d&apiVer=%@", [mtxUserInfo m_iHardwareId],
                      [NSString stringWithCString:"1.0.0" encoding:NSASCIIStringEncoding]];
        url = [NSString stringWithFormat:@"%@/user/api/iphone/getUid?%@&udid=%@", serverAddr,
                   common, [[UIDevice currentDevice] uniqueIdentifier]];
        break;
    case 9:
        common = [NSString stringWithFormat:@"hwId=%d&apiVer=%@", [mtxUserInfo m_iHardwareId],
                      [NSString stringWithCString:"1.0.1" encoding:NSASCIIStringEncoding]];
        url = [NSString stringWithFormat:@"%@/m2u/api/core/getBanner?%@&uid=%d&sellId=%d&language=%@&type=%d",
                   serverAddr,
                   common, [mtxUserInfo m_iEAUID], [mtxUserInfo m_iAppSellId], [mtxUserInfo m_LangCode], m_iBannerType];
        break;
    case 10:
        common = [NSString stringWithFormat:@"hwId=%d&apiVer=%@", [mtxUserInfo m_iHardwareId],
                      [NSString stringWithCString:"1.0.1" encoding:NSASCIIStringEncoding]];
        url = [NSString stringWithFormat:
                   @"%@/m2u/api/core/getTickers?%@&uid=%d&sellId=%d&language=%@&type=%d&maxTickers=%d", serverAddr,
                   common, [mtxUserInfo m_iEAUID], [mtxUserInfo m_iAppSellId], [mtxUserInfo m_LangCode], m_iTickerType,
                   m_iMaxTickers];
        break;
    case 11:
        common = [NSString stringWithFormat:@"hwId=%d&apiVer=%@", [mtxUserInfo m_iHardwareId],
                      [NSString stringWithCString:"1.0.1" encoding:NSASCIIStringEncoding]];
        url = [NSString stringWithFormat:
                   @"%@/m2u/api/core/getMessage?%@&uid=%d&sellId=%d&language=%@&type=%d&excludeIds=%@", serverAddr,
                   common, [mtxUserInfo m_iEAUID], [mtxUserInfo m_iAppSellId], [mtxUserInfo m_LangCode], m_iMessageType,
                   excluded];
        break;
    case 8:
        common = [NSString stringWithFormat:@"hwId=%d&apiVer=%@", [mtxUserInfo m_iHardwareId],
                      [NSString stringWithCString:"1.0.1" encoding:NSASCIIStringEncoding]];
        url = [NSString stringWithFormat:@"%@/m2u/api/iphone/storePushToken?%@&uid=%d&token=%@&language=%@&sellId=%d",
                   serverAddr,
                   common, [mtxUserInfo m_iEAUID], removeSpaces(tempDevToken), [mtxUserInfo m_LangCode],
                   [mtxUserInfo m_iAppSellId]];
        break;
    default:
        PRINT_LOG([NSString stringWithFormat:@"State Not Found: %d", [mtxController iCurrState]]);
        return;
    }
    NSMutableDictionary *request = [[NSMutableDictionary alloc] init];
    [request setObject:url forKey:@"url"];
    [request setObject:[NSString stringWithFormat:@"%d", [mtxController iCurrState]] forKey:@"currState"];
    [request setObject:[NSString stringWithFormat:@"%d", [mtxController iReturnState]] forKey:@"returnState"];
    CheckMTXController();
    PRINT_LOG([NSString stringWithFormat:@"Adding Request in Q: %@", url]);
    [[mtxController requestsQ] addObject:request];
}

int MTX_GetMessage(NSString *language, int kind)
{
    CheckMTXController();
    CheckMTXUserInfo();
    mtxUserInfo.m_LangCode = CheckNullString(language);
    m_iMessageType = kind;
    if ([[mtxUserInfo m_Messages] count])
        [mtxUserInfo showMessages];
    else {
        if ([mtxUserInfo m_iEAUID] == -1 && ![mtxController isUIDReqInQ]) {
            mtxController.iReturnState = 11;
            [mtxController addState:3];
        } else
            [mtxController addState:11];
        PRINT_LOG([NSString stringWithFormat:@"Done Thumbs"]);
    }
    return 1;
}

int MTX_GetTickers(NSString *language, int kind, int maxTickers)
{
    CheckMTXController();
    CheckMTXUserInfo();
    mtxUserInfo.m_LangCode = CheckNullString(language);
    m_iMaxTickers = maxTickers;
    if ([mtxUserInfo m_iEAUID] == -1 && ![mtxController isUIDReqInQ]) {
        m_iTickerType = kind;
        mtxController.iReturnState = 10;
        [mtxController addState:3];
    } else {
        if (m_TickersList && m_iTickerType == kind && tickersLangCode && [tickersLangCode isEqualToString:language])
            MTX_Events_Send((MTX_EventID)23, m_TickersList);
        else {
            if (tickersLangCode)
                [tickersLangCode release];
            tickersLangCode = language;
            [language retain];
            m_iTickerType = kind;
            [mtxController addState:10];
        }
    }
    PRINT_LOG([NSString stringWithFormat:@"Done Tickers"]);
    return 1;
}

int MTX_GetBanner(NSString *language, int kind)
{
    CheckMTXController();
    CheckMTXUserInfo();
    mtxUserInfo.m_LangCode = CheckNullString(language);
    if ([mtxUserInfo m_iEAUID] == -1 && ![mtxController isUIDReqInQ]) {
        m_iBannerType = kind;
        mtxController.iReturnState = 9;
        [mtxController addState:3];
    } else {
        if (m_MainBanner && m_iBannerType == kind && bannerLangCode && [bannerLangCode isEqualToString:language])
            MTX_Events_Send((MTX_EventID)19, m_MainBanner);
        else {
            if (bannerLangCode)
                [bannerLangCode release];
            bannerLangCode = language;
            [language retain];
            m_iBannerType = kind;
            [mtxController addState:9];
        }
    }
    return 1;
}

int MTX_SetLoggingConfig(double sendStart, double sendInterval, double maxCache)
{
    CheckMTXController();
    if (sendStart >= 10.0 && sendStart < 180.0)
        mtxController.dEventsSendStartTime = sendStart;
    else
        mtxController.dEventsSendStartTime = 60.0;
    if (sendInterval == -1.0 || (sendInterval > 300.0 && sendInterval < 3600.0))
        mtxController.dTimeIntervalForEventsSending = sendInterval;
    else
        mtxController.dTimeIntervalForEventsSending = 600.0;
    if (maxCache > 0.0 && maxCache < 100.0)
        mtxController.dMaxEventsCache = maxCache;
    else
        mtxController.dMaxEventsCache = 100.0;
    return 1;
}

NSString *MTX_GetNetworkConnectionType()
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

void generateSession()
{
    setEventsPriority();
    NSString *date = [GetUTCDateINStringFormat([NSDate date]) stringByReplacingOccurrencesOfString:@"_" withString:@""];
    sessionId = [NSString stringWithFormat:@"%@", date];
    if ([mtxUserInfo m_iEAUID] != -1) {
        NSString *digits = [NSString stringWithFormat:@"%d", [mtxUserInfo m_iEAUID]];
        if ([digits length] <= 24 - [sessionId length])
            sessionId = [sessionId stringByAppendingString:digits];
            else
            sessionId = [sessionId stringByAppendingString:
                             [digits substringFromIndex:[digits length] + [sessionId length] - 24]];
    } else {
        NSString *udid = [[[UIDevice currentDevice] uniqueIdentifier] stringByReplacingOccurrencesOfString:@"-"
                                                                                               withString:@""];
        unsigned number;
        if ([[NSScanner scannerWithString:[udid substringFromIndex:[udid length] - 8]] scanHexInt:&number]) {
            NSString *digits = [NSString stringWithFormat:@"%u", number];
            NSLog(@"Dec String: %@", digits);
            if ([digits length] <= 24 - [sessionId length])
                sessionId = [sessionId stringByAppendingString:digits];
            else
                sessionId = [sessionId stringByAppendingString:
                                 [digits substringFromIndex:[digits length] + [sessionId length] - 24]];
        }
    }
    int missing = 24 - [sessionId length];
    for (int i = 0; i < missing; i++)
        sessionId = [sessionId stringByAppendingFormat:@"%d", arc4random() % 10];
    [sessionId retain];
}

int MTX_LogEAServer(int event, int keyType01, NSString *value01, int keyType02, NSString *value02, NSDate *date)
{
    PRINT_LOG([NSString stringWithFormat:@"Logging Server: %d", event]);
    CheckMTXController();
    CheckMTXUserInfo();
    if ([mtxUserInfo m_bUserLoggingDisabled])
        return 1;
    if (!sessionId)
        generateSession();
    if (![mtxUserInfo m_EventsCounter])
        fillEventsCounterDefaults();
    if ([mtxController dEventsSendStartTime] == 0.0)
        mtxController.dEventsSendStartTime = 60.0;
    if ([mtxController dTimeIntervalForEventsSending] == 0.0)
        mtxController.dTimeIntervalForEventsSending = 600.0;
    if ([mtxController dMaxEventsCache] == 0.0)
        mtxController.dMaxEventsCache = 100.0;
    if (m_RefreshEventFilters) {
        [mtxController addState:7];
        m_RefreshEventFilters = NO;
    }
    if (!AllowEvent(event))
        return 0;
    if ([mtxUserInfo m_iEAUID] == -1 && ![mtxController isUIDReqInQ])
        [mtxController addState:3];
    if (![mtxUserInfo m_TrackingData])
        mtxUserInfo.m_TrackingData = [[NSMutableDictionary alloc] init];
    if (event == 20000 || event == 20001) {
        value01 = [NSString stringWithFormat:@"%d", lastEventTypeId];
        MTX_LogEAServer(20002, 8, [NSString stringWithFormat:@"%d", interruptscount], 0, nil, [NSDate date]);
        keyType01 = 15;
    } else if (event != 30043 && event != 30044 && event != 20002)
        lastEventTypeId = event;
    NSMutableDictionary *entry = [[NSMutableDictionary alloc] init];
    [entry setObject:[NSString stringWithFormat:@"%d", event] forKey:@"eventType"];
    [entry setObject:[NSString stringWithFormat:@"%d", ++stepNum] forKey:@"step"];
    [entry setObject:sessionId forKey:@"session"];
    [entry setObject:[NSString stringWithFormat:@"%d", keyType01] forKey:@"eventKeyType01"];
    [entry setObject:CheckNullString(value01) forKey:@"eventValue01"];
    [entry setObject:[NSString stringWithFormat:@"%d", keyType02] forKey:@"eventKeyType02"];
    [entry setObject:CheckNullString(value02) forKey:@"eventValue02"];
    [entry setObject:GetUTCDateINStringFormat(date) forKey:@"timestamp"];
    if ([[mtxUserInfo m_TrackingData] count] >= 100 && !(event == 20000 || event == 20001)) {
        [mtxController InsertEvents:[[mtxUserInfo m_TrackingData] allValues]];
        [[mtxUserInfo m_TrackingData] removeAllObjects];
    }
    addEventToArray(event, entry);
    [entry release];
    return 1;
}

void MTX_EnterForeground()
{
    if (mtxUserInfo && [mtxUserInfo m_EventsCounter] && [mtxUserInfo m_TrackingData]) {
        [[mtxUserInfo m_TrackingData] removeObjectForKey:[NSString stringWithFormat:@"%d-1", 20000]];
        stepNum--;
        [[mtxUserInfo m_TrackingData] removeObjectForKey:[NSString stringWithFormat:@"%d-1", 20002]];
        stepNum--;
        [[mtxUserInfo m_EventsCounter] setObject:@"0" forKey:[NSString stringWithFormat:@"%d", 20000]];
        [[mtxUserInfo m_EventsCounter] setObject:@"0" forKey:[NSString stringWithFormat:@"%d", 20002]];
    }
    MTX_LogEAServer(30044, 0, nil, 0, nil, [NSDate date]);
    bAppMinimized = NO;
    if (bShowingMoreGames)
        MTXDMG_EnterForeground();
}

int SendQueuedRequest(NSMutableDictionary *request)
{
    PRINT_LOG(@"Sending Queued Request");
    mtxController.iCurrState = [[request objectForKey:@"currState"] intValue];
    mtxController.iReturnState = [[request objectForKey:@"returnState"] intValue];
    iNetworkState = [mtxController iCurrState];
    mtxController.bRequestInPending = YES;
    CheckMTXNetwork();
    mtxNetwork.resumingDownload = NO;
    mtxNetwork.startingByteIdx = 0;
    NSString *url = [request objectForKey:@"url"];
    if ([mtxUserInfo m_iEAUID]) {
        if ([url rangeOfString:@"uid=-1"].length)
            url = [url stringByReplacingOccurrencesOfString:@"uid=-1"
                                                 withString:[NSString stringWithFormat:@"uid=%d", [mtxUserInfo m_iEAUID]]];
        if ([url rangeOfString:@"uid=0"].length)
            url = [url stringByReplacingOccurrencesOfString:@"uid=0"
                                                 withString:[NSString stringWithFormat:@"uid=%d", [mtxUserInfo m_iEAUID]]];
    }
    if ([mtxUserInfo m_iHWID]) {
        if ([url rangeOfString:@"hwId=-1"].length)
            url = [url stringByReplacingOccurrencesOfString:@"hwId=-1"
                                                 withString:[NSString stringWithFormat:@"hwId=%d", [mtxUserInfo m_iHWID]]];
        else if ([url rangeOfString:@"hwId=9879"].length)
            url = [url stringByReplacingOccurrencesOfString:@"hwId=9879"
                                                 withString:[NSString stringWithFormat:@"hwId=%d", [mtxUserInfo m_iHWID]]];
        else if ([url rangeOfString:@"hwId=0"].length)
            url = [url stringByReplacingOccurrencesOfString:@"hwId=0"
                                                 withString:[NSString stringWithFormat:@"hwId=%d", [mtxUserInfo m_iHWID]]];
    }
    if ([mtxUserInfo m_iAppSellId]) {
        if ([url rangeOfString:@"sellId=0"].length)
            url = [url stringByReplacingOccurrencesOfString:@"sellId=0"
                                                 withString:[NSString stringWithFormat:@"sellId=%d", [mtxUserInfo m_iAppSellId]]];
        if ([url rangeOfString:@"masterSellId=0"].length)
            url = [url stringByReplacingOccurrencesOfString:@"masterSellId=0"
                                                 withString:[NSString stringWithFormat:@"masterSellId=%d", [mtxUserInfo m_iAppSellId]]];
    }
    if ([mtxController iCurrState] == 1) {
        [mtxNetwork NetworkingURLPostRequest:url :eventsData];
        [eventsData autorelease];
    } else
        [mtxNetwork NetworkingURLRequest:url];
    mtxController.iCurrState = 2;
    [request release];
    return 1;
}

void MTX_EnterBackground()
{
    if (mtxUserInfo && [mtxUserInfo m_EventsCounter] && [mtxUserInfo m_TrackingData]) {
        [[mtxUserInfo m_EventsCounter] setObject:@"0" forKey:[NSString stringWithFormat:@"%d", 20000]];
        [[mtxUserInfo m_EventsCounter] setObject:@"0" forKey:[NSString stringWithFormat:@"%d", 20002]];
    }
    MTX_LogEAServer(30043, 0, nil, 0, nil, [NSDate date]);
    MTX_LogEAServer(20000, 0, nil, 0, nil, [NSDate date]);
    bAppMinimized = YES;
    PRINT_LOG(@"Saving Products Data");
    SaveProductsData();
    if (bShowingMoreGames)
        MTXDMG_EnterBackground();
}
