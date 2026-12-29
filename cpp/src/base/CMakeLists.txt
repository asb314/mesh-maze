# Lo que necesita cualquier programa con ventana: abrirla, el bucle principal, dibujar en 2D, los menús, los guiones y los ficheros.
# No sabe nada de laberintos: vale tal cual para otro juego.
add_part(mesh_maze_base
	canvas.cpp
	child_program.cpp
	gl.cpp
	menu.cpp
	program.cpp
	script.cpp
	text_file.cpp
	window_frame.cpp
	window_size.cpp
)
target_link_libraries(mesh_maze_base PUBLIC SDL3_ttf::SDL3_ttf SDL3::SDL3 OpenGL::GL)
