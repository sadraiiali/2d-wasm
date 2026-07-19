// -*-c++-*-

#include "debug_server.h"

#include "main_data.h"

DebugServer::DebugServer( QObject * parent,
                          MainData & main_data,
                          const int /*port*/ )
    : QObject( parent )
    , M_socket( nullptr )
    , M_main_data( main_data )
{
}

DebugServer::~DebugServer()
{
}

bool
DebugServer::isConnected() const
{
    return false;
}

void
DebugServer::handleReceive()
{
}