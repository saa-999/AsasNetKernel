#ifndef ASAS_PLATFORM_H
#define ASAS_PLATFORM_H


#if defined (__linux__) || defined (__gnu_linux__)
#include <sys/epoll.h>
#define ASAS_POLLIN   EPOLLIN
#define ASAS_POLLOUT  EPOLLOUT
#define ASAS_POLLERR  EPOLLERR
#define ASAS_POLLHUP  EPOLLHUP
#define ASAS_POLLRDHUP EPOLLRDHUP
#define ASAS_POLLET   EPOLLET
#define ASAS_POLLONESHOT EPOLLONESHOT
#define ASAS_CTL_ADD  EPOLL_CTL_ADD
#define ASAS_CTL_DEL  EPOLL_CTL_DEL
#define ASAS_CTL_MOD  EPOLL_CTL_MOD

#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__)
#include <sys/event.h>
#define ASAS_CTL_ADD EV_ADD
#define ASAS_CTL_DEL EV_DELETE
#define ASAS_CTL_MOD EV_ADD
#define ASAS_POLLIN 0x0001
#define ASAS_POLLOUT 0x0004
#define ASAS_POLLERR 0x0008
#define ASAS_POLLHUP 0x0010
#define ASAS_POLLET  0x80000000

#elif defined (_WIN32) || defined (_WIN64)
#include "event/model/wepoll/wepoll.h"
#define ASAS_POLLIN   EPOLLIN
#define ASAS_POLLOUT  EPOLLOUT
#define ASAS_POLLERR  EPOLLERR
#define ASAS_POLLHUP  EPOLLHUP
#define ASAS_POLLRDHUP EPOLLRDHUP
#define ASAS_POLLET   EPOLLET
#define ASAS_POLLONESHOT EPOLLONESHOT
#define ASAS_CTL_ADD  EPOLL_CTL_ADD
#define ASAS_CTL_DEL  EPOLL_CTL_DEL
#define ASAS_CTL_MOD  EPOLL_CTL_MOD

#endif

#if defined (__linux__) ||  defined (__gnu_linux__) || defined (__APPLE__) || defined (__FreeBSD__) || defined (__OpenBSD__)
#include <unistd.h>
typedef int asas_epoll_fd_t ;

#define FD_RETURN(fd) fd < 0 

#define ASAS_EPOLL_CLOSE(fd) close(fd)
#elif  defined (_WIN32) || defined (_WIN64)
#include <io.h>
#include <windows.h>
#include <winsock2.h>

typedef void* asas_epoll_fd_t ;
#define FD_RETURN(fd) fd == NULL
#define ASAS_EPOLL_CLOSE(fd) epoll_close(fd)
#define ASAS_SOCKET_CLOSE(fd) closesocket((SOCKET)(fd))
#define ASAS_EPOLL_PORT_CLOSE(port) epoll_close(port)
#endif

#endif
