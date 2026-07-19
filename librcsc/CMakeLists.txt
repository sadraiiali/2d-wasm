cmake_minimum_required(VERSION 3.5)

project(librcsc VERSION 2026)

option(LIBRCSC_WASM_BUILD "Build static librcsc library for WebAssembly" OFF)

set(LIBRCSC_SOVERSION 20) # protocol version
set(LIBRCSC_BUILDVERSION ${LIBRCSC_SOVERSION}.0.0)

if(CMAKE_VERSION VERSION_LESS "3.7.0")
  set(CMAKE_INCLUDE_CURRENT_DIR ON)
endif()

# compliler options
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Release" CACHE STRING "" FORCE)
endif()
set(CMAKE_CXX_FLAGS "-W -Wall")

# install destination
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/local" CACHE PATH "Install destination path" FORCE)
endif()

include(GNUInstallDirs)

# boost
if(EMSCRIPTEN OR LIBRCSC_WASM_BUILD)
  set(_boost_include_dir "${CMAKE_SOURCE_DIR}/deps/include")
  if(NOT EXISTS "${_boost_include_dir}/boost/version.hpp")
    message(FATAL_ERROR "Boost headers not found at ${_boost_include_dir}/boost (run: mkdir -p deps/include && ln -s /usr/include/boost deps/include/boost)")
  endif()
  set(Boost_INCLUDE_DIRS "${_boost_include_dir}")
else()
  find_package(Boost 1.41.0 COMPONENTS system REQUIRED)
  if(NOT Boost_FOUND)
    message(FATAL_ERROR "Boost not found!")
  endif()
endif()

if(EMSCRIPTEN OR LIBRCSC_WASM_BUILD)
  add_compile_definitions(BOOST_ERROR_CODE_HEADER_ONLY BOOST_SYSTEM_NO_LIB)
  add_compile_options(-sUSE_ZLIB=1)
  include_directories(BEFORE SYSTEM "${CMAKE_SOURCE_DIR}/deps/include")
endif()

# zlib
if(EMSCRIPTEN OR LIBRCSC_WASM_BUILD)
  set(HAVE_LIBZ TRUE)
else()
  find_package(ZLIB)
  if(ZLIB_FOUND)
    set(HAVE_LIBZ TRUE)
  endif()
endif()

if(EMSCRIPTEN OR LIBRCSC_WASM_BUILD)
  set(HAVE_ARPA_INET_H TRUE)
  set(HAVE_NETINET_IN_H TRUE)
  set(HAVE_FCNTL_H TRUE)
  set(HAVE_NETDB_H TRUE)
  set(HAVE_SYS_SOCKET_H TRUE)
  set(HAVE_SYS_TIME_H TRUE)
  set(HAVE_UNISTD_H TRUE)
  set(HAVE_INET_ADDR TRUE)
  set(HAVE_GETADDRINFO TRUE)
  set(HAVE_GETHOSTBYNAME TRUE)
  set(HAVE_GETTIMEOFDAY TRUE)
  set(HAVE_SELECT TRUE)
  set(HAVE_SOCKET TRUE)
else()
  include(CheckIncludeFileCXX)
  if(WIN32)
    check_include_file_cxx("windows.h" HAVE_WINDOWS_H)
  endif()
  check_include_file_cxx("arpa/inet.h" HAVE_ARPA_INET_H)
  check_include_file_cxx("fcntl.h" HAVE_FCNTL_H)
  check_include_file_cxx("netdb.h" HAVE_NETDB_H)
  check_include_file_cxx("sys/socket.h" HAVE_SYS_SOCKET_H)
  check_include_file_cxx("sys/time.h" HAVE_SYS_TIME_H)
  check_include_file_cxx("unistd.h" HAVE_UNISTD_H)

  include(CheckCXXSymbolExists)
  check_cxx_symbol_exists(inet_addr arpa/inet.h HAVE_INET_ADDR)
  check_cxx_symbol_exists(getaddrinfo netdb.h HAVE_GETADDRINFO)
  check_cxx_symbol_exists(gethostbyname netdb.h HAVE_GETHOSTBYNAME)
  check_cxx_symbol_exists(gettimeofday sys/time.h HAVE_GETTIMEOFDAY)
  check_cxx_symbol_exists(select sys/select.h HAVE_SELECT)
  check_cxx_symbol_exists(socket sys/socket.h HAVE_SOCKET)
endif()

# generate config.h
add_definitions(-DHAVE_CONFIG_H)
configure_file(
  ${PROJECT_SOURCE_DIR}/cmake-config.h.in
  ${PROJECT_BINARY_DIR}/config.h
  )

# check the settings
message(STATUS "Build settings:")
message(STATUS "  BUILD_TYPE=${CMAKE_BUILD_TYPE}")
message(STATUS "  INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}")

# sub directories
add_subdirectory(rcsc)
if(NOT (EMSCRIPTEN OR LIBRCSC_WASM_BUILD))
  add_subdirectory(src)
endif()

if(EMSCRIPTEN OR LIBRCSC_WASM_BUILD)
  target_compile_options(rcsc PRIVATE -Wno-deprecated-literal-operator -Wno-deprecated-declarations)
  target_link_options(rcsc INTERFACE -sUSE_ZLIB=1)
  return()
endif()

# additional installation files
set(PACKAGE ${PROJECT_NAME})
set(VERSION ${librcsc_VERSION})
set(prefix ${CMAKE_INSTALL_PREFIX})
set(exec_prefix ${CMAKE_INSTALL_PREFIX})
set(libdir ${CMAKE_INSTALL_FULL_LIBDIR})
set(includedir ${CMAKE_INSTALL_FULL_INCLUDEDIR})
set(builddir ${CMAKE_BINARY_DIR})
set(top_srcdir ${PROJECT_SOURCE_DIR})
set(HAVE_DOT "")

configure_file(Doxyfile.in Doxyfile @ONLY)
configure_file(librcsc-config.in librcsc-config @ONLY)
configure_file(librcscenv.in librcscenv @ONLY)
configure_file(librcsc.pc.in librcsc.pc @ONLY)

install(PROGRAMS
  ${CMAKE_CURRENT_BINARY_DIR}/librcsc-config
  ${CMAKE_CURRENT_BINARY_DIR}/librcscenv
  DESTINATION bin
  )

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/librcsc.pc
  DESTINATION lib/pkgconfig
  )
