cmake_minimum_required(VERSION 3.16)

project(soccerwindow2 VERSION 2026)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "Configure this directory with qt-cmake for the Qt WebAssembly kit.")
endif()

set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(WASM_BRIDGE_ROOT ${PROJECT_ROOT}/../rcss-wasm-bridge)
set(LIBRCSC_ROOT ${PROJECT_ROOT}/../librcsc)
set(LIBRCSC_LIB ${LIBRCSC_ROOT}/build-wasm/rcsc/librcsc.a)
set(LIBRCSC_INCLUDE ${LIBRCSC_ROOT})
set(BOOST_INCLUDE ${LIBRCSC_ROOT}/deps/include)

if(NOT EXISTS "${LIBRCSC_LIB}")
  message(FATAL_ERROR "librcsc not found: ${LIBRCSC_LIB}")
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Network Core5Compat)

set(CMAKE_AUTOMOC ON)

set(HAVE_LIBZ TRUE)
configure_file(
  ${PROJECT_ROOT}/cmake-config.h.in
  ${CMAKE_BINARY_DIR}/config.h
)

set(MODEL_SOURCES
  ${PROJECT_ROOT}/src/model/action_sequence_description.cpp
  ${PROJECT_ROOT}/src/model/action_sequence_log_parser.cpp
  ${PROJECT_ROOT}/src/model/csv_logger.cpp
  ${PROJECT_ROOT}/src/model/debug_client_parser.cpp
  ${PROJECT_ROOT}/src/model/debug_log_data.cpp
  ${PROJECT_ROOT}/src/model/debug_log_holder.cpp
  ${PROJECT_ROOT}/src/model/debug_view_data.cpp
  ${PROJECT_ROOT}/src/model/draw_data_holder.cpp
  ${PROJECT_ROOT}/src/model/draw_data_parser.cpp
  ${PROJECT_ROOT}/src/model/features_log.cpp
  ${PROJECT_ROOT}/src/model/features_log_parser.cpp
  ${PROJECT_ROOT}/src/model/field_evaluator_message_parser.cpp
  ${PROJECT_ROOT}/src/model/formation_edit_data.cpp
  ${PROJECT_ROOT}/src/model/game_event_holder.cpp
  ${PROJECT_ROOT}/src/model/game_event_log_parser.cpp
  ${PROJECT_ROOT}/src/model/grid_field_evaluation_data.cpp
  ${PROJECT_ROOT}/src/model/main_data.cpp
  ${PROJECT_ROOT}/src/model/mark_assignment_data.cpp
  ${PROJECT_ROOT}/src/model/mark_cost_features_log.cpp
  ${PROJECT_ROOT}/src/model/mark_cost_features_log_parser.cpp
  ${PROJECT_ROOT}/src/model/monitor_view_data.cpp
  ${PROJECT_ROOT}/src/model/options.cpp
  ${PROJECT_ROOT}/src/model/trainer_data.cpp
  ${PROJECT_ROOT}/src/model/view_holder.cpp
)

add_library(model STATIC ${MODEL_SOURCES})

target_include_directories(model
  PUBLIC
  ${PROJECT_ROOT}
  ${PROJECT_ROOT}/src/model
  ${CMAKE_BINARY_DIR}
  ${LIBRCSC_INCLUDE}
  ${BOOST_INCLUDE}
)

target_compile_definitions(model
  PRIVATE
  HAVE_CONFIG_H
  HAVE_LIBZ
)

target_compile_options(model
  PRIVATE
  -Wno-deprecated-literal-operator
  -sUSE_ZLIB=1
)

