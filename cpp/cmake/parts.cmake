# Las piezas con las que se hace todo: una biblioteca por cada parte del código (add_part) y un programa por cada ejecutable (add_program).

# Una biblioteca. Los ficheros son los de la carpeta desde la que se llama; los `#include` se escriben siempre desde src/.
function(add_part name)
	add_library(${name} STATIC ${ARGN})
	target_include_directories(${name} PUBLIC "${CMAKE_SOURCE_DIR}/src")
	target_compile_options(${name} PRIVATE ${MESH_MAZE_WARNINGS})
endfunction()

# Un ejecutable con ventana, con su icono y, al lado, las DLL que necesita: su carpeta se puede llevar a otro Windows tal cual.
function(add_program name icon)
	add_executable(${name} ${ARGN})
	target_compile_options(${name} PRIVATE ${MESH_MAZE_WARNINGS})
	if(WIN32)
		target_sources(${name} PRIVATE "${icon}")
	endif()
	if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
		set_target_properties(${name} PROPERTIES WIN32_EXECUTABLE ON) # sin la ventana negra de consola detrás
	endif()
	if(MINGW)
		target_link_options(${name} PRIVATE -static-libgcc -static-libstdc++)
		add_custom_command(TARGET ${name} POST_BUILD
			COMMAND ${CMAKE_COMMAND}
				-DEXE=$<TARGET_FILE:${name}>
				-DDEST=$<TARGET_FILE_DIR:${name}>
				-DSEARCH_DIR=${MESH_MAZE_MINGW_BIN}
				-DOBJDUMP=${CMAKE_OBJDUMP}
				-P "${CMAKE_SOURCE_DIR}/cmake/copy_runtime_dlls.cmake"
			VERBATIM
		)
	endif()
endfunction()

# Mete unos ficheros dentro del programa: hace un .cpp con ellos y con la función que los busca por su nombre, que se declara en `header`.
# La ruta del .cpp queda en la variable `result`.
function(embed_files result function header)
	string(TOLOWER "${result}.cpp" name)
	set(output "${CMAKE_CURRENT_BINARY_DIR}/${name}")
	add_custom_command(OUTPUT "${output}"
		COMMAND ${CMAKE_COMMAND} "-DOUTPUT=${output}" "-DHEADER=${header}" "-DFUNCTION=${function}" "-DFILES=${ARGN}"
			-P "${CMAKE_SOURCE_DIR}/cmake/embed_files.cmake"
		DEPENDS ${ARGN} "${CMAKE_SOURCE_DIR}/cmake/embed_files.cmake"
		VERBATIM
	)
	set(${result} "${output}" PARENT_SCOPE)
endfunction()
