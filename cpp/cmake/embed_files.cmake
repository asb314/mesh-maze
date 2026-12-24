# Mete unos ficheros dentro del programa: escribe un .cpp con sus bytes, para no tener que llevarlos al lado del exe.
# Uso: cmake -DOUTPUT=<.cpp> -DFILES=<lista> -P embed_files.cmake
set(arrays "")
set(cases "")
foreach(path IN LISTS FILES)
	get_filename_component(name "${path}" NAME_WE)
	file(READ "${path}" bytes HEX)
	string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
	string(APPEND arrays "constexpr unsigned char ${name}[] = {${bytes}};\n")
	string(APPEND cases "\tif (name == \"${name}\") {\n\t\treturn ${name};\n\t}\n")
endforeach()
file(WRITE "${OUTPUT}" "// Generado por cmake/embed_files.cmake.
#include \"render/sprite_files.h\"

namespace meshmaze {

namespace files {
${arrays}}

std::span<const unsigned char> findSpriteFile(std::string_view name) {
	using namespace files;
${cases}	return {};
}

} // namespace meshmaze
")
