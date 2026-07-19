// -*-c++-*-

#ifndef RCSSSERVER_WASM_FS_INIT_H
#define RCSSSERVER_WASM_FS_INIT_H

#ifdef __EMSCRIPTEN__

namespace rcss {
namespace wasm {

void initFilesystem();

} // namespace wasm
} // namespace rcss

#endif

#endif