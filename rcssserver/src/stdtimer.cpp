// -*-c++-*-

/***************************************************************************
                                   stdtimer.cc
                   The standard timer used by the simulator
                             -------------------
    begin                : AUG-2002
    copyright            : (C) 2002 by The RoboCup Soccer Server
                           Maintenance Group.
    email                : sserver-admin@lists.sourceforge.net
***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU LGPL as published by the Free Software  *
 *   Foundation; either version 3 of the License, or (at your option) any  *
 *   later version.                                                        *
 *                                                                         *
 ***************************************************************************/

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "stdtimer.h"

#include "timeable.h"
#include "param.h"          // needed for TIMEDELTA
#include "serverparam.h"    // needed for ServerParam

#include <chrono>
#include <iostream>
#include <thread>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

StandardTimer::StandardTimer( Timeable & timeable )
    : Timer( timeable )
{

}

#ifdef __EMSCRIPTEN__

namespace {

struct StandardTimerState {
    Timeable * timeable = nullptr;
    double lcmt = 0.0;
    int c_simt = 1;
    int c_sent = 1;
    int c_rect = 1;
    int c_sbt = 1;
    int c_svt = 1;
    int q_simt = 0;
    int q_sent = 0;
    int q_rect = 0;
    int q_sbt = 0;
    int q_svt = 0;
    int c_synch_see = 1;
    bool sent_synch_see = false;
};

StandardTimerState g_std_timer_state;

void
standard_timer_tick()
{
    StandardTimerState & state = g_std_timer_state;
    if ( ! state.timeable )
    {
        emscripten_cancel_main_loop();
        return;
    }

    if ( ! state.timeable->alive() )
    {
        state.timeable->quit();
        state.timeable = nullptr;
        emscripten_cancel_main_loop();
        return;
    }

    state.lcmt += TIMEDELTA;

    if ( state.lcmt >= ServerParam::instance().simStep() * state.c_simt )
    {
        state.c_simt = static_cast< int >( std::floor( state.lcmt / ServerParam::instance().simStep() ) );
        state.lcmt = ServerParam::instance().simStep() * state.c_simt;
    }

    if ( state.lcmt >= ServerParam::instance().recvStep() * state.c_rect )
    {
        state.timeable->recvFromClients();
        state.c_rect = static_cast< int >( std::floor( state.lcmt / ServerParam::instance().recvStep() ) );
        if ( state.q_rect <= state.c_rect )
        {
            state.c_rect = 1;
        }
        else
        {
            state.c_rect++;
        }
    }

    if ( state.lcmt >= ServerParam::instance().simStep() * state.c_simt )
    {
        state.timeable->newSimulatorStep();
        if ( state.q_simt <= state.c_simt )
        {
            state.c_simt = 1;
        }
        else
        {
            state.c_simt++;
        }
        state.sent_synch_see = false;
    }

    if ( state.lcmt >= ServerParam::instance().senseBodyStep() * state.c_sbt )
    {
        state.timeable->sendSenseBody();
        state.c_sbt = static_cast< int >( std::floor( state.lcmt / ServerParam::instance().senseBodyStep() ) );
        if ( state.q_sbt <= state.c_sbt )
        {
            state.c_sbt = 1;
        }
        else
        {
            state.c_sbt++;
        }
    }

    if ( state.lcmt >= ( ServerParam::instance().sendStep() * 0.25 ) * state.c_sent )
    {
        state.timeable->sendVisuals();
        state.c_sent = static_cast< int >( std::floor( state.lcmt / ( ServerParam::instance().sendStep() * 0.25 ) ) );
        if ( state.q_sent <= state.c_sent )
        {
            state.c_sent = 1;
        }
        else
        {
            state.c_sent++;
        }
    }

    if ( ! state.sent_synch_see
         && state.lcmt >= ( ServerParam::instance().simStep() * ( state.c_synch_see - 1 )
                            + ServerParam::instance().synchSeeOffset() ) )
    {
        state.timeable->sendSynchVisuals();
        ++state.c_synch_see;
        state.sent_synch_see = true;
    }

    if ( state.lcmt >= ServerParam::instance().coachVisualStep() * state.c_svt )
    {
        state.timeable->sendCoachMessages();
        state.c_svt = static_cast< int >( std::floor( state.lcmt / ServerParam::instance().coachVisualStep() ) );
        if ( state.q_svt <= state.c_svt )
        {
            state.c_svt = 1;
        }
        else
        {
            state.c_svt++;
        }
    }

    if ( state.lcmt >= ServerParam::instance().lcmStep() )
    {
        state.lcmt = 0;
        state.c_synch_see = 1;
    }
}

} // namespace

#endif

/** This method controls the standard timer.
    In the mainloop, the sleep is called for each trial.
    The sleep time is determined by subtracting the consumued time from the default delta.
    After finishing the sleep, checking which messages should be sent / received by the clients and handles them appropriately. */
