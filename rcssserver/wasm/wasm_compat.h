// -*-c++-*-

#ifndef RCSS_WASM_COMPAT_H
#define RCSS_WASM_COMPAT_H

#ifdef __EMSCRIPTEN__

#include <chrono>
#include <cstdint>

#include <emscripten.h>

namespace rcss {
namespace wasm {

inline void
sleepFor( const std::chrono::nanoseconds & duration )
{
    const auto ms = std::chrono::duration_cast< std::chrono::milliseconds >( duration ).count();
    if ( ms > 0 )
    {
        emscripten_sleep( static_cast< unsigned int >( ms ) );
    }
}

} // namespace wasm
} // namespace rcss

#endif

#endif