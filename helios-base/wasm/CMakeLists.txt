cmake_minimum_required(VERSION 3.16)

project(helios-base VERSION 2023.03)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "Configure this directory with emcmake cmake for WebAssembly.")
endif()

set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(LIBRCSC_WASM_DIR ${PROJECT_ROOT}/../librcsc/build-wasm/rcsc)
set(LIBRCSC_WASM_LIB ${LIBRCSC_WASM_DIR}/librcsc.a)
set(WASM_BRIDGE_ROOT ${PROJECT_ROOT}/../rcss-wasm-bridge)

if(NOT EXISTS "${LIBRCSC_WASM_LIB}")
  message(FATAL_ERROR "librcsc wasm static library not found at ${LIBRCSC_WASM_LIB}. Run: make -C ../librcsc build-wasm")
endif()

set(_boost_include_dir "${PROJECT_ROOT}/../librcsc/deps/include")
if(NOT EXISTS "${_boost_include_dir}/boost/version.hpp")
  message(FATAL_ERROR "Boost headers not found at ${_boost_include_dir}/boost")
endif()

add_compile_definitions(
  HAVE_CONFIG_H
  HAVE_LIBZ
  BOOST_ERROR_CODE_HEADER_ONLY
  BOOST_SYSTEM_NO_LIB
  _LIBCPP_ENABLE_CXX17_REMOVED_UNARY_BINARY_FUNCTION
)
add_compile_options(-sUSE_ZLIB=1 -Wno-deprecated-literal-operator)

include_directories(BEFORE SYSTEM "${_boost_include_dir}")
include_directories(BEFORE SYSTEM "${WASM_BRIDGE_ROOT}")
include_directories(
  ${PROJECT_ROOT}/src
  ${PROJECT_ROOT}/src/player
  ${PROJECT_ROOT}/src/player/planner
  ${PROJECT_ROOT}/src/player/setplay
  ${CMAKE_BINARY_DIR}
  ${PROJECT_ROOT}/../librcsc
  ${PROJECT_ROOT}/../librcsc/build-wasm
)

configure_file(
  ${PROJECT_ROOT}/cmake-config.h.in
  ${CMAKE_BINARY_DIR}/config.h
)

