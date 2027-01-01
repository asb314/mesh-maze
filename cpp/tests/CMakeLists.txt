add_executable(mesh_maze_tests
	test_main.cpp
	maze_tests.cpp
	movement_tests.cpp
	session_tests.cpp
	medal_tests.cpp
	return_tests.cpp
	ghost_tests.cpp
	replay_tests.cpp
	pilot_tests.cpp
	guard_tests.cpp
	guard_kind_tests.cpp
	guard_traits_tests.cpp
	spider_tests.cpp
	weapon_tests.cpp
	character_tests.cpp
	difficulty_tests.cpp
	skill_tests.cpp
	cheats_tests.cpp
	controls_tests.cpp
	lock_tests.cpp
	door_tests.cpp
	search_tests.cpp
	secret_tests.cpp
	window_tests.cpp
	outdoors_tests.cpp
	fight_tests.cpp
	trap_tests.cpp
	boss_tests.cpp
	wraith_tests.cpp
	flyer_tests.cpp
	pursuer_tests.cpp
	zombie_tests.cpp
	target_tests.cpp
	escape_tests.cpp
	crusher_tests.cpp
	low_passage_tests.cpp
	low_wall_tests.cpp
	relief_tests.cpp
	raised_floor_tests.cpp
	bent_wall_tests.cpp
	cell_height_tests.cpp
	chalk_tests.cpp
	ceiling_shape_tests.cpp
	cable_tests.cpp
	current_tests.cpp
	fire_tests.cpp
	fog_tests.cpp
	gas_tests.cpp
	bottle_tests.cpp
	secret_exit_tests.cpp
	pond_tests.cpp
	fountain_tests.cpp
	timed_door_tests.cpp
	water_tests.cpp
	friend_tests.cpp
	survivor_tests.cpp
	bystander_tests.cpp
	company_tests.cpp
	versus_tests.cpp
	horde_tests.cpp
	hotel_tests.cpp
	descent_tests.cpp
	arena_tests.cpp
	lockstep_tests.cpp
	connection_tests.cpp
	network_tests.cpp
	security_camera_tests.cpp
	hard_fall_tests.cpp
	downfall_tests.cpp
	hoist_tests.cpp
	hall_tests.cpp
	stair_tests.cpp
	raft_tests.cpp
	lift_tests.cpp
	power_tests.cpp
	supply_tests.cpp
	teleport_tests.cpp
	ambush_tests.cpp
	arsenal_tests.cpp
	sidearm_tests.cpp
	barrel_tests.cpp
	block_tests.cpp
	blueprint_tests.cpp
	editor_tests.cpp
	level_camera_tests.cpp
	daily_tests.cpp
	decor_tests.cpp
	prop_tests.cpp
	reflection_tests.cpp
	mark_tests.cpp
	progress_tests.cpp
	score_tests.cpp
	language_tests.cpp
	level_code_tests.cpp
	level_pack_tests.cpp
	discovery_tests.cpp
	light_tests.cpp
	hearing_tests.cpp
	talk_tests.cpp
	cry_tests.cpp
	thing_sound_tests.cpp
	caption_tests.cpp
	photo_tests.cpp
	rumble_tests.cpp
	throwable_tests.cpp
	fragile_tests.cpp
	music_tests.cpp
	sign_tests.cpp
	flood_tests.cpp
	trigger_tests.cpp
	soundscape_tests.cpp
	video_tests.cpp
	figure_tests.cpp
	recording_tests.cpp
	"${CMAKE_SOURCE_DIR}/src/game/marks.cpp" # estos dos solo hacen cuentas
	"${CMAKE_SOURCE_DIR}/src/game/wound_pulse.cpp"
)
target_link_libraries(mesh_maze_tests PRIVATE mesh_maze_editing mesh_maze_net mesh_maze_shapes mesh_maze_synth mesh_maze_video_file)
target_include_directories(mesh_maze_tests PRIVATE "${CMAKE_SOURCE_DIR}/third_party" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(mesh_maze_tests PRIVATE ${MESH_MAZE_WARNINGS})
# Una prueba busca en el código los textos sin traducir.
target_compile_definitions(mesh_maze_tests PRIVATE MESH_MAZE_SOURCES="${CMAKE_SOURCE_DIR}/src")
if(MINGW)
	# Sin DLL de MinGW: se ejecuta igual desde cualquier consola.
	target_link_options(mesh_maze_tests PRIVATE -static)
endif()

# `ctest` las pasa en trozos, para hacer varios a la vez: cada una de las que recorren todos los niveles, que son las más largas,
# y las demás, de diez en diez. El último trozo de cada clase no tiene final, así que no se queda ninguna fuera.
function(add_test_parts name filter step last)
	foreach(first RANGE 1 ${last} ${step})
		math(EXPR end "${first} + ${step} - 1")
		if(end GREATER_EQUAL last)
			set(end 100000)
		endif()
		add_test(NAME ${name}_${first} COMMAND mesh_maze_tests "${filter}" --first=${first} --last=${end})
	endforeach()
endfunction()
add_test_parts(all_levels "--test-case=Todos los niveles*" 1 7)
add_test_parts(rest "--test-case-exclude=Todos los niveles*" 10 1071)

# El jugador simulado, para probar laberintos sueltos: `mesh_maze_play nivel.txt`.
add_executable(mesh_maze_play "${CMAKE_SOURCE_DIR}/tools/play_level.cpp")
target_link_libraries(mesh_maze_play PRIVATE mesh_maze_core)
target_include_directories(mesh_maze_play PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(mesh_maze_play PRIVATE ${MESH_MAZE_WARNINGS})
if(MINGW)
	target_link_options(mesh_maze_play PRIVATE -static)
endif()
