cmake_minimum_required(VERSION 3.21)
project(mesh_maze VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MESH_MAZE_BUILD_APP "Compila el juego (necesita SDL3, SDL3_ttf y OpenGL)" ON)

if(MSVC)
	set(MESH_MAZE_WARNINGS /W4 /utf-8 /permissive-)
else()
	set(MESH_MAZE_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# 1. Las reglas del juego. Sin ventana ni gráficos: lo usan el juego y las pruebas.
add_library(mesh_maze_core STATIC
	src/core/random.cpp
	src/core/maze.cpp
	src/core/cell_layers.cpp
	src/core/movement.cpp
	src/core/difficulty.cpp
	src/core/sign.cpp
	src/core/trigger.cpp
	src/core/skill.cpp
	src/core/traveler.cpp
	src/core/ghost.cpp
	src/core/recording.cpp
	src/core/pilot.cpp
	src/core/guard.cpp
	src/core/horde.cpp
	src/core/character.cpp
	src/core/spiderling.cpp
	src/core/survivor.cpp
	src/core/security_camera.cpp
	src/core/weapon.cpp
	src/core/ambush.cpp
	src/core/arena.cpp
	src/core/arena_drawings.cpp
	src/core/barrel.cpp
	src/core/bent_wall.cpp
	src/core/block.cpp
	src/core/blueprint.cpp
	src/core/blueprint_text.cpp
	src/core/blueprint_check.cpp
	src/core/editor.cpp
	src/core/cheats.cpp
	src/core/controls.cpp
	src/core/lock.cpp
	src/core/door.cpp
	src/core/search.cpp
	src/core/secret.cpp
	src/core/trap.cpp
	src/core/window.cpp
	src/core/outdoors.cpp
	src/core/escape.cpp
	src/core/crusher.cpp
	src/core/low_passage.cpp
	src/core/low_wall.cpp
	src/core/raised_floor.cpp
	src/core/ceiling_shape.cpp
	src/core/cell_height.cpp
	src/core/cable.cpp
	src/core/fire.cpp
	src/core/flood.cpp
	src/core/fog.cpp
	src/core/gas.cpp
	src/core/water.cpp
	src/core/fountain.cpp
	src/core/follower.cpp
	src/core/friend.cpp
	src/core/talk.cpp
	src/core/cry.cpp
	src/core/thing_sound.cpp
	src/core/hoist.cpp
	src/core/hall.cpp
	src/core/stair.cpp
	src/core/raft.cpp
	src/core/lift.cpp
	src/core/power.cpp
	src/core/teleport.cpp
	src/core/daily.cpp
	src/core/decor.cpp
	src/core/prop.cpp
	src/core/language.cpp
	src/core/level.cpp
	src/core/level_code.cpp
	src/core/level_pack.cpp
	src/core/zip_file.cpp
	src/core/discovery.cpp
	src/core/light.cpp
	src/core/handmade_levels.cpp
	src/core/session.cpp
	src/core/soundscape.cpp
	src/core/hearing.cpp
	src/core/progress.cpp
	src/core/score.cpp
	src/core/letters.cpp
)
target_include_directories(mesh_maze_core PUBLIC src)
# Para comprimir los niveles que se mandan por mensaje. Ya hacía falta para los PNG.
find_package(ZLIB REQUIRED)
target_link_libraries(mesh_maze_core PUBLIC $<IF:$<BOOL:${MINGW}>,z,ZLIB::ZLIB>)
target_compile_options(mesh_maze_core PRIVATE ${MESH_MAZE_WARNINGS})
if(NOT MSVC)
	# Que una suma y una multiplicación no se junten en una sola cuenta: en red, dos ordenadores tienen que dar lo mismo (core/trig.h).
	target_compile_options(mesh_maze_core PUBLIC -ffp-contract=off)
endif()

# 2. Jugar en red. Lo que no necesita conexión va aparte (lockstep), para poder probarlo con una red de mentira.
find_path(ENET_INCLUDE_DIR enet/enet.h REQUIRED)
if(MINGW)
	find_library(ENET_LIBRARY libenet.a REQUIRED) # dentro del exe: una DLL menos
else()
	find_library(ENET_LIBRARY enet REQUIRED)
endif()
add_library(mesh_maze_net STATIC
	src/net/lockstep.cpp
	src/net/connection.cpp
	src/net/datagram.cpp
	src/net/finder.cpp
	src/net/firewall.cpp
	src/net/network_test.cpp
	src/net/company.cpp
)
target_include_directories(mesh_maze_net PRIVATE ${ENET_INCLUDE_DIR})
target_link_libraries(mesh_maze_net PUBLIC mesh_maze_core PRIVATE ${ENET_LIBRARY})
if(WIN32)
	target_link_libraries(mesh_maze_net PRIVATE ws2_32 winmm iphlpapi ole32 oleaut32 uuid)
endif()
target_compile_options(mesh_maze_net PRIVATE ${MESH_MAZE_WARNINGS})

# 3. Las pruebas.
enable_testing()
add_executable(mesh_maze_tests
	tests/test_main.cpp
	tests/maze_tests.cpp
	tests/movement_tests.cpp
	tests/session_tests.cpp
	tests/medal_tests.cpp
	tests/ghost_tests.cpp
	tests/replay_tests.cpp
	tests/pilot_tests.cpp
	tests/guard_tests.cpp
	tests/guard_kind_tests.cpp
	tests/spider_tests.cpp
	tests/weapon_tests.cpp
	tests/character_tests.cpp
	tests/difficulty_tests.cpp
	tests/skill_tests.cpp
	tests/cheats_tests.cpp
	tests/controls_tests.cpp
	tests/lock_tests.cpp
	tests/door_tests.cpp
	tests/search_tests.cpp
	tests/secret_tests.cpp
	tests/window_tests.cpp
	tests/outdoors_tests.cpp
	tests/fight_tests.cpp
	tests/trap_tests.cpp
	tests/boss_tests.cpp
	tests/wraith_tests.cpp
	tests/flyer_tests.cpp
	tests/target_tests.cpp
	tests/escape_tests.cpp
	tests/crusher_tests.cpp
	tests/low_passage_tests.cpp
	tests/low_wall_tests.cpp
	tests/raised_floor_tests.cpp
	tests/bent_wall_tests.cpp
	tests/cell_height_tests.cpp
	tests/ceiling_shape_tests.cpp
	tests/cable_tests.cpp
	tests/current_tests.cpp
	tests/fire_tests.cpp
	tests/fog_tests.cpp
	tests/gas_tests.cpp
	tests/bottle_tests.cpp
	tests/secret_exit_tests.cpp
	tests/pond_tests.cpp
	tests/fountain_tests.cpp
	tests/timed_door_tests.cpp
	tests/water_tests.cpp
	tests/friend_tests.cpp
	tests/survivor_tests.cpp
	tests/company_tests.cpp
	tests/versus_tests.cpp
	tests/horde_tests.cpp
	tests/arena_tests.cpp
	tests/lockstep_tests.cpp
	tests/connection_tests.cpp
	tests/network_tests.cpp
	tests/security_camera_tests.cpp
	tests/hard_fall_tests.cpp
	tests/hoist_tests.cpp
	tests/hall_tests.cpp
	tests/stair_tests.cpp
	tests/raft_tests.cpp
	tests/lift_tests.cpp
	tests/power_tests.cpp
	tests/supply_tests.cpp
	tests/teleport_tests.cpp
	tests/ambush_tests.cpp
	tests/arsenal_tests.cpp
	tests/barrel_tests.cpp
	tests/block_tests.cpp
	tests/blueprint_tests.cpp
	tests/editor_tests.cpp
	tests/daily_tests.cpp
	tests/decor_tests.cpp
	tests/prop_tests.cpp
	tests/reflection_tests.cpp
	tests/mark_tests.cpp
	tests/progress_tests.cpp
	tests/score_tests.cpp
	tests/language_tests.cpp
	tests/level_code_tests.cpp
	tests/level_pack_tests.cpp
	tests/discovery_tests.cpp
	tests/light_tests.cpp
	tests/hearing_tests.cpp
	tests/talk_tests.cpp
	tests/cry_tests.cpp
	tests/thing_sound_tests.cpp
	tests/fragile_tests.cpp
	tests/music_tests.cpp
	tests/sign_tests.cpp
	tests/flood_tests.cpp
	tests/trigger_tests.cpp
	tests/soundscape_tests.cpp
	tests/video_tests.cpp
	src/audio/calm_tune.cpp
	src/audio/metal_tune.cpp
	src/audio/music.cpp
	src/audio/noise_maker.cpp
	src/audio/synth.cpp
	src/app/marks.cpp
	src/render/camera.cpp
	src/render/ceiling_maker.cpp
	src/render/figure.cpp
	src/render/outdoor_props.cpp
	src/render/prop_maker.cpp
	src/render/sign_maker.cpp
	src/render/reflection.cpp
	src/render/shape.cpp
	src/video/video_file.cpp
)
target_link_libraries(mesh_maze_tests PRIVATE mesh_maze_core mesh_maze_net $<$<BOOL:${WIN32}>:mfuuid$<SEMICOLON>ole32>)
target_include_directories(mesh_maze_tests PRIVATE third_party tests)
target_compile_options(mesh_maze_tests PRIVATE ${MESH_MAZE_WARNINGS})
# Una prueba busca en el código los textos sin traducir.
target_compile_definitions(mesh_maze_tests PRIVATE MESH_MAZE_SOURCES="${CMAKE_SOURCE_DIR}/src")
if(MINGW)
	# Sin DLL de MinGW: se ejecuta igual desde cualquier consola.
	target_link_options(mesh_maze_tests PRIVATE -static)
endif()
add_test(NAME mesh_maze_tests COMMAND mesh_maze_tests)

# 4. El juego.
if(MESH_MAZE_BUILD_APP)
	find_package(SDL3 CONFIG REQUIRED)
	find_package(SDL3_ttf CONFIG REQUIRED)
	find_package(OpenGL REQUIRED)
	find_package(PNG REQUIRED) # ya viene con SDL3_ttf

	# Las hojas con los dibujos de las criaturas y las grabaciones van dentro del programa.
	file(GLOB sheets CONFIGURE_DEPENDS assets/sprites/*.png)
	file(GLOB recordings CONFIGURE_DEPENDS assets/sounds/*.wav)
	set(MESH_MAZE_SPRITES "${CMAKE_BINARY_DIR}/sprite_files.cpp")
	set(MESH_MAZE_SOUNDS "${CMAKE_BINARY_DIR}/sound_files.cpp")
	add_custom_command(OUTPUT "${MESH_MAZE_SPRITES}"
		COMMAND ${CMAKE_COMMAND} "-DOUTPUT=${MESH_MAZE_SPRITES}" -DHEADER=render/sprite_files.h -DFUNCTION=findSpriteFile
			"-DFILES=${sheets}" -P "${CMAKE_SOURCE_DIR}/cmake/embed_files.cmake"
		DEPENDS ${sheets} cmake/embed_files.cmake
		VERBATIM
	)
	add_custom_command(OUTPUT "${MESH_MAZE_SOUNDS}"
		COMMAND ${CMAKE_COMMAND} "-DOUTPUT=${MESH_MAZE_SOUNDS}" -DHEADER=audio/sound_files.h -DFUNCTION=findSoundFile
			"-DFILES=${recordings}" -P "${CMAKE_SOURCE_DIR}/cmake/embed_files.cmake"
		DEPENDS ${recordings} cmake/embed_files.cmake
		VERBATIM
	)

	# Las pruebas de los dibujos necesitan leer PNG.
	target_sources(mesh_maze_tests PRIVATE
		tests/figure_tests.cpp
		tests/recording_tests.cpp
		src/render/picture.cpp
		${MESH_MAZE_SPRITES}
		${MESH_MAZE_SOUNDS}
	)
	target_link_libraries(mesh_maze_tests PRIVATE $<IF:$<BOOL:${MINGW}>,png16$<SEMICOLON>z,PNG::PNG>)

	add_executable(mesh_maze
		src/main.cpp
		src/app/app.cpp
		src/app/control_names.cpp
		src/app/controls_screen.cpp
		src/app/editor_screen.cpp
		src/app/gamepad.cpp
		src/app/hud.cpp
		src/app/level_library.cpp
		src/app/pack_library.cpp
		src/app/pack_screens.cpp
		src/app/level_screens.cpp
		src/app/menu.cpp
		src/app/notice_board.cpp
		src/app/marks.cpp
		src/app/plan_view.cpp
		src/app/tool_options.cpp
		src/app/floor_map.cpp
		src/app/recording_library.cpp
		src/app/replay_screens.cpp
		src/app/video_screens.cpp
		src/app/save_screens.cpp
		src/app/score_screens.cpp
		src/app/company_screens.cpp
		src/app/exchange_screens.cpp
		src/app/versus_screens.cpp
		src/app/versus_hud.cpp
		src/app/horde_screens.cpp
		src/app/graphics_screen.cpp
		src/app/scene_builder.cpp
		src/app/screens.cpp
		src/app/script.cpp
		src/app/text_file.cpp
		src/audio/calm_tune.cpp
		src/audio/metal_tune.cpp
		src/audio/music.cpp
		src/audio/noise_maker.cpp
		src/audio/sound_player.cpp
		src/audio/synth.cpp
		src/render/camera.cpp
		src/render/canvas.cpp
		src/render/ceiling_maker.cpp
		src/render/gl.cpp
		src/render/bloom.cpp
		src/render/figure.cpp
		src/render/outdoor_props.cpp
		src/render/picture.cpp
		src/render/prop_maker.cpp
		src/render/sign_maker.cpp
		src/render/reflection.cpp
		src/render/renderer.cpp
		src/render/shape.cpp
		src/render/texture_maker.cpp
		src/video/video_file.cpp
		src/video/video_picture.cpp
		${MESH_MAZE_SPRITES}
		${MESH_MAZE_SOUNDS}
	)
	target_link_libraries(mesh_maze PRIVATE mesh_maze_core mesh_maze_net SDL3_ttf::SDL3_ttf SDL3::SDL3 OpenGL::GL PNG::PNG)
	target_compile_options(mesh_maze PRIVATE ${MESH_MAZE_WARNINGS})
	if(WIN32)
		target_link_libraries(mesh_maze PRIVATE mfuuid ole32) # los vídeos; lo demás de Media Foundation se carga al usarlo
		enable_language(RC)
		target_sources(mesh_maze PRIVATE assets/mesh_maze.rc) # el icono
	endif()
	if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
		# Sin la ventana negra de consola detrás del juego.
		set_target_properties(mesh_maze PROPERTIES WIN32_EXECUTABLE ON)
	endif()
	if(MINGW)
		# Copia junto al exe las DLL que necesita: la carpeta se puede llevar a otro Windows tal cual.
		target_link_options(mesh_maze PRIVATE -static-libgcc -static-libstdc++)
		get_filename_component(MESH_MAZE_MINGW_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
		add_custom_command(TARGET mesh_maze POST_BUILD
			COMMAND ${CMAKE_COMMAND}
				-DEXE=$<TARGET_FILE:mesh_maze>
				-DDEST=$<TARGET_FILE_DIR:mesh_maze>
				-DSEARCH_DIR=${MESH_MAZE_MINGW_BIN}
				-DOBJDUMP=${CMAKE_OBJDUMP}
				-P ${CMAKE_SOURCE_DIR}/cmake/copy_runtime_dlls.cmake
			VERBATIM
		)
	endif()

	# 5. El ZIP para pasar el juego a otra persona: `cpack --preset release`.
	if(MINGW)
		install(TARGETS mesh_maze
			RUNTIME_DEPENDENCIES
				DIRECTORIES "${MESH_MAZE_MINGW_BIN}"
				PRE_EXCLUDE_REGEXES "^[Aa][Pp][Ii]-[Mm][Ss]-.*" "^[Ee][Xx][Tt]-[Mm][Ss]-.*"
				POST_EXCLUDE_REGEXES ".*[/\\\\][Ww][Ii][Nn][Dd][Oo][Ww][Ss][/\\\\].*"
			RUNTIME DESTINATION .
		)
		configure_file(package/README.txt.in package/README.txt @ONLY NEWLINE_STYLE CRLF)
		configure_file("package/Level editor.cmd.in" "package/Level editor.cmd" @ONLY NEWLINE_STYLE CRLF)
		install(FILES "${CMAKE_BINARY_DIR}/package/README.txt" "${CMAKE_BINARY_DIR}/package/Level editor.cmd" DESTINATION .)
		install(FILES ../LICENSE DESTINATION . RENAME LICENSE.txt)
		install(FILES assets/sprites/LICENSE.txt DESTINATION licenses/freedoom)
		install(FILES assets/sounds/LICENSE.txt DESTINATION licenses/sounds)
		install(FILES third_party/enet/LICENSE.txt DESTINATION licenses/enet) # va dentro del exe, y MSYS2 no la trae
		# Las licencias de esas DLL, que piden ir con ellas. Si cambia alguna DLL, revisar la lista.
		foreach(name IN ITEMS
			SDL3 SDL3_ttf brotli bzip2 freetype gcc-libs gettext-runtime glib2 graphite2 harfbuzz libiconv libpng pcre2
			winpthreads zlib
		)
			install(DIRECTORY "${MESH_MAZE_MINGW_BIN}/../share/licenses/${name}" DESTINATION licenses)
		endforeach()

		set(CPACK_GENERATOR ZIP)
		set(CPACK_PACKAGE_FILE_NAME "Mesh Maze ${PROJECT_VERSION}") # también es la carpeta de dentro
		set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/package")
		set(CPACK_STRIP_FILES ON)
		include(CPack)
	endif()
endif()