set(PLAYER_SOURCES
  ${PROJECT_ROOT}/src/player/basic_actions/basic_actions.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/bhv_before_kick_off.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/bhv_emergency.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/bhv_go_to_point_look_ball.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/bhv_scan_field.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_advance_ball2009.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_clear_ball2009.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_dribble2008.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_go_to_point.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_go_to_point_dodge.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_hold_ball2008.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_intercept2018.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_kick_one_step.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_kick_to_relative.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_pass.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_smart_kick.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_stop_ball.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/body_stop_dash.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/focus_move_to_point.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/focus_reset.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/intention_dribble2008.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/intention_time_limit_action.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/intercept_evaluator.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/kick_table.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/neck_scan_field.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/neck_scan_players.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/neck_turn_to_ball_and_player.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/neck_turn_to_ball_or_scan.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/neck_turn_to_goalie_or_scan.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/neck_turn_to_player_or_scan.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/neck_turn_to_low_conf_teammate.cpp
  ${PROJECT_ROOT}/src/player/basic_actions/view_synch.cpp
  ${PROJECT_ROOT}/src/player/planner/actgen_cross.cpp
  ${PROJECT_ROOT}/src/player/planner/actgen_direct_pass.cpp
  ${PROJECT_ROOT}/src/player/planner/actgen_self_pass.cpp
  ${PROJECT_ROOT}/src/player/planner/actgen_shoot.cpp
  ${PROJECT_ROOT}/src/player/planner/actgen_short_dribble.cpp
  ${PROJECT_ROOT}/src/player/planner/actgen_simple_dribble.cpp
  ${PROJECT_ROOT}/src/player/planner/actgen_strict_check_pass.cpp
  ${PROJECT_ROOT}/src/player/planner/action_chain_graph.cpp
  ${PROJECT_ROOT}/src/player/planner/action_chain_holder.cpp
  ${PROJECT_ROOT}/src/player/planner/bhv_planned_action.cpp
  ${PROJECT_ROOT}/src/player/planner/bhv_normal_dribble.cpp
  ${PROJECT_ROOT}/src/player/planner/bhv_pass_kick_find_receiver.cpp
  ${PROJECT_ROOT}/src/player/planner/bhv_strict_check_shoot.cpp
  ${PROJECT_ROOT}/src/player/planner/body_force_shoot.cpp
  ${PROJECT_ROOT}/src/player/planner/clear_ball.cpp
  ${PROJECT_ROOT}/src/player/planner/clear_generator.cpp
  ${PROJECT_ROOT}/src/player/planner/cooperative_action.cpp
  ${PROJECT_ROOT}/src/player/planner/cross_generator.cpp
  ${PROJECT_ROOT}/src/player/planner/dribble.cpp
  ${PROJECT_ROOT}/src/player/planner/field_analyzer.cpp
  ${PROJECT_ROOT}/src/player/planner/hold_ball.cpp
  ${PROJECT_ROOT}/src/player/planner/neck_turn_to_receiver.cpp
  ${PROJECT_ROOT}/src/player/planner/pass.cpp
  ${PROJECT_ROOT}/src/player/planner/predict_state.cpp
  ${PROJECT_ROOT}/src/player/planner/self_pass_generator.cpp
  ${PROJECT_ROOT}/src/player/planner/shoot.cpp
  ${PROJECT_ROOT}/src/player/planner/shoot_generator.cpp
  ${PROJECT_ROOT}/src/player/planner/short_dribble_generator.cpp
  ${PROJECT_ROOT}/src/player/planner/simple_pass_checker.cpp
  ${PROJECT_ROOT}/src/player/planner/strict_check_pass_generator.cpp
  ${PROJECT_ROOT}/src/player/planner/tackle_generator.cpp
  ${PROJECT_ROOT}/src/player/setplay/bhv_go_to_placed_ball.cpp
  ${PROJECT_ROOT}/src/player/setplay/bhv_prepare_set_play_kick.cpp
  ${PROJECT_ROOT}/src/player/setplay/bhv_set_play.cpp
  ${PROJECT_ROOT}/src/player/setplay/bhv_set_play_free_kick.cpp
  ${PROJECT_ROOT}/src/player/setplay/bhv_set_play_goal_kick.cpp
  ${PROJECT_ROOT}/src/player/setplay/bhv_set_play_indirect_free_kick.cpp
  ${PROJECT_ROOT}/src/player/setplay/bhv_set_play_kick_in.cpp
  ${PROJECT_ROOT}/src/player/setplay/bhv_set_play_kick_off.cpp
  ${PROJECT_ROOT}/src/player/setplay/bhv_their_goal_kick_move.cpp
  ${PROJECT_ROOT}/src/player/setplay/intention_wait_after_set_play_kick.cpp
  ${PROJECT_ROOT}/src/player/bhv_basic_move.cpp
  ${PROJECT_ROOT}/src/player/bhv_basic_tackle.cpp
  ${PROJECT_ROOT}/src/player/bhv_custom_before_kick_off.cpp
  ${PROJECT_ROOT}/src/player/bhv_goalie_basic_move.cpp
  ${PROJECT_ROOT}/src/player/bhv_goalie_chase_ball.cpp
  ${PROJECT_ROOT}/src/player/bhv_goalie_free_kick.cpp
  ${PROJECT_ROOT}/src/player/bhv_penalty_kick.cpp
  ${PROJECT_ROOT}/src/player/neck_default_intercept_neck.cpp
  ${PROJECT_ROOT}/src/player/neck_goalie_turn_neck.cpp
  ${PROJECT_ROOT}/src/player/neck_offensive_intercept_neck.cpp
  ${PROJECT_ROOT}/src/player/view_tactical.cpp
  ${PROJECT_ROOT}/src/player/intention_receive.cpp
  ${PROJECT_ROOT}/src/player/intercept_evaluator_sample.cpp
  ${PROJECT_ROOT}/src/player/soccer_role.cpp
  ${PROJECT_ROOT}/src/player/role_center_back.cpp
  ${PROJECT_ROOT}/src/player/role_center_forward.cpp
  ${PROJECT_ROOT}/src/player/role_defensive_half.cpp
  ${PROJECT_ROOT}/src/player/role_goalie.cpp
  ${PROJECT_ROOT}/src/player/role_offensive_half.cpp
  ${PROJECT_ROOT}/src/player/role_sample.cpp
  ${PROJECT_ROOT}/src/player/role_side_back.cpp
  ${PROJECT_ROOT}/src/player/role_side_forward.cpp
  ${PROJECT_ROOT}/src/player/role_side_half.cpp
  ${PROJECT_ROOT}/src/player/role_keepaway_keeper.cpp
  ${PROJECT_ROOT}/src/player/role_keepaway_taker.cpp
  ${PROJECT_ROOT}/src/player/keepaway_communication.cpp
  ${PROJECT_ROOT}/src/player/sample_communication.cpp
  ${PROJECT_ROOT}/src/player/sample_field_evaluator.cpp
  ${PROJECT_ROOT}/src/player/sample_freeform_message_parser.cpp
  ${PROJECT_ROOT}/src/player/sample_player.cpp
  ${PROJECT_ROOT}/src/player/strategy.cpp
  ${PROJECT_ROOT}/src/player/main_player.cpp
)

add_executable(sample_player ${PLAYER_SOURCES})

target_link_libraries(sample_player PRIVATE ${LIBRCSC_WASM_LIB})

target_link_options(sample_player PRIVATE
  -sUSE_ZLIB=1
  -sALLOW_MEMORY_GROWTH=1
  -sMAXIMUM_MEMORY=256MB
  -sFORCE_FILESYSTEM=1
  -sASYNCIFY=1
  -sENVIRONMENT=web
  -sEXPORTED_FUNCTIONS=['_main','_rcss_bridge_server_recv','_malloc','_free']
  -sEXPORTED_RUNTIME_METHODS=['ccall','cwrap','HEAPU8','callMain','FS','ENV']
  "SHELL:--preload-file ${PROJECT_ROOT}/src/player.conf@/work/player.conf"
  "SHELL:--preload-file ${PROJECT_ROOT}/src/formations-dt@/work/formations-dt"
)

set_target_properties(sample_player
  PROPERTIES
  RUNTIME_OUTPUT_NAME "sample_player"
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)