set(SOCCERWINDOW2_SOURCES
  ${PROJECT_ROOT}/src/qt/action_sequence_option_window.cpp
  ${PROJECT_ROOT}/src/qt/action_sequence_selector.cpp
  ${PROJECT_ROOT}/src/qt/action_sequence_tree_view.cpp
  ${PROJECT_ROOT}/src/qt/ball_painter.cpp
  ${PROJECT_ROOT}/src/qt/ball_painter_rcss.cpp
  ${PROJECT_ROOT}/src/qt/ball_trace_painter.cpp
  ${PROJECT_ROOT}/src/qt/color_setting_dialog.cpp
  ${PROJECT_ROOT}/src/qt/coordinate_delegate.cpp
  ${PROJECT_ROOT}/src/qt/debug_log_dir_dialog.cpp
  ${PROJECT_ROOT}/src/qt/debug_log_painter.cpp
  ${PROJECT_ROOT}/src/qt/debug_message_window.cpp
  ${PROJECT_ROOT}/src/qt/debug_painter.cpp
  ${PROJECT_ROOT}/src/qt/detail_dialog.cpp
  ${PROJECT_ROOT}/src/qt/dir_selector.cpp
  ${PROJECT_ROOT}/src/qt/draw_config.cpp
  ${PROJECT_ROOT}/src/qt/draw_data_painter.cpp
  ${PROJECT_ROOT}/src/qt/features_log_painter.cpp
  ${PROJECT_ROOT}/src/qt/field_canvas.cpp
  ${PROJECT_ROOT}/src/qt/field_painter.cpp
  ${PROJECT_ROOT}/src/qt/font_setting_dialog.cpp
  ${PROJECT_ROOT}/src/qt/formation_data_view.cpp
  ${PROJECT_ROOT}/src/qt/formation_editor_painter.cpp
  ${PROJECT_ROOT}/src/qt/formation_editor_window.cpp
  ${PROJECT_ROOT}/src/qt/image_save_dialog.cpp
  ${PROJECT_ROOT}/src/qt/label_editor_window.cpp
  ${PROJECT_ROOT}/src/qt/launcher_dialog.cpp
  ${PROJECT_ROOT}/src/qt/log_player.cpp
  ${PROJECT_ROOT}/src/qt/log_player_tool_bar.cpp
  ${PROJECT_ROOT}/src/qt/main.cpp
  ${PROJECT_ROOT}/src/qt/main_window.cpp
  ${PROJECT_ROOT}/src/qt/mark_assignment_editor.cpp
  ${PROJECT_ROOT}/src/qt/mark_assignment_painter.cpp
  ${PROJECT_ROOT}/src/qt/mark_assignment_table_model.cpp
  ${PROJECT_ROOT}/src/qt/offside_line_painter.cpp
  ${PROJECT_ROOT}/src/qt/open_url_dialog.cpp
  ${PROJECT_ROOT}/src/qt/player_control_painter.cpp
  ${PROJECT_ROOT}/src/qt/player_painter.cpp
  ${PROJECT_ROOT}/src/qt/player_painter_rcss.cpp
  ${PROJECT_ROOT}/src/qt/player_trace_painter.cpp
  ${PROJECT_ROOT}/src/qt/player_type_dialog.cpp
  ${PROJECT_ROOT}/src/qt/score_board_painter.cpp
  ${PROJECT_ROOT}/src/qt/score_board_painter_rcss.cpp
  ${PROJECT_ROOT}/src/qt/simple_label_selector.cpp
  ${PROJECT_ROOT}/src/qt/shortcut_keys_dialog.cpp
  ${PROJECT_ROOT}/src/qt/team_graphic_painter.cpp
  ${PROJECT_ROOT}/src/qt/trainer_dialog.cpp
  ${PROJECT_ROOT}/src/qt/view_config_dialog.cpp
  ${PROJECT_ROOT}/src/qt/voronoi_diagram_painter.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/monitor_client_stub.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/debug_server_stub.cpp
  ${WASM_BRIDGE_ROOT}/wasm_udp_bridge.cpp
)

qt_add_executable(soccerwindow2
  ${SOCCERWINDOW2_SOURCES}
  ${PROJECT_ROOT}/src/qt/monitor_client.h
  ${PROJECT_ROOT}/src/qt/debug_server.h
)

target_include_directories(soccerwindow2
  PRIVATE
  ${PROJECT_ROOT}
  ${PROJECT_ROOT}/src/model
  ${PROJECT_ROOT}/src/qt
  ${CMAKE_BINARY_DIR}
  ${LIBRCSC_INCLUDE}
  ${BOOST_INCLUDE}
  ${WASM_BRIDGE_ROOT}
)

target_compile_definitions(soccerwindow2
  PRIVATE
  HAVE_CONFIG_H
  HAVE_LIBZ
)

target_compile_options(soccerwindow2
  PRIVATE
  -Wno-deprecated-literal-operator
  -sUSE_ZLIB=1
)

target_link_libraries(soccerwindow2
  PRIVATE
  model
  ${LIBRCSC_LIB}
  Qt6::Core
  Qt6::Gui
  Qt6::Widgets
  Qt6::Network
  Qt6::Core5Compat
)

target_link_options(soccerwindow2 PRIVATE
  -sUSE_ZLIB=1
  -sALLOW_MEMORY_GROWTH=1
  -sMAXIMUM_MEMORY=512MB
  -sFORCE_FILESYSTEM=1
  -sEXPORTED_FUNCTIONS=['_main','_rcss_bridge_monitor_recv','_malloc','_free']
  -sEXPORTED_RUNTIME_METHODS=['ccall','cwrap','HEAPU8']
)

target_link_options(model PRIVATE -sUSE_ZLIB=1)