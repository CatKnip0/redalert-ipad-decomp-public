#import <sqlite3.h>
#import "eamtx.h"

enum MTX_EventID { MTX_EVENT_NONE };

extern EAMTX_UserInfo *mtxUserInfo;
extern NSString *connectionType;
extern int eventsToPost;
extern bool bAppMinimized;

void PRINT_LOG(NSString *text);
bool AllowEvent(int type);
void MTX_CancelNetworkRequest();
NSString *MTX_GetNetworkConnectionType();
void LoadProductsData();
void PrepareAndQueueRequest();
int SendQueuedRequest(NSMutableDictionary *request);
void MTX_Events_Send(MTX_EventID event, void *data);

NSString *dbPath;
NSDate *appStartTime;
NSDate *lastEventsSentTime;
bool bDBCreated;

@implementation EAMTX_Controller

@synthesize iCurrState;
@synthesize iReturnState;
@synthesize requestsQ;
@synthesize bRequestInPending;
@synthesize iTotalRestoredItems;
@synthesize dMaxEventsCache;
@synthesize dEventsSendStartTime;
@synthesize dTimeIntervalForEventsSending;
@synthesize bForcePostEventsData;
@synthesize requestStartTime;
@synthesize bReceivedResponse;
@synthesize bProcessStarted;

- (int)isHWIDReqInQ
{
    if (requestsQ && [requestsQ count]) {
        for (int i = 0; i < [requestsQ count]; i++) {
            NSDictionary *request = [requestsQ objectAtIndex:i];
            if (request && [[request valueForKey:@"currState"] intValue] == 5)
                return 1;
        }
    }
    return 0;
}

- (int)isUIDReqInQ
{
    if (requestsQ && [requestsQ count]) {
        for (int i = 0; i < [requestsQ count]; i++) {
            NSDictionary *request = [requestsQ objectAtIndex:i];
            if (request && [[request valueForKey:@"currState"] intValue] == 3)
                return 1;
        }
    }
    return 0;
}

- (void)StartTimer
{
    [NSTimer scheduledTimerWithTimeInterval:0.04 target:self selector:@selector(Run:) userInfo:nil repeats:YES];
}

- (void)Start
{
    iCurrState = 0;
    iReturnState = 0;
    connectionType = MTX_GetNetworkConnectionType();
    bRequestInPending = NO;
    bReceivedResponse = YES;
    bDBCreated = NO;
    appStartTime = [NSDate date];
    [appStartTime retain];
    LoadProductsData();
    mtxUserInfo.m_ItemsLastUpdatedTime = nil;
    requestsQ = [[NSMutableArray alloc] init];
    bProcessStarted = NO;
    [self StartTimer];
}

- (NSData *)base64DataFromString:(NSString *)string
{
    unsigned long ixtext, lentext;
    unsigned char ch, inbuf[4], outbuf[3];
    short i, ixinbuf;
    BOOL flignore, flendtext = false;
    const char *tempcstring;
    NSMutableData *theData;

    if (string == nil)
        return [NSData data];
    ixtext = 0;
    tempcstring = [string UTF8String];
    lentext = [string length];
    PRINT_LOG([NSString stringWithFormat:@"Length: %u", lentext]);
    theData = [NSMutableData dataWithCapacity:lentext];
    [theData retain];
    ixinbuf = 0;
    while (true) {
        if (ixtext >= lentext)
            break;
        ch = tempcstring[ixtext++];
        flignore = false;
        unsigned char letter = ch - 'A';
        if (letter <= 'Z' - 'A')
            ch = letter;
        else if ((ch >= 'a') && (ch <= 'z'))
            ch = ch - 'a' + 26;
        else if ((ch >= '0') && (ch <= '9'))
            ch = ch - '0' + 52;
        else if (ch == '+')
            ch = 62;
        else if (ch == '=')
            flendtext = true;
        else if (ch == '/')
            ch = 63;
        else
            flignore = true;
        if (!flignore) {
            short ctcharsinbuf = 3;
            BOOL flbreak = false;
            if (flendtext) {
                if (ixinbuf == 0)
                    break;
                if ((ixinbuf == 1) || (ixinbuf == 2))
                    ctcharsinbuf = 1;
                else
                    ctcharsinbuf = 2;
                ixinbuf = 3;
                flbreak = true;
            }
            inbuf[ixinbuf++] = ch;
            if (ixinbuf == 4) {
                ixinbuf = 0;
                outbuf[0] = (inbuf[0] << 2) | ((inbuf[1] & 0x30) >> 4);
                outbuf[1] = ((inbuf[1] & 0x0F) << 4) | ((inbuf[2] & 0x3C) >> 2);
                outbuf[2] = ((inbuf[2] & 0x03) << 6) | (inbuf[3] & 0x3F);
                for (i = 0; i < ctcharsinbuf; i++)
                    [theData appendBytes:&outbuf[i] length:1];
            }
            if (flbreak)
                break;
        }
    }
    return theData;
}

