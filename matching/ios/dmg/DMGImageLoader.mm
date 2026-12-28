#import "dmg.h"

@implementation DMGImageLoader

@synthesize imgLoadingFinished;

- (void)connection:(NSURLConnection *)connection didFailWithError:(NSError *)error
{
    if ([fileName isEqual:prevFileName]) {
        if (noOfAttempts > 5)
            [cachedImagesList removeObjectForKey:fileName];
        noOfAttempts++;
    } else {
        noOfAttempts = 0;
    }
    requestStarted = NO;
    [loadedData release];
    [connection release];
}

- (void)connection:(NSURLConnection *)connection didReceiveResponse:(NSURLResponse *)response
{
    [loadedData setLength:0];
}

- (void)connection:(NSURLConnection *)connection didReceiveData:(NSData *)data
{
    [loadedData appendData:data];
}

- (bool)downloadImage
{
    NSString *escaped = [imgURL stringByAddingPercentEscapesUsingEncoding:NSASCIIStringEncoding];
    NSMutableURLRequest *request = [NSMutableURLRequest requestWithURL:[NSURL URLWithString:escaped]
                                                          cachePolicy:NSURLRequestUseProtocolCachePolicy
                                                      timeoutInterval:120];
    requestStarted = YES;
    NSURLConnection *connection = [[NSURLConnection alloc] initWithRequest:request delegate:self startImmediately:YES];
    if (connection) {
        loadedData = [[NSMutableData data] retain];
        return true;
    }
    return false;
}

- (void)Run:(NSTimer *)timer
{
    if (!requestStarted) {
        if (cachedImagesList && [[cachedImagesList allKeys] count]) {
            prevFileName = fileName;
            fileName = [[cachedImagesList allKeys] objectAtIndex:0];
            imgURL = [cachedImagesList valueForKey:fileName];
            [self downloadImage];
        } else {
            imgLoadingFinished = YES;
        }
    }
    if (exitLoader) {
        [timer invalidate];
        [cacheTimer release];
        cacheTimer = nil;
    }
}

- (void)addImage:(NSString *)url :(NSString *)name
{
    if (!cachedImagesList) {
        cachedImagesList = [[NSMutableDictionary alloc] init];
        cacheTimer = [NSTimer scheduledTimerWithTimeInterval:0.05 target:self selector:@selector(Run:) userInfo:nil
                                                     repeats:YES];
        [cacheTimer retain];
    }
    imgLoadingFinished = NO;
    [cachedImagesList setValue:url forKey:name];
}

- (void)connectionDidFinishLoading:(NSURLConnection *)connection
{
    NSFileManager *files = [NSFileManager defaultManager];
    NSString *path = [NSString stringWithFormat:@"%@images/%@", NSTemporaryDirectory(), fileName];
    if (loadedData && [loadedData length]) {
        if ([files createDirectoryAtPath:[NSString stringWithFormat:@"%@images", NSTemporaryDirectory()]
                              attributes:nil])
            MTX_PrintLog(@"DMG: Images Directory created");
        if ([files createFileAtPath:path contents:loadedData attributes:nil])
            MTX_PrintLog(@"DMG: File Saved");
    }
    [loadedData release];
    [connection release];
    [cachedImagesList removeObjectForKey:fileName];
    requestStarted = NO;
}

- (void)dealloc
{
    exitLoader = YES;
    [cachedImagesList release];
    [super dealloc];
}

@end
