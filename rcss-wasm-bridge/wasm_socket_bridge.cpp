// -*-c++-*-

#ifdef __EMSCRIPTEN__

#include "wasm_socket_bridge.h"

#include <emscripten.h>

#include <cerrno>
#include <cstring>
#include <deque>
#include <map>
#include <set>
#include <vector>

namespace rcss {
namespace wasm {

namespace {

const std::set< std::uint16_t > SERVER_PORTS = { 6000, 6001, 6002, 6032 };

struct Datagram {
    std::vector< char > data;
    std::uint16_t src_port = 0;
    std::uint32_t src_host = 0;
};

struct SocketState {
    std::uint16_t bound_port = 0;
    std::deque< Datagram > rx;
    bool connected = false;
    std::uint16_t peer_port = 0;
    std::uint32_t peer_host = 0;
};

std::map< int, SocketState > g_sockets;
int g_next_fd = BRIDGE_FD_BASE;

EM_JS( void, js_bind_server_port, ( int port ), {
    const bridge = (typeof rcssBridge !== 'undefined') ? rcssBridge : Module.rcssBridge;
    if (bridge) {
        bridge.bindServerPort(port);
    }
});

EM_JS( int, js_register_client, ( int fd ), {
    const bridge = (typeof rcssBridge !== 'undefined') ? rcssBridge : Module.rcssBridge;
    if (!bridge) {
        return 0;
    }
    return bridge.registerClient(fd);
});

EM_JS( void, js_unregister_client, ( int local_port ), {
    const bridge = (typeof rcssBridge !== 'undefined') ? rcssBridge : Module.rcssBridge;
    if (bridge) {
        bridge.unregisterClient(local_port);
    }
});

EM_JS( void, js_server_send, ( int src_port, int dst_port, int ptr, int len ), {
    const bridge = (typeof rcssBridge !== 'undefined') ? rcssBridge : Module.rcssBridge;
    if (!bridge || len <= 0) {
        return;
    }
    const heap = HEAPU8;
    if (ptr < 0 || ptr >= heap.length) {
        console.error('[rcss-bridge] js_server_send: bad ptr', ptr, len, heap.length);
        return;
    }
    const end = Math.min(ptr + len, heap.length);
    if (end < ptr + len) {
        console.error('[rcss-bridge] js_server_send: truncated', ptr, len, heap.length);
    }
    bridge.serverSend(src_port, dst_port, 0x7f000001, heap.subarray(ptr, end));
});

EM_JS( void, js_client_send, ( int src_port, int dst_port, int ptr, int len ), {
    const bridge = (typeof rcssBridge !== 'undefined') ? rcssBridge : Module.rcssBridge;
    if (!bridge || len <= 0) {
        return;
    }
    const heap = HEAPU8;
    if (ptr < 0 || ptr >= heap.length) {
        console.error('[rcss-bridge] js_client_send: bad ptr', ptr, len, heap.length);
        return;
    }
    const end = Math.min(ptr + len, heap.length);
    if (end < ptr + len) {
        console.error('[rcss-bridge] js_client_send: truncated', ptr, len, heap.length);
    }
    bridge.clientSend(src_port, dst_port, heap.subarray(ptr, end));
});

bool
isServerPort( const std::uint16_t port )
{
    return SERVER_PORTS.find( port ) != SERVER_PORTS.end();
}

} // namespace

SocketBridge &
SocketBridge::instance()
{
    static SocketBridge s_instance;
    return s_instance;
}

int
SocketBridge::createSocket()
{
    const int fd = g_next_fd++;
    g_sockets.emplace( fd, SocketState{} );
    return fd;
}

void
SocketBridge::ensureSocket( const int fd )
{
    if ( fd < BRIDGE_FD_BASE )
    {
        return;
    }

    if ( g_sockets.find( fd ) == g_sockets.end() )
    {
        g_sockets.emplace( fd, SocketState{} );
        if ( fd >= g_next_fd )
        {
            g_next_fd = fd + 1;
        }
    }
}

bool
SocketBridge::isManaged( const int fd ) const
{
    return g_sockets.find( fd ) != g_sockets.end();
}

bool
SocketBridge::usesBridgeFd( const int fd ) const
{
    return fd >= BRIDGE_FD_BASE;
}

bool
SocketBridge::bindSocket( const int fd,
                           const std::uint16_t port )
{
    if ( ! isManaged( fd ) )
    {
        if ( ! usesBridgeFd( fd ) )
        {
            return false;
        }
        ensureSocket( fd );
    }

    auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() )
    {
        return false;
    }

    if ( port == 0 )
    {
        const int assigned = js_register_client( fd );
        if ( assigned <= 0 )
        {
            return false;
        }
        it->second.bound_port = static_cast< std::uint16_t >( assigned );
        return true;
    }

    it->second.bound_port = port;
    if ( isServerPort( port ) )
    {
        js_bind_server_port( port );
    }
    return true;
}

std::uint16_t
SocketBridge::boundPort( const int fd ) const
{
    const auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() )
    {
        return 0;
    }
    return it->second.bound_port;
}

