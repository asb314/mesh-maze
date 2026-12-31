#include "render/image_loader.h"

#include "render/figure.h"
#include "render/sprite_files.h"

namespace meshmaze {

namespace {

constexpr int kTextureSize = 512;
// Los píxeles de alto que debe tener cada dibujo, como poco.
constexpr int kSharpHeight = 160;
constexpr int kSharpHeldHeight = 500; // el arma en la mano se ve mucho más de cerca
constexpr int kWidestSheet = 8192;	  // y lo ancha que puede ser una hoja: las tarjetas antiguas no admiten más

// Son dibujos de los años noventa: se agrandan unas cuantas veces, redondeando, para que de cerca no se noten los píxeles.
// El volumen, en cambio, es suave: basta con el tamaño del original.
ImageLoader::SheetImage loadSheet(Sheet sheet) {
	const SheetPlan& plan = planOf(sheet);
	Picture picture = readPng(findSpriteFile(plan.file));
	Picture relief = isRound(sheet) ? makeRelief(picture, plan.columns, plan.rows) : Picture{};
	const int sharp = (isHeld(sheet) ? kSharpHeldHeight : kSharpHeight) * plan.rows;
	while (picture.height < sharp && 2 * picture.width <= kWidestSheet) {
		picture = enlarge(picture);
	}
	return {soften(picture), std::move(relief)};
}

} // namespace

ImageLoader::ImageLoader() {
	for (int i = 0; i < kSheetCount; ++i) {
		sheets.push_back(std::async(std::launch::async, loadSheet, static_cast<Sheet>(i)));
	}
	for (int i = 0; i < kPatternCount; ++i) {
		textures.push_back(std::async(std::launch::async, makeTexture, static_cast<Pattern>(i), kTextureSize));
	}
}

} // namespace meshmaze
