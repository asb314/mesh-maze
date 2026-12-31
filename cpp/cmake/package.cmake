# El ZIP para pasar el juego a otra persona: `cpack --preset release`.
if(MINGW)
	install(TARGETS mesh_maze mesh_maze_editor
		RUNTIME_DEPENDENCIES
			DIRECTORIES "${MESH_MAZE_MINGW_BIN}"
			PRE_EXCLUDE_REGEXES "^[Aa][Pp][Ii]-[Mm][Ss]-.*" "^[Ee][Xx][Tt]-[Mm][Ss]-.*"
			POST_EXCLUDE_REGEXES ".*[/\\\\][Ww][Ii][Nn][Dd][Oo][Ww][Ss][/\\\\].*"
		RUNTIME DESTINATION .
	)
	configure_file(package/README.txt.in package/README.txt @ONLY NEWLINE_STYLE CRLF)
	install(FILES "${CMAKE_BINARY_DIR}/package/README.txt" DESTINATION .)
	install(FILES ../LICENSE DESTINATION . RENAME LICENSE.txt)
	install(DIRECTORY levels DESTINATION . PATTERN .gitkeep EXCLUDE)
	install(CODE "execute_process(COMMAND \"$<TARGET_FILE:mesh_maze_export>\" \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/levels\" \"${CMAKE_SOURCE_DIR}/packs\" COMMAND_ERROR_IS_FATAL ANY)")
	install(FILES assets/sprites/LICENSE.txt DESTINATION licenses/freedoom)
	install(FILES assets/sounds/LICENSE.txt DESTINATION licenses/sounds)
	install(FILES third_party/enet/LICENSE.txt DESTINATION licenses/enet) # va dentro del exe, y MSYS2 no la trae
	# Las licencias de esas DLL, que piden ir con ellas. Si cambia alguna DLL, revisar la lista.
	foreach(name IN ITEMS
		SDL3 SDL3_ttf brotli bzip2 freetype gcc-libs gettext-runtime glib2 graphite2 harfbuzz libiconv libpng pcre2
		winpthreads zlib
	)
		install(DIRECTORY "${MESH_MAZE_MINGW_BIN}/../share/licenses/${name}" DESTINATION licenses)
	endforeach()

	set(CPACK_GENERATOR ZIP)
	set(CPACK_PACKAGE_FILE_NAME "Mesh Maze ${PROJECT_VERSION}") # también es la carpeta de dentro
	set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/package")
	set(CPACK_STRIP_FILES ON)
	include(CPack)
endif()
