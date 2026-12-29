# Los sonidos y la música: por un lado calcularlos, que se puede probar sin altavoces, y por otro tocarlos.
file(GLOB recordings CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/assets/sounds/*.wav")
embed_files(SOUND_FILES findSoundFile audio/sound_files.h ${recordings})
add_part(mesh_maze_synth
	calm_tune.cpp
	metal_tune.cpp
	music.cpp
	noise_maker.cpp
	synth.cpp
	${SOUND_FILES}
)
target_link_libraries(mesh_maze_synth PUBLIC mesh_maze_core)

if(MESH_MAZE_BUILD_APP)
	add_part(mesh_maze_audio sound_player.cpp)
	target_link_libraries(mesh_maze_audio PUBLIC mesh_maze_synth SDL3::SDL3)
endif()
