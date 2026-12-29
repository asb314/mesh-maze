# Cómo se ve un laberinto, por dentro, desde fuera y en un plano. Lo comparten el juego y el editor.
add_part(mesh_maze_view
	icons.cpp
	plan_view.cpp
	player_files.cpp
	scene_builder.cpp
	sign_board.cpp
	steering.cpp
	world_setup.cpp
)
target_link_libraries(mesh_maze_view PUBLIC mesh_maze_render)
