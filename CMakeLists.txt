cmake_minimum_required(VERSION 3.28)

project(D2RAccess VERSION 0.1.0 LANGUAGES CXX RC)

# Where the game lives. The build copies the plugin into <D2R_GAME_DIR>/d2rloader/plugins
# and PRISM into d2r-access/prism/ there (a DLL directly in plugins/ is treated as a
# plugin by D2RLoader and rejected), so a rebuild is immediately testable.
set(D2R_GAME_DIR "" CACHE PATH "Diablo II: Resurrected install folder")
if(NOT D2R_GAME_DIR)
	message(FATAL_ERROR "D2R_GAME_DIR is not set. Build with .\\build.ps1, which finds the game, or pass -DD2R_GAME_DIR=<game or staging folder>.")
endif()
set(D2R_PLUGINS_DIR "${D2R_GAME_DIR}/d2rloader/plugins")

set(D2RLPLUGIN_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(D2RLPLUGIN_BUILD_TESTS OFF CACHE BOOL "" FORCE)
# D2RLoader PluginSDK: git submodule in external/ (`git submodule update --init`).
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/external/PluginSDK" "${CMAKE_BINARY_DIR}/PluginSDK")

set(PRISM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/prism")

# The reader of the units around the player, whole in the plugin and in its own tests.
set(NATIVE_ENTITIES src/native_entities.cpp
	src/native_entities_support.cpp
	src/native_entities_reads.cpp
	src/native_entities_glance.cpp
	src/native_entities_monsters.cpp
	src/native_entities_town.cpp
	src/native_entities_bosses.cpp
	src/native_entities_players.cpp
	src/native_entities_objects.cpp
	src/native_entities_exits.cpp)

# The tutorial's guide, messages, watchers and lessons, whole in the plugin and in its own test.
set(TUTORIAL_SERVICE src/tutorial_service.cpp
	src/tutorial_player.cpp
	src/tutorial_words.cpp
	src/tutorial_start.cpp
	src/tutorial_watch.cpp
	src/tutorial_level_up.cpp
	src/tutorial_inventory.cpp)

# D2RLoader picks up a companion d2rl-<id>.mpq by this file name, so keep the
# "d2rl-" prefix and the plugin id from src/plugin.cpp in sync.
add_library(d2r-access SHARED
	src/death_place.cpp
	src/death_place_service.cpp
	src/boss_life.cpp
	src/boss_life_service.cpp
	src/tutorial.cpp
	src/tutorial_offer.cpp
	src/tutorial_records.cpp
	src/tutorial_text.cpp
	${TUTORIAL_SERVICE}
	src/native_preset_map.cpp
	src/passages.cpp
	src/places.cpp
	src/place_service.cpp
	src/doorways.cpp
	src/secret_doors.cpp
	src/inventory_arrivals.cpp
	src/inventory_moves.cpp
	src/inventory_arrival_service.cpp
	src/cube_state.cpp
	src/cube_notice.cpp
	src/item_hand.cpp
	src/attack_reach.cpp
	src/crosshair.cpp
	src/native_attack.cpp
	src/async_log.cpp
	src/auto_detail.cpp
	src/control_hints.cpp
	src/tab_reader.cpp
	src/tooltip_text.cpp
	src/text_field.cpp
	src/text_field_edit.cpp
	src/text_entry.cpp
	src/multiplayer_window.cpp
	src/multiplayer_lists.cpp
	src/multiplayer_part.cpp
	src/box_typing.cpp
	src/native_text_box.cpp
	src/grid_edge.cpp
	src/grid_edge_service.cpp
	src/stash_count.cpp
	src/stash_pages.cpp
	src/native_stash_pages.cpp
	src/sound_glossary.cpp
	src/character_saves.cpp
	src/code_dump.cpp
	src/control_state.cpp
	src/equip_attempt.cpp
	src/npc_speech.cpp
	src/dialogue_voice.cpp
	src/display_modes.cpp
	src/focus_tracker.cpp
	src/focus_indicator.cpp
	src/focus_probe.cpp
	src/widget_words.cpp
	src/widget_values.cpp
	src/dropdown_popup.cpp
	src/popup_scroll.cpp
	src/character_rows.cpp
	src/front_end_hints.cpp
	src/frontend_native_fallback.cpp
	src/multiplayer_reader.cpp
	src/multiplayer_status.cpp
	src/menu_navigation.cpp
	src/pad_typing.cpp
	src/menu_navigation_policy.cpp
	src/wall_slide_service.cpp
	src/native_wall_slide.cpp
	src/game_text_reader.cpp
	src/input_direction.cpp
	src/game_window.cpp
	src/test_mode.cpp
	src/stay_behind.cpp
	src/told_keys.cpp
	src/test_typing.cpp
	src/test_command.cpp
	src/test_pipe.cpp
	src/test_driver.cpp
	src/owed_answers.cpp
	src/loader_console.cpp
	src/situation_facts.cpp
	src/situation_items.cpp
	src/situation_look.cpp
	src/situation_command.cpp
	src/situation_service.cpp
	src/game_turns.cpp
	src/command_log.cpp
	src/host_view.cpp
	src/first_order.cpp
	src/answer_log.cpp
	src/feature_report.cpp
	src/delete_countdown.cpp
	src/loader_notifications.cpp
	src/modal_reader.cpp
	src/panel_text.cpp
	src/question_reader.cpp
	src/title_screen.cpp
	src/window_announcer.cpp
	src/credits_reader.cpp
	src/interaction_reader.cpp
	src/on_demand_reader.cpp
	src/inventory_place.cpp
	src/item_words.cpp
	src/item_tooltip_reader.cpp
	src/item_hand_reader.cpp
	src/tooltip_match.cpp
	src/skill_branch_reader.cpp
	src/world_label_reader.cpp
	src/mercenary_reader.cpp
	src/waypoint_reader.cpp
	src/place_speech.cpp
	src/phrase.cpp
	src/hire_stats.cpp
	src/inventory_census.cpp
	src/inventory_cursor.cpp
	src/plugin.cpp
	src/localization.cpp
	src/native_widgets.cpp
	src/native_memory.cpp
	src/held_place.cpp
	src/native_world.cpp
	src/route_finder.cpp
	src/border_crossing.cpp
	src/area_description.cpp
	src/navigation_mode_service.cpp
	src/passage_squeeze.cpp
	src/blocked_step.cpp
	src/route_description.cpp
	src/route_start.cpp
	src/navigation_mode.cpp
	src/mod_sounds.cpp
	src/navigation_policy.cpp
	src/navigation_grid.cpp
	src/collision_world.cpp
	src/spoken_direction.cpp
	src/route_legs.cpp
	src/step_counter.cpp
	src/crossing_memory.cpp
	src/pass_through.cpp
	src/teleport_aim.cpp
	src/play_screen.cpp
	src/game_session.cpp
	src/mod_config.cpp
	src/entity_model.cpp
	src/npc_service.cpp
	src/entity_cues.cpp
	src/entity_cue_audio.cpp
	src/entity_cue_synth.cpp
	src/entity_cue_service.cpp
	src/npc_proximity.cpp
	src/target_sight.cpp
	${NATIVE_ENTITIES}
	src/native_pets.cpp
	src/town_npcs.cpp
	src/npc_spawn_rules.cpp
	src/quest_bosses.cpp
	src/monster_plate.cpp
	src/monster_names.cpp
	src/native_cairn.cpp
	src/cairn_scroll_service.cpp
	src/native_level_exits.cpp
	src/native_level_areas.cpp
	src/level_areas.cpp
	src/native_drlg.cpp
	src/native_rooms.cpp
	src/room_graph.cpp
	src/room_catalogue.cpp
	src/corpse_memory.cpp
	src/rooms.cpp
	src/room_service.cpp
	src/room_sides.cpp
	src/explored_rooms.cpp
	src/room_floor.cpp
	src/explored_store.cpp
	src/explored_store_worker.cpp
	src/zone_transitions.cpp
	src/terrain_overview.cpp
	src/forget_question.cpp
	src/terrain_service.cpp
	src/exploration_store_service.cpp
	src/place_discovery.cpp
	src/map_survey.cpp
	src/map_survey_catalogue.cpp
	src/map_survey_log.cpp
	src/map_survey_reach.cpp
	src/map_survey_service.cpp
	src/automap_cells.cpp
	src/native_automap.cpp
	src/automap_service.cpp
	src/legacy_graphics.cpp
	src/native_ui.cpp
	src/image_slots.cpp
	src/pad_filter.cpp
	src/message_hold.cpp
	src/widget_probe.cpp
	src/native_focus.cpp
	src/native_pointer.cpp
	src/native_cursor_gesture.cpp
	src/skill_grid.cpp
	src/skill_navigation.cpp
	src/native_progression.cpp
	src/native_controller_help.cpp
	src/controller_text.cpp
	src/progression_text.cpp
	src/character_stats.cpp
	src/character_stats_reader.cpp
	src/mercenary_stats.cpp
	src/advanced_stats_reader.cpp
	src/native_tooltips.cpp
	src/tooltip_delay.cpp
	src/panel_audit.cpp
	src/panel_audit_service.cpp
	src/panel_list.cpp
	src/panel_state.cpp
	src/quest_log.cpp
	src/quest_progress.cpp
	src/quest_service.cpp
	src/quest_seals.cpp
	src/screen_reader.cpp
	src/settings_file.cpp
	src/speech_strings.cpp
	src/covered_message.cpp
	src/tab_highlight.cpp
	src/ui_message_monitor.cpp
	src/failure_reader.cpp
	src/close_cause.cpp
	src/ui_thread_pump.cpp
	src/update_pace_log.cpp
	src/ui_text.cpp
	src/ui_notifications.cpp
	src/vitals.cpp
	src/vitals_service.cpp
	src/vitals_orbs.cpp
	src/vitals_status.cpp
	src/vitals_charges.cpp
	src/vitals_movement.cpp
	src/vitals_equipment.cpp
	src/vitals_party.cpp
	src/vitals_report.cpp
	src/vitals_text.cpp
	src/low_life_audio.cpp
	src/charge_chord.cpp
	src/status_effects.cpp
	src/speech_queue.cpp
	src/news.cpp
	src/news_board.cpp
	src/enemies_about.cpp
	src/minion_report.cpp
	src/summon_target.cpp
	src/party_reader.cpp
	src/equipment_census.cpp
	src/native_weapon_set.cpp
	src/weapon_swap.cpp
	src/weapon_swap_service.cpp
	src/weapon_swap_order.cpp
	src/skill_hotkey_service.cpp
	src/native_skill_hotkeys.cpp
	src/native_trade.cpp
	src/trade.cpp
	src/trade_service.cpp
	src/belt_reader.cpp
	src/native_belt.cpp
	src/skill_bar.cpp
	src/native_skill_bar.cpp
	src/native_skill_text.cpp
	src/skill_text_probe.cpp
	src/skill_bar_service.cpp
	src/native_status.cpp
	src/widgets.cpp
	src/auto_walk.cpp
	src/walk_obstacles.cpp
	src/standing_units.cpp
	src/detour_service.cpp
	src/level_detour.cpp
	src/level_route.cpp
	src/level_view.cpp
	src/known_ground.cpp
	src/known_ground_service.cpp
	src/party_trail.cpp
	src/pad_links.cpp
	src/combat_target.cpp
	src/current_target.cpp
	src/jump.cpp
	src/target_readout.cpp
	src/target_service.cpp
	src/explore_goal.cpp
	src/grid_jump.cpp
	src/key_repeat.cpp
	src/menu_cursor.cpp
	src/click_words.cpp
	src/menu_mouse.cpp
	src/native_sort.cpp
	src/native_class_choice.cpp
	src/native_list_rows.cpp
	src/native_skill_hand.cpp
	src/native_skill_icons.cpp
	src/native_pad_approach.cpp
	src/native_swap.cpp
	src/native_hover.cpp
	src/native_hit_chance.cpp
	src/native_waypoints.cpp
	src/native_quest_flags.cpp
	src/native_eclipse.cpp
	src/descriptions.cpp
	src/descriptions_bundle.cpp
	src/audio_description.cpp
	src/audio_description_script.cpp
	src/sealed_text.cpp
	src/native_buttons.cpp
	src/native_value_controls.cpp
	src/native_belt_rows.cpp
	src/native_belt_fill.cpp
	src/belt_fill.cpp
	src/native_actions.cpp
	src/native_object_use.cpp
	src/keyboard_service.cpp
	src/key_bindings.cpp
	src/play_requests.cpp
	src/describe_service.cpp
	src/describe_words.cpp
	src/skill_description.cpp
	src/skill_cast_plan.cpp
	src/hand_restore.cpp
	src/skill_press.cpp
	src/skill_aim.cpp
	src/kill_watch.cpp
	src/kill_notice.cpp
	src/progress_service.cpp
	src/cast_service.cpp
	src/skill_key_service.cpp
	src/skill_assign.cpp
	src/skill_assign_service.cpp
	src/skill_list_hand.cpp
	src/typing_guard.cpp
	src/key_watch.cpp
	src/game_keys.cpp
	src/game_keys_belt.cpp
	src/screen_keys.cpp
	src/screen_keys_watch.cpp
	src/keyboard_console.cpp
	src/hop_watch.cpp
	src/jump_service.cpp
	src/pack.cpp
	src/pack_words.cpp
	src/pack_service.cpp
	src/act_service.cpp
	src/own_drops.cpp
	src/own_drops_service.cpp
	src/player_items.cpp
	src/body_state.cpp
	src/act_watch.cpp
	src/act_outcome.cpp
	src/walk_leg.cpp
	src/steer_hold.cpp
	src/steer_service.cpp
	src/back_away.cpp
	src/away_course.cpp
	src/seen_ground.cpp
	src/walk_orders.cpp
	src/carried_walk.cpp
	src/movement_service.cpp
	src/look_due.cpp
	src/way_in.cpp
	src/way_out.cpp
	src/pad_watch.cpp
	src/combat_service.cpp
	src/fight_words.cpp
	src/level_memory.cpp
	src/play_scene.cpp
	src/hand_notice.cpp
	src/settings_menu.cpp
	src/settings_rows.cpp
	src/settings_groups_sound.cpp
	src/settings_groups_world.cpp
	src/settings_groups_play.cpp
	src/settings_groups_input.cpp
	src/settings_persist.cpp
	src/input_actions.cpp
	src/binding_store.cpp
	src/keyboard_menu.cpp
	src/menu_links.cpp
	src/menu_nearest.cpp
	src/menu_landing.cpp
	src/menu_scroll.cpp
	src/menu_order.cpp
	src/menu_cells.cpp
	src/menu_part.cpp
	src/menu_layer.cpp
	src/front_part.cpp
	src/item_lists.cpp
	src/item_part.cpp
	src/sort_report.cpp
	src/gold_moved.cpp
	src/hire_news_service.cpp
	src/skill_pad_ask.cpp
	src/gold_part.cpp
	src/rest_part.cpp
	src/menu_parts.cpp
	src/skill_tree_lists.cpp
	src/skill_tree_part.cpp
	src/menu_model.cpp
	src/menu_cursor_service.cpp
	src/menu_cursor_words.cpp
	src/place_words.cpp
	src/menu_arrow_log.cpp
	src/cursor_voice.cpp
	src/menu_controls.cpp
	src/menu_actions.cpp
	src/click_guard.cpp
	src/menu_keys.cpp
	src/settings_list.cpp
	src/settings_store.cpp
	plugin.rc
)
target_link_libraries(d2r-access PRIVATE D2RLPlugin::D2RLPlugin winmm version bcrypt)
d2rlplugin_embed_config(TARGET d2r-access FILE "${CMAKE_CURRENT_SOURCE_DIR}/d2r-access.toml")
# The descriptions, one file per language, sealed into the plugin at build time (docs/descriptions.md).
add_executable(seal-descriptions tools/seal-descriptions/seal_descriptions.cpp src/sealed_text.cpp)
target_include_directories(seal-descriptions PRIVATE src)
target_compile_features(seal-descriptions PRIVATE cxx_std_20)
target_compile_definitions(seal-descriptions PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(seal-descriptions PRIVATE bcrypt)
file(GLOB D2R_DESCRIPTION_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/descriptions/*.txt")
set(D2R_DESCRIPTIONS_SEALED "${CMAKE_CURRENT_BINARY_DIR}/descriptions.sealed")
set(D2R_DESCRIPTIONS_KEY "${CMAKE_CURRENT_BINARY_DIR}/generated/descriptions_key.h")
add_custom_command(OUTPUT "${D2R_DESCRIPTIONS_SEALED}" "${D2R_DESCRIPTIONS_KEY}"
	COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/generated"
	COMMAND seal-descriptions "${CMAKE_CURRENT_SOURCE_DIR}/data/descriptions" "${D2R_DESCRIPTIONS_SEALED}" "${D2R_DESCRIPTIONS_KEY}"
	DEPENDS seal-descriptions ${D2R_DESCRIPTION_FILES}
	VERBATIM)
# The cinematics' audio description, one file per edition and language, sealed the same way
# (docs/cinematics-audio-description.md).
file(GLOB D2R_AUDIODESC_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/audiodesc/*/*.txt" "${CMAKE_CURRENT_SOURCE_DIR}/data/audiodesc/speech.tsv" "${CMAKE_CURRENT_SOURCE_DIR}/data/audiodesc/subtitles.tsv")
set(D2R_AUDIODESC_SEALED "${CMAKE_CURRENT_BINARY_DIR}/audiodesc.sealed")
set(D2R_AUDIODESC_KEY "${CMAKE_CURRENT_BINARY_DIR}/generated/audiodesc_key.h")
add_custom_command(OUTPUT "${D2R_AUDIODESC_SEALED}" "${D2R_AUDIODESC_KEY}"
	COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/generated"
	COMMAND seal-descriptions "${CMAKE_CURRENT_SOURCE_DIR}/data/audiodesc" "${D2R_AUDIODESC_SEALED}" "${D2R_AUDIODESC_KEY}" AudioDescriptionKey
	DEPENDS seal-descriptions ${D2R_AUDIODESC_FILES}
	VERBATIM)
set(D2R_DESCRIPTIONS_RC "${CMAKE_CURRENT_BINARY_DIR}/descriptions.rc")
file(CONFIGURE OUTPUT "${D2R_DESCRIPTIONS_RC}" CONTENT
	"DESCRIPTIONS RCDATA \"${D2R_DESCRIPTIONS_SEALED}\"\nAUDIODESC RCDATA \"${D2R_AUDIODESC_SEALED}\"\n")
set_property(SOURCE "${D2R_DESCRIPTIONS_RC}" APPEND PROPERTY OBJECT_DEPENDS "${D2R_DESCRIPTIONS_SEALED};${D2R_AUDIODESC_SEALED}")
# Every seal makes a new key, so the file that compiles the keys in must follow it. Stated here rather
# than left to ninja's header scan, which misses it when the compiler's "including file" note comes in
# another code page than the one detected at configure time (Spanish MSVC: the 2026-11-01 build
# embedded a stale key, "the sealed words were altered", 0 scripts).
set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/descriptions_bundle.cpp" APPEND PROPERTY OBJECT_DEPENDS "${D2R_DESCRIPTIONS_KEY};${D2R_AUDIODESC_KEY}")
target_sources(d2r-access PRIVATE "${D2R_DESCRIPTIONS_RC}" "${D2R_DESCRIPTIONS_KEY}" "${D2R_AUDIODESC_KEY}")
target_include_directories(d2r-access PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_include_directories(d2r-access PRIVATE "${PRISM_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/src")
set_target_properties(d2r-access PROPERTIES
	CXX_STANDARD 20
	CXX_STANDARD_REQUIRED TRUE
	CXX_EXTENSIONS FALSE
	OUTPUT_NAME "d2rl-d2r-access"
)
target_compile_definitions(d2r-access PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
# The release name spoken at start (build.ps1 -Release); empty for a local build.
set(D2R_ACCESS_RELEASE "" CACHE STRING "Release name spoken at start; empty for a local build")
set_property(SOURCE src/plugin.cpp APPEND PROPERTY COMPILE_DEFINITIONS "D2R_ACCESS_RELEASE=\"${D2R_ACCESS_RELEASE}\"")
# The code dump at the main menu is for local builds; a published release never writes it.
if(D2R_ACCESS_RELEASE STREQUAL "")
	set_property(SOURCE src/code_dump.cpp src/focus_probe.cpp APPEND PROPERTY COMPILE_DEFINITIONS D2R_ACCESS_LOCAL_BUILD=1)
endif()
if(MSVC)
	target_compile_options(d2r-access PRIVATE /W4 /permissive- /EHsc /utf-8)
endif()

# D2RAccess.exe: starts the game through a short online license check (docs/launcher.md).
add_executable(D2RAccess WIN32
	launcher/launcher_main.cpp
	launcher/launcher_logic.cpp
	launcher/launcher_log.cpp
	launcher/launcher_ocr.cpp
	launcher/link_code.cpp
	launcher/launcher_speech.cpp
	launcher/launcher_system.cpp
	src/speech_strings.cpp
)
target_include_directories(D2RAccess PRIVATE launcher src "${PRISM_DIR}/include")
target_compile_definitions(D2RAccess PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_link_libraries(D2RAccess PRIVATE shell32 ole32 advapi32 user32 gdi32 oleaut32 runtimeobject delayimp)
# The WinRT libraries of its OCR load only when it runs, so a system without them still starts the launcher.
set(D2R_ACCESS_WINRT_DLLS api-ms-win-core-winrt-l1-1-0.dll api-ms-win-core-winrt-error-l1-1-1.dll)
list(TRANSFORM D2R_ACCESS_WINRT_DLLS PREPEND "/DELAYLOAD:" OUTPUT_VARIABLE D2R_ACCESS_WINRT_DELAYLOAD)
target_link_options(D2RAccess PRIVATE ${D2R_ACCESS_WINRT_DELAYLOAD})
list(JOIN D2R_ACCESS_WINRT_DLLS "\",\"" D2R_ACCESS_WINRT_NAMES)
set_property(SOURCE launcher/launcher_ocr.cpp APPEND PROPERTY COMPILE_DEFINITIONS "D2R_ACCESS_WINRT_DLLS=\"${D2R_ACCESS_WINRT_NAMES}\"")
set_target_properties(D2RAccess PROPERTIES
	CXX_STANDARD 20
	CXX_STANDARD_REQUIRED TRUE
	CXX_EXTENSIONS FALSE
	MSVC_RUNTIME_LIBRARY "MultiThreaded"
)
if(MSVC)
	target_compile_options(D2RAccess PRIVATE /W4 /permissive- /EHsc /utf-8)
endif()
# Best effort: the game folder may be absent or the launcher running.
add_custom_command(TARGET D2RAccess POST_BUILD
	COMMAND "${CMAKE_COMMAND}" "-DSOURCE=$<TARGET_FILE:D2RAccess>" "-DDEST_DIR=${D2R_GAME_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BestEffortCopy.cmake"
	COMMENT "Copying D2RAccess.exe to ${D2R_GAME_DIR}"
	VERBATIM
)

include(CTest)
include(cmake/GroundItems.cmake)
# Each shared src/*.cpp is compiled once as an OBJECT library; a test links the objects of exactly
# the src files it lists, so stubs for unlisted sources keep working. Other sources stay direct.
function(d2r_test name test_source)
	set(direct ${test_source})
	set(objects)
	foreach(source IN LISTS ARGN)
		if(source MATCHES "^src/(.+)\\.cpp$")
			set(object "testobj-${CMAKE_MATCH_1}")
			if(NOT TARGET ${object})
				add_library(${object} OBJECT ${source})
				target_include_directories(${object} PRIVATE src)
				target_link_libraries(${object} PRIVATE D2RLPlugin::D2RLPlugin)
				target_compile_features(${object} PRIVATE cxx_std_20)
				target_compile_definitions(${object} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
				if(MSVC)
					target_compile_options(${object} PRIVATE /W4 /permissive- /EHsc /utf-8)
				endif()
			endif()
			list(APPEND objects ${object})
		else()
			list(APPEND direct ${source})
		endif()
	endforeach()
	add_executable(${name} ${direct})
	target_include_directories(${name} PRIVATE src)
	target_compile_features(${name} PRIVATE cxx_std_20)
	target_compile_definitions(${name} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
	if(MSVC)
		target_compile_options(${name} PRIVATE /W4 /permissive- /EHsc /utf-8)
	endif()
	if(objects)
		target_link_libraries(${name} PRIVATE ${objects})
	endif()
endfunction()

if(BUILD_TESTING)
	d2r_test(callback-boundary-tests tests/callback_boundary_tests.cpp tests/allocation_failure.cpp src/navigation_grid.cpp src/collision_world.cpp)
	add_test(NAME callback-boundary COMMAND callback-boundary-tests)
	d2r_test(ui-thread-pump-tests tests/ui_thread_pump_tests.cpp tests/allocation_failure.cpp src/ui_thread_pump.cpp src/async_log.cpp)
	target_link_libraries(ui-thread-pump-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME ui-thread-pump COMMAND ui-thread-pump-tests)
	add_library(process-lifetime-fixture SHARED tests/process_lifetime_fixture.cpp)
	target_include_directories(process-lifetime-fixture PRIVATE src)
	target_compile_features(process-lifetime-fixture PRIVATE cxx_std_20)
	add_executable(process-lifetime-tests tests/process_lifetime_tests.cpp)
	target_include_directories(process-lifetime-tests PRIVATE src)
	target_compile_features(process-lifetime-tests PRIVATE cxx_std_20)
	add_dependencies(process-lifetime-tests process-lifetime-fixture)
	add_test(NAME process-lifetime COMMAND process-lifetime-tests $<TARGET_FILE:process-lifetime-fixture>)
	if(MSVC)
		foreach(target callback-boundary-tests ui-thread-pump-tests process-lifetime-fixture process-lifetime-tests)
			target_compile_options(${target} PRIVATE /W4 /permissive- /EHsc /utf-8)
			target_compile_definitions(${target} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
		endforeach()
	endif()
	d2r_test(attack-reach-tests tests/attack_reach_tests.cpp src/attack_reach.cpp src/entity_cues.cpp src/combat_target.cpp src/auto_walk.cpp src/navigation_grid.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME attack-reach COMMAND attack-reach-tests)
	d2r_test(crosshair-tests tests/crosshair_tests.cpp src/crosshair.cpp src/entity_cues.cpp src/combat_target.cpp src/auto_walk.cpp src/navigation_grid.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME crosshair COMMAND crosshair-tests)
	d2r_test(death-place-tests tests/death_place_tests.cpp src/death_place.cpp src/speech_strings.cpp)
	add_test(NAME death-place COMMAND death-place-tests)
	d2r_test(binding-store-tests tests/binding_store_tests.cpp src/binding_store.cpp)
	add_test(NAME binding-store COMMAND binding-store-tests)
	d2r_test(boss-life-tests tests/boss_life_tests.cpp src/boss_life.cpp src/vitals.cpp)
	add_test(NAME boss-life COMMAND boss-life-tests)
	d2r_test(tutorial-tests tests/tutorial_tests.cpp src/tutorial.cpp src/tutorial_text.cpp src/key_bindings.cpp)
	target_link_libraries(tutorial-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME tutorial COMMAND tutorial-tests)
	d2r_test(tutorial-service-tests tests/tutorial_service_tests.cpp ${TUTORIAL_SERVICE} src/tutorial.cpp src/tutorial_text.cpp src/speech_strings.cpp src/key_bindings.cpp src/async_log.cpp)
	target_link_libraries(tutorial-service-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME tutorial-service COMMAND tutorial-service-tests)
	d2r_test(inventory-arrivals-tests tests/inventory_arrivals_tests.cpp src/inventory_arrivals.cpp)
	add_test(NAME inventory-arrivals COMMAND inventory-arrivals-tests)
	d2r_test(inventory-moves-tests tests/inventory_moves_tests.cpp src/inventory_moves.cpp)
	add_test(NAME inventory-moves COMMAND inventory-moves-tests)
	d2r_test(item-hand-tests tests/item_hand_tests.cpp src/item_hand.cpp)
	add_test(NAME item-hand COMMAND item-hand-tests)
	d2r_test(phrase-tests tests/phrase_tests.cpp src/phrase.cpp)
	add_test(NAME phrase COMMAND phrase-tests)
	d2r_test(panel-audit-tests tests/panel_audit_tests.cpp src/panel_audit.cpp)
	add_test(NAME panel-audit COMMAND panel-audit-tests)
	d2r_test(panel-state-tests tests/panel_state_tests.cpp src/panel_state.cpp)
	add_test(NAME panel-state COMMAND panel-state-tests)
	d2r_test(popup-scroll-tests tests/popup_scroll_tests.cpp src/popup_scroll.cpp)
	add_test(NAME popup-scroll COMMAND popup-scroll-tests)
	d2r_test(passages-tests tests/passages_tests.cpp src/passages.cpp)
	add_test(NAME passages COMMAND passages-tests)
	d2r_test(places-tests tests/places_tests.cpp src/places.cpp)
	add_test(NAME places COMMAND places-tests)
	d2r_test(doorways-tests tests/doorways_tests.cpp src/doorways.cpp src/secret_doors.cpp src/rooms.cpp src/collision_world.cpp src/speech_strings.cpp)
	target_link_libraries(doorways-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME doorways COMMAND doorways-tests)
	# Full-resolution native body connectivity.
	d2r_test(route-finder-tests tests/route_finder_tests.cpp src/route_finder.cpp src/collision_world.cpp)
	add_test(NAME route-finder COMMAND route-finder-tests)
	# The exploration memory (seen/visited rooms) and its disk form.
	d2r_test(exploration-tests tests/exploration_tests.cpp src/explored_rooms.cpp src/explored_store.cpp src/explored_store_worker.cpp src/room_floor.cpp src/navigation_grid.cpp src/collision_world.cpp src/native_rooms.cpp src/native_memory.cpp)
	add_test(NAME exploration COMMAND exploration-tests)
	d2r_test(zone-transitions-tests tests/zone_transitions_tests.cpp src/zone_transitions.cpp src/passages.cpp src/rooms.cpp src/collision_world.cpp)
	add_test(NAME zone-transitions COMMAND zone-transitions-tests)
	d2r_test(navigation-grid-tests tests/navigation_grid_tests.cpp src/navigation_grid.cpp src/collision_world.cpp)
	add_test(NAME navigation-grid COMMAND navigation-grid-tests)
	d2r_test(rooms-tests tests/rooms_tests.cpp src/rooms.cpp src/collision_world.cpp)
	add_test(NAME rooms COMMAND rooms-tests)
	d2r_test(spoken-direction-tests tests/spoken_direction_tests.cpp src/spoken_direction.cpp src/speech_strings.cpp)
	add_test(NAME spoken-direction COMMAND spoken-direction-tests)
	d2r_test(room-sides-tests tests/room_sides_tests.cpp src/room_sides.cpp src/spoken_direction.cpp src/speech_strings.cpp)
	add_test(NAME room-sides COMMAND room-sides-tests)
	d2r_test(terrain-overview-tests tests/terrain_overview_tests.cpp src/terrain_overview.cpp src/target_readout.cpp src/spoken_direction.cpp src/explored_rooms.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME terrain-overview COMMAND terrain-overview-tests)
	d2r_test(teleport-aim-tests tests/teleport_aim_tests.cpp src/teleport_aim.cpp src/collision_world.cpp)
	add_test(NAME teleport-aim COMMAND teleport-aim-tests)
	d2r_test(cast-service-tests tests/cast_service_tests.cpp src/cast_service.cpp src/current_target.cpp src/teleport_aim.cpp src/skill_aim.cpp src/auto_walk.cpp src/combat_target.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp src/async_log.cpp)
	target_link_libraries(cast-service-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME cast-service COMMAND cast-service-tests)
	d2r_test(controller-help-tests tests/controller_help_tests.cpp src/native_controller_help.cpp src/controller_text.cpp src/native_memory.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(controller-help-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME controller-help COMMAND controller-help-tests)
	d2r_test(skill-bar-tests tests/skill_bar_tests.cpp src/skill_bar.cpp src/controller_text.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(skill-bar-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME skill-bar COMMAND skill-bar-tests)
	d2r_test(native-cursor-gesture-tests tests/native_cursor_gesture_tests.cpp src/native_cursor_gesture.cpp)
	add_test(NAME native-cursor-gesture COMMAND native-cursor-gesture-tests)
	d2r_test(skill-navigation-tests tests/skill_navigation_tests.cpp src/skill_grid.cpp src/skill_navigation.cpp src/progression_text.cpp src/ui_text.cpp src/speech_strings.cpp src/async_log.cpp)
	target_link_libraries(skill-navigation-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME skill-navigation COMMAND skill-navigation-tests)
	d2r_test(native-focus-tests tests/native_focus_tests.cpp src/native_focus.cpp)
	d2r_test(frontend-native-fallback-tests tests/frontend_native_fallback_tests.cpp src/frontend_native_fallback.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_include_directories(frontend-native-fallback-tests PRIVATE src tests)
	add_test(NAME frontend-native-fallback-tests COMMAND frontend-native-fallback-tests)
	d2r_test(multiplayer-lists-tests tests/multiplayer_lists_tests.cpp src/multiplayer_lists.cpp src/menu_part.cpp src/speech_strings.cpp)
	add_test(NAME multiplayer-lists COMMAND multiplayer-lists-tests)
	d2r_test(multiplayer-status-tests tests/multiplayer_status_tests.cpp src/multiplayer_status.cpp)
	target_include_directories(multiplayer-status-tests PRIVATE src tests)
	add_test(NAME multiplayer-status COMMAND multiplayer-status-tests)
	d2r_test(menu-navigation-policy-tests tests/menu_navigation_policy_tests.cpp src/menu_navigation_policy.cpp)
	target_include_directories(menu-navigation-policy-tests PRIVATE src tests)
	add_test(NAME menu-navigation-policy COMMAND menu-navigation-policy-tests)
	d2r_test(menu-navigation-tests tests/menu_navigation_tests.cpp src/menu_navigation.cpp src/menu_navigation_policy.cpp)
	target_link_libraries(menu-navigation-tests PRIVATE D2RLPlugin::D2RLPlugin)
	target_include_directories(menu-navigation-tests PRIVATE src tests)
	add_test(NAME menu-navigation COMMAND menu-navigation-tests)
	d2r_test(pad-typing-tests tests/pad_typing_tests.cpp src/pad_typing.cpp src/game_window.cpp src/speech_strings.cpp)
	target_link_libraries(pad-typing-tests PRIVATE D2RLPlugin::D2RLPlugin)
	target_include_directories(pad-typing-tests PRIVATE src tests)
	add_test(NAME pad-typing COMMAND pad-typing-tests)
	target_link_libraries(native-focus-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME native-focus COMMAND native-focus-tests)
	d2r_test(progression-tests tests/progression_tests.cpp src/native_progression.cpp src/progression_text.cpp src/tooltip_text.cpp src/controller_text.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(progression-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME progression COMMAND progression-tests)
	d2r_test(skill-prerequisite-tests tests/skill_prerequisite_tests.cpp)
	add_test(NAME skill-prerequisites COMMAND skill-prerequisite-tests)
	d2r_test(native-wall-slide-tests tests/native_wall_slide_tests.cpp src/native_wall_slide.cpp src/native_memory.cpp)
	target_link_libraries(native-wall-slide-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME native-wall-slide COMMAND native-wall-slide-tests)
	d2r_test(wall-slide-service-tests tests/wall_slide_service_tests.cpp src/wall_slide_service.cpp src/passage_squeeze.cpp src/collision_world.cpp src/speech_strings.cpp)
	target_link_libraries(wall-slide-service-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME wall-slide-service COMMAND wall-slide-service-tests)
	d2r_test(entity-cues-tests tests/entity_cues_tests.cpp src/entity_cues.cpp src/combat_target.cpp src/auto_walk.cpp src/navigation_grid.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME entity-cues COMMAND entity-cues-tests)
	d2r_test(entity-cue-audio-tests tests/entity_cue_audio_tests.cpp src/entity_cue_synth.cpp)
	target_link_libraries(entity-cue-audio-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME entity-cue-audio COMMAND entity-cue-audio-tests)
	d2r_test(entity-cue-service-tests tests/entity_cue_service_tests.cpp src/game_session.cpp src/entity_cue_service.cpp src/attack_reach.cpp src/crosshair.cpp src/entity_cues.cpp src/combat_target.cpp src/auto_walk.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp src/async_log.cpp src/tutorial.cpp)
	target_link_libraries(entity-cue-service-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME entity-cue-service COMMAND entity-cue-service-tests)
	d2r_test(entity-model-tests tests/entity_model_tests.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME entity-model COMMAND entity-model-tests)
	d2r_test(town-npcs-tests tests/town_npcs_tests.cpp src/town_npcs.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME town-npcs COMMAND town-npcs-tests)
	d2r_test(npc-spawn-rules-tests tests/npc_spawn_rules_tests.cpp src/npc_spawn_rules.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME npc-spawn-rules COMMAND npc-spawn-rules-tests)
	d2r_test(quest-bosses-tests tests/quest_bosses_tests.cpp src/quest_bosses.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME quest-bosses COMMAND quest-bosses-tests)
	d2r_test(map-survey-tests tests/map_survey_tests.cpp src/map_survey.cpp src/npc_proximity.cpp src/target_readout.cpp src/spoken_direction.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp src/native_rooms.cpp src/native_memory.cpp)
	add_test(NAME map-survey COMMAND map-survey-tests)
	d2r_test(map-survey-reach-tests tests/map_survey_reach_tests.cpp src/map_survey_reach.cpp src/map_survey.cpp src/room_catalogue.cpp src/room_graph.cpp src/npc_proximity.cpp src/target_readout.cpp src/spoken_direction.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp src/native_rooms.cpp src/native_memory.cpp src/async_log.cpp)
	target_link_libraries(map-survey-reach-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME map-survey-reach COMMAND map-survey-reach-tests)
	d2r_test(npc-proximity-tests tests/npc_proximity_tests.cpp src/npc_proximity.cpp src/target_readout.cpp src/spoken_direction.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME npc-proximity COMMAND npc-proximity-tests)
	d2r_test(target-sight-tests tests/target_sight_tests.cpp src/target_sight.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME target-sight COMMAND target-sight-tests)
	d2r_test(native-entities-tests tests/native_entities_tests.cpp ${NATIVE_ENTITIES} src/native_pets.cpp src/town_npcs.cpp src/npc_spawn_rules.cpp src/quest_bosses.cpp src/quest_seals.cpp src/monster_plate.cpp src/native_level_exits.cpp src/native_preset_map.cpp src/native_level_areas.cpp src/level_areas.cpp src/room_graph.cpp src/native_rooms.cpp src/native_drlg.cpp src/navigation_grid.cpp src/native_ground_items.cpp src/ground_items.cpp src/ground_item_text.cpp src/native_memory.cpp src/ui_text.cpp src/speech_strings.cpp src/async_log.cpp src/entity_model.cpp src/collision_world.cpp src/native_quest_flags.cpp)
	target_link_libraries(native-entities-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME native-entities COMMAND native-entities-tests)
	d2r_test(entity-scene-tests tests/entity_scene_tests.cpp ${NATIVE_ENTITIES} src/town_npcs.cpp src/npc_spawn_rules.cpp src/quest_bosses.cpp src/quest_seals.cpp src/monster_plate.cpp src/native_level_exits.cpp src/level_areas.cpp src/room_graph.cpp src/native_rooms.cpp src/navigation_grid.cpp src/native_ground_items.cpp src/ground_items.cpp src/ground_item_text.cpp src/native_memory.cpp src/ui_text.cpp src/speech_strings.cpp src/async_log.cpp src/entity_model.cpp src/collision_world.cpp)
	target_link_libraries(entity-scene-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME entity-scene COMMAND entity-scene-tests)
	d2r_test(play-screen-tests tests/play_screen_tests.cpp src/play_screen.cpp src/game_window.cpp src/panel_state.cpp)
	target_link_libraries(play-screen-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME play-screen COMMAND play-screen-tests)
	d2r_test(game-session-tests tests/game_session_tests.cpp src/game_session.cpp)
	target_link_libraries(game-session-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME game-session COMMAND game-session-tests)
	d2r_test(service-table-tests tests/service_table_tests.cpp)
	add_test(NAME service-table COMMAND service-table-tests)
	d2r_test(update-answer-tests tests/update_answer_tests.cpp)
	add_test(NAME update-answer COMMAND update-answer-tests)
	d2r_test(native-world-tests tests/native_world_tests.cpp src/native_world.cpp src/held_place.cpp src/native_memory.cpp src/collision_world.cpp src/mod_config.cpp src/async_log.cpp)
	target_link_libraries(native-world-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME native-world COMMAND native-world-tests)
	# The speech tables: one per game locale, matched against English.
	d2r_test(speech-strings-tests tests/speech_strings_tests.cpp src/speech_strings.cpp)
	add_test(NAME speech-strings COMMAND speech-strings-tests)

	d2r_test(launcher-logic-tests tests/launcher_logic_tests.cpp launcher/launcher_logic.cpp)
	target_include_directories(launcher-logic-tests PRIVATE launcher)
	add_test(NAME launcher-logic COMMAND launcher-logic-tests)

	d2r_test(link-code-tests tests/link_code_tests.cpp launcher/link_code.cpp launcher/launcher_logic.cpp)
	target_include_directories(link-code-tests PRIVATE launcher)
	add_test(NAME link-code COMMAND link-code-tests)



	d2r_test(lootables-tests tests/lootables_tests.cpp)
	add_test(NAME lootables COMMAND lootables-tests)
	d2r_test(item-sizes-tests tests/item_sizes_tests.cpp)
	add_test(NAME item-sizes COMMAND item-sizes-tests)
	d2r_test(cairn-stones-tests tests/cairn_stones_tests.cpp)
	add_test(NAME cairn-stones COMMAND cairn-stones-tests)
	d2r_test(native-cairn-cache-tests tests/native_cairn_cache_tests.cpp)
	add_test(NAME native-cairn-cache COMMAND native-cairn-cache-tests)
	d2r_test(quest-seals-tests tests/quest_seals_tests.cpp src/quest_seals.cpp src/speech_strings.cpp)
	add_test(NAME quest-seals COMMAND quest-seals-tests)
	d2r_test(cairn-scroll-service-tests tests/cairn_scroll_service_tests.cpp src/cairn_scroll_service.cpp src/speech_strings.cpp)
	target_link_libraries(cairn-scroll-service-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME cairn-scroll-service COMMAND cairn-scroll-service-tests)
	d2r_test(ui-text-tests tests/ui_text_tests.cpp src/ui_text.cpp src/speech_strings.cpp)
	d2r_test(native-level-exits-tests tests/native_level_exits_tests.cpp src/native_level_exits.cpp src/native_memory.cpp)
	add_test(NAME native-level-exits COMMAND native-level-exits-tests)
	d2r_test(native-level-areas-tests tests/native_level_areas_tests.cpp src/native_level_areas.cpp src/level_areas.cpp src/room_graph.cpp src/native_rooms.cpp src/native_memory.cpp src/navigation_grid.cpp src/collision_world.cpp)
	add_test(NAME native-level-areas COMMAND native-level-areas-tests)
	d2r_test(native-rooms-tests tests/native_rooms_tests.cpp src/native_rooms.cpp src/native_memory.cpp)
	add_test(NAME native-rooms COMMAND native-rooms-tests)
	d2r_test(room-graph-tests tests/room_graph_tests.cpp src/room_graph.cpp src/native_rooms.cpp src/native_memory.cpp src/navigation_grid.cpp src/collision_world.cpp)
	add_test(NAME room-graph COMMAND room-graph-tests)
	d2r_test(room-catalogue-tests tests/room_catalogue_tests.cpp src/room_catalogue.cpp src/room_graph.cpp src/navigation_grid.cpp src/native_rooms.cpp src/native_memory.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME room-catalogue COMMAND room-catalogue-tests)
	d2r_test(navigation-policy-tests tests/navigation_policy_tests.cpp src/navigation_policy.cpp src/route_start.cpp src/level_route.cpp src/route_finder.cpp src/room_graph.cpp src/native_rooms.cpp src/native_memory.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME navigation-policy COMMAND navigation-policy-tests)
	d2r_test(native-drlg-tests tests/native_drlg_tests.cpp src/native_drlg.cpp src/native_memory.cpp)
	add_test(NAME native-drlg COMMAND native-drlg-tests)
	# The stock automap's current layer: cell decoding and the guarded tree walk.
	d2r_test(automap-tests tests/automap_tests.cpp src/automap_cells.cpp)
	add_test(NAME automap COMMAND automap-tests)
	d2r_test(corpse-memory-tests tests/corpse_memory_tests.cpp src/corpse_memory.cpp src/room_graph.cpp src/navigation_grid.cpp src/native_rooms.cpp src/native_memory.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME corpse-memory COMMAND corpse-memory-tests)
	add_test(NAME ui-text COMMAND ui-text-tests)
	d2r_test(native-memory-tests tests/native_memory_tests.cpp src/native_memory.cpp)
	add_test(NAME native-memory COMMAND native-memory-tests)
	d2r_test(native-ui-tests tests/native_ui_tests.cpp src/native_ui.cpp src/native_memory.cpp src/ui_text.cpp src/speech_strings.cpp src/localization.cpp src/quest_log.cpp)
	target_link_libraries(native-ui-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME native-ui COMMAND native-ui-tests)
	d2r_test(layout-check-tests tests/layout_check_tests.cpp src/native_memory.cpp)
	target_link_libraries(layout-check-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME layout-check COMMAND layout-check-tests)
	d2r_test(feature-report-tests tests/feature_report_tests.cpp src/feature_report.cpp src/speech_strings.cpp)
	target_compile_definitions(feature-report-tests PRIVATE D2R_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src")
	add_test(NAME feature-report COMMAND feature-report-tests)
	d2r_test(game-text-reader-tests tests/game_text_reader_tests.cpp src/game_session.cpp src/async_log.cpp src/game_text_reader.cpp src/cursor_voice.cpp src/place_speech.cpp src/covered_message.cpp src/dialogue_voice.cpp src/native_memory.cpp src/ui_text.cpp src/ui_notifications.cpp src/speech_strings.cpp src/descriptions.cpp src/controller_text.cpp)
	target_link_libraries(game-text-reader-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME game-text-reader COMMAND game-text-reader-tests)
	d2r_test(dialogue-voice-tests tests/dialogue_voice_tests.cpp src/dialogue_voice.cpp src/npc_speech.cpp src/ui_text.cpp src/speech_strings.cpp)
	add_test(NAME dialogue-voice COMMAND dialogue-voice-tests)
	d2r_test(ui-notifications-tests tests/ui_notifications_tests.cpp src/ui_notifications.cpp src/ui_text.cpp src/speech_strings.cpp src/controller_text.cpp)
	add_test(NAME ui-notifications COMMAND ui-notifications-tests)
	d2r_test(native-tooltips-tests tests/native_tooltips_tests.cpp src/native_tooltips.cpp src/native_memory.cpp)
	target_link_libraries(native-tooltips-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME native-tooltips COMMAND native-tooltips-tests)
	d2r_test(tooltip-delay-tests tests/tooltip_delay_tests.cpp src/tooltip_delay.cpp src/native_memory.cpp src/async_log.cpp)
	target_link_libraries(tooltip-delay-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME tooltip-delay COMMAND tooltip-delay-tests)
	d2r_test(character-stats-tests tests/character_stats_tests.cpp src/character_stats.cpp src/character_stats_reader.cpp src/click_words.cpp src/mercenary_stats.cpp src/native_memory.cpp src/tooltip_text.cpp src/controller_text.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(character-stats-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME character-stats COMMAND character-stats-tests)
	d2r_test(advanced-stats-tests tests/advanced_stats_tests.cpp src/advanced_stats_reader.cpp src/mercenary_stats.cpp src/character_stats.cpp src/character_stats_reader.cpp src/click_words.cpp src/tooltip_text.cpp src/controller_text.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(advanced-stats-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME advanced-stats COMMAND advanced-stats-tests)
	d2r_test(hire-stats-tests tests/hire_stats_tests.cpp src/hire_stats.cpp src/tooltip_text.cpp src/controller_text.cpp src/ui_text.cpp src/speech_strings.cpp src/async_log.cpp)
	target_link_libraries(hire-stats-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME hire-stats COMMAND hire-stats-tests)
	d2r_test(interaction-reader-tests tests/interaction_reader_tests.cpp src/async_log.cpp src/interaction_reader.cpp src/on_demand_reader.cpp src/inventory_place.cpp src/item_words.cpp src/item_tooltip_reader.cpp src/item_hand_reader.cpp src/tooltip_match.cpp src/skill_branch_reader.cpp src/world_label_reader.cpp src/mercenary_reader.cpp src/waypoint_reader.cpp src/cursor_voice.cpp src/place_speech.cpp src/phrase.cpp src/cube_state.cpp src/monster_names.cpp src/item_hand.cpp src/click_words.cpp src/equip_attempt.cpp src/ground_item_text.cpp src/panel_state.cpp src/control_hints.cpp src/progression_text.cpp src/tooltip_text.cpp src/ui_text.cpp src/speech_strings.cpp src/belt_reader.cpp src/controller_text.cpp src/stash_count.cpp)
	target_link_libraries(interaction-reader-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME interaction-reader COMMAND interaction-reader-tests)
	d2r_test(inventory-cursor-tests tests/inventory_cursor_tests.cpp src/inventory_cursor.cpp)
	target_link_libraries(inventory-cursor-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME inventory-cursor COMMAND inventory-cursor-tests)
	d2r_test(async-log-tests tests/async_log_tests.cpp tests/allocation_failure.cpp src/async_log.cpp)
	target_link_libraries(async-log-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME async-log COMMAND async-log-tests)
	d2r_test(equip-attempt-tests tests/equip_attempt_tests.cpp src/equip_attempt.cpp)
	add_test(NAME equip-attempt COMMAND equip-attempt-tests)
	d2r_test(answer-wait-tests tests/answer_wait_tests.cpp)
	add_test(NAME answer-wait COMMAND answer-wait-tests)
	d2r_test(belt-fill-watch-tests tests/belt_fill_watch_tests.cpp)
	add_test(NAME belt-fill-watch COMMAND belt-fill-watch-tests)
	d2r_test(press-gate-tests tests/press_gate_tests.cpp)
	add_test(NAME press-gate COMMAND press-gate-tests)
	d2r_test(swap-answer-tests tests/swap_answer_tests.cpp)
	add_test(NAME swap-answer COMMAND swap-answer-tests)
	d2r_test(tooltip-text-tests tests/tooltip_text_tests.cpp src/tooltip_text.cpp src/controller_text.cpp src/ui_text.cpp src/speech_strings.cpp)
	add_test(NAME tooltip-text COMMAND tooltip-text-tests)
	d2r_test(tab-reader-tests tests/tab_reader_tests.cpp src/tab_reader.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(tab-reader-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME tab-reader COMMAND tab-reader-tests)
	d2r_test(text-field-edit-tests tests/text_field_edit_tests.cpp src/text_field_edit.cpp src/speech_strings.cpp)
	add_test(NAME text-field-edit COMMAND text-field-edit-tests)
	d2r_test(box-typing-tests tests/box_typing_tests.cpp src/box_typing.cpp)
	add_test(NAME box-typing COMMAND box-typing-tests)
	d2r_test(grid-edge-tests tests/grid_edge_tests.cpp src/grid_edge.cpp)
	add_test(NAME grid-edge COMMAND grid-edge-tests)
	d2r_test(stash-count-tests tests/stash_count_tests.cpp src/stash_count.cpp)
	target_link_libraries(stash-count-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME stash-count COMMAND stash-count-tests)
	d2r_test(native-stash-pages-tests tests/native_stash_pages_tests.cpp src/native_memory.cpp src/async_log.cpp)
	target_link_libraries(native-stash-pages-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_test(NAME native-stash-pages COMMAND native-stash-pages-tests)
	d2r_test(stash-pages-tests tests/stash_pages_tests.cpp src/stash_pages.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(stash-pages-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME stash-pages COMMAND stash-pages-tests)
	d2r_test(quest-log-tests tests/quest_log_tests.cpp src/quest_log.cpp)
	add_test(NAME quest-log COMMAND quest-log-tests)
	d2r_test(quest-progress-tests tests/quest_progress_tests.cpp src/quest_progress.cpp src/quest_log.cpp src/ui_text.cpp src/speech_strings.cpp)
	add_test(NAME quest-progress COMMAND quest-progress-tests)
	d2r_test(vitals-tests tests/vitals_tests.cpp src/vitals.cpp)
	add_test(NAME vitals COMMAND vitals-tests)
	d2r_test(vitals-text-tests tests/vitals_text_tests.cpp src/vitals_text.cpp src/vitals.cpp src/target_readout.cpp src/spoken_direction.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME vitals-text COMMAND vitals-text-tests)
	d2r_test(status-effects-tests tests/status_effects_tests.cpp src/status_effects.cpp)
	add_test(NAME status-effects COMMAND status-effects-tests)
	d2r_test(charge-tracker-tests tests/charge_tracker_tests.cpp)
	add_test(NAME charge-tracker COMMAND charge-tracker-tests)
	d2r_test(charge-chord-tests tests/charge_chord_tests.cpp)
	add_test(NAME charge-chord COMMAND charge-chord-tests)
	d2r_test(news-board-tests tests/news_board_tests.cpp src/news_board.cpp src/phrase.cpp src/speech_strings.cpp)
	add_test(NAME news-board COMMAND news-board-tests)
	d2r_test(news-play-tests tests/news_play_tests.cpp src/pack.cpp src/pack_words.cpp src/pack_service.cpp src/news.cpp src/news_board.cpp src/enemies_about.cpp src/kill_notice.cpp src/kill_watch.cpp src/target_service.cpp src/current_target.cpp src/phrase.cpp src/combat_target.cpp src/attack_reach.cpp src/entity_cues.cpp src/auto_walk.cpp src/navigation_grid.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp src/async_log.cpp)
	target_link_libraries(news-play-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME news-play COMMAND news-play-tests)
	d2r_test(call-timing-tests tests/call_timing_tests.cpp)
	add_test(NAME call-timing COMMAND call-timing-tests)
	d2r_test(speech-queue-tests tests/speech_queue_tests.cpp src/speech_queue.cpp)
	add_test(NAME speech-queue COMMAND speech-queue-tests)
	# The whole sink, its thread included, on a stand-in for PRISM whose calls take as long as NVDA's.
	add_library(fake-prism SHARED tests/fake_prism.cpp)
	target_include_directories(fake-prism PRIVATE "${PRISM_DIR}/include")
	target_compile_features(fake-prism PRIVATE cxx_std_20)
	set_target_properties(fake-prism PROPERTIES OUTPUT_NAME prism
		RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fake-prism/d2r-access/prism" ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fake-prism")
	d2r_test(screen-reader-tests tests/screen_reader_tests.cpp src/speech_queue.cpp src/async_log.cpp)
	target_sources(screen-reader-tests PRIVATE src/screen_reader.cpp)
	target_include_directories(screen-reader-tests PRIVATE "${PRISM_DIR}/include")
	target_link_libraries(screen-reader-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	add_dependencies(screen-reader-tests fake-prism)
	add_test(NAME screen-reader COMMAND screen-reader-tests "${CMAKE_CURRENT_BINARY_DIR}/fake-prism")
	d2r_test(minion-report-tests tests/minion_report_tests.cpp src/minion_report.cpp)
	add_test(NAME minion-report COMMAND minion-report-tests)
	d2r_test(summon-target-tests tests/summon_target_tests.cpp src/summon_target.cpp src/minion_report.cpp src/speech_strings.cpp)
	target_link_libraries(summon-target-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME summon-target COMMAND summon-target-tests)
	d2r_test(weapon-swap-tests tests/weapon_swap_tests.cpp src/weapon_swap.cpp src/speech_strings.cpp)
	add_test(NAME weapon-swap COMMAND weapon-swap-tests)
	d2r_test(skill-hotkey-tests tests/skill_hotkey_tests.cpp)
	add_test(NAME skill-hotkey COMMAND skill-hotkey-tests)
	d2r_test(trade-tests tests/trade_tests.cpp src/trade.cpp src/speech_strings.cpp)
	add_test(NAME trade COMMAND trade-tests)
	d2r_test(quest-service-tests tests/quest_service_tests.cpp src/game_session.cpp src/quest_service.cpp src/game_window.cpp src/quest_seals.cpp src/quest_progress.cpp src/quest_log.cpp src/native_memory.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(quest-service-tests PRIVATE D2RLPlugin::D2RLPlugin version)
	# One test per scene, so their real waits overlap. The names match Scenes[] in the source.
	foreach(scene registration fallback navigation completion journal toggle seals eclipse eclipse-repeats leaving)
		add_test(NAME quest-service-${scene} COMMAND quest-service-tests ${scene})
	endforeach()
	d2r_test(modal-reader-tests tests/modal_reader_tests.cpp src/modal_reader.cpp src/delete_countdown.cpp src/loader_notifications.cpp src/panel_text.cpp src/question_reader.cpp src/title_screen.cpp src/game_window.cpp src/control_hints.cpp src/controller_text.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(modal-reader-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME modal-reader COMMAND modal-reader-tests)
	d2r_test(window-announcer-tests tests/window_announcer_tests.cpp src/window_announcer.cpp src/place_speech.cpp src/panel_state.cpp src/panel_text.cpp src/controller_text.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(window-announcer-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME window-announcer COMMAND window-announcer-tests)
	d2r_test(pad-filter-tests tests/pad_filter_tests.cpp src/pad_filter.cpp src/image_slots.cpp src/game_window.cpp)
	target_link_libraries(pad-filter-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME pad-filter COMMAND pad-filter-tests)
	# Keyboard play: the routes and choices behind the walking and fighting keys.
	d2r_test(auto-walk-tests tests/auto_walk_tests.cpp src/auto_walk.cpp src/route_finder.cpp src/collision_world.cpp)
	add_test(NAME auto-walk COMMAND auto-walk-tests)
	d2r_test(forget-question-tests tests/forget_question_tests.cpp src/forget_question.cpp)
	d2r_test(look-due-tests tests/look_due_tests.cpp src/look_due.cpp)
	add_test(NAME look-due COMMAND look-due-tests)
	d2r_test(walk-orders-tests tests/walk_orders_tests.cpp src/walk_orders.cpp src/collision_world.cpp src/async_log.cpp)
	target_link_libraries(walk-orders-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME walk-orders COMMAND walk-orders-tests)
	d2r_test(object-reach-tests tests/object_reach_tests.cpp)
	add_test(NAME object-reach COMMAND object-reach-tests)
	d2r_test(walk-leg-tests tests/walk_leg_tests.cpp src/standing_units.cpp src/walk_obstacles.cpp src/walk_leg.cpp src/current_target.cpp src/combat_target.cpp src/auto_walk.cpp src/route_finder.cpp src/route_start.cpp src/navigation_policy.cpp src/level_route.cpp src/room_graph.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/native_rooms.cpp src/native_memory.cpp src/speech_strings.cpp src/async_log.cpp)
	target_link_libraries(walk-leg-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME walk-leg COMMAND walk-leg-tests)
	# Fights and walks whole, press by press, by the real services over a level in memory.
	d2r_test(fight-walk-tests tests/fight_walk_tests.cpp src/pack.cpp src/pack_words.cpp src/pack_service.cpp src/news.cpp src/news_board.cpp src/enemies_about.cpp src/phrase.cpp src/kill_notice.cpp src/kill_watch.cpp src/act_service.cpp src/own_drops.cpp src/own_drops_service.cpp src/skill_aim.cpp src/teleport_aim.cpp src/combat_service.cpp src/fight_words.cpp src/movement_service.cpp src/look_due.cpp src/feature_report.cpp src/steer_service.cpp src/standing_units.cpp src/walk_leg.cpp src/walk_orders.cpp src/play_scene.cpp src/target_service.cpp src/target_readout.cpp src/level_memory.cpp src/body_state.cpp src/play_requests.cpp src/current_target.cpp src/combat_target.cpp src/attack_reach.cpp src/entity_cues.cpp src/steer_hold.cpp src/back_away.cpp src/away_course.cpp src/blocked_step.cpp src/spoken_direction.cpp src/carried_walk.cpp src/pass_through.cpp src/crossing_memory.cpp src/level_areas.cpp src/ground_items.cpp src/auto_walk.cpp src/route_finder.cpp src/route_start.cpp src/navigation_policy.cpp src/level_view.cpp src/level_route.cpp src/level_detour.cpp src/pad_links.cpp src/room_graph.cpp src/walk_obstacles.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp src/async_log.cpp)
	target_link_libraries(fight-walk-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME fight-walk COMMAND fight-walk-tests)
	d2r_test(standing-units-tests tests/standing_units_tests.cpp src/standing_units.cpp src/collision_world.cpp)
	add_test(NAME standing-units COMMAND standing-units-tests)
	d2r_test(walk-obstacles-tests tests/walk_obstacles_tests.cpp src/walk_obstacles.cpp src/collision_world.cpp)
	add_test(NAME walk-obstacles COMMAND walk-obstacles-tests)
	d2r_test(route-legs-tests tests/route_legs_tests.cpp src/route_legs.cpp src/spoken_direction.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME route-legs COMMAND route-legs-tests)
	d2r_test(pad-approach-tests tests/pad_approach_tests.cpp)
	add_test(NAME pad-approach COMMAND pad-approach-tests)
	d2r_test(step-counter-tests tests/step_counter_tests.cpp src/step_counter.cpp)
	add_test(NAME step-counter COMMAND step-counter-tests)
	d2r_test(route-description-tests tests/route_description_tests.cpp src/route_description.cpp src/route_legs.cpp src/level_route.cpp src/current_target.cpp src/combat_target.cpp src/auto_walk.cpp src/entity_model.cpp src/spoken_direction.cpp src/navigation_grid.cpp src/collision_world.cpp src/room_graph.cpp src/native_rooms.cpp src/native_memory.cpp src/speech_strings.cpp src/async_log.cpp)
	target_link_libraries(route-description-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME route-description COMMAND route-description-tests)
	d2r_test(crossing-memory-tests tests/crossing_memory_tests.cpp src/crossing_memory.cpp)
	add_test(NAME crossing-memory COMMAND crossing-memory-tests)
	d2r_test(pass-through-tests tests/pass_through_tests.cpp src/pass_through.cpp src/crossing_memory.cpp src/level_areas.cpp)
	add_test(NAME pass-through COMMAND pass-through-tests)
	d2r_test(level-route-tests tests/level_route_tests.cpp src/level_detour.cpp src/level_route.cpp src/walk_obstacles.cpp src/route_finder.cpp src/navigation_grid.cpp src/collision_world.cpp src/native_rooms.cpp src/native_memory.cpp)
	add_test(NAME level-route COMMAND level-route-tests)
	# Walks held to known ground: which rooms count, and the masked world with its copy of the map.
	d2r_test(known-ground-tests tests/known_ground_tests.cpp src/known_ground.cpp src/level_view.cpp src/level_route.cpp src/navigation_grid.cpp src/collision_world.cpp src/native_rooms.cpp src/native_memory.cpp)
	add_test(NAME known-ground COMMAND known-ground-tests)
	d2r_test(party-trail-tests tests/party_trail_tests.cpp src/party_trail.cpp src/known_ground.cpp src/level_route.cpp src/navigation_grid.cpp src/collision_world.cpp src/native_rooms.cpp src/native_memory.cpp)
	add_test(NAME party-trail COMMAND party-trail-tests)
	d2r_test(level-view-tests tests/level_view_tests.cpp src/known_ground.cpp src/level_view.cpp src/level_route.cpp src/navigation_grid.cpp src/collision_world.cpp src/native_rooms.cpp src/native_memory.cpp)
	add_test(NAME level-view COMMAND level-view-tests)
	# The same through the live glue: the real service and level memory over a level in memory.
	d2r_test(known-ground-service-tests tests/known_ground_service_tests.cpp src/known_ground_service.cpp src/seen_ground.cpp src/combat_target.cpp src/auto_walk.cpp src/entity_model.cpp src/body_state.cpp src/level_memory.cpp src/known_ground.cpp src/party_trail.cpp src/level_view.cpp src/level_route.cpp src/level_detour.cpp src/level_areas.cpp src/pad_links.cpp src/room_graph.cpp src/crossing_memory.cpp src/pass_through.cpp src/walk_obstacles.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp src/async_log.cpp)
	target_link_libraries(known-ground-service-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME known-ground-service COMMAND known-ground-service-tests)
	d2r_test(pad-links-tests tests/pad_links_tests.cpp src/pad_links.cpp src/native_rooms.cpp src/native_memory.cpp)
	add_test(NAME pad-links COMMAND pad-links-tests)
	d2r_test(combat-target-tests tests/combat_target_tests.cpp src/combat_target.cpp src/auto_walk.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME combat-target COMMAND combat-target-tests)
	# The one thing chosen: found again, lost, stepped from, attacked and acted on.
	d2r_test(own-drops-tests tests/own_drops_tests.cpp src/own_drops.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME own-drops COMMAND own-drops-tests)
	d2r_test(current-target-tests tests/current_target_tests.cpp src/current_target.cpp src/combat_target.cpp src/auto_walk.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME current-target COMMAND current-target-tests)
	d2r_test(pack-tests tests/pack_tests.cpp src/pack.cpp src/pack_words.cpp src/current_target.cpp src/combat_target.cpp src/attack_reach.cpp src/entity_cues.cpp src/target_readout.cpp src/spoken_direction.cpp src/auto_walk.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME pack COMMAND pack-tests)
	# What came of an order given to the game, by the signs read of it.
	d2r_test(body-state-tests tests/body_state_tests.cpp src/body_state.cpp)
	target_link_libraries(body-state-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME body-state COMMAND body-state-tests)
	d2r_test(act-outcome-tests tests/act_outcome_tests.cpp src/act_outcome.cpp)
	add_test(NAME act-outcome COMMAND act-outcome-tests)
	d2r_test(list-bars-tests tests/list_bars_tests.cpp)
	target_include_directories(list-bars-tests PRIVATE src tests)
	add_test(NAME list-bars COMMAND list-bars-tests)
	d2r_test(progress-watch-tests tests/progress_watch_tests.cpp)
	add_test(NAME progress-watch COMMAND progress-watch-tests)
	d2r_test(cast-sign-tests tests/cast_sign_tests.cpp)
	add_test(NAME cast-sign COMMAND cast-sign-tests)
	d2r_test(blocked-step-tests tests/blocked_step_tests.cpp src/blocked_step.cpp)
	add_test(NAME blocked-step COMMAND blocked-step-tests)
	# The way through a narrow passage, for the stick's slide.
	d2r_test(passage-squeeze-tests tests/passage_squeeze_tests.cpp src/passage_squeeze.cpp src/collision_world.cpp)
	add_test(NAME passage-squeeze COMMAND passage-squeeze-tests)
	d2r_test(border-crossing-tests tests/border_crossing_tests.cpp src/border_crossing.cpp src/crossing_memory.cpp src/pass_through.cpp src/level_areas.cpp src/room_graph.cpp src/navigation_grid.cpp src/collision_world.cpp)
	target_link_libraries(border-crossing-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME border-crossing COMMAND border-crossing-tests)
	d2r_test(area-description-tests tests/area_description_tests.cpp src/area_description.cpp src/speech_strings.cpp)
	target_link_libraries(area-description-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME area-description COMMAND area-description-tests)
	d2r_test(steer-keys-tests tests/steer_keys_tests.cpp)
	add_test(NAME steer-keys COMMAND steer-keys-tests)
	# What a held W or S keeps between updates, sequence by sequence.
	d2r_test(steer-hold-tests tests/steer_hold_tests.cpp src/steer_hold.cpp src/current_target.cpp src/combat_target.cpp src/auto_walk.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME steer-hold COMMAND steer-hold-tests)
	# Where S backs away to, and that it holds steady: whole chases on small maps.
	d2r_test(back-away-tests tests/back_away_tests.cpp src/back_away.cpp src/away_course.cpp src/auto_walk.cpp src/route_finder.cpp src/combat_target.cpp src/entity_model.cpp src/native_rooms.cpp src/native_memory.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp src/spoken_direction.cpp)
	add_test(NAME back-away COMMAND back-away-tests)
	# S with enemies all round: the gap, whom to cut through, and ground seen before.
	d2r_test(away-ring-tests tests/away_ring_tests.cpp src/back_away.cpp src/away_course.cpp src/auto_walk.cpp src/route_finder.cpp src/combat_target.cpp src/entity_model.cpp src/native_rooms.cpp src/native_memory.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp src/spoken_direction.cpp)
	add_test(NAME away-ring COMMAND away-ring-tests)
	d2r_test(seen-ground-tests tests/seen_ground_tests.cpp src/seen_ground.cpp src/combat_target.cpp src/auto_walk.cpp src/entity_model.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME seen-ground COMMAND seen-ground-tests)
	d2r_test(jump-tests tests/jump_tests.cpp src/jump.cpp src/current_target.cpp src/combat_target.cpp src/auto_walk.cpp src/entity_model.cpp src/native_level_exits.cpp src/native_memory.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME jump COMMAND jump-tests)
	d2r_test(jump-service-tests tests/jump_service_tests.cpp src/jump_service.cpp src/phrase.cpp src/jump.cpp src/explore_goal.cpp src/current_target.cpp src/combat_target.cpp src/auto_walk.cpp src/entity_model.cpp src/level_route.cpp src/native_level_exits.cpp src/room_graph.cpp src/native_rooms.cpp src/native_memory.cpp src/navigation_grid.cpp src/collision_world.cpp src/speech_strings.cpp src/async_log.cpp)
	target_link_libraries(jump-service-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME jump-service COMMAND jump-service-tests)
	d2r_test(target-readout-tests tests/target_readout_tests.cpp src/target_readout.cpp src/spoken_direction.cpp src/entity_model.cpp src/collision_world.cpp src/speech_strings.cpp)
	add_test(NAME target-readout COMMAND target-readout-tests)
	d2r_test(explore-goal-tests tests/explore_goal_tests.cpp src/explore_goal.cpp src/room_graph.cpp src/native_rooms.cpp src/native_memory.cpp src/navigation_grid.cpp src/collision_world.cpp)
	add_test(NAME explore-goal COMMAND explore-goal-tests)
	d2r_test(grid-jump-tests tests/grid_jump_tests.cpp src/grid_jump.cpp)
	add_test(NAME grid-jump COMMAND grid-jump-tests)
	# When a held menu arrow steps again: the mod's pace, Windows' keyboard settings and FilterKeys.
	d2r_test(key-repeat-tests tests/key_repeat_tests.cpp src/key_repeat.cpp)
	add_test(NAME key-repeat COMMAND key-repeat-tests)
	d2r_test(carried-walk-tests tests/carried_walk_tests.cpp src/carried_walk.cpp)
	add_test(NAME carried-walk COMMAND carried-walk-tests)
	d2r_test(arrow-takeover-tests tests/arrow_takeover_tests.cpp)
	target_link_libraries(arrow-takeover-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME arrow-takeover COMMAND arrow-takeover-tests)
	# A way out D used is not used again until the level change has settled.
	d2r_test(warp-guard-tests tests/warp_guard_tests.cpp)
	add_test(NAME warp-guard COMMAND warp-guard-tests)
	d2r_test(waiting-order-tests tests/waiting_order_tests.cpp)
	target_link_libraries(waiting-order-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME waiting-order COMMAND waiting-order-tests)
	d2r_test(menu-cursor-tests tests/menu_cursor_tests.cpp src/menu_cursor.cpp src/grid_jump.cpp)
	add_test(NAME menu-cursor COMMAND menu-cursor-tests)
	d2r_test(menu-order-tests tests/menu_order_tests.cpp src/menu_order.cpp)
	add_test(NAME menu-order COMMAND menu-order-tests)
	d2r_test(menu-cells-tests tests/menu_cells_tests.cpp src/menu_cells.cpp src/menu_order.cpp src/grid_jump.cpp)
	add_test(NAME menu-cells COMMAND menu-cells-tests)
	d2r_test(menu-layer-tests tests/menu_layer_tests.cpp src/menu_layer.cpp src/menu_cells.cpp src/menu_part.cpp src/menu_order.cpp src/grid_jump.cpp)
	add_test(NAME menu-layer COMMAND menu-layer-tests)
	d2r_test(pad-ask-gate-tests tests/pad_ask_gate_tests.cpp src/menu_layer.cpp src/menu_cells.cpp src/menu_part.cpp src/menu_order.cpp src/grid_jump.cpp)
	add_test(NAME pad-ask-gate COMMAND pad-ask-gate-tests)
	d2r_test(ui-canvas-tests tests/ui_canvas_tests.cpp)
	add_test(NAME ui-canvas COMMAND ui-canvas-tests)
	d2r_test(click-words-tests tests/click_words_tests.cpp src/click_words.cpp src/speech_strings.cpp)
	add_test(NAME click-words COMMAND click-words-tests)
	d2r_test(skill-jump-tests tests/skill_jump_tests.cpp src/skill_grid.cpp)
	add_test(NAME skill-jump COMMAND skill-jump-tests)
	d2r_test(skill-attacks-tests tests/skill_attacks_tests.cpp)
	add_test(NAME skill-attacks COMMAND skill-attacks-tests)
	d2r_test(monster-plate-tests tests/monster_plate_tests.cpp src/monster_plate.cpp)
	add_test(NAME monster-plate COMMAND monster-plate-tests)
	d2r_test(monster-names-tests tests/monster_names_tests.cpp src/monster_names.cpp)
	add_test(NAME monster-names COMMAND monster-names-tests)
	d2r_test(settings-list-tests tests/settings_list_tests.cpp src/settings_list.cpp src/menu_order.cpp)
	add_test(NAME settings-list COMMAND settings-list-tests)
	d2r_test(settings-store-tests tests/settings_store_tests.cpp src/settings_store.cpp)
	add_test(NAME settings-store COMMAND settings-store-tests)
	d2r_test(settings-persist-tests tests/settings_persist_tests.cpp src/settings_persist.cpp src/settings_store.cpp src/settings_list.cpp src/menu_order.cpp)
	target_link_libraries(settings-persist-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME settings-persist COMMAND settings-persist-tests)
	# The whole plugin's objects, so the list is built by the code that ships.
	add_executable(settings-menu-tests tests/settings_menu_tests.cpp $<TARGET_OBJECTS:d2r-access>)
	target_include_directories(settings-menu-tests PRIVATE src)
	target_link_libraries(settings-menu-tests PRIVATE D2RLPlugin::D2RLPlugin winmm version bcrypt xaudio2 ole32)
	target_compile_features(settings-menu-tests PRIVATE cxx_std_20)
	target_compile_definitions(settings-menu-tests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
	add_test(NAME settings-menu COMMAND settings-menu-tests)
	# The table of the menu's parts as it ships.
	add_executable(menu-parts-tests tests/menu_parts_tests.cpp $<TARGET_OBJECTS:d2r-access>)
	target_include_directories(menu-parts-tests PRIVATE src)
	target_link_libraries(menu-parts-tests PRIVATE D2RLPlugin::D2RLPlugin winmm version bcrypt xaudio2 ole32)
	target_compile_features(menu-parts-tests PRIVATE cxx_std_20)
	target_compile_definitions(menu-parts-tests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
	add_test(NAME menu-parts COMMAND menu-parts-tests)
	d2r_test(descriptions-tests tests/descriptions_tests.cpp src/descriptions.cpp src/async_log.cpp)
	target_link_libraries(descriptions-tests PRIVATE D2RLPlugin::D2RLPlugin)
	target_compile_definitions(descriptions-tests PRIVATE D2R_DESCRIPTIONS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/descriptions")
	add_test(NAME descriptions COMMAND descriptions-tests)
	d2r_test(audio-description-tests tests/audio_description_tests.cpp src/audio_description_script.cpp)
	target_compile_definitions(audio-description-tests PRIVATE D2R_AUDIODESC_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/audiodesc")
	add_test(NAME audio-description COMMAND audio-description-tests)
	d2r_test(sealed-text-tests tests/sealed_text_tests.cpp src/sealed_text.cpp)
	target_link_libraries(sealed-text-tests PRIVATE bcrypt)
	add_test(NAME sealed-text COMMAND sealed-text-tests)
	# Test mode: off as every player has it, on as a runner starts it, and the seam both answer through.
	d2r_test(test-mode-tests tests/test_mode_tests.cpp src/test_mode.cpp src/game_window.cpp src/settings_file.cpp)
	target_link_libraries(test-mode-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME test-mode-off COMMAND test-mode-tests off)
	add_test(NAME test-mode-on COMMAND test-mode-tests on)
	d2r_test(test-command-tests tests/test_command_tests.cpp src/test_command.cpp src/situation_command.cpp src/key_bindings.cpp)
	target_link_libraries(test-command-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME test-command COMMAND test-command-tests)
	d2r_test(loader-console-tests tests/loader_console_tests.cpp src/loader_console.cpp src/test_mode.cpp)
	target_link_libraries(loader-console-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME loader-console COMMAND loader-console-tests)
	d2r_test(situation-facts-tests tests/situation_facts_tests.cpp src/situation_facts.cpp)
	add_test(NAME situation-facts COMMAND situation-facts-tests)
	d2r_test(situation-items-tests tests/situation_items_tests.cpp src/situation_items.cpp src/test_command.cpp src/situation_command.cpp src/key_bindings.cpp src/test_mode.cpp)
	target_link_libraries(situation-items-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME situation-items COMMAND situation-items-tests)
	d2r_test(situation-command-tests tests/situation_command_tests.cpp src/situation_command.cpp src/test_command.cpp src/key_bindings.cpp)
	target_link_libraries(situation-command-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME situation-command COMMAND situation-command-tests)
	d2r_test(situation-service-tests tests/situation_service_tests.cpp src/situation_service.cpp src/game_turns.cpp src/situation_command.cpp src/test_command.cpp src/key_bindings.cpp src/test_mode.cpp)
	target_link_libraries(situation-service-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME situation-service COMMAND situation-service-tests)
	d2r_test(test-pipe-tests tests/test_pipe_tests.cpp src/test_pipe.cpp)
	add_test(NAME test-pipe COMMAND test-pipe-tests)
	d2r_test(owed-answers-tests tests/owed_answers_tests.cpp src/owed_answers.cpp)
	target_link_libraries(owed-answers-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME owed-answers COMMAND owed-answers-tests)
	d2r_test(test-driver-tests tests/test_driver_tests.cpp src/test_driver.cpp src/stay_behind.cpp src/image_slots.cpp src/test_pipe.cpp src/test_command.cpp src/situation_command.cpp src/test_mode.cpp src/game_window.cpp
		src/input_actions.cpp src/binding_store.cpp src/speech_strings.cpp src/key_bindings.cpp src/told_keys.cpp src/test_typing.cpp src/key_repeat.cpp)
	target_link_libraries(test-driver-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME test-driver-off COMMAND test-driver-tests off)
	add_test(NAME test-driver-on COMMAND test-driver-tests on)
	# The runner beside the mod, with test-driver-tests as its game. Python is no part of the mod's build.
	find_package(Python3 3.12 COMPONENTS Interpreter)
	if(Python3_Interpreter_FOUND)
		add_test(NAME background-run COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/background_run_tests.py" $<TARGET_FILE:test-driver-tests>)
		add_test(NAME background-front COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/background_front_tests.py" $<TARGET_FILE:test-driver-tests>)
		add_test(NAME check-script COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_script_tests.py" $<TARGET_FILE:test-driver-tests>)
		add_test(NAME test-copies COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_copies_tests.py" $<TARGET_FILE:test-driver-tests>)
		add_test(NAME warm-copies COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/warm_copies_tests.py" $<TARGET_FILE:test-driver-tests> TieTests CharacterTests BuildingTests WarmTests)
		add_test(NAME warm-copies-end COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/warm_copies_tests.py" $<TARGET_FILE:test-driver-tests> EndTests)
		add_test(NAME warm-copies-build COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/warm_copies_tests.py" $<TARGET_FILE:test-driver-tests> BuildTests)
		add_test(NAME game-pool COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/game_pool_tests.py" $<TARGET_FILE:test-driver-tests> RuleTests AloneTests ChanceTests LockTests)
		add_test(NAME game-pool-turns COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/game_pool_tests.py" $<TARGET_FILE:test-driver-tests> TurnTests)
		add_test(NAME game-pool-behind COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/game_pool_tests.py" $<TARGET_FILE:test-driver-tests> BehindTests)
		add_test(NAME game-pool-leaving COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/game_pool_tests.py" $<TARGET_FILE:test-driver-tests> LeavingTests)
		add_test(NAME game-pool-alone COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/game_pool_tests.py" $<TARGET_FILE:test-driver-tests> AloneTogetherTests)
		add_test(NAME pool-demand COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/pool_demand_tests.py")
	endif()
	d2r_test(held-key-watch-tests tests/held_key_watch_tests.cpp)
	add_test(NAME held-key-watch COMMAND held-key-watch-tests)
	d2r_test(told-keys-tests tests/told_keys_tests.cpp src/told_keys.cpp src/test_typing.cpp src/image_slots.cpp src/game_window.cpp src/test_mode.cpp)
	target_link_libraries(told-keys-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME told-keys-off COMMAND told-keys-tests off)
	add_test(NAME told-keys-on COMMAND told-keys-tests on)
	d2r_test(menu-mouse-tests tests/menu_mouse_tests.cpp src/menu_mouse.cpp src/game_window.cpp src/test_mode.cpp)
	target_link_libraries(menu-mouse-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME menu-mouse COMMAND menu-mouse-tests)
	d2r_test(menu-answer-tests tests/menu_answer_tests.cpp)
	add_test(NAME menu-answer COMMAND menu-answer-tests)
	d2r_test(input-seam-tests tests/input_seam_tests.cpp)
	add_test(NAME input-seam COMMAND input-seam-tests "${CMAKE_CURRENT_SOURCE_DIR}/src")
	d2r_test(patience-tests tests/patience_tests.cpp)
	add_test(NAME patience COMMAND patience-tests)
	d2r_test(seen-press-tests tests/seen_press_tests.cpp)
	add_test(NAME seen-press COMMAND seen-press-tests)
	d2r_test(update-pace-tests tests/update_pace_tests.cpp)
	add_test(NAME update-pace COMMAND update-pace-tests)
	d2r_test(screen-keys-tests tests/screen_keys_tests.cpp src/screen_keys_watch.cpp)
	add_test(NAME screen-keys COMMAND screen-keys-tests)
	# Every key of the mod, across services, and what the ones of keyboard play mean where.
	d2r_test(game-keys-tests tests/game_keys_tests.cpp src/game_keys_belt.cpp)
	add_test(NAME game-keys COMMAND game-keys-tests)
	d2r_test(key-bindings-tests tests/key_bindings_tests.cpp src/key_bindings.cpp)
	target_link_libraries(key-bindings-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME key-bindings COMMAND key-bindings-tests "${CMAKE_CURRENT_SOURCE_DIR}/src")
	d2r_test(describe-words-tests tests/describe_words_tests.cpp src/describe_words.cpp src/phrase.cpp src/speech_strings.cpp)
	add_test(NAME describe-words COMMAND describe-words-tests)
	d2r_test(play-requests-tests tests/play_requests_tests.cpp src/play_requests.cpp src/key_bindings.cpp)
	target_link_libraries(play-requests-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME play-requests COMMAND play-requests-tests)
	d2r_test(hold-stack-tests tests/hold_stack_tests.cpp)
	add_test(NAME hold-stack COMMAND hold-stack-tests)
	d2r_test(skill-cast-plan-tests tests/skill_cast_plan_tests.cpp src/skill_cast_plan.cpp)
	target_link_libraries(skill-cast-plan-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME skill-cast-plan COMMAND skill-cast-plan-tests)
	d2r_test(hand-restore-tests tests/hand_restore_tests.cpp src/hand_restore.cpp src/skill_cast_plan.cpp)
	target_link_libraries(hand-restore-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME hand-restore COMMAND hand-restore-tests)
	d2r_test(skill-aim-tests tests/skill_aim_tests.cpp src/skill_aim.cpp src/teleport_aim.cpp src/auto_walk.cpp src/collision_world.cpp)
	add_test(NAME skill-aim COMMAND skill-aim-tests)
	d2r_test(kill-watch-tests tests/kill_watch_tests.cpp src/kill_watch.cpp)
	add_test(NAME kill-watch COMMAND kill-watch-tests)
	d2r_test(skill-press-tests tests/skill_press_tests.cpp src/skill_press.cpp src/hand_restore.cpp src/skill_cast_plan.cpp src/play_requests.cpp)
	target_link_libraries(skill-press-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME skill-press COMMAND skill-press-tests)
	d2r_test(skill-queue-tests tests/skill_queue_tests.cpp src/skill_press.cpp src/hand_restore.cpp src/skill_cast_plan.cpp src/play_requests.cpp)
	target_link_libraries(skill-queue-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME skill-queue COMMAND skill-queue-tests)
	d2r_test(click-modifiers-tests tests/click_modifiers_tests.cpp)
	add_test(NAME click-modifiers COMMAND click-modifiers-tests)
	d2r_test(missed-press-tests tests/missed_press_tests.cpp)
	add_test(NAME missed-press COMMAND missed-press-tests)
	d2r_test(skill-turns-tests tests/skill_turns_tests.cpp src/play_requests.cpp)
	add_test(NAME skill-turns COMMAND skill-turns-tests)
	d2r_test(skill-assign-tests tests/skill_assign_tests.cpp src/skill_assign.cpp)
	add_test(NAME skill-assign COMMAND skill-assign-tests)
	d2r_test(escape-key-tests tests/escape_key_tests.cpp)
	add_test(NAME escape-key COMMAND escape-key-tests)
	d2r_test(skill-choice-tests tests/skill_choice_tests.cpp)
	add_test(NAME skill-choice COMMAND skill-choice-tests)
	d2r_test(class-choice-tests tests/class_choice_tests.cpp)
	add_test(NAME class-choice COMMAND class-choice-tests)
	d2r_test(dialog-answer-tests tests/dialog_answer_tests.cpp)
	add_test(NAME dialog-answer COMMAND dialog-answer-tests)
	d2r_test(menu-arrival-tests tests/menu_arrival_tests.cpp)
	add_test(NAME menu-arrival COMMAND menu-arrival-tests)
	d2r_test(act-tabs-tests tests/act_tabs_tests.cpp src/menu_cursor.cpp src/grid_jump.cpp src/speech_strings.cpp)
	add_test(NAME act-tabs COMMAND act-tabs-tests)
	d2r_test(covered-message-tests tests/covered_message_tests.cpp src/covered_message.cpp src/ui_text.cpp src/speech_strings.cpp)
	add_test(NAME covered-message COMMAND covered-message-tests)
	d2r_test(tab-highlight-tests tests/tab_highlight_tests.cpp src/tab_highlight.cpp src/place_speech.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(tab-highlight-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME tab-highlight COMMAND tab-highlight-tests)
	d2r_test(widget-words-tests tests/widget_words_tests.cpp src/widget_words.cpp src/ui_text.cpp src/speech_strings.cpp)
	target_link_libraries(widget-words-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME widget-words COMMAND widget-words-tests)
	d2r_test(control-phrase-tests tests/control_phrase_tests.cpp src/frontend_native_fallback.cpp src/ui_text.cpp src/speech_strings.cpp)
	add_test(NAME control-phrase COMMAND control-phrase-tests)
	d2r_test(passing-screen-tests tests/passing_screen_tests.cpp)
	add_test(NAME passing-screen COMMAND passing-screen-tests)
	d2r_test(game-word-tests tests/game_word_tests.cpp)
	add_test(NAME game-word COMMAND game-word-tests)
	d2r_test(place-news-tests tests/place_news_tests.cpp)
	add_test(NAME place-news COMMAND place-news-tests)
	d2r_test(area-name-tests tests/area_name_tests.cpp)
	add_test(NAME area-name COMMAND area-name-tests)
	d2r_test(detour-service-tests tests/detour_service_tests.cpp src/detour_service.cpp src/speech_strings.cpp)
	target_link_libraries(detour-service-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME detour-service COMMAND detour-service-tests)
	d2r_test(place-speech-tests tests/place_speech_tests.cpp src/place_speech.cpp)
	add_test(NAME place-speech COMMAND place-speech-tests)
	d2r_test(cursor-voice-tests tests/cursor_voice_tests.cpp src/cursor_voice.cpp src/place_speech.cpp)
	target_link_libraries(cursor-voice-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME cursor-voice COMMAND cursor-voice-tests)
	d2r_test(gold-moved-tests tests/gold_moved_tests.cpp)
	add_test(NAME gold-moved COMMAND gold-moved-tests)
	d2r_test(hire-news-tests tests/hire_news_tests.cpp)
	add_test(NAME hire-news COMMAND hire-news-tests)
	d2r_test(screen-change-tests tests/screen_change_tests.cpp)
	add_test(NAME screen-change COMMAND screen-change-tests)
	d2r_test(failure-notice-tests tests/failure_notice_tests.cpp)
	add_test(NAME failure-notice COMMAND failure-notice-tests)
	d2r_test(cursor-first-tests tests/cursor_first_tests.cpp)
	add_test(NAME cursor-first COMMAND cursor-first-tests)
	d2r_test(repeated-lines-tests tests/repeated_lines_tests.cpp)
	add_test(NAME repeated-lines COMMAND repeated-lines-tests)
	d2r_test(typing-guard-tests tests/typing_guard_tests.cpp src/typing_guard.cpp src/key_bindings.cpp)
	target_link_libraries(typing-guard-tests PRIVATE D2RLPlugin::D2RLPlugin)
	add_test(NAME typing-guard COMMAND typing-guard-tests)
endif()

add_custom_command(TARGET d2r-access POST_BUILD
	COMMAND "${CMAKE_COMMAND}" -E make_directory "${D2R_PLUGINS_DIR}"
	COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:d2r-access>" "${D2R_PLUGINS_DIR}/"
	# prism.dll with its Wine bridges, as shipped (docs/history/proton.md).
	COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different "${PRISM_DIR}/bin" "${D2R_PLUGINS_DIR}/d2r-access/prism"
	COMMENT "Deploying d2r-access plugin and PRISM to ${D2R_PLUGINS_DIR}"
	VERBATIM
)
