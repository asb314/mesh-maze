# La carpeta `levels`, al lado de los programas: una copia de los laberintos de la campaña, los niveles de regalo y los paquetes que
# vienen con el juego, que se hacen con lo que hay en `packs`.
# En el ZIP se hace de nuevo (package.cmake), para que no lleve nada de lo que se haya guardado aquí a mano.
add_executable(mesh_maze_export tools/export_levels.cpp)
target_compile_options(mesh_maze_export PRIVATE ${MESH_MAZE_WARNINGS})
target_link_libraries(mesh_maze_export PRIVATE mesh_maze_core)
if(MINGW)
	target_link_options(mesh_maze_export PRIVATE -static) # sin DLL: se ejecuta mientras se compila
endif()
add_custom_target(mesh_maze_levels ALL
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/levels" "${CMAKE_BINARY_DIR}/levels"
	COMMAND ${CMAKE_COMMAND} -E rm -f "${CMAKE_BINARY_DIR}/levels/extra/.gitkeep"
	COMMAND mesh_maze_export "${CMAKE_BINARY_DIR}/levels" "${CMAKE_SOURCE_DIR}/packs"
	VERBATIM
)
