/***************************************************************************
               socket.cpp  -  Base newtork socket class
                             -------------------
    begin                : 08-JAN-2003
    copyright            : (C) 2003 by The RoboCup Soccer Server
                           Maintenance Group.
    email                : sserver-admin@lists.sourceforge.net
***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU LGPL as published by the Free Software  *
 *   Foundation; either version 2 of the License, or (at your option) any  *
 *   later version.                                                        *
 *                                                                         *
 ***************************************************************************/

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "socket.hpp"

#ifdef __EMSCRIPTEN__
#include "wasm_socket_bridge.h"
#endif

#include <sys/types.h>

#ifdef HAVE_SYS_SOCKET_H
#include <sys/socket.h>
#endif
#ifdef HAVE_NETINET_IN_H
#include <netinet/in.h>
#endif
#ifdef HAVE_ARPA_INET_H
#include <arpa/inet.h>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <fcntl.h>
#include <cerrno>
#if defined (HAVE_POLL_H)
#include <poll.h>
#endif

#ifndef HAVE_SOCKLEN_T
typedef int socklen_t;
#endif

#include <iostream>

#ifdef __CYGWIN__
// cygwin is not win32
#elif defined(_WIN32) || defined(__WIN32__) || defined (WIN32)
#define RCSS_WIN
#ifdef HAVE_WINSOCK2_H
#include <winsock2.h>
#endif
#endif

