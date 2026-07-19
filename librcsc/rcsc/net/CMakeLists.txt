
set(RCSC_NET_SOURCES
  abstract_socket.cpp
  host_address.cpp
  udp_socket.cpp
  tcp_socket.cpp
  )

if(EMSCRIPTEN)
  list(APPEND RCSC_NET_SOURCES
    ${CMAKE_SOURCE_DIR}/../rcss-wasm-bridge/wasm_socket_bridge.cpp
  )
endif()

add_library(rcsc_net OBJECT ${RCSC_NET_SOURCES})

target_include_directories(rcsc_net
  PUBLIC
  ${Boost_INCLUDE_DIRS}
  PRIVATE
  ${PROJECT_SOURCE_DIR}
  ${PROJECT_BINARY_DIR}
  )

if(EMSCRIPTEN)
  target_include_directories(rcsc_net
    PRIVATE
    ${CMAKE_SOURCE_DIR}/../rcss-wasm-bridge
  )
endif()

install(FILES
  abstract_socket.h
  host_address.h
  udp_socket.h
  tcp_socket.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/rcsc/net
  )
