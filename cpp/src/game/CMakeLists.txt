# El juego.
add_program(mesh_maze "${CMAKE_SOURCE_DIR}/assets/mesh_maze.rc"
	app.cpp
	caption_view.cpp
	company_screens.cpp
	control_names.cpp
	controls_screen.cpp
	downfall_view.cpp
	exchange_screens.cpp
	floor_map.cpp
	gamepad.cpp
	graphics_screen.cpp
	horde_screens.cpp
	descent_screens.cpp
	hud.cpp
	hud_screen.cpp
	level_library.cpp
	level_screens.cpp
	main.cpp
	marks.cpp
	mask_view.cpp
	notice_board.cpp
	pack_library.cpp
	pack_screens.cpp
	photo_screen.cpp
	recording_library.cpp
	replay_screens.cpp
	save_screens.cpp
	scope_view.cpp
	score_screens.cpp
	screens.cpp
	sound_screen.cpp
	versus_hud.cpp
	versus_screens.cpp
	video_screens.cpp
	wound_pulse.cpp
)
target_link_libraries(mesh_maze PRIVATE mesh_maze_view mesh_maze_audio mesh_maze_video mesh_maze_net)
