// -*-c++-*-

/***************************************************************************
                          udpsocket.cpp  -  A simple udp socket class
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

#include "udpsocket.hpp"

#ifdef __EMSCRIPTEN__
#include "wasm_socket_bridge.h"
#endif

#include <sys/types.h>
#ifdef HAVE_SYS_SOCKET_H
#include <sys/socket.h>
#endif
#include <cerrno>
#ifdef HAVE_NETINET_IN_H
#include <netinet/in.h>
#endif

#ifdef HAVE_WINSOCK2_H
#include <winsock2.h>
#endif

#include <iostream>

namespace rcss {
namespace net {

UDPSocket::UDPSocket()
{
#ifndef __EMSCRIPTEN__
    open();
#endif
}

UDPSocket::UDPSocket( SocketDesc & s )
    : Socket( s )
{

}

UDPSocket::UDPSocket( const Addr & addr )
{
#ifndef __EMSCRIPTEN__
    open();
    bind( addr );
#endif
}

UDPSocket::UDPSocket( const Addr & addr,
                      const Addr & dest )
{
#ifndef __EMSCRIPTEN__
    open();
    bind( addr );
    connect( dest );
#endif
}

bool
UDPSocket::doOpen( SocketDesc & fd )
{
    close();
#ifdef __EMSCRIPTEN__
    fd = rcss::wasm::SocketBridge::instance().createSocket();
    return fd >= 0;
#else
    fd = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP );
    return fd >= 0;
#endif
}

}
}
