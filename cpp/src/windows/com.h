#pragma once

// Solo en Windows: lo mínimo para usar los servicios que ofrece por COM, como el cortafuegos o los codificadores de vídeo.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <unknwn.h>

#include <memory>

namespace meshmaze {

struct Releaser {
	void operator()(IUnknown* object) const { object->Release(); }
};
// Un objeto de COM, que se suelta solo.
template <typename Interface>
using Held = std::unique_ptr<Interface, Releaser>;

// COM hay que encenderlo en cada hilo.
struct ComLibrary {
	ComLibrary() : isMine(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {}
	~ComLibrary() {
		if (isMine) {
			CoUninitialize();
		}
	}
	ComLibrary(const ComLibrary&) = delete;
	ComLibrary& operator=(const ComLibrary&) = delete;

	bool isMine;
};

} // namespace meshmaze
