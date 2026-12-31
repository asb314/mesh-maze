# El editor de niveles. Lo que hace cada herramienta va aparte, sin ventana, para poder probarlo.
add_part(mesh_maze_editing
	block.cpp
	editor.cpp
	level_camera.cpp
)
target_link_libraries(mesh_maze_editing PUBLIC mesh_maze_core mesh_maze_shapes)

if(MESH_MAZE_BUILD_APP)
	add_program(mesh_maze_editor "${CMAKE_SOURCE_DIR}/assets/mesh_maze_editor.rc"
		autosave.cpp
		contents.cpp
		editor_app.cpp
		editor_screen.cpp
		help_sheet.cpp
		main.cpp
		tool_options.cpp
	)
	target_link_libraries(mesh_maze_editor PRIVATE mesh_maze_editing mesh_maze_view mesh_maze_audio)
endif()
