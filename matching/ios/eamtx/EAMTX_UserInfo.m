#import "eamtx.h"

@implementation EAMTX_UserInfo

@synthesize m_iEAUID;
@synthesize m_iHWID;
@synthesize m_iAppProdId;
@synthesize m_iAppSellId;
@synthesize m_iHardwareId;
@synthesize m_iBundleId;
@synthesize m_iDMGId;
@synthesize m_Email;
@synthesize m_Password;
@synthesize m_DOB;
@synthesize m_LangCode;
@synthesize m_AppVersion;
@synthesize m_DeviceToken;
@synthesize m_bMarketOpt;
@synthesize m_ListLastUpdatedTime;
@synthesize m_ItemsLastUpdatedTime;
@synthesize m_TrackingData;
@synthesize m_bUserRegistered;
@synthesize m_UserName;
@synthesize m_Country;
@synthesize m_EventsCounter;
@synthesize m_bUserLoggingDisabled;
@synthesize m_bAppLoggingDisabled;
@synthesize m_DisabledEvents;
@synthesize m_Messages;
@synthesize m_ExcludedMessageIds;

- (void)messageFinished:(EAMTX_Message *)message keep:(BOOL)keep
{
    [m_Messages indexOfObject:message];
    if (!keep) {
        [m_Messages removeObject:message];
        [m_ExcludedMessageIds addObject:[message messageId]];
    }
}

- (void)showMessages
{
    if ([m_Messages count]) {
        EAMTX_Message *message = [m_Messages objectAtIndex:0];
        [message setDelegate:self];
        [message show];
    }
}

- (void)dealloc
{
    [m_Email release];
    [m_Password release];
    [m_DOB release];
    [m_LangCode release];
    [m_AppVersion release];
    [m_DeviceToken release];
    [m_ListLastUpdatedTime release];
    [m_ItemsLastUpdatedTime release];
    [m_TrackingData release];
    [m_EventsCounter release];
    [m_DisabledEvents release];
    [m_Messages release];
    [m_ExcludedMessageIds release];
    [super dealloc];
}

- (void)encodeWithCoder:(NSCoder *)coder
{
    [coder encodeObject:self.m_UserName forKey:@"username"];
    [coder encodeObject:self.m_Email forKey:@"email"];
    [coder encodeObject:self.m_Password forKey:@"passcode"];
    [coder encodeObject:self.m_DOB forKey:@"dob"];
    [coder encodeObject:self.m_LangCode forKey:@"langCode"];
    [coder encodeObject:self.m_AppVersion forKey:@"appVersion"];
    [coder encodeObject:self.m_DeviceToken forKey:@"devToken"];
    [coder encodeObject:self.m_ListLastUpdatedTime forKey:@"listUpdatedTime"];
    [coder encodeObject:self.m_ItemsLastUpdatedTime forKey:@"itemsUpdatedTime"];
    [coder encodeObject:self.m_TrackingData forKey:@"trackingData"];
    [coder encodeObject:self.m_Country forKey:@"country"];
    [coder encodeObject:self.m_EventsCounter forKey:@"eventsCounter"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_iEAUID] forKey:@"eauid"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_iHWID] forKey:@"hwid"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_iBundleId] forKey:@"bundleId"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_iDMGId] forKey:@"dmgId"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_iAppProdId] forKey:@"appProdId"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_iAppSellId] forKey:@"appSellId"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_iHardwareId] forKey:@"hardwareId"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_bMarketOpt] forKey:@"marketOpt"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_bUserRegistered] forKey:@"registered"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_bUserLoggingDisabled] forKey:@"userLoggingDisabled"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_bAppLoggingDisabled] forKey:@"appLoggingDisabled"];
    [coder encodeObject:self.m_DisabledEvents forKey:@"disabledEvents"];
    [coder encodeObject:self.m_Messages forKey:@"messages"];
    [coder encodeObject:self.m_ExcludedMessageIds forKey:@"excludedMessages"];
}

- (id)initWithCoder:(NSCoder *)coder
{
    if ((self = [super init])) {
        self.m_UserName = [coder decodeObjectForKey:@"username"];
        self.m_Email = [coder decodeObjectForKey:@"email"];
        self.m_Password = [coder decodeObjectForKey:@"passcode"];
        self.m_DOB = [coder decodeObjectForKey:@"dob"];
        self.m_LangCode = [coder decodeObjectForKey:@"langCode"];
        self.m_AppVersion = [coder decodeObjectForKey:@"appVersion"];
        self.m_DeviceToken = [coder decodeObjectForKey:@"devToken"];
        self.m_ListLastUpdatedTime = [coder decodeObjectForKey:@"listUpdatedTime"];
        self.m_ItemsLastUpdatedTime = [coder decodeObjectForKey:@"itemsUpdatedTime"];
        self.m_TrackingData = [coder decodeObjectForKey:@"trackingData"];
        self.m_EventsCounter = [coder decodeObjectForKey:@"eventsCounter"];
        self.m_Country = [coder decodeObjectForKey:@"country"];
        self.m_iEAUID = [[coder decodeObjectForKey:@"eauid"] intValue];
        self.m_iHWID = [[coder decodeObjectForKey:@"hwid"] intValue];
        self.m_iBundleId = [[coder decodeObjectForKey:@"bundleId"] intValue];
        self.m_iDMGId = [[coder decodeObjectForKey:@"dmgId"] intValue];
        self.m_iAppProdId = [[coder decodeObjectForKey:@"appProdId"] intValue];
        self.m_iAppSellId = [[coder decodeObjectForKey:@"appSellId"] intValue];
        self.m_iHardwareId = [[coder decodeObjectForKey:@"hardwareId"] intValue];
        self.m_bMarketOpt = [[coder decodeObjectForKey:@"marketOpt"] boolValue];
        self.m_bUserRegistered = [[coder decodeObjectForKey:@"registered"] boolValue];
        self.m_bUserLoggingDisabled = [[coder decodeObjectForKey:@"userLoggingDisabled"] boolValue];
        self.m_bAppLoggingDisabled = [[coder decodeObjectForKey:@"appLoggingDisabled"] boolValue];
        self.m_DisabledEvents = [coder decodeObjectForKey:@"disabledEvents"];
        self.m_Messages = [coder decodeObjectForKey:@"messages"];
        self.m_ExcludedMessageIds = [coder decodeObjectForKey:@"excludedMessages"];
    }
    return self;
}

- (id)init
{
    self = [super init];
    self.m_bUserLoggingDisabled = NO;
    self.m_bAppLoggingDisabled = NO;
    self.m_DisabledEvents = [NSMutableArray array];
    self.m_Messages = [NSMutableArray array];
    self.m_ExcludedMessageIds = [NSMutableArray array];
    return self;
}

- (void)addMessage:(EAMTX_Message *)message
{
    if (![m_ExcludedMessageIds containsObject:[message messageId]]) {
        for (EAMTX_Message *old in m_Messages)
            if ([old messageId] == [message messageId])
                return;
        [m_Messages addObject:message];
    }
}

@end
