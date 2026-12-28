// The view the game draws in: an OpenGL ES 1 layer, touches and the accelerometer. Part of the engine library.
#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import <OpenGLES/EAGL.h>
#import <OpenGLES/EAGLDrawable.h>
#import <OpenGLES/ES1/gl.h>
#import <OpenGLES/ES1/glext.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif
    int GetOrient();
    void OnEvent(int x, int y, int type, int value);
    void SetJoystickValues(int x, int y, int z);
#ifdef __cplusplus
}
#endif
id g_EAGLView = nil;

@interface EAGLView : UIView <UIAccelerometerDelegate> {
    GLint backingWidth, backingHeight;      // 0x20
    EAGLContext *context;                   // 0x28
    GLuint viewRenderbuffer, viewFramebuffer, depthRenderbuffer;
}
@property(nonatomic, retain) EAGLContext *context;
- (BOOL)createFramebuffer;
- (void)destroyFramebuffer;
@end

#ifdef __cplusplus
extern "C"
#endif
void UpdateScreen()
{
    if (g_EAGLView)
        [g_EAGLView drawView];
}

@implementation EAGLView

@synthesize context;

+ (Class)layerClass
{
    return [CAEAGLLayer class];
}

- (id)initWithFrame:(CGRect)frame
{
    if ((self = [super initWithFrame:frame])) {
        char path[512];
        g_EAGLView = self;
        NSString *resources = [[NSBundle mainBundle] resourcePath];
        NSString *home = [resources stringByDeletingLastPathComponent];
        [resources getCString:path];
        int n = strlen(path);
        path[n] = '/';
        path[n + 1] = 0;
        setenv("FUSEAPPPATH", path, 1);
        [[home stringByAppendingString:@"/Documents/"] getCString:path];
        setenv("FUSEAPP_SAVEPATH", path, 1);
        [[UIAccelerometer sharedAccelerometer] setUpdateInterval:1.0 / 30.0];
        [[UIAccelerometer sharedAccelerometer] setDelegate:self];
        CAEAGLLayer *layer = (CAEAGLLayer *)self.layer;
        layer.opaque = YES;
        layer.drawableProperties = [NSDictionary dictionaryWithObjectsAndKeys:[NSNumber numberWithBool:NO], kEAGLDrawablePropertyRetainedBacking,
                                    kEAGLColorFormatRGB565, kEAGLDrawablePropertyColorFormat, nil];
        context = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES1];
        if (!context || ![EAGLContext setCurrentContext:context] || ![self createFramebuffer]) {
            [self release];
            return nil;
        }
        [self setMultipleTouchEnabled:YES];
    }
    return self;
}

- (void)drawView
{
    glBindRenderbufferOES(GL_RENDERBUFFER_OES, viewRenderbuffer);
    [context presentRenderbuffer:GL_RENDERBUFFER_OES];
}

- (void)layoutSubviews
{
    [EAGLContext setCurrentContext:context];
    [self destroyFramebuffer];
    [self createFramebuffer];
}

- (BOOL)createFramebuffer
{
    glGenFramebuffersOES(1, &viewFramebuffer);
    glGenRenderbuffersOES(1, &viewRenderbuffer);
    glBindFramebufferOES(GL_FRAMEBUFFER_OES, viewFramebuffer);
    glBindRenderbufferOES(GL_RENDERBUFFER_OES, viewRenderbuffer);
    [context renderbufferStorage:GL_RENDERBUFFER_OES fromDrawable:(CAEAGLLayer *)self.layer];
    glFramebufferRenderbufferOES(GL_FRAMEBUFFER_OES, GL_COLOR_ATTACHMENT0_OES, GL_RENDERBUFFER_OES, viewRenderbuffer);
    glGetRenderbufferParameterivOES(GL_RENDERBUFFER_OES, GL_RENDERBUFFER_WIDTH_OES, &backingWidth);
    glGetRenderbufferParameterivOES(GL_RENDERBUFFER_OES, GL_RENDERBUFFER_HEIGHT_OES, &backingHeight);
    glGenRenderbuffersOES(1, &depthRenderbuffer);
    glBindRenderbufferOES(GL_RENDERBUFFER_OES, depthRenderbuffer);
    glRenderbufferStorageOES(GL_RENDERBUFFER_OES, GL_DEPTH_COMPONENT16_OES, backingWidth, backingHeight);
    glFramebufferRenderbufferOES(GL_FRAMEBUFFER_OES, GL_DEPTH_ATTACHMENT_OES, GL_RENDERBUFFER_OES, depthRenderbuffer);
    if (glCheckFramebufferStatusOES(GL_FRAMEBUFFER_OES) != GL_FRAMEBUFFER_COMPLETE_OES) {
        NSLog(@"failed to make complete framebuffer object %x", glCheckFramebufferStatusOES(GL_FRAMEBUFFER_OES));
        return NO;
    }
    glViewport(0, 0, backingWidth, backingHeight);
    glClearColorx(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    return YES;
}

- (void)destroyFramebuffer
{
    glDeleteFramebuffersOES(1, &viewFramebuffer);
    viewFramebuffer = 0;
    glDeleteRenderbuffersOES(1, &viewRenderbuffer);
    viewRenderbuffer = 0;
    if (depthRenderbuffer) {
        glDeleteRenderbuffersOES(1, &depthRenderbuffer);
        depthRenderbuffer = 0;
    }
}

- (void)touchesBegan:(NSSet *)touches withEvent:(UIEvent *)event
{
    for (UITouch *touch in touches) {
        CGPoint p = [touch locationInView:self];
        if (GetOrient() == 8)
            OnEvent((int)(480.0f - p.y), (int)p.x, 1, (int)touch << 16 | 1);
        else if (GetOrient() == 2)
            OnEvent((int)p.y, (int)(320.0f - p.x), 1, (int)touch << 16 | 1);
        else
            OnEvent((int)p.x, (int)p.y, 1, (int)touch << 16 | 1);
    }
}

- (void)touchesMoved:(NSSet *)touches withEvent:(UIEvent *)event
{
    for (UITouch *touch in touches) {
        CGPoint p = [touch locationInView:self];
        if (GetOrient() == 8)
            OnEvent((int)(480.0f - p.y), (int)p.x, 1, (int)touch << 16 | 2);
        else if (GetOrient() == 2)
            OnEvent((int)p.y, (int)(320.0f - p.x), 1, (int)touch << 16 | 2);
        else
            OnEvent((int)p.x, (int)p.y, 1, (int)touch << 16 | 2);
    }
}

- (void)touchesEnded:(NSSet *)touches withEvent:(UIEvent *)event
{
    for (UITouch *touch in touches) {
        CGPoint p = [touch locationInView:self];
        if (GetOrient() == 8)
            OnEvent((int)(480.0f - p.y), (int)p.x, 1, (int)touch << 16);
        if (GetOrient() == 2)
            OnEvent((int)p.y, (int)(320.0f - p.x), 1, (int)touch << 16);
        else
            OnEvent((int)p.x, (int)p.y, 1, (int)touch << 16);
    }
}

- (void)dealloc
{
    if ([EAGLContext currentContext] == context)
        [EAGLContext setCurrentContext:nil];
    [context release];
    [super dealloc];
}

- (void)accelerometer:(UIAccelerometer *)accelerometer didAccelerate:(UIAcceleration *)a
{
    double x = a.x, y = a.y, z = a.z;
    SetJoystickValues((int)(x * 32768.0), (int)(y * 32768.0), (int)(z * 32768.0));
}

@end
