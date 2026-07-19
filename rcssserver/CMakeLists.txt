cmake_minimum_required(VERSION 3.5.1)

project(RCSSServer VERSION 19.0.0)

option(RCSSSERVER_WASM_BUILD "Build rcssserver for WebAssembly" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Release" CACHE STRING "" FORCE)
endif()

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_INCLUDE_CURRENT_DIR_IN_INTERFACE ON)

if(EMSCRIPTEN OR RCSSSERVER_WASM_BUILD)
  set(HAVE_LIBZ TRUE)
  set(HAVE_SYS_SOCKET_H TRUE)
  set(HAVE_SYS_PARAM_H TRUE)
  set(HAVE_SYS_TIME_H TRUE)
  set(HAVE_NETINET_IN_H TRUE)
  set(HAVE_ARPA_INET_H TRUE)
  set(HAVE_NETDB_H TRUE)
  set(HAVE_UNISTD_H TRUE)
  set(HAVE_POLL_H TRUE)
  set(HAVE_PWD_H TRUE)
  set(_boost_include_dir "${CMAKE_SOURCE_DIR}/../librcsc/deps/include")
  if(NOT EXISTS "${_boost_include_dir}/boost/version.hpp")
    message(FATAL_ERROR "Boost headers not found at ${_boost_include_dir}/boost")
  endif()
  set(Boost_INCLUDE_DIRS "${_boost_include_dir}")
  add_compile_definitions(BOOST_ERROR_CODE_HEADER_ONLY BOOST_SYSTEM_NO_LIB)
  add_compile_options(-sUSE_ZLIB=1)
  include_directories(BEFORE SYSTEM "${_boost_include_dir}")
  include_directories(BEFORE SYSTEM "${CMAKE_SOURCE_DIR}/wasm")
  include_directories(BEFORE SYSTEM "${CMAKE_SOURCE_DIR}/wasm/deps")
  include_directories(BEFORE SYSTEM "${CMAKE_SOURCE_DIR}/../rcss-wasm-bridge")
  add_library(rcss_zlib INTERFACE)
  add_library(ZLIB::ZLIB ALIAS rcss_zlib)
  target_link_options(rcss_zlib INTERFACE -sUSE_ZLIB=1)
else()
  find_package(ZLIB REQUIRED)
  if(ZLIB_FOUND)
    set(HAVE_LIBZ TRUE)
  endif()
  find_package(Boost 1.44.0 COMPONENTS system REQUIRED)
endif()

find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)

include(GNUInstallDirs)

if(NOT (EMSCRIPTEN OR RCSSSERVER_WASM_BUILD))
  include(CheckIncludeFileCXX)
  check_include_file_cxx("sys/socket.h" HAVE_SYS_SOCKET_H)
  check_include_file_cxx("sys/param.h" HAVE_SYS_PARAM_H)
  check_include_file_cxx("sys/time.h" HAVE_SYS_TIME_H)
  check_include_file_cxx("netinet/in.h" HAVE_NETINET_IN_H)
  check_include_file_cxx("arpa/inet.h" HAVE_ARPA_INET_H)
  check_include_file_cxx("netdb.h" HAVE_NETDB_H)
  check_include_file_cxx("unistd.h" HAVE_UNISTD_H)
  check_include_file_cxx("poll.h" HAVE_POLL_H)
  check_include_file_cxx("pwd.h" HAVE_PWD_H)
endif()

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config.h.cmake config.h)

add_subdirectory(rcss)
add_subdirectory(src)

if(EMSCRIPTEN OR RCSSSERVER_WASM_BUILD)
  target_link_options(RCSSServer PRIVATE
    -sUSE_ZLIB=1
    -sALLOW_MEMORY_GROWTH=1
    -sMAXIMUM_MEMORY=512MB
    -sFORCE_FILESYSTEM=1
    -sASYNCIFY=1
    -sASYNCIFY_STACK_SIZE=65536
    -sASYNCIFY_IMPORTS=['emscripten_sleep']
    -sENVIRONMENT=web

    -sEXPORTED_FUNCTIONS=['_main','_rcss_bridge_server_recv','_malloc','_free']
    -sEXPORTED_RUNTIME_METHODS=['ccall','cwrap','HEAPU8','callMain','FS','ENV']
  )
  target_compile_options(RCSSServer PRIVATE -Wno-deprecated-declarations)
endif()
