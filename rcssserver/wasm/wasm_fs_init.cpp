// -*-c++-*-

#ifdef __EMSCRIPTEN__

#include "wasm_fs_init.h"

#include <cstdlib>
#include <sys/stat.h>

namespace rcss {
namespace wasm {

namespace {
constexpr const char * HOME_DIR = "/home/rcss";
constexpr const char * CONF_DIR = "/home/rcss/.rcssserver";
}

void
initFilesystem()
{
    setenv( "HOME", HOME_DIR, 1 );
    setenv( "USER", "rcss", 1 );
    setenv( "USERNAME", "rcss", 1 );
    setenv( "RCSS_CONF_DIR", CONF_DIR, 1 );

    mkdir( HOME_DIR, 0777 );
    mkdir( CONF_DIR, 0777 );
}

} // namespace wasm
} // namespace rcss

#endif