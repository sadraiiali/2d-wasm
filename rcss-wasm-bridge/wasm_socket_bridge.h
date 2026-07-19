// -*-c++-*-

#ifndef RCSS_WASM_SOCKET_BRIDGE_H
#define RCSS_WASM_SOCKET_BRIDGE_H

#ifdef __EMSCRIPTEN__

#include <cstddef>
#include <cstdint>

namespace rcss {
namespace wasm {

constexpr int BRIDGE_FD_BASE = 100;

class SocketBridge {
public:
    static SocketBridge & instance();

    int createSocket();
    void ensureSocket( int fd );
    bool isManaged( int fd ) const;
    bool usesBridgeFd( int fd ) const;
    bool bindSocket( int fd, std::uint16_t port );
    std::uint16_t boundPort( int fd ) const;
    bool connectSocket( int fd,
                        std::uint16_t peer_port,
                        std::uint32_t peer_host );
    bool isConnected( int fd ) const;
    bool peerAddress( int fd,
                      std::uint16_t & peer_port,
                      std::uint32_t & peer_host ) const;

    int sendTo( int fd,
                const char * msg,
                std::size_t len,
                std::uint16_t dst_port,
                std::uint32_t dst_host );

    int sendConnected( int fd,
                       const char * msg,
                       std::size_t len );

    int recvFrom( int fd,
                  char * msg,
                  std::size_t len,
                  std::uint16_t & src_port,
                  std::uint32_t & src_host );

    bool hasPending( int fd ) const;

    void closeSocket( int fd );

    void inject( std::uint16_t dst_port,
                 const char * msg,
                 std::size_t len,
                 std::uint16_t src_port,
                 std::uint32_t src_host );

private:
    SocketBridge() = default;
};

} // namespace wasm
} // namespace rcss

extern "C" void rcss_bridge_server_recv( std::uint16_t dst_port,
                                         const char * data,
                                         int len,
                                         std::uint16_t src_port,
                                         std::uint32_t src_host );

#endif

#endif