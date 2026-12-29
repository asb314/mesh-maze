#include "base/child_program.h"

namespace meshmaze {

namespace {

std::string pathOf(const std::string& name) {
#ifdef SDL_PLATFORM_WINDOWS
	const char* const ending = ".exe";
#else
	const char* const ending = "";
#endif
	const char* const folder = SDL_GetBasePath(); // la de este programa; acaba en barra
	return (folder ? folder : "") + name + ending;
}

} // namespace

ChildProgram::~ChildProgram() {
	release();
}

bool ChildProgram::exists(const std::string& name) {
	return SDL_GetPathInfo(pathOf(name).c_str(), nullptr);
}

bool ChildProgram::open(const std::string& name, const std::vector<std::string>& arguments) {
	release();
	const std::string path = pathOf(name);
	std::vector<const char*> words = {path.c_str()};
	for (const std::string& argument : arguments) {
		words.push_back(argument.c_str());
	}
	words.push_back(nullptr);
	const SDL_PropertiesID options = SDL_CreateProperties();
	SDL_SetPointerProperty(options, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, words.data());
	// Sin consola que compartir: un programa con ventana no la tiene, y sin decir esto Windows no abriría el otro.
	for (const char* const stream : {SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER}) {
		SDL_SetNumberProperty(options, stream, SDL_PROCESS_STDIO_NULL);
	}
	m_process = SDL_CreateProcessWithProperties(options);
	SDL_DestroyProperties(options);
	if (!m_process) {
		SDL_Log("Cannot open %s: %s", path.c_str(), SDL_GetError());
	}
	return m_process != nullptr;
}

void ChildProgram::close() {
	if (m_process) {
		SDL_KillProcess(m_process, true);
		release();
	}
}

void ChildProgram::release() {
	SDL_DestroyProcess(m_process); // solo lo suelta: no lo cierra
	m_process = nullptr;
}

} // namespace meshmaze
