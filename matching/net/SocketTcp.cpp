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

SocketTcp::SocketTcp()
{
    m_type = 1;
    m_socket = -1;
    m_client = false;
}

void SocketTcp::SetNonBlocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int SocketTcp::Close()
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

int SocketTcp::Poll()
{
    if (m_socket == -1)
        return -1;
    fd_set write, error;
    FD_ZERO(&write);
    FD_ZERO(&error);
    FD_SET(m_socket, &write);
    FD_SET(m_socket, &error);
    timeval time;
    time.tv_sec = 0;
    time.tv_usec = 0;
    if (select(m_socket + 1, &write, &write, &error, &time) == 0)
        return 0;
    if (FD_ISSET(m_socket, &error)) {
        Close();
        return -1;
    }
    if (FD_ISSET(m_socket, &write))
        return 1;
    return 0;
}

int SocketTcp::ConnectToHost(const char *host, u32 port)
{
    Close();
    m_client = true;
    hostent *entry = gethostbyname(host);
    if (!entry) {
        perror("");
        return -1;
    }
    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    memcpy(&address.sin_addr, entry->h_addr_list[0], entry->h_length);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("");
        return -1;
    }
    SetNonBlocking(fd);
    m_socket = fd;
    if (connect(fd, (sockaddr *)&address, sizeof address) < 0) {
        int error = errno;
        if (error != EWOULDBLOCK && error != EINPROGRESS) {
            perror("");
            m_socket = fd = -1;
        } else
            fd = 0;
    }
    return fd;
}

int SocketTcp::ConnectTo(char *address)
{
    char *port = strchr(address, ':');
    if (!port)
        return -1;
    *port++ = 0;
    return ConnectToHost(address, atoi(port));
}

SocketTcp::~SocketTcp()
{
    SocketTcp::Close();
}

int SocketTcp::Send(const void *data, int size)
{
    int n = send(m_socket, data, size, 0);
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

int SocketTcp::Recv(void *data, int size)
{
    if (size == 0)
        return 0;
    int n = recv(m_socket, data, size, 0);
    if (n >= 0)
        return n;
    if (n == -1 && errno == EWOULDBLOCK)
        return 0;
    Close();
    if (n != -1)
        return -1;
    perror("");
    return n;
}

int SocketTcp::Accept(SocketTcp *client)
{
    sockaddr address;
    socklen_t size = sizeof address;
    int fd = accept(m_socket, &address, &size);
    if (fd == -1) {
        if (errno == EWOULDBLOCK)
            return 0;
        perror("");
        return -1;
    }
    client->m_socket = fd;
    client->m_client = true;
    return 1;
}

int SocketTcp::Listen(u32 port)
{
    Close();
    m_client = false;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("");
        return -1;
    }
    int on = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on) == -1) {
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
    listen(fd, 5);
    m_socket = fd;
    return fd;
}

int SocketTcp::IsConnected()
{
    return m_socket != -1;
}

}
