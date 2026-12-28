#include "gapi.h"
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

namespace GAPI {

SocketBt::SocketBt()
{
}

SocketBt *SocketBt::Create(int buffer_size)
{
    return new SocketBt_iphone(buffer_size);
}

}