void
StandardTimer::run()
{
#ifdef __EMSCRIPTEN__
    g_std_timer_state.timeable = &getTimeableRef();
    g_std_timer_state.lcmt = 0.0;
    g_std_timer_state.c_simt = 1;
    g_std_timer_state.c_sent = 1;
    g_std_timer_state.c_rect = 1;
    g_std_timer_state.c_sbt = 1;
    g_std_timer_state.c_svt = 1;
    g_std_timer_state.c_synch_see = 1;
    g_std_timer_state.sent_synch_see = false;
    g_std_timer_state.q_simt = ServerParam::instance().lcmStep() / ServerParam::instance().simStep();
    g_std_timer_state.q_sent = ServerParam::instance().lcmStep() / ServerParam::instance().sendStep() * 4;
    g_std_timer_state.q_rect = ServerParam::instance().lcmStep() / ServerParam::instance().recvStep();
    g_std_timer_state.q_sbt = ServerParam::instance().lcmStep() / ServerParam::instance().senseBodyStep();
    g_std_timer_state.q_svt = ServerParam::instance().lcmStep() / ServerParam::instance().coachVisualStep();

    emscripten_set_main_loop( standard_timer_tick, TIMEDELTA, 1 );
    return;
#endif

    double lcmt = 0.0;

    int c_simt = 1, c_sent = 1, c_rect = 1, c_sbt = 1, c_svt = 1,
        q_simt = ServerParam::instance().lcmStep() / ServerParam::instance().simStep(),
        q_sent = ServerParam::instance().lcmStep() / ServerParam::instance().sendStep()*4,
        q_rect = ServerParam::instance().lcmStep() / ServerParam::instance().recvStep(),
        q_sbt = ServerParam::instance().lcmStep() / ServerParam::instance().senseBodyStep(),
        q_svt = ServerParam::instance().lcmStep() / ServerParam::instance().coachVisualStep();
    int c_synch_see = 1;
    bool sent_synch_see = false;

    const std::chrono::milliseconds default_delta( TIMEDELTA );
    std::chrono::system_clock::time_point start_time = std::chrono::system_clock::now();

    while ( getTimeableRef().alive() )
    {
        const std::chrono::nanoseconds elapsed = std::chrono::duration_cast< std::chrono::nanoseconds >( std::chrono::system_clock::now() - start_time );
        const std::chrono::nanoseconds sleep_count = default_delta - elapsed;
        std::this_thread::sleep_for( sleep_count );

        start_time = std::chrono::system_clock::now();
        lcmt += ( sleep_count.count() < 0
                  ? elapsed.count() * 0.001 * 0.001
                  : ( sleep_count.count() + elapsed.count() ) * 0.001 * 0.001 );

        if ( lcmt >= ServerParam::instance().simStep() * c_simt )
        {
            c_simt = static_cast< int >( std::floor( lcmt / ServerParam::instance().simStep() ) );
            lcmt = ServerParam::instance().simStep() * c_simt;
        }

        if ( lcmt >= ServerParam::instance().recvStep() * c_rect )
        {
            getTimeableRef().recvFromClients();
            c_rect = static_cast< int >( std::floor( lcmt / ServerParam::instance().recvStep() ) );
            if ( q_rect <= c_rect )
                c_rect = 1;
            else
                c_rect++;
        }

        if ( lcmt >= ServerParam::instance().simStep() * c_simt )
        {
            getTimeableRef().newSimulatorStep();
            if ( q_simt <= c_simt )
                c_simt = 1;
            else
                c_simt++;
            sent_synch_see = false;
        }

        if ( lcmt >= ServerParam::instance().senseBodyStep() * c_sbt )
        {
            getTimeableRef().sendSenseBody();
            c_sbt = static_cast< int >( std::floor( lcmt / ServerParam::instance().senseBodyStep() ) );
            if ( q_sbt <= c_sbt )
                c_sbt = 1;
            else
                c_sbt++;
        }

        if ( lcmt >= ( ServerParam::instance().sendStep() * 0.25 ) * c_sent )
        {
            getTimeableRef().sendVisuals();
            c_sent = static_cast< int >( std::floor( lcmt/(ServerParam::instance().sendStep() * 0.25 ) ) );
            if ( q_sent <= c_sent )
                c_sent = 1;
            else
                c_sent++;
        }

        if ( ! sent_synch_see
             && lcmt >= ( ServerParam::instance().simStep() * ( c_synch_see - 1 )
                          + ServerParam::instance().synchSeeOffset() ) )
        {
            getTimeableRef().sendSynchVisuals();
            ++c_synch_see;
            sent_synch_see = true;
        }

        if ( lcmt >= ServerParam::instance().coachVisualStep() * c_svt )
        {
            getTimeableRef().sendCoachMessages();
            c_svt = static_cast< int >( std::floor( lcmt / ServerParam::instance().coachVisualStep() ) );
            if ( q_svt <= c_svt )
                c_svt = 1;
            else
                c_svt++;
        }

        if ( lcmt >= ServerParam::instance().lcmStep() )
        {
            lcmt = 0;
            c_synch_see = 1;
        }
    }

    getTimeableRef().quit();
}