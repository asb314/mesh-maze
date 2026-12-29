#include "core/cell_layers.h"

#include <tuple>
#include <vector>

namespace meshmaze {

namespace {

template <typename Value>
struct Layer {
	std::vector<Value> Blueprint::*cells;
	Value usual;  // lo que hay en una celda sin nada
	bool spreads; // ¿sigue más allá del borde al agrandar el plano?
};

constexpr std::tuple kLayers{
	Layer{&Blueprint::materials, Material::Brick, true},
	Layer{&Blueprint::lights, Light::Lit, true},
	Layer{&Blueprint::burning, false, false},
	Layer{&Blueprint::foggy, false, true},
	Layer{&Blueprint::gases, Gas::None, true},
	Layer{&Blueprint::waters, Water::None, false},
	Layer{&Blueprint::currents, -1, false},
	Layer{&Blueprint::crushers, false, false},
	Layer{&Blueprint::lows, false, false},
	Layer{&Blueprint::ceilings, CeilingShape::Flat, false},
	Layer{&Blueprint::tunes, Tune::Usual, true},
	Layer{&Blueprint::ambiences, Noise::None, true},
};

// Llama a `visit` con cada línea de la tabla.
template <typename Visit>
void visitLayers(Visit visit) {
	std::apply([&](const auto&... layer) { (visit(layer), ...); }, kLayers);
}

} // namespace

void clearLayers(Blueprint& plan) {
	visitLayers([&](const auto& layer) { (plan.*layer.cells).assign(plan.layout.links.size(), layer.usual); });
}

void clearLayersAt(Blueprint& plan, int cell) {
	visitLayers([&](const auto& layer) { (plan.*layer.cells)[cell] = layer.usual; });
}

void copyLayersAt(const Blueprint& from, int cell, Blueprint& to, int there) {
	visitLayers([&](const auto& layer) { (to.*layer.cells)[there] = (from.*layer.cells)[cell]; });
}

void spreadLayersAt(const Blueprint& from, int cell, Blueprint& to, int there) {
	visitLayers([&](const auto& layer) {
		if (layer.spreads) {
			(to.*layer.cells)[there] = (from.*layer.cells)[cell];
		}
	});
}

bool hasSameLayersAt(const Blueprint& one, const Blueprint& other, int cell) {
	bool isSame = true;
	visitLayers([&](const auto& layer) { isSame = isSame && (one.*layer.cells)[cell] == (other.*layer.cells)[cell]; });
	return isSame;
}

} // namespace meshmaze