- (void)Run:(NSTimer *)timer
{
    bProcessStarted = YES;
    if (!bRequestInPending) {
        if (bAppMinimized) {
            MTX_CancelNetworkRequest();
            return;
        }
        if ([requestsQ count]) {
            if (SendQueuedRequest([requestsQ objectAtIndex:0]))
                [requestsQ removeObjectAtIndex:0];
        } else if (!mtxUserInfo.m_bUserLoggingDisabled &&
                   (bForcePostEventsData ||
                    (dEventsSendStartTime > 0 && [appStartTime timeIntervalSinceNow] < -dEventsSendStartTime) ||
                    (dTimeIntervalForEventsSending != -1 && lastEventsSentTime &&
                     [lastEventsSentTime timeIntervalSinceNow] < -dTimeIntervalForEventsSending))) {
            if ([[mtxUserInfo m_TrackingData] count]) {
                [self InsertEvents:[[mtxUserInfo m_TrackingData] allValues]];
                [[mtxUserInfo m_TrackingData] removeAllObjects];
            }
            [self RemoveDisabledEvents];
            if (!bForcePostEventsData) {
                if (connectionType == @"W")
                    eventsToPost = 200;
                else if (connectionType == @"G")
                    eventsToPost = 200;
                else
                    eventsToPost = 100;
            }
            bForcePostEventsData = NO;
            dEventsSendStartTime = -1;
            if (lastEventsSentTime)
                [lastEventsSentTime release];
            lastEventsSentTime = [NSDate date];
            [lastEventsSentTime retain];
            if ([self GetCount] > 0)
                [self addState:1];
        }
    }
    switch (iCurrState) {
    case 0:
    case 2:
        if (!bReceivedResponse && [requestStartTime timeIntervalSinceNow] < -40) {
            bReceivedResponse = YES;
            MTX_Events_Send((MTX_EventID)34, NULL);
        }
        break;
    case 4:
        PRINT_LOG(@"Stopping");
        [timer invalidate];
        break;
    }
}

- (void)addState:(int)state
{
    iCurrState = state;
    switch (state) {
    case 1:
    case 3:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        if (![self isHWIDReqInQ] && (mtxUserInfo.m_iHWID == 0 || mtxUserInfo.m_iHWID == 9879)) {
            int previous = iCurrState;
            iCurrState = 5;
            PrepareAndQueueRequest();
            iCurrState = previous;
        }
        PrepareAndQueueRequest();
        break;
    }
}

- (void)CreateDB
{
    NSString *name;
    if (mtxUserInfo && mtxUserInfo.m_iAppSellId != (unsigned long)-1) {
        NSLog(@"Warning!!!!Creating DB: App Sell Id Set -- %d", mtxUserInfo.m_iAppSellId);
        name = [NSString stringWithFormat:@"/%d_%@", mtxUserInfo.m_iAppSellId, @"trackingdb.sqlite"];
    } else {
        NSLog(@"Warning!!!!Creating DB: App Sell Id is Not Set");
        name = [NSString stringWithFormat:@"/%@", @"trackingdb.sqlite"];
    }
    NSFileManager *manager = [NSFileManager defaultManager];
    NSString *directory = [NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES)
                              objectAtIndex:0];
    dbPath = [[directory stringByAppendingString:name] retain];
    PRINT_LOG([NSString stringWithFormat:@"Checking DB file exists at path: %@", dbPath]);
    if ([manager fileExistsAtPath:dbPath]) {
        if ([[manager contentsAtPath:dbPath] length])
            return;
        PRINT_LOG(@"DB File Exists ut contents are exmpty");
        [manager removeItemAtPath:dbPath error:NULL];
    }
    PRINT_LOG([NSString stringWithFormat:@"DB File Not exists at path: %@", dbPath]);
    NSString *source = [[[NSBundle mainBundle] resourcePath]
        stringByAppendingPathComponent:[NSString stringWithFormat:@"/%@", @"trackingdb.sqlite"]];
    PRINT_LOG([NSString stringWithFormat:@"Testing DB Path: %@ File Path: %@", dbPath, source]);
    PRINT_LOG([NSString stringWithFormat:@"DB File Copying From: %@ to: %@", source, dbPath]);
    NSError *error;
    if (![manager copyItemAtPath:source toPath:dbPath error:&error]) {
        NSLog(@"Error!!!!! Not able to create tracking dabase -- %@", error);
        [manager removeItemAtPath:dbPath error:NULL];
    }
}