namespace rcss {
namespace net {

#ifdef RCSS_WIN
const Socket::SocketDesc Socket::INVALIDSOCKET = INVALID_SOCKET;
#else
const Socket::SocketDesc Socket::INVALIDSOCKET = -1;
#endif

#ifdef __EMSCRIPTEN__
namespace {

bool
socketUsesWasmBridge( const Socket::SocketDesc fd,
                      const bool tracked )
{
    if ( tracked )
    {
        return true;
    }

    return rcss::wasm::SocketBridge::instance().usesBridgeFd( fd )
        || rcss::wasm::SocketBridge::instance().isManaged( fd );
}

} // namespace
#endif


void
Socket::closeFD( SocketDesc* s )
{
#ifdef __EMSCRIPTEN__
    if ( socketUsesWasmBridge( *s, false ) )
    {
        rcss::wasm::SocketBridge::instance().closeSocket( *s );
        delete s;
        return;
    }
#endif
#ifdef RCSS_WIN
    ::closesocket( *s );
#else
    ::close( *s );
#endif
    delete s;
}

Socket::Socket()
{

}

Socket::Socket( SocketDesc s )
{
    M_handle = std::shared_ptr< SocketDesc >( new SocketDesc( s ),
                                              Socket::closeFD );
}


Socket::~Socket()
{
    close();
}

bool
Socket::open()
{
    SocketDesc s;
    if ( ! doOpen( s ) )
    {
        return false;
    }

    M_handle = std::shared_ptr< SocketDesc >( new SocketDesc( s ),
                                              Socket::closeFD );
#ifndef RCSS_WIN
#ifdef __EMSCRIPTEN__
    M_uses_wasm_bridge = socketUsesWasmBridge( getFD(), false );
    if ( M_uses_wasm_bridge )
    {
        rcss::wasm::SocketBridge::instance().ensureSocket( getFD() );
        return true;
    }
#endif
    int err = setCloseOnExec();
    if ( err < 0 )
    {
        err = errno;
        close();
        return false;
    }
#endif
    return true;
}

bool
Socket::bind( const Addr & addr )
{
#ifdef __EMSCRIPTEN__
    if ( ! isOpen() )
    {
        if ( ! open() )
        {
            return false;
        }
    }
#endif
    if ( isOpen() )
    {
#ifdef __EMSCRIPTEN__
        if ( socketUsesWasmBridge( getFD(), M_uses_wasm_bridge ) )
        {
            const bool ok = rcss::wasm::SocketBridge::instance().bindSocket(
                getFD(),
                addr.getPort() );
            if ( ! ok )
            {
                errno = EINVAL;
            }
            return ok;
        }
#endif
        int err = ::bind( getFD(),
                          (struct sockaddr *)&( addr.getAddr() ),
                          sizeof( addr.getAddr() ) );
#ifdef RCSS_WIN
        if ( err == SOCKET_ERROR )
        {
            return false;
        }
#else
        if ( err < 0 )
        {
            return false;
        }
#endif
        return true;
    }
    return false;
}

Addr
Socket::getName() const
{
    if ( isOpen() )
    {
        Addr::AddrType name;
        socklen_t from_len = sizeof( name );
        int err = ::getsockname( getFD(),
                                 (struct sockaddr *)&name,
                                 &from_len );
#ifdef RCSS_WIN
        if( err == SOCKET_ERROR )
        {
            err = WSAGetLastError();
            return Addr();
        }
#else
        if ( err < 0 )
        {
            return Addr();
        }
#endif
        return Addr( name );
    }
    else
    {
        return Addr();
    }
}

bool
Socket::connect( const Addr & addr )
{
    if ( isOpen() )
    {
#ifdef __EMSCRIPTEN__
        if ( socketUsesWasmBridge( getFD(), M_uses_wasm_bridge ) )
        {
            return rcss::wasm::SocketBridge::instance().connectSocket(
                getFD(),
                addr.getPort(),
                addr.getHost() );
        }
#endif
        int err = ::connect( getFD(),
                             (const struct sockaddr *)&( addr.getAddr() ),
                             sizeof( addr.getAddr() ) );
#ifdef RCSS_WIN
        if ( err == SOCKET_ERROR )
        {
            return false;
        }
#else
        if ( err < 0 )
        {
            return false;
        }
#endif

        return true;
    }
    else
    {
        return false;
    }
}

Addr
Socket::getPeer() const
{
    if ( isOpen() )
    {
#ifdef __EMSCRIPTEN__
        if ( socketUsesWasmBridge( getFD(), M_uses_wasm_bridge ) )
        {
            std::uint16_t peer_port = 0;
            std::uint32_t peer_host = 0;
            if ( rcss::wasm::SocketBridge::instance().peerAddress( getFD(),
                                                                     peer_port,
                                                                     peer_host ) )
            {
                Addr::AddrType name{};
                name.sin_family = AF_INET;
                name.sin_port = htons( peer_port );
                name.sin_addr.s_addr = htonl( peer_host );
                return Addr( name );
            }
            return Addr();
        }
#endif
        Addr::AddrType name;
        socklen_t from_len = sizeof( name );
        int err = ::getpeername( getFD(),
                                 (struct sockaddr *)&name,
                                 &from_len );
#ifdef RCSS_WIN
        if ( err == SOCKET_ERROR )
        {
            return Addr();
        }
#else
        if ( err < 0 )
        {
            return Addr();
        }
#endif
        return Addr( name );
    }
    else
    {
        return Addr();
    }
}

void
Socket::close()
{
#ifdef __EMSCRIPTEN__
    M_uses_wasm_bridge = false;
#endif
    M_handle.reset();
}

int
Socket::setCloseOnExec( bool on )
{
    if ( isOpen() )
    {
#ifdef __EMSCRIPTEN__
        if ( socketUsesWasmBridge( getFD(), M_uses_wasm_bridge ) )
        {
            return 0;
        }
#endif
#ifdef RCSS_WIN
        errno = EPERM;
        return -1;
#else
        return fcntl( getFD(), F_SETFD,
                      ( on ? FD_CLOEXEC : ~FD_CLOEXEC ) );
#endif
    }
    else
    {
        errno = EPERM;
        return -1;
    }
}

int
Socket::setNonBlocking( bool on )
{
    if ( isOpen() )
    {
#ifdef __EMSCRIPTEN__
        if ( socketUsesWasmBridge( getFD(), M_uses_wasm_bridge ) )
        {
            return 0;
        }
#endif
#ifdef RCSS_WIN
        u_long tmp = on;
        return ioctlsocket( getFD(), FIONBIO, &tmp );
#else
        int flags = fcntl( getFD(), F_GETFL, 0 );
        if ( flags == -1 )
        {
            return flags;
        }

        if ( on )
        {
            return fcntl( getFD(), F_SETFL,
                          O_NONBLOCK | flags );
        }
        else
        {
            return fcntl( getFD(), F_SETFL,
                          ~O_NONBLOCK & flags );
        }
#endif
    }
    else
    {
        errno = EPERM;
        return -1;
    }
}

int
Socket::setAsync( bool on )
{
#ifdef O_ASYNC
    if ( isOpen() )
    {
        int flags = fcntl( getFD(), F_GETFL, 0 );

        if ( on )
        {
            return fcntl( getFD(), F_SETFL,
                          O_ASYNC | flags );
        }
        else
        {
            return fcntl( getFD(), F_SETFL,
                          ~O_ASYNC & flags );
        }
    }
#endif
    errno = EPERM;
    return -1;

}

int
Socket::setBroadcast( bool on )
{
#ifdef SO_BROADCAST
    if ( isOpen() )
    {
        int ison = on;
        return setsockopt( getFD(), SOL_SOCKET,
                           SO_BROADCAST,
#ifdef RCSS_WIN
                           (const char*)&ison,
#else
                           (void*)&ison,
#endif
                           sizeof( int ) );
    }
#endif
    errno = EPERM;
    return -1;
}

Socket::SocketDesc
Socket::getFD() const
{
    return ( isOpen() ? *(M_handle.get()) : Socket::INVALIDSOCKET );
}

bool
Socket::isOpen() const
{
    return M_handle.get() != nullptr;
}

bool
Socket::isConnected() const
{
    return getPeer() != Addr();
}

Addr
Socket::getDest() const
{
    return getPeer();
}

int
Socket::send( const char * msg,
              size_t len,
              const Addr & dest,
              int flags,
              CheckingType check )
{
#ifdef __EMSCRIPTEN__
    if ( socketUsesWasmBridge( getFD(), M_uses_wasm_bridge ) )
    {
        return rcss::wasm::SocketBridge::instance().sendTo( getFD(),
                                                            msg,
                                                            len,
                                                            dest.getPort(),
                                                            dest.getHost() );
    }
#endif
    if ( check == DONT_CHECK )
    {
        return ::sendto( getFD(), msg,
#ifdef RCSS_WIN
                         (int)len,
#else
                         len,
#endif
                         flags,
                         (struct sockaddr *)&( dest.getAddr() ),
                         sizeof( dest.getAddr() ) );
    }
    else
    {
        for ( ; ; )
        {
            int sent = ::sendto( getFD(), msg,
#ifdef RCSS_WIN
                                 (int)len,
#else
                                 len,
#endif
                                 flags,
                                 (struct sockaddr *)&( dest.getAddr() ),
                                 sizeof( dest.getAddr() ) );
            if ( sent != -1
                 || ( errno != EINTR
#ifdef RCSS_WIN
                      && errno != WSAEWOULDBLOCK
#else
                      && errno != EWOULDBLOCK
#endif
                      ) )
            {
                return sent;
            }
        }
    }
}

int
Socket::send( const char * msg,
              size_t len,
              int flags,
              CheckingType check )
{
#ifdef __EMSCRIPTEN__
    if ( socketUsesWasmBridge( getFD(), M_uses_wasm_bridge ) )
    {
        if ( check == DONT_CHECK )
        {
            return rcss::wasm::SocketBridge::instance().sendConnected( getFD(),
                                                                         msg,
                                                                         len );
        }

        for ( ; ; )
        {
            const int sent = rcss::wasm::SocketBridge::instance().sendConnected(
                getFD(),
                msg,
                len );
            if ( sent != -1
                 || ( errno != EINTR
                      && errno != EWOULDBLOCK ) )
            {
                return sent;
            }
        }
    }
#endif
    if ( check == DONT_CHECK )
    {
        return ::send( getFD(), msg,
#ifdef RCSS_WIN
                       (int)len,
#else
                       len,
#endif
                       flags );
    }
    else
    {
        for ( ; ; )
        {
            int sent = ::send( getFD(), msg,
#ifdef RCSS_WIN
                               (int)len,
#else
                               len,
#endif
                               flags );
            if ( sent != -1
                 || ( errno != EINTR
#ifdef RCSS_WIN
                      && errno != WSAEWOULDBLOCK
#else
                      && errno != EWOULDBLOCK
#endif
                      ) )
            {
                return sent;
            }
        }
    }
}

int
Socket::recv( char * msg,
              size_t len,
              Addr & from,
              int flags,
              CheckingType check )
{
#ifdef __EMSCRIPTEN__
    if ( socketUsesWasmBridge( getFD(), M_uses_wasm_bridge ) )
    {
        std::uint16_t src_port = 0;
        std::uint32_t src_host = 0;
        const int rval = rcss::wasm::SocketBridge::instance().recvFrom( getFD(),
                                                                          msg,
                                                                          len,
                                                                          src_port,
                                                                          src_host );
        if ( rval >= 0 )
        {
            Addr::AddrType addr{};
            addr.sin_family = AF_INET;
            addr.sin_port = htons( src_port );
            addr.sin_addr.s_addr = htonl( src_host );
            from = Addr( addr );
        }
        return rval;
    }
#endif
    if ( check == DONT_CHECK )
    {
        Addr::AddrType addr;
        socklen_t from_len = sizeof( addr );
        int rval = ::recvfrom( getFD(), msg,
#ifdef RCSS_WIN
                               (int)len,
#else
                               len,
#endif
                               flags,
                               (struct sockaddr *)&addr, &from_len );
        from = Addr( addr );
        return rval;
    }
    else
    {
        for ( ; ; )
        {
            Addr::AddrType addr;
            socklen_t from_len = sizeof( addr );
            int received = ::recvfrom( getFD(), msg,
#ifdef RCSS_WIN
                                       (int)len,
#else
                                       len,
#endif
                                       flags,
                                       (struct sockaddr *)&addr,
                                       &from_len );
            from = Addr( addr );
            if ( received != -1
                 || errno != EINTR )
            {
                return received;
            }
        }
    }
}

int
Socket::recv( char * msg,
              size_t len,
              int flags,
              CheckingType check )
{
#ifdef __EMSCRIPTEN__
    if ( socketUsesWasmBridge( getFD(), M_uses_wasm_bridge ) )
    {
        std::uint16_t src_port = 0;
        std::uint32_t src_host = 0;
        if ( check == DONT_CHECK )
        {
            return rcss::wasm::SocketBridge::instance().recvFrom( getFD(),
                                                                    msg,
                                                                    len,
                                                                    src_port,
                                                                    src_host );
        }

        for ( ; ; )
        {
            const int received = rcss::wasm::SocketBridge::instance().recvFrom(
                getFD(),
                msg,
                len,
                src_port,
                src_host );
            if ( received != -1
                 || errno != EINTR )
            {
                return received;
            }
        }
    }
#endif
    if ( check == DONT_CHECK )
    {
        return ::recv( getFD(), msg,
#ifdef RCSS_WIN
                       (int)len,
#else
                       len,
#endif
                       flags );
    }
    else
    {
        for ( ; ; )
        {
            int received = ::recv( getFD(), msg,
#ifdef RCSS_WIN
                                   (int)len,
#else
                                   len,
#endif
                                   flags );
            if ( received != -1
                 || errno != EINTR )
            {
                return received;
            }
        }
    }
}

int
Socket::recv( int timeout,
              char * msg,
              size_t len,
              Addr & from,
              int flags )
{
#if defined (HAVE_POLL_H)
    pollfd fd = { getFD(), POLLIN | POLLPRI, 0 };
    int res = poll( &fd, 1, timeout );
    if ( res == 0 )
    {
        errno = EAGAIN;
        return -1;
    }
    else if ( res == 1 )
    {
        return recv( msg,
#ifdef RCSS_WIN
                     (int)len,
#else
                     len,
#endif
                     from, flags );
    }
    else
    {
        return res;
    }
#else
    errno = EPERM;
    return -1;
#endif
}

int
Socket::recv( int timeout,
              char * msg,
              size_t len,
              int flags )
{
#if defined (HAVE_POLL_H)
    pollfd fd = { getFD(), POLLIN | POLLPRI, 0 };
    int res = poll( &fd, 1, timeout );
    if ( res == 0 )
    {
        errno = EAGAIN;
        return -1;
    }
    else if ( res == 1 )
    {
        return recv( msg,
#ifdef RCSS_WIN
                     (int)len,
#else
                     len,
#endif
                     flags );
    }
    else
    {
        return res;
    }
#else
    errno = EPERM;
    return -1;
#endif
}

}
}
