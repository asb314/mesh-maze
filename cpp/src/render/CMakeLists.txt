# El laberinto en 3D. Las formas y los dibujos son solo números, y se pueden probar sin ventana; lo que usa OpenGL va aparte.
find_package(PNG REQUIRED)
file(GLOB sheets CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/assets/sprites/*.png") # las hojas de las criaturas
embed_files(SPRITE_FILES findSpriteFile render/sprite_files.h ${sheets})
add_part(mesh_maze_shapes
	camera.cpp
	ceiling_maker.cpp
	figure.cpp
	outdoor_props.cpp
	picture.cpp
	prop_maker.cpp
	reflection.cpp
	relief.cpp
	room_props.cpp
	shape.cpp
	sign_maker.cpp
	${SPRITE_FILES}
)
target_link_libraries(mesh_maze_shapes PUBLIC mesh_maze_core $<IF:$<BOOL:${MINGW}>,png16$<SEMICOLON>z,PNG::PNG>)

if(MESH_MAZE_BUILD_APP)
	add_part(mesh_maze_render
		bloom.cpp
		image_loader.cpp
		renderer.cpp
		room_textures.cpp
		texture_maker.cpp
	)
	target_link_libraries(mesh_maze_render PUBLIC mesh_maze_shapes mesh_maze_base)
endif()