- (void)InsertEvents:(NSArray *)events
{
    sqlite3 *database;
    sqlite3_stmt *statement;

    if (!bDBCreated) {
        bDBCreated = true;
        [self CreateDB];
    }
    int stored = [self GetCount];
    PRINT_LOG([NSString stringWithFormat:@"Events in DB Store: %d", stored]);
    if (stored >= 10000 || (events && ![events count]))
        return;
    {
        if (sqlite3_open([dbPath UTF8String], &database) == SQLITE_OK) {
            if (sqlite3_prepare(database, "insert into trackingdb (session, eventType, step, priority, eventKeyType01, eventValue01, eventKeyType02, eventValue02, timestamp) values (?, ?, ?, ?, ?, ?, ?, ?, ?)", -1, &statement, NULL) != SQLITE_OK)
                PRINT_LOG([NSString stringWithFormat:@"Failed to create insert statement '%s'", sqlite3_errmsg(database)]);
            int lastRow = -1;
            for (int i = 0; i < [events count]; i++) {
                NSDictionary *event = [events objectAtIndex:i];
                if (AllowEvent([[event valueForKey:@"eventType"] intValue])) {
                    sqlite3_bind_text(statement, 1, [[event valueForKey:@"session"] UTF8String], -1, SQLITE_TRANSIENT);
                    sqlite3_bind_int(statement, 2, [[event valueForKey:@"eventType"] intValue]);
                    sqlite3_bind_int(statement, 3, [[event valueForKey:@"step"] intValue]);
                    sqlite3_bind_int(statement, 4, [[event valueForKey:@"priority"] intValue]);
                    sqlite3_bind_int(statement, 5, [[event valueForKey:@"eventKeyType01"] intValue]);
                    sqlite3_bind_text(statement, 6, [[event valueForKey:@"eventValue01"] UTF8String], -1, SQLITE_TRANSIENT);
                    sqlite3_bind_int(statement, 7, [[event valueForKey:@"eventKeyType02"] intValue]);
                    sqlite3_bind_text(statement, 8, [[event valueForKey:@"eventValue02"] UTF8String], -1, SQLITE_TRANSIENT);
                    sqlite3_bind_text(statement, 9, [[event valueForKey:@"timestamp"] UTF8String], -1, SQLITE_TRANSIENT);
                    if (sqlite3_step(statement) != SQLITE_DONE)
                        PRINT_LOG([NSString stringWithFormat:@"Error while inserting data '%s'", sqlite3_errmsg(database)]);
                    else
                        lastRow = sqlite3_last_insert_rowid(database);
                    sqlite3_reset(statement);
                    if (lastRow > 10000)
                        break;
                }
            }
            PRINT_LOG([NSString stringWithFormat:@"Last ROW Inserted at '%d'", lastRow]);
        } else
            PRINT_LOG([NSString stringWithFormat:@"Error while opening Database: '%s'", sqlite3_errmsg(database)]);
        sqlite3_close(database);
    }
}

- (int)GetCount
{
    sqlite3 *database;
    sqlite3_stmt *statement;
    int count;

    if (!bDBCreated) {
        bDBCreated = true;
        [self CreateDB];
    }
    if (sqlite3_open([dbPath UTF8String], &database) == SQLITE_OK) {
        if (sqlite3_prepare_v2(database, "select count(*) from trackingdb", -1, &statement, NULL) == SQLITE_OK) {
            if (sqlite3_step(statement) == SQLITE_ROW)
                count = sqlite3_column_int(statement, 0);
            else
                count = 0;
        } else
            count = 0;
        sqlite3_finalize(statement);
    } else {
        PRINT_LOG([NSString stringWithFormat:@"Error while opening Database: '%s'", sqlite3_errmsg(database)]);
        count = 0;
    }
    sqlite3_close(database);
    return count;
}

