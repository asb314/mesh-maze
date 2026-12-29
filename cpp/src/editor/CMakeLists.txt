# El editor de niveles. Lo que hace cada herramienta va aparte, sin ventana, para poder probarlo.
add_part(mesh_maze_editing
	block.cpp
	editor.cpp
)
target_link_libraries(mesh_maze_editing PUBLIC mesh_maze_core)
