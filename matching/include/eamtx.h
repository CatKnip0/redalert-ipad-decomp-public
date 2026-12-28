// EA's message and tracking library.
#import <UIKit/UIKit.h>


int MTX_LogEAServer(int event, int a, NSString *b, int c, NSString *d, NSDate *date);

@interface EAMTX_Banner : NSObject <NSCoding> {
    int m_iBannerId;
    NSString *m_Title, *m_URL;
    NSData *m_ImgData;
    NSString *m_Type;
}
@property (nonatomic, assign) int m_iBannerId;
@property (nonatomic, retain) NSString *m_Title;
@property (nonatomic, retain) NSString *m_URL;
@property (nonatomic, retain) NSData *m_ImgData;
@property (nonatomic, retain) NSString *m_Type;
@end

@interface EAMTX_Ticker : NSObject <NSCoding> {
    int m_iTickerId;
    NSString *m_Title, *m_URL, *m_Message, *m_Type;
}
@property (nonatomic, assign) int m_iTickerId;
@property (nonatomic, retain) NSString *m_Title;
@property (nonatomic, retain) NSString *m_URL;
@property (nonatomic, retain) NSString *m_Message;
@property (nonatomic, retain) NSString *m_Type;
@end

@class EAMTX_Message;

@protocol EAMTX_MessageDelegate <NSObject>
- (void)messageFinished:(EAMTX_Message *)message keep:(BOOL)keep;
@end

@interface EAMTX_Message : NSObject <UIAlertViewDelegate, NSCoding> {
    id<EAMTX_MessageDelegate> mDelegate;
    NSNumber *mID;
    NSString *mTitle, *mMessage, *mURL, *mBut1Title, *mBut2Title, *mBut3Title;
}
@property (nonatomic, retain) id<EAMTX_MessageDelegate> delegate;
@property (nonatomic, retain) NSNumber *messageId;
@property (nonatomic, retain) NSString *title;
@property (nonatomic, retain) NSString *message;
@property (nonatomic, retain) NSString *url;
@property (nonatomic, retain) NSString *but1;
@property (nonatomic, retain) NSString *but2;
@property (nonatomic, retain) NSString *but3;
- (void)show;
@end

@interface EAMTX_UserInfo : NSObject <EAMTX_MessageDelegate, NSCoding> {
    unsigned long m_iEAUID, m_iHWID, m_iAppProdId, m_iAppSellId, m_iHardwareId, m_iBundleId, m_iDMGId;
    bool m_bMarketOpt, m_bUserRegistered;
    NSString *m_Email, *m_Password, *m_DOB, *m_LangCode, *m_AppVersion, *m_DeviceToken;
    NSDate *m_ItemsLastUpdatedTime, *m_ListLastUpdatedTime;
    NSString *m_UserName, *m_Country;
    NSMutableDictionary *m_TrackingData, *m_EventsCounter;
    bool m_bAppLoggingDisabled, m_bUserLoggingDisabled;
    NSMutableArray *m_DisabledEvents, *m_Messages, *m_ExcludedMessageIds;
}
@property (nonatomic, assign) unsigned long m_iEAUID;
@property (nonatomic, assign) unsigned long m_iHWID;
@property (nonatomic, assign) unsigned long m_iAppProdId;
@property (nonatomic, assign) unsigned long m_iAppSellId;
@property (nonatomic, assign) unsigned long m_iHardwareId;
@property (nonatomic, assign) unsigned long m_iBundleId;
@property (nonatomic, assign) unsigned long m_iDMGId;
@property (nonatomic, retain) NSString *m_Email;
@property (nonatomic, retain) NSString *m_Password;
@property (nonatomic, retain) NSString *m_DOB;
@property (nonatomic, retain) NSString *m_LangCode;
@property (nonatomic, retain) NSString *m_AppVersion;
@property (nonatomic, retain) NSString *m_DeviceToken;
@property (nonatomic, assign) bool m_bMarketOpt;
@property (nonatomic, retain) NSDate *m_ListLastUpdatedTime;
@property (nonatomic, retain) NSDate *m_ItemsLastUpdatedTime;
@property (nonatomic, retain) NSMutableDictionary *m_TrackingData;
@property (nonatomic, assign) bool m_bUserRegistered;
@property (nonatomic, retain) NSString *m_UserName;
@property (nonatomic, retain) NSString *m_Country;
@property (nonatomic, retain) NSMutableDictionary *m_EventsCounter;
@property (nonatomic, assign) bool m_bUserLoggingDisabled;
@property (nonatomic, assign) bool m_bAppLoggingDisabled;
@property (nonatomic, retain) NSMutableArray *m_DisabledEvents;
@property (nonatomic, retain) NSMutableArray *m_Messages;
@property (nonatomic, retain) NSMutableArray *m_ExcludedMessageIds;
- (void)showMessages;
- (void)addMessage:(EAMTX_Message *)message;
@end

@interface EAMTX_Network : NSObject {
    int startingByteIdx, endingByteIdx;
    bool resumingDownload;
    int noofAttempts;
}
@property (nonatomic, assign) int startingByteIdx;
@property (nonatomic, assign) int endingByteIdx;
@property (nonatomic, assign) bool resumingDownload;
@property (nonatomic, assign) int noofAttempts;
- (BOOL)NetworkingURLRequest:(NSString *)url;
- (BOOL)NetworkingURLPostRequest:(NSString *)url :(NSString *)body;
- (void)CancelRequest;
@end

@interface EAMTX_Controller : NSObject {
    int iCurrState, iReturnState;
    bool bRequestInPending;
    double dTimeIntervalForEventsSending, dMaxEventsCache, dEventsSendStartTime;
    int iTotalRestoredItems;
    NSMutableArray *requestsQ;
    bool bForcePostEventsData;
    NSDate *requestStartTime;
    bool bReceivedResponse, bProcessStarted;
}
@property (nonatomic, assign) int iCurrState;
@property (nonatomic, assign) int iReturnState;
@property (nonatomic, retain) NSMutableArray *requestsQ;
@property (nonatomic, assign) bool bRequestInPending;
@property (nonatomic, assign) int iTotalRestoredItems;
@property (nonatomic, assign) double dMaxEventsCache;
@property (nonatomic, assign) double dEventsSendStartTime;
@property (nonatomic, assign) double dTimeIntervalForEventsSending;
@property (nonatomic, assign) bool bForcePostEventsData;
@property (nonatomic, retain) NSDate *requestStartTime;
@property (nonatomic, assign) bool bReceivedResponse;
@property (nonatomic, assign) bool bProcessStarted;
- (int)isHWIDReqInQ;
- (int)isUIDReqInQ;
- (void)StartTimer;
- (void)Start;
- (NSData *)base64DataFromString:(NSString *)string;
- (void)Run:(NSTimer *)timer;
- (void)addState:(int)state;
- (void)CreateDB;
- (void)InsertEvents:(NSArray *)events;
- (int)GetCount;
- (NSMutableArray *)SelectEvents:(int)count;
- (void)DeleteEvents:(int)count;
- (void)RemoveDisabledEvents;
@end
