// -*-c++-*-

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "monitor_client.h"

#include "main_data.h"
#include "options.h"
#include "wasm_udp_bridge.h"

#include <rcsc/monitor/monitor_command.h>
#include <rcsc/trainer/trainer_command.h>

#include <QCoreApplication>
#include <QTimer>

#include <cstring>
#include <iostream>
#include <sstream>

namespace {
const int POLL_INTERVAL_MS = 1000;
}

struct MonitorClient::Impl {
    quint16 server_port_ = 0;
};

MonitorClient::MonitorClient( QObject * parent,
                              MainData & main_data,
                              const char * /*hostname*/,
                              const int port,
                              const int version )
    : QObject( parent )
    , M_impl( new Impl() )
    , M_main_data( main_data )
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
    else if ( version < 1 || 5 < version )
    {
        std::cerr << "(MonitorClient) Unsupported protocol version " << version << std::endl;
        return;
    }

    M_impl->server_port_ = static_cast< quint16 >( port );

    M_peer_id = rcss::wasm::MonitorBridge::instance().registerPeer( "soccerwindow2",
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
    disconnect();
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

        if ( M_version == -1 || M_version >= 3 )
        {
            if ( ! packet.data.empty()
                 && ! M_main_data.receiveMonitorPacket( packet.data.data(), M_version ) )
            {
                std::cerr << PACKAGE_NAME << " recv: " << packet.data.data() << std::endl;
            }
        }
        else if ( M_version == 2 )
        {
            if ( packet.data.size() >= sizeof( rcsc::rcg::dispinfo_t2 ) )
            {
                rcsc::rcg::dispinfo_t2 disp2;
                std::memcpy( &disp2, packet.data.data(), sizeof( disp2 ) );
                if ( ! M_main_data.receiveMonitorPacket( disp2 ) )
                {
                    std::cerr << PACKAGE_NAME << " recv: binary v2 packet" << std::endl;
                }
            }
        }
        else if ( M_version == 1 )
        {
            if ( packet.data.size() >= sizeof( rcsc::rcg::dispinfo_t ) )
            {
                rcsc::rcg::dispinfo_t disp1;
                std::memcpy( &disp1, packet.data.data(), sizeof( disp1 ) );
                if ( ! M_main_data.receiveMonitorPacket( disp1 ) )
                {
                    std::cerr << PACKAGE_NAME << " recv: binary v1 packet" << std::endl;
                }
            }
        }

        if ( from_port > 0 && from_port != M_impl->server_port_ )
        {
            M_impl->server_port_ = from_port;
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

    if ( Options::instance().waitSeconds() > 0
         && M_waited_msec >= Options::instance().waitSeconds() * 1000 )
    {
        if ( Options::instance().autoQuitMode() )
        {
            std::cerr << PACKAGE_NAME << " waited " << M_waited_msec << " seconds.\n"
                      << "exit..." << std::endl;
            QCoreApplication::exit();
        }
        emit timeout();
    }
}

void
MonitorClient::sendCommand( const rcsc::MonitorCommand & com )
{
    if ( ! isConnected() )
    {
        return;
    }

    std::ostringstream ostr;
    com.toCommandString( ostr );
    const std::string com_str = ostr.str();

    rcss::wasm::MonitorBridge::instance().send( M_peer_id,
                                                  M_impl->server_port_,
                                                  com_str.c_str(),
                                                  com_str.length() + 1 );
    std::cerr << PACKAGE_NAME << " send: " << com_str << std::endl;
}

void
MonitorClient::sendCommand( const rcsc::TrainerCommand & com )
{
    if ( ! isConnected() )
    {
        return;
    }

    std::ostringstream ostr;
    com.toCommandString( ostr );
    const std::string com_str = ostr.str();

    rcss::wasm::MonitorBridge::instance().send( M_peer_id,
                                                  M_impl->server_port_,
                                                  com_str.c_str(),
                                                  com_str.length() + 1 );
    std::cerr << PACKAGE_NAME << " send: " << com_str << std::endl;
}

void
MonitorClient::sendDispInit()
{
    rcsc::MonitorInitCommand com( M_version );
    sendCommand( com );

    if ( M_timer )
    {
        M_timer->start( POLL_INTERVAL_MS );
    }
}

void
MonitorClient::sendDispBye()
{
    rcsc::MonitorByeCommand com;
    sendCommand( com );
}

void
MonitorClient::sendKickOff()
{
    rcsc::MonitorKickOffCommand com;
    sendCommand( com );
}

void
MonitorClient::sendFreeKick( const double & x,
                             const double & y,
                             const rcsc::SideID side )
{
    rcsc::MonitorFreeKickCommand com( x, y, side );
    sendCommand( com );
}

void
MonitorClient::sendMove( const rcsc::SideID side,
                         const int unum,
                         const double & x,
                         const double & y,
                         const double & angle )
{
    if ( side == rcsc::NEUTRAL )
    {
        return;
    }
    rcsc::MonitorMovePlayerCommand com( side, unum, x, y, angle );
    sendCommand( com );
}

void
MonitorClient::sendDiscard( const rcsc::SideID side,
                            const int unum )
{
    rcsc::MonitorDiscardPlayerCommand com( side, unum );
    sendCommand( com );
}

void
MonitorClient::sendCard( const rcsc::SideID side,
                         const int unum,
                         const rcsc::Card card )
{
    rcsc::MonitorCardCommand com( side, unum, card );
    sendCommand( com );
}

void
MonitorClient::sendChangeMode( const rcsc::PlayMode pmode )
{
    rcsc::TrainerChangeModeCommand com( pmode );
    sendCommand( com );
}

void
MonitorClient::sendTrainerMoveBall( const double & x,
                                    const double & y )
{
    rcsc::TrainerMoveBallCommand com( x, y );
    sendCommand( com );
}

void
MonitorClient::sendTrainerMoveBall( const double & x,
                                    const double & y,
                                    const double & vx,
                                    const double & vy )
{
    rcsc::TrainerMoveBallCommand com( x, y, vx, vy );
    sendCommand( com );
}

void
MonitorClient::sendTrainerMovePlayer( const std::string & team_name,
                                      const int unum,
                                      const double & x,
                                      const double & y )
{
    rcsc::TrainerMovePlayerCommand com( team_name, unum, x, y );
    sendCommand( com );
}

void
MonitorClient::sendTrainerMovePlayer( const std::string & team_name,
                                      const int unum,
                                      const double & x,
                                      const double & y,
                                      const double & angle )
{
    rcsc::TrainerMovePlayerCommand com( team_name, unum, x, y, angle );
    sendCommand( com );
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
    rcsc::TrainerMovePlayerCommand com( team_name, unum, x, y, angle, vx, vy );
    sendCommand( com );
}

void
MonitorClient::sendRecover()
{
    rcsc::TrainerRecoverCommand com;
    sendCommand( com );
}

void
MonitorClient::sencChangePlayerType( const std::string & team_name,
                                     const int unum,
                                     const int type )
{
    rcsc::TrainerChangePlayerTypeCommand com( team_name, unum, type );
    sendCommand( com );
}

void
MonitorClient::sendCheckBal()
{
    rcsc::TrainerCheckBallCommand com;
    sendCommand( com );
}