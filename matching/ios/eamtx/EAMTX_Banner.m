#import "eamtx.h"

@implementation EAMTX_Banner

@synthesize m_iBannerId;
@synthesize m_Title;
@synthesize m_URL;
@synthesize m_ImgData;
@synthesize m_Type;

- (void)dealloc
{
    [m_Title release];
    [m_URL release];
    [m_ImgData release];
    [m_Type release];
    [super dealloc];
}

- (void)encodeWithCoder:(NSCoder *)coder
{
    [coder encodeObject:[NSString stringWithFormat:@"%d", self.m_iBannerId] forKey:@"m_iBannerId"];
    [coder encodeObject:self.m_Title forKey:@"m_Title"];
    [coder encodeObject:self.m_URL forKey:@"m_URL"];
    [coder encodeObject:self.m_ImgData forKey:@"m_ImgData"];
    [coder encodeObject:self.m_Type forKey:@"m_Type"];
}

- (id)initWithCoder:(NSCoder *)coder
{
    if ((self = [super init])) {
        self.m_iBannerId = [[coder decodeObjectForKey:@"m_iBannerId"] intValue];
        self.m_Title = [coder decodeObjectForKey:@"m_Title"];
        self.m_URL = [coder decodeObjectForKey:@"m_URL"];
        self.m_ImgData = [coder decodeObjectForKey:@"m_ImgData"];
        self.m_Type = [coder decodeObjectForKey:@"m_Type"];
    }
    return self;
}

@end
