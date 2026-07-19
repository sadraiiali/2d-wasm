// -*-c++-*-

#ifdef __EMSCRIPTEN__

#include "wasm_udp_bridge.h"

#include <QMetaObject>
#include <QObject>
#include <QTimer>

#include <emscripten.h>

#include <cstring>

namespace rcss {
namespace wasm {

namespace {

EM_JS( int, js_register_monitor, ( const char * app_name, int version ), {
    const bridge = (typeof rcssBridge !== 'undefined') ? rcssBridge : (Module.rcssBridge || null);
    if (!bridge) {
        return 0;
    }
    return bridge.registerMonitor(version);
});

EM_JS( void, js_unregister_monitor, ( int peer_id ), {
    const bridge = (typeof rcssBridge !== 'undefined') ? rcssBridge : (Module.rcssBridge || null);
    if (bridge) {
        bridge.unregisterMonitor(peer_id);
    }
});

EM_JS( void, js_monitor_send, ( int peer_id, int dst_port, int ptr, int len ), {
    const bridge = (typeof rcssBridge !== 'undefined') ? rcssBridge : (Module.rcssBridge || null);
    if (!bridge || len <= 0) {
        return;
    }
    const heap = HEAPU8;
    if (ptr < 0 || ptr >= heap.length) {
        console.error('[rcss-bridge] js_monitor_send: bad ptr', ptr, len, heap.length);
        return;
    }
    const end = Math.min(ptr + len, heap.length);
    bridge.monitorSend(peer_id, dst_port, heap.subarray(ptr, end));
});

} // namespace

MonitorBridge &
MonitorBridge::instance()
{
    static MonitorBridge s_instance;
    return s_instance;
}

int
MonitorBridge::registerPeer( const char * app_name,
                             QObject * client,
                             const int version )
{
    const int peer_id = js_register_monitor( app_name, version );
    if ( peer_id > 0 && client )
    {
        M_clients[ peer_id ] = client;
    }
    return peer_id;
}

void
MonitorBridge::unregisterPeer( const int peer_id )
{
    js_unregister_monitor( peer_id );
    M_clients.erase( peer_id );
    M_rx.erase( peer_id );
}

QObject *
MonitorBridge::peerClient( const int peer_id ) const
{
    const auto it = M_clients.find( peer_id );
    if ( it == M_clients.end() )
    {
        return nullptr;
    }
    return it->second;
}

void
MonitorBridge::send( const int peer_id,
                     const std::uint16_t dst_port,
                     const void * data,
                     const std::size_t len )
{
    if ( peer_id <= 0 || ! data || len == 0 )
    {
        return;
    }

    js_monitor_send( peer_id,
                     dst_port,
                     reinterpret_cast< int >( data ),
                     static_cast< int >( len ) );
}

bool
MonitorBridge::popDatagram( const int peer_id,
                            MonitorDatagram & out )
{
    auto it = M_rx.find( peer_id );
    if ( it == M_rx.end() || it->second.empty() )
    {
        return false;
    }

    out = std::move( it->second.front() );
    it->second.pop_front();
    return true;
}

void
MonitorBridge::inject( const int peer_id,
                       const void * data,
                       const std::size_t len,
                       const std::uint16_t from_port )
{
    if ( peer_id <= 0 || ! data || len == 0 )
    {
        return;
    }

    MonitorDatagram packet;
    packet.data.resize( len );
    std::memcpy( packet.data.data(), data, len );
    packet.from_port = from_port;
    M_rx[ peer_id ].push_back( std::move( packet ) );

    QObject * client = peerClient( peer_id );
    if ( ! client )
    {
        return;
    }

    // Deliver on the Qt event loop (recv is triggered from browser/bridge JS).
    QTimer::singleShot( 0, client, SLOT( handleReceive() ) );
}

} // namespace wasm
} // namespace rcss

extern "C" void
rcss_bridge_monitor_recv( const int peer_id,
                          const char * data,
                          const int len,
                          const int from_port )
{
    if ( ! data || len <= 0 )
    {
        return;
    }

    rcss::wasm::MonitorBridge::instance().inject( peer_id,
                                                    data,
                                                    static_cast< std::size_t >( len ),
                                                    static_cast< std::uint16_t >( from_port ) );
}

#endif