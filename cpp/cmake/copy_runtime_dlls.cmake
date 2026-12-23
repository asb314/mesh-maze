# Copia junto a un ejecutable de MinGW las DLL que necesita y no son del sistema.
# Uso: cmake -DEXE=<exe> -DDEST=<carpeta> -DSEARCH_DIR=<bin de MinGW> -DOBJDUMP=<objdump> -P copy_runtime_dlls.cmake

set(CMAKE_GET_RUNTIME_DEPENDENCIES_PLATFORM "windows+pe")
set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL "objdump")
set(CMAKE_GET_RUNTIME_DEPENDENCIES_COMMAND "${OBJDUMP}")

file(GET_RUNTIME_DEPENDENCIES
	EXECUTABLES "${EXE}"
	RESOLVED_DEPENDENCIES_VAR resolved
	UNRESOLVED_DEPENDENCIES_VAR unresolved
	DIRECTORIES "${SEARCH_DIR}"
	PRE_EXCLUDE_REGEXES "^[Aa][Pp][Ii]-[Mm][Ss]-.*" "^[Ee][Xx][Tt]-[Mm][Ss]-.*"
	POST_EXCLUDE_REGEXES ".*[/\\\\][Ww][Ii][Nn][Dd][Oo][Ww][Ss][/\\\\].*"
)

file(TO_CMAKE_PATH "${DEST}" dest)
set(copied 0)
foreach(dll IN LISTS resolved)
	file(TO_CMAKE_PATH "${dll}" dll)
	get_filename_component(dir "${dll}" DIRECTORY)
	if(NOT dir STREQUAL dest)
		file(COPY "${dll}" DESTINATION "${dest}")
		math(EXPR copied "${copied} + 1")
	endif()
endforeach()
message(STATUS "copy_runtime_dlls: ${copied} DLL copiadas a ${dest}")

foreach(name IN LISTS unresolved)
	message(WARNING "copy_runtime_dlls: no se encontró ${name}")
endforeach()
