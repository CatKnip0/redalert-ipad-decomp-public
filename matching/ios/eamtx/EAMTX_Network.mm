#import "eamtx.h"

extern EAMTX_Controller *mtxController;
void PRINT_LOG(NSString *message);
void NetworkHandler_CallBack(NSString *response, int length);
void NetworkHandler_ErrorCallBack(void);

NSMutableData *goReceivedData;
NSString *m_ReturnContentType;
NSURLConnection *theConnection;
NSString *m_LastRequestURL;

@implementation EAMTX_Network

@synthesize startingByteIdx;
@synthesize endingByteIdx;
@synthesize resumingDownload;
@synthesize noofAttempts;

- (void)connection:(NSURLConnection *)connection didReceiveData:(NSData *)data
{
    [goReceivedData appendData:data];
}

- (void)CancelRequest
{
    if (theConnection) {
        [theConnection cancel];
        if (theConnection && [theConnection retainCount])
            [theConnection release];
        if (goReceivedData && [goReceivedData retainCount])
            [goReceivedData release];
        theConnection = nil;
        goReceivedData = nil;
    }
}

- (void)connection:(NSURLConnection *)connection didReceiveResponse:(NSURLResponse *)response
{
    PRINT_LOG([NSString stringWithFormat:@"Response MIME Type: %@", [response MIMEType]]);
    mtxController.bReceivedResponse = YES;
    m_ReturnContentType = [response MIMEType];
    [goReceivedData setLength:0];
}

- (BOOL)NetworkingURLPostRequest:(NSString *)url :(NSString *)body
{
    NSString *escaped = [url stringByAddingPercentEscapesUsingEncoding:NSASCIIStringEncoding];
    PRINT_LOG([NSString stringWithFormat:@"Before Connection URL is: %@", escaped]);
    PRINT_LOG([NSString stringWithFormat:@"Posting Data: %@", body]);
    NSMutableURLRequest *request = [NSMutableURLRequest requestWithURL:[NSURL URLWithString:escaped]
                                                           cachePolicy:NSURLRequestUseProtocolCachePolicy
                                                       timeoutInterval:40];
    [request setValue:@"application/json" forHTTPHeaderField:@"Content-Type"];
    [request setHTTPMethod:@"POST"];
    [request setHTTPBody:[body dataUsingEncoding:NSUTF8StringEncoding]];
    mtxController.requestStartTime = [NSDate date];
    mtxController.bReceivedResponse = NO;
    theConnection = [[NSURLConnection alloc] initWithRequest:request delegate:self startImmediately:YES];
    if (theConnection) {
        goReceivedData = [[NSMutableData data] retain];
        return YES;
    }
    return NO;
}

- (BOOL)NetworkingURLRequest:(NSString *)url
{
    BOOL same = m_LastRequestURL && [m_LastRequestURL isEqual:url];
    if (!same) {
        if (m_LastRequestURL && [m_LastRequestURL retainCount]) {
            [m_LastRequestURL release];
            m_LastRequestURL = nil;
        }
        m_LastRequestURL = [[NSString stringWithString:url] retain];
    }
    NSString *escaped = [url stringByAddingPercentEscapesUsingEncoding:NSASCIIStringEncoding];
    PRINT_LOG([NSString stringWithFormat:@"Before Connection URL is: %@", url]);
    NSMutableURLRequest *request = [NSMutableURLRequest requestWithURL:[NSURL URLWithString:escaped]
                                                           cachePolicy:NSURLRequestUseProtocolCachePolicy
                                                       timeoutInterval:40];
    if (startingByteIdx > 0)
        [request setValue:[NSString stringWithFormat:@"bytes=%d-%d", startingByteIdx, endingByteIdx]
            forHTTPHeaderField:@"Range"];
    mtxController.requestStartTime = [NSDate date];
    mtxController.bReceivedResponse = NO;
    theConnection = [[NSURLConnection alloc] initWithRequest:request delegate:self startImmediately:YES];
    if (theConnection) {
        goReceivedData = [[NSMutableData data] retain];
        return YES;
    }
    return NO;
}

- (void)connectionDidFinishLoading:(NSURLConnection *)connection
{
    NSString *received = [[NSString alloc] initWithData:goReceivedData encoding:NSUTF8StringEncoding];
    NSString *response = [received stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    NetworkHandler_CallBack(response, [response length]);
    if (received && [received retainCount])
        [received release];
    if (theConnection && [theConnection retainCount])
        [theConnection release];
    if (goReceivedData && [goReceivedData retainCount])
        [goReceivedData release];
    theConnection = nil;
    goReceivedData = nil;
}

- (void)connection:(NSURLConnection *)connection didFailWithError:(NSError *)error
{
    NSLog(@"Warning!!!!!!Connection error. Please check network settings and server address.");
    noofAttempts = 0;
    mtxController.bReceivedResponse = YES;
    NetworkHandler_ErrorCallBack();
    if (theConnection && [theConnection retainCount])
        [theConnection release];
    if (goReceivedData && [goReceivedData retainCount])
        [goReceivedData release];
    theConnection = nil;
    goReceivedData = nil;
}

- (void)dealloc
{
    if (m_LastRequestURL && [m_LastRequestURL retainCount]) {
        [m_LastRequestURL release];
        m_LastRequestURL = nil;
    }
    [super dealloc];
}

@end
