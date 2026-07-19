cmake_minimum_required(VERSION 3.16)

project(rcssmonitor VERSION 19.0.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "Configure this directory with qt-cmake for the Qt WebAssembly kit.")
endif()

set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(WASM_BRIDGE_ROOT ${PROJECT_ROOT}/../rcss-wasm-bridge)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Network Core5Compat)

set(CMAKE_AUTOMOC ON)

configure_file(
  ${PROJECT_ROOT}/cmake-config.h.in
  ${CMAKE_BINARY_DIR}/config.h
)

set(RCG_SOURCES
  ${PROJECT_ROOT}/rcss/rcg/simdjson/simdjson.cpp
  ${PROJECT_ROOT}/rcss/rcg/handler.cpp
  ${PROJECT_ROOT}/rcss/rcg/parser.cpp
  ${PROJECT_ROOT}/rcss/rcg/parser_v1.cpp
  ${PROJECT_ROOT}/rcss/rcg/parser_v2.cpp
  ${PROJECT_ROOT}/rcss/rcg/parser_v3.cpp
  ${PROJECT_ROOT}/rcss/rcg/parser_v4.cpp
  ${PROJECT_ROOT}/rcss/rcg/parser_simdjson.cpp
  ${PROJECT_ROOT}/rcss/rcg/util.cpp
  ${PROJECT_ROOT}/rcss/rcg/types.cpp
)

add_library(rcssrcg STATIC ${RCG_SOURCES})

target_include_directories(rcssrcg
  PUBLIC
  ${PROJECT_ROOT}
  ${PROJECT_ROOT}/rcss/rcg
  ${CMAKE_BINARY_DIR}
)

target_compile_definitions(rcssrcg
  PRIVATE
  HAVE_CONFIG_H
  HAVE_LIBZ
  HAVE_ARPA_INET_H
)

target_compile_options(rcssrcg
  PRIVATE
  -Wno-deprecated-literal-operator
)

set(RMONITOR_SOURCES
  ${PROJECT_ROOT}/src/gzfstream.cpp
  ${PROJECT_ROOT}/src/angle_deg.cpp
  ${PROJECT_ROOT}/src/ball_painter.cpp
  ${PROJECT_ROOT}/src/circle_2d.cpp
  ${PROJECT_ROOT}/src/config_dialog.cpp
  ${PROJECT_ROOT}/src/disp_holder.cpp
  ${PROJECT_ROOT}/src/draw_info_painter.cpp
  ${PROJECT_ROOT}/src/field_canvas.cpp
  ${PROJECT_ROOT}/src/field_painter.cpp
  ${PROJECT_ROOT}/src/line_2d.cpp
  ${PROJECT_ROOT}/src/log_player.cpp
  ${PROJECT_ROOT}/src/log_player_slider.cpp
  ${PROJECT_ROOT}/src/main_window.cpp
  ${PROJECT_ROOT}/src/open_url_dialog.cpp
  ${PROJECT_ROOT}/src/options.cpp
  ${PROJECT_ROOT}/src/player_painter.cpp
  ${PROJECT_ROOT}/src/player_type_dialog.cpp
  ${PROJECT_ROOT}/src/rcg_handler.cpp
  ${PROJECT_ROOT}/src/score_board_painter.cpp
  ${PROJECT_ROOT}/src/team_graphic.cpp
  ${PROJECT_ROOT}/src/team_graphic_painter.cpp
  ${PROJECT_ROOT}/src/vector_2d.cpp
  ${PROJECT_ROOT}/src/main.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/monitor_client_stub.cpp
  ${WASM_BRIDGE_ROOT}/wasm_udp_bridge.cpp
)

qt_add_executable(rcssmonitor
  ${RMONITOR_SOURCES}
  ${PROJECT_ROOT}/src/monitor_client.h
)

target_include_directories(rcssmonitor
  PRIVATE
  ${PROJECT_ROOT}
  ${PROJECT_ROOT}/src
  ${CMAKE_BINARY_DIR}
  ${PROJECT_ROOT}/rcss/rcg
  ${WASM_BRIDGE_ROOT}
)

target_compile_definitions(rcssmonitor
  PRIVATE
  HAVE_CONFIG_H
  HAVE_LIBZ
  HAVE_ARPA_INET_H
)

target_compile_options(rcssmonitor
  PRIVATE
  -Wno-deprecated-literal-operator
)

target_link_libraries(rcssmonitor
  PRIVATE
  rcssrcg
  Qt6::Core
  Qt6::Gui
  Qt6::Widgets
  Qt6::Network
  Qt6::Core5Compat
)

target_link_options(rcssmonitor PRIVATE
  -sUSE_ZLIB=1
  -sALLOW_MEMORY_GROWTH=1
  -sMAXIMUM_MEMORY=512MB
  -sFORCE_FILESYSTEM=1
  -sEXPORTED_FUNCTIONS=['_main','_rcss_bridge_monitor_recv','_malloc','_free']
  -sEXPORTED_RUNTIME_METHODS=['ccall','cwrap','HEAPU8']
)
target_compile_options(rcssmonitor PRIVATE -sUSE_ZLIB=1)
target_link_options(rcssrcg PRIVATE -sUSE_ZLIB=1)
target_compile_options(rcssrcg PRIVATE -sUSE_ZLIB=1)