bool
SocketBridge::connectSocket( const int fd,
                             const std::uint16_t peer_port,
                             const std::uint32_t peer_host )
{
    if ( peer_port == 0 )
    {
        return false;
    }

    if ( ! isManaged( fd ) )
    {
        if ( ! usesBridgeFd( fd ) )
        {
            return false;
        }
        ensureSocket( fd );
    }

    auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() )
    {
        return false;
    }

    it->second.connected = true;
    it->second.peer_port = peer_port;
    it->second.peer_host = peer_host;
    return true;
}

bool
SocketBridge::isConnected( const int fd ) const
{
    const auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() )
    {
        return false;
    }
    return it->second.connected;
}

bool
SocketBridge::peerAddress( const int fd,
                           std::uint16_t & peer_port,
                           std::uint32_t & peer_host ) const
{
    const auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() || ! it->second.connected )
    {
        return false;
    }

    peer_port = it->second.peer_port;
    peer_host = it->second.peer_host;
    return true;
}

void
SocketBridge::closeSocket( const int fd )
{
    const auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() )
    {
        return;
    }

    if ( it->second.bound_port > 0 && ! isServerPort( it->second.bound_port ) )
    {
        js_unregister_client( it->second.bound_port );
    }

    g_sockets.erase( it );
}

int
SocketBridge::sendTo( const int fd,
                      const char * msg,
                      const std::size_t len,
                      const std::uint16_t dst_port,
                      const std::uint32_t /*dst_host*/ )
{
    const auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() )
    {
        errno = EBADF;
        return -1;
    }

    const std::uint16_t src_port = it->second.bound_port;

    // Copy before EM_JS: streambuf/stack pointers must not be read after flush.
    std::vector< char > payload( msg, msg + len );
    const int ptr = reinterpret_cast< int >( payload.data() );
    const int size = static_cast< int >( payload.size() );

    const bool from_server = isServerPort( src_port )
        || ( it->second.connected
             && src_port == 0
             && ! isServerPort( dst_port ) );

    if ( from_server )
    {
        js_server_send( src_port, dst_port, ptr, size );
    }
    else
    {
        js_client_send( src_port, dst_port, ptr, size );
    }

    return static_cast< int >( len );
}

int
SocketBridge::sendConnected( const int fd,
                             const char * msg,
                             const std::size_t len )
{
    const auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() || ! it->second.connected )
    {
        errno = ENOTCONN;
        return -1;
    }

    return sendTo( fd,
                   msg,
                   len,
                   it->second.peer_port,
                   it->second.peer_host );
}

int
SocketBridge::recvFrom( const int fd,
                        char * msg,
                        const std::size_t len,
                        std::uint16_t & src_port,
                        std::uint32_t & src_host )
{
    auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() )
    {
        errno = EBADF;
        return -1;
    }

    if ( it->second.rx.empty() )
    {
        errno = EAGAIN;
        return -1;
    }

    Datagram packet = std::move( it->second.rx.front() );
    it->second.rx.pop_front();

    const std::size_t copy_len = std::min( len, packet.data.size() );
    if ( copy_len > 0 )
    {
        std::memcpy( msg, packet.data.data(), copy_len );
    }

    src_port = packet.src_port;
    src_host = packet.src_host;
    return static_cast< int >( copy_len );
}

bool
SocketBridge::hasPending( const int fd ) const
{
    const auto it = g_sockets.find( fd );
    if ( it == g_sockets.end() )
    {
        return false;
    }
    return ! it->second.rx.empty();
}

void
SocketBridge::inject( const std::uint16_t dst_port,
                      const char * msg,
                      const std::size_t len,
                      const std::uint16_t src_port,
                      const std::uint32_t src_host )
{
    Datagram packet;
    packet.data.assign( msg, msg + len );
    packet.src_port = src_port;
    packet.src_host = src_host;

    // v8+ clients use a dedicated connected socket on the server. In native UDP
    // that path is handled by the kernel; in wasm we must deliver player/monitor
    // packets to the connected peer socket instead of the shared server port.
    if ( isServerPort( dst_port ) && src_port > 0 )
    {
        for ( auto & entry : g_sockets )
        {
            if ( ! entry.second.connected
                 || entry.second.peer_port != src_port )
            {
                continue;
            }

            if ( entry.second.peer_host != 0
                 && src_host != 0
                 && entry.second.peer_host != src_host )
            {
                continue;
            }

            entry.second.rx.push_back( packet );
            return;
        }
    }

    for ( auto & entry : g_sockets )
    {
        if ( entry.second.bound_port == dst_port )
        {
            entry.second.rx.push_back( std::move( packet ) );
            return;
        }
    }
}

} // namespace wasm
} // namespace rcss

extern "C" void
rcss_bridge_server_recv( const std::uint16_t dst_port,
                         const char * data,
                         const int len,
                         const std::uint16_t src_port,
                         const std::uint32_t src_host )
{
    if ( ! data || len <= 0 )
    {
        return;
    }

    rcss::wasm::SocketBridge::instance().inject( dst_port,
                                                   data,
                                                   static_cast< std::size_t >( len ),
                                                   src_port,
                                                   src_host );
}

#endif