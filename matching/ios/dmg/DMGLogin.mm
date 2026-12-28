#import "dmg.h"
#include <ifaddrs.h>
#include <net/if_dl.h>
#include <sys/socket.h>

@implementation DMGLogin

- (id)init
{
    self = [super init];
    return self;
}

- (void)connection:(NSURLConnection *)connection didReceiveData:(NSData *)data
{
    [goReceivedData appendData:data];
}

- (void)connection:(NSURLConnection *)connection didFailWithError:(NSError *)error
{
    MTX_PrintLog([NSString stringWithFormat:@"DMGLogin: Connection Fail -- %@", error]);
    [goReceivedData release];
    MTXDMG_LoginDone();
}

- (void)connectionDidFinishLoading:(NSURLConnection *)connection
{
    MTX_PrintLog([NSString stringWithFormat:@"DMGLogin: Done Connection: %@",
        [[NSString alloc] initWithData:goReceivedData encoding:NSUTF8StringEncoding]]);
    [connection release];
    [goReceivedData release];
    MTXDMG_LoginDone();
}

- (void)connection:(NSURLConnection *)connection didReceiveResponse:(NSURLResponse *)response
{
    MTX_PrintLog([NSString stringWithFormat:@"DMGLogin: Http Response Code: %d",
                                            [(NSHTTPURLResponse *)response statusCode]]);
    if ([(NSHTTPURLResponse *)response statusCode] == 200)
        [self saveLoginFlag];
    [goReceivedData setLength:0];
}

- (void)sendLoginRequest:(int)gameId
{
    if ([self loadLoginFlag]) {
        MTXDMG_LoginDone();
    } else {
        NSString *url = [NSString stringWithFormat:@"%@/j2play-rest/auth/login", [DMGController serverAddress]];
        NSString *body = [NSString stringWithFormat:
            @"socialid=%@&password=%@&networkname=apple&screenname=guest&gameid=%d&clienttype=iphone",
            [[UIDevice currentDevice] uniqueIdentifier], [self macAddress], gameId];
        MTX_PrintLog([NSString stringWithFormat:@"DMGLogin: URL: %@", url]);
        MTX_PrintLog([NSString stringWithFormat:@"DMGLogin: Post Data: %@", body]);
        NSMutableURLRequest *request = [NSMutableURLRequest requestWithURL:[NSURL URLWithString:url]
                                                              cachePolicy:NSURLRequestUseProtocolCachePolicy
                                                          timeoutInterval:120];
        [request setHTTPMethod:@"POST"];
        [request setHTTPBody:[body dataUsingEncoding:NSUTF8StringEncoding]];
        NSURLConnection *connection = [[NSURLConnection alloc] initWithRequest:request delegate:self
                                                              startImmediately:YES];
        if (connection)
            goReceivedData = [[NSMutableData data] retain];
    }
}

- (bool)loadLoginFlag
{
    NSFileManager *files = [NSFileManager defaultManager];
    NSString *path = [NSString stringWithFormat:@"%@/loggedIn", NSTemporaryDirectory()];
    NSData *data = [files contentsAtPath:path];
    return [[NSKeyedUnarchiver unarchiveObjectWithData:data] boolValue];
}

- (void)saveLoginFlag
{
    NSData *data = [NSKeyedArchiver archivedDataWithRootObject:[NSString stringWithFormat:@"%d", 1]];
    NSFileManager *files = [NSFileManager defaultManager];
    NSString *path = [NSString stringWithFormat:@"%@/loggedIn", NSTemporaryDirectory()];
    if (data && [data length]) {
        if ([files createFileAtPath:path contents:data attributes:nil])
            NSLog(@"DMG Login: Data Saved");
        else
            NSLog(@"DMG Login: Data Saving Error");
    }
}

- (NSString *)macAddress
{
    NSString *address = @"";
    struct ifaddrs *interfaces = NULL;
    if (getifaddrs(&interfaces) == 0) {
        for (struct ifaddrs *p = interfaces; p; p = p->ifa_next) {
            if (p->ifa_addr->sa_family == AF_LINK &&
                [[NSString stringWithUTF8String:p->ifa_name] isEqualToString:@"en0"]) {
                struct sockaddr_dl *link = (struct sockaddr_dl *)p->ifa_addr;
                if (link && link->sdl_alen == 6) {
                    unsigned char *mac = (unsigned char *)LLADDR(link);
                    address = [NSString stringWithFormat:@"%02X-%02X-%02X-%02X-%02X-%02X", mac[0], mac[1], mac[2],
                                                         mac[3], mac[4], mac[5]];
                    break;
                }
            }
        }
        freeifaddrs(interfaces);
    }
    return address;
}

@end
