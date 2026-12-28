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

SocketUdp::SocketUdp()
{
    m_type = 2;
    m_socket = -1;
    m_client = false;
}

void SocketUdp::SetNonBlocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int SocketUdp::Close()
{
    int fd = m_socket;
    if (fd != -1) {
        m_socket = -1;
        if (m_client) {
            if (shutdown(fd, SHUT_RDWR) == -1) {
                perror("");
                return -1;
            }
        } else if (close(fd) == -1) {
            perror("");
            return -1;
        }
    }
    return 0;
}

SocketUdp::~SocketUdp()
{
    SocketUdp::Close();
}

int SocketUdp::Send(const void *data, int size)
{
    int n = sendto(m_socket, data, size, 0, (sockaddr *)&m_to, sizeof m_to);
    if (n > 0)
        return n;
    if (n == -1) {
        if (errno == EWOULDBLOCK)
            return 0;
    } else {
        Close();
        return -1;
    }
    Close();
    perror("");
    return n;
}

int SocketUdp::Recv(void *data, int size)
{
    m_from_size = sizeof m_from;
    int n = recvfrom(m_socket, data, size, 0, (sockaddr *)&m_from, &m_from_size);
    if (n > 0)
        return n;
    if (n == -1) {
        if (errno == EWOULDBLOCK)
            return 0;
    } else {
        Close();
        return -1;
    }
    Close();
    perror("");
    return n;
}

int SocketUdp::InitBroadcastSocket(u32 port)
{
    Close();
    m_client = false;
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd == -1) {
        perror("");
        return -1;
    }
    int on = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on) == -1) {
        perror("");
        return -1;
    }
    on = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &on, sizeof on) == -1) {
        perror("");
        return -1;
    }
    sockaddr_in address;
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);
    if (bind(fd, (sockaddr *)&address, sizeof address) == -1) {
        perror("");
        return -1;
    }
    SetNonBlocking(fd);
    m_socket = fd;
    m_port = port;
    memset(&m_to, 0, sizeof m_to);
    m_to.sin_family = AF_INET;
    m_to.sin_addr.s_addr = INADDR_BROADCAST;
    m_to.sin_port = htons(port);
    return m_socket;
}

int SocketUdp::IsConnected()
{
    return m_socket != -1;
}

}
