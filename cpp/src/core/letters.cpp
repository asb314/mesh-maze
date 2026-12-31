#include "core/letters.h"

#include <algorithm>
#include <sstream>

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

std::vector<std::string> wrapText(const std::string& text, int longest) {
	std::vector<std::string> lines(1);
	std::istringstream words(text);
	for (std::string word; words >> word;) {
		const std::string longer = lines.back().empty() ? word : lines.back() + " " + word;
		if (lines.back().empty() || std::count_if(longer.begin(), longer.end(), startsLetter) <= longest) {
			lines.back() = longer;
		} else {
			lines.push_back(word);
		}
	}
	return lines;
}

} // namespace meshmaze
