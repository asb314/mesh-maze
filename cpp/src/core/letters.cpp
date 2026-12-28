#include "core/letters.h"

namespace meshmaze {

// Los bytes de una letra que van detrás del primero empiezan por 10.
bool startsLetter(char byte) {
	return (static_cast<unsigned char>(byte) & 0xC0) != 0x80;
}

void removeLastLetter(std::string& text) {
	while (!text.empty() && !startsLetter(text.back())) {
		text.pop_back();
	}
	if (!text.empty()) {
		text.pop_back();
	}
}

std::string cleanName(const std::string& name, int longest) {
	std::string clean;
	int letters = 0;
	for (const char byte : name) {
		const bool isExtraSpace = byte == ' ' && (clean.empty() || clean.back() == ' ');
		const bool isControl = static_cast<unsigned char>(byte) < ' ' || byte == '\x7F';
		if (isExtraSpace || isControl) {
			continue;
		}
		if (startsLetter(byte) && ++letters > longest) {
			break;
		}
		clean += byte;
	}
	while (clean.ends_with(' ')) {
		clean.pop_back();
	}
	return clean;
}

} // namespace meshmaze
