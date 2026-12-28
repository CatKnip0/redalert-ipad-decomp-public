// GameKit's peer picker and session report to this object, which passes it all on to the Bluetooth socket.
#import <Foundation/Foundation.h>
#import <GameKit/GameKit.h>
#include "gapi.h"

struct BtSocketFields {                 // the members of SocketBt_iphone used here
    char pad[0x10];
    GKSession *session;                 // 0x10
    s32 unused;
    GAPI::CircularMessageBuffer *receive;   // 0x18
    id lock;                            // 0x1c
};

#define FIELDS ((BtSocketFields *)_socket)

@interface SocketBtDelegate : NSObject <GKPeerPickerControllerDelegate, GKSessionDelegate> {
    GAPI::SocketBt_iphone *_socket;
    GKPeerPickerController *_picker;
}
- (void)initDelegate:(GAPI::SocketBt_iphone *)socket;
- (GKPeerPickerController *)getPeerPicker;
- (void)setPicker:(GKPeerPickerController *)picker;
- (void)dismissPeerPicker;
@end

@implementation SocketBtDelegate

- (void)initDelegate:(GAPI::SocketBt_iphone *)socket
{
    _socket = socket;
    _picker = 0;
}

- (GKPeerPickerController *)getPeerPicker
{
    return _picker;
}

- (void)setPicker:(GKPeerPickerController *)picker
{
    _picker = picker;
}

- (GKSession *)peerPickerController:(GKPeerPickerController *)picker sessionForConnectionType:(GKPeerPickerConnectionType)type
{
    return FIELDS->session;
}

- (void)session:(GKSession *)session peer:(NSString *)peer didChangeState:(GKPeerConnectionState)state
{
    if (state == GKPeerStateDisconnected)
        _socket->SetState(2);
}

- (void)peerPickerController:(GKPeerPickerController *)picker didConnectPeer:(NSString *)peer toSession:(GKSession *)session
{
    _socket->SetState(0);
    [picker dismiss];
    [picker setDelegate:0];
    [picker release];
}

- (void)peerPickerControllerDidCancel:(GKPeerPickerController *)picker
{
    [picker setDelegate:0];
    [picker release];
    _socket->SetState(2);
}

- (void)dismissPeerPicker
{
    if (_picker) {
        [_picker dismiss];
        [self peerPickerControllerDidCancel:_picker];
    }
    _socket->SetState(2);
    _picker = 0;
}

- (void)receiveData:(NSData *)data fromPeer:(NSString *)peer inSession:(GKSession *)session context:(void *)context
{
    @synchronized(FIELDS->lock) {
        if ((int)[data length] > 0)
            FIELDS->receive->WriteData([data bytes], [data length]);
    }
}

@end
