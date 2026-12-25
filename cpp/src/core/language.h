#pragma once

#include <format>
#include <string>

namespace meshmaze {

// Los idiomas del juego. El orden se guarda en el progreso: los nuevos, al final.
enum class Language { English, Spanish };
inline constexpr int kLanguageCount = 2;

// El idioma de todos los textos, desde ahora. Al arrancar es el inglés.
void setLanguage(Language language);
Language chosenLanguage();

// `tr`, de «translate»: el texto en el idioma elegido. En el código los textos se escriben en inglés, siempre
// así: tr("Play"). La traducción se añade en language.cpp; una prueba avisa si falta alguna.
const char* tr(const char* english);
inline std::string tr(const std::string& english) {
	return tr(english.c_str());
}

// Con huecos: tr("Level {}", 3). El texto traducido lleva los mismos huecos.
template <typename... Values>
std::string tr(const char* english, const Values&... values) {
	return std::vformat(tr(english), std::make_format_args(values...));
}

// Uno o varios: trCount(guards, "1 guard", "{} guards").
inline std::string trCount(long long count, const char* one, const char* many) {
	return count == 1 ? tr(one) : tr(many, count);
}

} // namespace meshmaze