- (NSMutableArray *)SelectEvents:(int)count
{
    sqlite3 *database;
    sqlite3_stmt *statement;

    if (!bDBCreated) {
        bDBCreated = true;
        [self CreateDB];
    }
    PRINT_LOG([NSString stringWithFormat:@"Selecting Events Count '%d'", count]);
    NSMutableArray *events = [[NSMutableArray alloc] init];
    if (sqlite3_open([dbPath UTF8String], &database) == SQLITE_OK) {
        if (sqlite3_prepare_v2(database, "select * from trackingdb order by priority asc, session asc, step asc, rowid asc limit ?", -1, &statement, NULL) == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, count);
            while (sqlite3_step(statement) == SQLITE_ROW) {
                NSMutableDictionary *event = [[NSMutableDictionary alloc] init];
                [event setObject:[NSString stringWithUTF8String:(const char *)sqlite3_column_text(statement, 0)] forKey:@"session"];
                [event setObject:[NSString stringWithFormat:@"%d", sqlite3_column_int(statement, 1)] forKey:@"eventType"];
                [event setObject:[NSString stringWithFormat:@"%d", sqlite3_column_int(statement, 2)] forKey:@"step"];
                [event setObject:[NSString stringWithFormat:@"%d", sqlite3_column_int(statement, 4)] forKey:@"eventKeyType01"];
                [event setObject:[NSString stringWithUTF8String:(const char *)sqlite3_column_text(statement, 5)] forKey:@"eventValue01"];
                [event setObject:[NSString stringWithFormat:@"%d", sqlite3_column_int(statement, 6)] forKey:@"eventKeyType02"];
                [event setObject:[NSString stringWithUTF8String:(const char *)sqlite3_column_text(statement, 7)] forKey:@"eventValue02"];
                [event setObject:[NSString stringWithUTF8String:(const char *)sqlite3_column_text(statement, 8)] forKey:@"timestamp"];
                if (AllowEvent([[event valueForKey:@"eventType"] intValue]))
                    [events addObject:event];
                [event release];
            }
        }
        sqlite3_finalize(statement);
    } else
        PRINT_LOG([NSString stringWithFormat:@"Error while opening Database: '%s'", sqlite3_errmsg(database)]);
    sqlite3_close(database);
    if (events)
        PRINT_LOG([NSString stringWithFormat:@"Selected Events Count '%d'", [events count]]);
    return events;
}

- (void)DeleteEvents:(int)count
{
    sqlite3 *database;
    sqlite3_stmt *statement;

    if (!bDBCreated) {
        bDBCreated = true;
        [self CreateDB];
    }
    if (sqlite3_open([dbPath UTF8String], &database) == SQLITE_OK) {
        if (sqlite3_prepare_v2(database, "delete from trackingdb where rowid in ( select rowid from trackingdb order by priority desc, session desc, step desc, rowid desc limit ?)", -1, &statement, NULL) == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, count);
            if (sqlite3_step(statement) != SQLITE_DONE)
                PRINT_LOG([NSString stringWithFormat:@"Error while deleting data '%s'", sqlite3_errmsg(database)]);
            else
                PRINT_LOG([NSString stringWithFormat:@"'%d' events deleted", sqlite3_changes(database)]);
        }
        sqlite3_reset(statement);
    } else
        PRINT_LOG([NSString stringWithFormat:@"Error while opening Database: '%s'", sqlite3_errmsg(database)]);
    sqlite3_close(database);
}

- (void)RemoveDisabledEvents
{
    sqlite3 *database;
    sqlite3_stmt *statement;

    if (!bDBCreated)
        return;
    NSMutableSet *disabled = [[NSMutableSet alloc] init];
    if (sqlite3_open([dbPath UTF8String], &database) == SQLITE_OK) {
        if (sqlite3_prepare_v2(database, "select * from trackingdb order by priority asc, session asc, step asc, rowid asc limit ?", -1, &statement, NULL) == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, 1000);
            while (sqlite3_step(statement) == SQLITE_ROW) {
                NSNumber *type = [NSNumber numberWithInt:sqlite3_column_int(statement, 1)];
                if (!AllowEvent([type intValue]))
                    [disabled addObject:type];
            }
        }
        sqlite3_finalize(statement);
        if ([disabled count]) {
            PRINT_LOG([NSString stringWithFormat:@"Removing %d Disabled Events", [disabled count]]);
            for (NSNumber *type in disabled) {
                if (sqlite3_prepare_v2(database, "delete from trackingdb where eventType=?", -1, &statement, NULL) == SQLITE_OK) {
                    sqlite3_bind_int(statement, 1, [type intValue]);
                    if (sqlite3_step(statement) != SQLITE_DONE) {
                        PRINT_LOG(@"Remove Disabled Events : Unable to execute statement.");
                        break;
                    }
                } else {
                    PRINT_LOG(@"Remove Disabled Events : Unable to prepare statement.");
                    break;
                }
            }
        }
    } else
        PRINT_LOG([NSString stringWithFormat:@"Error while opening Database: '%s'", sqlite3_errmsg(database)]);
    sqlite3_close(database);
    [disabled release];
}

- (void)dealloc
{
    [requestStartTime release];
    [requestsQ release];
    [dbPath release];
    [super dealloc];
}

@end
