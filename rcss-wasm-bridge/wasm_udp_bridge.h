// -*-c++-*-

#ifndef RCSS_WASM_UDP_BRIDGE_H
#define RCSS_WASM_UDP_BRIDGE_H

#ifdef __EMSCRIPTEN__

#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <vector>

class QObject;

namespace rcss {
namespace wasm {

struct MonitorDatagram {
    std::vector< char > data;
    std::uint16_t from_port = 0;
};

class MonitorBridge {
public:
    static MonitorBridge & instance();

    int registerPeer( const char * app_name, QObject * client, int version );
    void unregisterPeer( int peer_id );
    QObject * peerClient( int peer_id ) const;

    void send( int peer_id,
               std::uint16_t dst_port,
               const void * data,
               std::size_t len );

    bool popDatagram( int peer_id, MonitorDatagram & out );
    void inject( int peer_id,
                 const void * data,
                 std::size_t len,
                 std::uint16_t from_port );

private:
    MonitorBridge() = default;

    std::map< int, QObject * > M_clients;
    std::map< int, std::deque< MonitorDatagram > > M_rx;
};

} // namespace wasm
} // namespace rcss

extern "C" void rcss_bridge_monitor_recv( int peer_id,
                                          const char * data,
                                          int len,
                                          int from_port );

#endif

#endif