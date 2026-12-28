#import "eamtx.h"

@implementation EAMTX_Ticker

@synthesize m_iTickerId;
@synthesize m_Title;
@synthesize m_URL;
@synthesize m_Message;
@synthesize m_Type;

- (void)dealloc
{
    [m_Title release];
    [m_URL release];
    [m_Message release];
    [m_Type release];
    [super dealloc];
}

- (void)encodeWithCoder:(NSCoder *)coder
{
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_iTickerId] forKey:@"tickerId"];
    [coder encodeObject:self.m_Title forKey:@"title"];
    [coder encodeObject:self.m_URL forKey:@"url"];
    [coder encodeObject:self.m_Message forKey:@"message"];
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_Type] forKey:@"type"];
}

- (id)initWithCoder:(NSCoder *)coder
{
    if ((self = [super init])) {
        self.m_iTickerId = [[coder decodeObjectForKey:@"tickerId"] intValue];
        self.m_Title = [coder decodeObjectForKey:@"title"];
        self.m_URL = [coder decodeObjectForKey:@"url"];
        self.m_Message = [coder decodeObjectForKey:@"message"];
        self.m_Type = [coder decodeObjectForKey:@"type"];
    }
    return self;
}

@end
