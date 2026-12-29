# Escribir un vídeo MP4, y sacar sus fotogramas de lo que se dibuja.
add_part(mesh_maze_video_file video_file.cpp)
if(WIN32)
	target_link_libraries(mesh_maze_video_file PUBLIC mfuuid ole32) # lo demás de Media Foundation se carga al usarlo
endif()

if(MESH_MAZE_BUILD_APP)
	add_part(mesh_maze_video video_picture.cpp)
	target_link_libraries(mesh_maze_video PUBLIC mesh_maze_video_file mesh_maze_render)
endif()
