// -*-c++-*-

#include "monitor_client.h"

#include "disp_holder.h"
#include "options.h"
#include "wasm_udp_bridge.h"

#include <QTimer>

#include <cstring>
#include <iostream>
#include <sstream>

namespace {
const int POLL_INTERVAL_MS = 1000;
}

MonitorClient::MonitorClient( QObject * parent,
                              DispHolder & disp_holder,
                              const char * /*hostname*/,
                              const int port,
                              const int version )
    : QObject( parent )
    , M_disp_holder( disp_holder )
    , M_server_port( static_cast< quint16 >( port ) )
    , M_socket( nullptr )
    , M_timer( new QTimer( this ) )
    , M_version( version )
    , M_waited_msec( 0 )
    , M_peer_id( 0 )
{
    if ( version == -1 )
    {
        M_version = -1;
    }
    else if ( version < 1 )
    {
        M_version = 1;
    }
    else if ( 5 < version )
    {
        M_version = 5;
    }

    M_peer_id = rcss::wasm::MonitorBridge::instance().registerPeer( "rcssmonitor",
                                                                      this,
                                                                      M_version );
    if ( M_peer_id <= 0 )
    {
        std::cerr << "MonitorClient: tab bridge not available (open via rcss-wasm-hub)" << std::endl;
        return;
    }

    connect( M_timer, SIGNAL( timeout() ),
             this, SLOT( handleTimer() ) );
}

MonitorClient::~MonitorClient()
{
    if ( M_peer_id > 0 )
    {
        rcss::wasm::MonitorBridge::instance().unregisterPeer( M_peer_id );
        M_peer_id = 0;
    }
}

void
MonitorClient::disconnect()
{
    if ( M_timer )
    {
        M_timer->stop();
    }

    if ( isConnected() )
    {
        sendDispBye();
    }

    if ( M_peer_id > 0 )
    {
        rcss::wasm::MonitorBridge::instance().unregisterPeer( M_peer_id );
        M_peer_id = 0;
    }
}

bool
MonitorClient::isConnected() const
{
    return M_peer_id > 0;
}

void
MonitorClient::handleReceive()
{
    if ( M_peer_id <= 0 )
    {
        return;
    }

    int receive_count = 0;
    rcss::wasm::MonitorDatagram packet;

    while ( rcss::wasm::MonitorBridge::instance().popDatagram( M_peer_id, packet ) )
    {
        const quint16 from_port = packet.from_port;

        if ( ! packet.data.empty() && packet.data.back() != '\0' )
        {
            packet.data.push_back( '\0' );
        }

        if ( M_version == -1 )
        {
            if ( ! packet.data.empty() )
            {
                if ( ! M_disp_holder.addJSON( packet.data.data() ) )
                {
                    std::cerr << "recv: " << packet.data.data() << std::endl;
                }
            }
        }
        else if ( M_version >= 3 )
        {
            if ( ! packet.data.empty() )
            {
                if ( ! M_disp_holder.addDispInfoV3( packet.data.data() ) )
                {
                    std::cerr << "recv: " << packet.data.data() << std::endl;
                }
            }
        }
        else if ( M_version == 2 )
        {
            if ( packet.data.size() >= sizeof( rcss::rcg::dispinfo_t2 ) )
            {
                rcss::rcg::dispinfo_t2 disp2;
                std::memcpy( &disp2, packet.data.data(), sizeof( disp2 ) );
                if ( ! M_disp_holder.addDispInfoV2( disp2 ) )
                {
                    std::cerr << "recv: binary v2 packet" << std::endl;
                }
            }
        }
        else if ( M_version == 1 )
        {
            if ( packet.data.size() >= sizeof( rcss::rcg::dispinfo_t ) )
            {
                rcss::rcg::dispinfo_t disp1;
                std::memcpy( &disp1, packet.data.data(), sizeof( disp1 ) );
                if ( ! M_disp_holder.addDispInfoV1( disp1 ) )
                {
                    std::cerr << "recv: binary v1 packet" << std::endl;
                }
            }
        }

        if ( from_port > 0 && from_port != M_server_port )
        {
            M_server_port = from_port;
        }

        ++receive_count;
    }

    if ( receive_count > 0 )
    {
        M_waited_msec = 0;
        M_timer->start( POLL_INTERVAL_MS );
        emit received();
    }
}

