// -*-c++-*-

/*!
  \file udp_socket.cpp
  \brief UDP connection socket class Source File.
*/

/*
 *Copyright:

 Copyright (C) Hidehisa AKIYAMA, Hiroki SHIMORA

 This code is free software; you can redistribute it and/or
 modify it under the terms of the GNU Lesser General Public
 License as published by the Free Software Foundation; either
 version 3 of the License, or (at your option) any later version.

 This library is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 Lesser General Public License for more details.

 You should have received a copy of the GNU Lesser General Public
 License along with this library; if not, write to the Free Software
 Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

 *EndCopyright:
 */

/////////////////////////////////////////////////////////////////////

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "udp_socket.h"

#ifdef __EMSCRIPTEN__
#include "wasm_socket_bridge.h"
#endif

#include <cstdio>
#include <cerrno>
#include <cstring>

#ifdef HAVE_SYS_TYPES_H
#include <sys/types.h>
#endif
#ifdef HAVE_SYS_SOCKET_H
#include <sys/socket.h>
#endif
#ifdef HAVE_NETINET_IN_H
#include <netinet/in.h> // struct sockaddr_in, struct in_addr, htons
#endif

namespace rcsc {

/*-------------------------------------------------------------------*/
/*!

*/
UDPSocket::UDPSocket( const int port )
    : AbstractSocket()
{
    if ( open( AbstractSocket::DATAGRAM_TYPE )
         && bind( port )
         && setNonBlocking() != -1 )
    {
        return;
    }

    this->close();
}

/*-------------------------------------------------------------------*/
/*!

*/
UDPSocket::UDPSocket( const char * hostname,
                      const int port )
    : AbstractSocket()
{
    if ( open( AbstractSocket::DATAGRAM_TYPE )
         && bind( 0 )
         && setPeerAddress( hostname, port )
         && setNonBlocking() != -1 )
    {
        return;
    }

    this->close();
}

/*-------------------------------------------------------------------*/
/*!

*/
UDPSocket::~UDPSocket()
{
}

/*-------------------------------------------------------------------*/
/*!

 */
int
UDPSocket::writeDatagram( const char * data,
                          const size_t len )
{
    return writeDatagram( data, len, M_peer_address );
}

/*-------------------------------------------------------------------*/
/*!

 */
int
UDPSocket::writeDatagram( const char * data,
                          const size_t len,
                          const HostAddress & dest )
{
#ifdef __EMSCRIPTEN__
    if ( rcss::wasm::SocketBridge::instance().isManaged( fd() ) )
    {
        const int n = rcss::wasm::SocketBridge::instance().sendTo( fd(),
                                                                     data,
                                                                     len,
                                                                     dest.portNumber(),
                                                                     dest.toIPV4Address() );
        if ( n < 0 )
        {
            return -1;
        }
        return n;
    }
#endif

    int n = ::sendto( fd(), data, len, 0,
                      reinterpret_cast< const sockaddr * >( &(dest.toAddress()) ),
                      sizeof( HostAddress::AddrType ) );
    if ( n != static_cast< int >( len ) )
    {
        std::perror( "sendto" );
        return -1;
    }

    return len;
}

/*-------------------------------------------------------------------*/
/*!

*/
int
UDPSocket::readDatagram( char * buf,
                         const size_t len )
{
    return readDatagram( buf, len, &M_peer_address );
}

/*-------------------------------------------------------------------*/
/*!

 */
int
UDPSocket::readDatagram( char * buf,
                         const size_t len,
                         HostAddress * from )
{
#ifdef __EMSCRIPTEN__
    if ( rcss::wasm::SocketBridge::instance().isManaged( fd() ) )
    {
        std::uint16_t src_port = 0;
        std::uint32_t src_host = 0;
        const int n = rcss::wasm::SocketBridge::instance().recvFrom( fd(),
                                                                       buf,
                                                                       len,
                                                                       src_port,
                                                                       src_host );
        if ( n < 0 )
        {
            if ( errno == EAGAIN || errno == EWOULDBLOCK )
            {
                return 0;
            }
            return -1;
        }

        if ( from )
        {
            HostAddress::AddrType from_addr;
            std::memset( reinterpret_cast< char * >( &from_addr ),
                         0,
                         sizeof( HostAddress::AddrType ) );
            from_addr.sin_family = AF_INET;
            from_addr.sin_port = htons( src_port );
            from_addr.sin_addr.s_addr = htonl( src_host );
            from->setAddress( from_addr );
        }

        return n;
    }
#endif

    HostAddress::AddrType from_addr;
    socklen_t from_size = sizeof( HostAddress::AddrType );
    int n = ::recvfrom( fd(), buf, len, 0,
                        reinterpret_cast< struct sockaddr * >( &from_addr ),
                        &from_size );

    if ( n == -1 )
    {
        if ( errno == EWOULDBLOCK )
        {
            return 0;
        }

        std::perror( "recvfrom" );
        return -1;
    }

    if ( from )
    {
        from->setAddress( from_addr );
    }

    return n;
}

} // end namespace
