// The Bluetooth socket: a GameKit session found with the peer picker; received bytes wait in a ring buffer.
#import <Foundation/Foundation.h>
#import <GameKit/GameKit.h>
#include <string.h>
#include "gapi.h"

@interface SocketBtDelegate : NSObject <GKPeerPickerControllerDelegate, GKSessionDelegate>
- (void)initDelegate:(GAPI::SocketBt_iphone *)socket;
- (void)setPicker:(GKPeerPickerController *)picker;
- (void)dismissPeerPicker;
@end

namespace GAPI {

void SocketBt_iphone::DismissPicker()
{
    [(SocketBtDelegate *)m_delegate dismissPeerPicker];
}

int SocketBt_iphone::Close()
{
    GKSession *session = (GKSession *)m_session;
    if (session) {
        [session setDisconnectTimeout:5.0];
        [session disconnectFromAllPeers];
        [session setAvailable:NO];
        [session setDataReceiveHandler:nil withContext:nil];
        [session setDelegate:nil];
        [session release];
        m_session = 0;
    }
    return 1;
}

void SocketBt_iphone::SetState(int state)
{
    @synchronized((id)m_lock) {
        m_state = state;
    }
}

int SocketBt_iphone::IsConnected()
{
    int connected;
    @synchronized((id)m_lock) {
        connected = m_state == 0;
    }
    return connected;
}

int SocketBt_iphone::PollConnect()
{
    int result;
    @synchronized((id)m_lock) {
        if (m_state == 0)
            result = 1;
        else if (m_state == 2)
            result = -1;
        else
            result = 0;
    }
    return result;
}

int SocketBt_iphone::Recv(void *data, int size)
{
    if (!IsConnected())
        return -1;
    int received;
    @synchronized((id)m_receiveLock) {
        void *bytes;
        u16 length;
        m_receive->ReadData(&bytes, &length, 1);
        received = 0;
        if (length) {
            received = size >= length ? length : size;
            memcpy(data, bytes, received);
            m_receive->SkipData(received);
        }
    }
    return received;
}

int SocketBt_iphone::Connect(const char *id, const char *name)
{
    GKSession *session = (GKSession *)m_session;
    SocketBtDelegate *delegate = (SocketBtDelegate *)m_delegate;
    NSString *sessionId = id ? [NSString stringWithUTF8String:id] : nil;
    NSString *displayName = name ? [NSString stringWithUTF8String:name] : nil;
    if (!session)
        session = [GKSession alloc];
    if (!delegate) {
        delegate = [SocketBtDelegate alloc];
        [delegate initDelegate:this];
    }
    SetState(1);
    if (m_receive)
        m_receive->Reset();
    if (![session initWithSessionID:sessionId displayName:displayName sessionMode:GKSessionModePeer])
        return -1;
    [session setDelegate:delegate];
    [session setDataReceiveHandler:delegate withContext:nil];
    [session setDisconnectTimeout:1.0];
    m_session = session;
    m_delegate = delegate;
    @try {
        GKPeerPickerController *picker = [[GKPeerPickerController alloc] init];
        [picker setDelegate:delegate];
        [picker setConnectionTypesMask:GKPeerPickerConnectionTypeNearby];
        [(SocketBtDelegate *)m_delegate setPicker:picker];
        [picker show];
    }
    @catch (NSException *exception) {
        NSLog(@"SocketBt_iphone: Caught %@: %@", [exception name], [exception reason]);
        return -1;
    }
    return 1;
}

SocketBt_iphone::~SocketBt_iphone()
{
    [(NSObject *)m_lock dealloc];
    [(NSObject *)m_receiveLock dealloc];
    if (m_session)
        [(GKSession *)m_session dealloc];
    if (m_delegate)
        [(SocketBtDelegate *)m_delegate dealloc];
    if (m_receive) {
        delete m_receive;
        m_receive = 0;
    }
}

int SocketBt_iphone::Send(const void *data, int size)
{
    if (!IsConnected())
        return -1;
    GKSession *session = (GKSession *)m_session;
    NSData *packet = [[NSData alloc] initWithBytes:data length:size];
    NSError *error;
    BOOL sent = [session sendDataToAllPeers:packet withDataMode:GKSendDataReliable error:&error];
    [packet dealloc];
    if (!sent)
        return -1;
    return size;
}

SocketBt_iphone::SocketBt_iphone(int buffer_size)
{
    m_lock = [NSObject alloc];
    id receiveLock = [NSObject alloc];
    m_session = 0;
    m_delegate = 0;
    m_receiveLock = receiveLock;
    SetState(2);
    m_receive = 0;
    if (buffer_size > 0)
        m_receive = new CircularMessageBuffer(buffer_size);
}

}