void
MonitorClient::handleTimer()
{
    M_waited_msec += POLL_INTERVAL_MS;

    if ( Options::instance().autoReconnectMode() )
    {
        if ( M_waited_msec >= Options::instance().autoReconnectWait() * 1000 )
        {
            emit reconnectRequested();
        }
    }
    else if ( M_waited_msec >= 5 * 1000 )
    {
        emit disconnectRequested();
    }
}

void
MonitorClient::sendCommand( const std::string & com )
{
    if ( ! isConnected() )
    {
        return;
    }

    rcss::wasm::MonitorBridge::instance().send( M_peer_id,
                                                  M_server_port,
                                                  com.c_str(),
                                                  com.length() + 1 );
    std::cerr << "send: " << com << std::endl;
}

void
MonitorClient::sendDispInit()
{
    std::ostringstream ostr;
    if ( M_version )
    {
        ostr << "(dispinit version " << M_version << ")";
    }
    else
    {
        ostr << "(dispinit)";
    }

    sendCommand( ostr.str() );

    if ( M_timer )
    {
        M_timer->start( POLL_INTERVAL_MS );
    }
}

void
MonitorClient::sendDispBye()
{
    sendCommand( "(dispbye)" );
}

void
MonitorClient::sendKickOff()
{
    sendCommand( "(dispstart)" );
}

void
MonitorClient::sendFreeKick( const double & x,
                             const double & y,
                             const rcss::rcg::Side side )
{
    std::ostringstream ostr;
    ostr << "(dispfreekick " << x << ' ' << y << ' ' << side << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendMove( const rcss::rcg::Side side,
                         const int unum,
                         const double & x,
                         const double & y,
                         const double & angle )
{
    std::ostringstream ostr;
    ostr << "(dispmove " << side << ' ' << unum << ' ' << x << ' ' << y << ' ' << angle << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendDiscard( const rcss::rcg::Side side,
                            const int unum )
{
    std::ostringstream ostr;
    ostr << "(dispdiscard " << side << ' ' << unum << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendYellowCard( const rcss::rcg::Side side,
                               const int unum )
{
    std::ostringstream ostr;
    ostr << "(dispyellowcard " << side << ' ' << unum << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendRedCard( const rcss::rcg::Side side,
                            const int unum )
{
    std::ostringstream ostr;
    ostr << "(dispredcard " << side << ' ' << unum << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendChangeMode( const rcss::rcg::PlayMode pmode )
{
    std::ostringstream ostr;
    ostr << "(changemode " << pmode << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendTrainerMoveBall( const double & x,
                                    const double & y )
{
    std::ostringstream ostr;
    ostr << "(moveball " << x << ' ' << y << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendTrainerMoveBall( const double & x,
                                    const double & y,
                                    const double & vx,
                                    const double & vy )
{
    std::ostringstream ostr;
    ostr << "(moveball " << x << ' ' << y << ' ' << vx << ' ' << vy << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendTrainerMovePlayer( const std::string & team_name,
                                      const int unum,
                                      const double & x,
                                      const double & y )
{
    std::ostringstream ostr;
    ostr << "(moveplayer \"" << team_name << "\" " << unum << ' ' << x << ' ' << y << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendTrainerMovePlayer( const std::string & team_name,
                                      const int unum,
                                      const double & x,
                                      const double & y,
                                      const double & angle )
{
    std::ostringstream ostr;
    ostr << "(moveplayer \"" << team_name << "\" " << unum << ' ' << x << ' ' << y << ' ' << angle << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendTrainerMovePlayer( const std::string & team_name,
                                      const int unum,
                                      const double & x,
                                      const double & y,
                                      const double & angle,
                                      const double & vx,
                                      const double & vy )
{
    std::ostringstream ostr;
    ostr << "(moveplayer \"" << team_name << "\" " << unum << ' ' << x << ' ' << y << ' '
         << angle << ' ' << vx << ' ' << vy << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendRecover()
{
    sendCommand( "(recover)" );
}

void
MonitorClient::sencChangePlayerType( const std::string & team_name,
                                     const int unum,
                                     const int type )
{
    std::ostringstream ostr;
    ostr << "(changeplayer \"" << team_name << "\" " << unum << ' ' << type << ')';
    sendCommand( ostr.str() );
}

void
MonitorClient::sendCheckBal()
{
    sendCommand( "(checkbal)" );
}