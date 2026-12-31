#include "render/renderer.h"

#include "core/fog.h"
#include "render/ceiling_maker.h"
#include "render/prop_maker.h"
#include "render/shaders.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace meshmaze {

namespace {

constexpr float kGlowStrength = 2.0f; // cuánto se nota el resplandor

// El material de cada dibujo de la pila, para pintarlo de su color.
constexpr Material kPatternMaterials[] = {
	Material::Brick, Material::Stone, Material::Metal, Material::Wood, Material::Tile, Material::Castle, Material::Field, Material::Field, Material::Field, Material::Field, Material::Tile, Material::Tile,
	Material::Hotel, Material::Hotel, Material::Hotel, Material::Marble, Material::Marble, Material::Marble, Material::Kitchen, Material::Kitchen, Material::Kitchen,
	Material::Pool, Material::Pool, Material::Garage, Material::Garage, Material::Gym, Material::Gym,
};
static_assert(std::size(kPatternMaterials) == kPatternCount);
constexpr double kSkySide = 100; // la mitad del cubo en el que se pinta el cielo; menos de kFar, contando las esquinas
constexpr int kSkyVertices = 36;

// Para lo que va pegado a la pantalla, que no se acerca con lo demás.
Matrix plainMatrixOf(Camera camera, const Viewport& view) {
	camera.zoom = 1;
	return viewProjectionOf(camera, static_cast<double>(view.width) / view.height);
}

float layerOf(Material material, int axis, Land land, bool isOutside, bool isCeiling = false) {
	return static_cast<float>(patternOf(material, axis, land, isCeiling) + (isOutside ? 100 : 0)); // lo deshace el sombreador de paredes
}

// Los mismos números que en el sombreador de paredes.
enum WallMode { XRay = 0, PanelOnly = 1, Solid = 2, Doom = 3 };

void append(std::vector<float>& values, const Vec3& point) {
	for (const double coordinate : point) {
		values.push_back(static_cast<float>(coordinate));
	}
}

void append(std::vector<float>& values, const Color3& color) {
	values.insert(values.end(), color.begin(), color.end());
}

// Una lámina, en dos triángulos. `frame` es su dibujo en la hoja, y lo demás, lo que pide el sombreador de figuras (shaders.h).
void addBoard(
	std::vector<float>& values, const std::array<Vec3, 4>& corners, bool isMirrored, const std::array<double, 4>& frame,
	double light, double opacity, const Color3& dye, const Vec3& right, const Vec3& body
) {
	for (const int corner : {0, 1, 2, 0, 2, 3}) {
		const bool isRight = (corner == 1 || corner == 2) != isMirrored;
		append(values, corners[corner]);
		values.push_back(isRight ? 1.0f : 0.0f);
		values.push_back(corner < 2 ? 1.0f : 0.0f);
		for (const double number : frame) {
			values.push_back(static_cast<float>(number));
		}
		values.push_back(static_cast<float>(light));
		values.push_back(static_cast<float>(opacity));
		append(values, dye);
		append(values, right);
		append(values, body);
	}
}

// Los que están más lejos no se dibujan: no se distinguen.
constexpr double kFigureRange = 16;
// Y al meterse en uno se va deshaciendo, para que no tape la vista.
constexpr float kFigureMelt = 0.22f;
// La sombra de una figura: lo que mide respecto a su altura, lo oscura que es y lo que se separa del suelo, para que no se mezcle con él.
constexpr double kShadowSize = 0.36;
constexpr double kShadowDarkness = 0.6;
constexpr double kShadowLift = 0.006;
// De qué color se tiñe lo verde de cada una, para que no salgan todas iguales. Es el truco de DOOM para distinguir a los
// jugadores.
constexpr Color3 kDyes[kFigureVariants] = {{0, 1, 0}, {0.2f, 0.45f, 1.1f}, {1, 0.6f, 0.1f}};
// Quien juega a solas y, si son varias, cada una (ver palette::kPlayers).
constexpr Color3 kPlayerDyes[] = {{1.8f, 1.8f, 1.8f}, {0.4f, 1.8f, 0.7f}, {0.5f, 1.2f, 2.2f}, {2.2f, 1.1f, 0.3f}, {2.2f, 0.9f, 1.8f}};
constexpr Color3 kGhostDye = {0.6f, 1.1f, 1.3f};

int wallModeOf(const Scene& scene) {
	return scene.walls == WallView::Mesh ? PanelOnly : scene.walls == WallView::Doom ? Doom : Solid;
}

// Crea una pila de imágenes del mismo tamaño y la deja elegida.
GLuint createTextureStack(int size, int layers) {
	GLuint texture = 0;
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
	glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, size, size, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	// Filtro anisótropo: el suelo, visto de refilón, se mantiene nítido. No es parte de OpenGL 3.3, pero lo
	// tienen casi todas las tarjetas.
	if (SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic")) {
		glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
	}
	return texture;
}

void fillLayer(GLuint texture, int layer, int size, const std::vector<std::uint8_t>& pixels) {
	glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
	glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, size, size, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
}

} // namespace

void Scene::addLine(const Vec3& from, const Vec3& to, const Color3& color, double width) {
	append(lines, from);
	append(lines, to);
	append(lines, color);
	lines.push_back(static_cast<float>(width));
}

void Scene::addPoint(const Vec3& position, const Color3& color, double size) {
	append(points, position);
	append(points, color);
	points.push_back(static_cast<float>(size));
}

void Scene::addBox(const Vec3& center, const Vec3& half, const Color3& color, double width) {
	addTurnedBox(center, half, 0, color, width);
}

void Scene::addCube(const Vec3& center, double half, double angle, const Color3& color, double width) {
	addTurnedBox(center, {half, half, half}, angle, color, width);
}

void Scene::addTurnedBox(const Vec3& center, const Vec3& half, double angle, const Color3& color, double width) {
	// Las esquinas van del 0 al 7: cada bit dice en qué lado está en x, en y y en z.
	const auto corner = [&](int index) {
		const double x = index & 1 ? half[0] : -half[0];
		const double y = index & 2 ? half[1] : -half[1];
		const double z = index & 4 ? half[2] : -half[2];
		return center + Vec3{x * std::cos(angle) - z * std::sin(angle), y, x * std::sin(angle) + z * std::cos(angle)};
	};
	// Dos esquinas forman arista si solo cambia un bit.
	for (int index = 0; index < 8; ++index) {
		for (const int bit : {1, 2, 4}) {
			if ((index & bit) == 0) {
				addLine(corner(index), corner(index | bit), color, width);
			}
		}
	}
}

void Scene::addRing(const Vec3& center, const Vec3& u, const Vec3& v, const Color3& color, double width) {
	constexpr int kSides = 20;
	const auto point = [&](int side) {
		const double angle = 2 * std::numbers::pi * side / kSides;
		return center + u * std::cos(angle) + v * std::sin(angle);
	};
	for (int side = 0; side < kSides; ++side) {
		addLine(point(side), point(side + 1), color, width);
	}
}

void Scene::addBlock(const Vec3& center, const Vec3& half, const Color3& color) {
	addTurnedBlock(center, std::array{Vec3{half[0], 0, 0}, Vec3{0, half[1], 0}, Vec3{0, 0, half[2]}}, color);
}

void Scene::addTurnedBlock(const Vec3& center, const std::array<Vec3, 3>& axes, const Color3& color) {
	for (int axis = 0; axis < 3; ++axis) {
		const Vec3& u = axes[axis == 0 ? 1 : 0];
		const Vec3& v = axes[axis == 2 ? 1 : 2];
		for (const double side : {1.0, -1.0}) {
			const Vec3 middle = center + axes[axis] * side;
			// Cada cara con su tono, como en addGem: la de arriba es la más clara.
			const float shade = axis == 1 ? (side > 0 ? 1.0f : 0.35f) : axis == 0 ? 0.72f : 0.55f;
			const Color3 faceColor = {color[0] * shade, color[1] * shade, color[2] * shade};
			for (const Vec3& corner : {middle - u - v, middle + u - v, middle + u + v, middle - u - v, middle + u + v, middle - u + v}) {
				append(solids, corner);
				append(solids, faceColor);
			}
		}
	}
}

void Scene::addGem(const Vec3& center, double radius, double angle, const Color3& color) {
	constexpr double kPi = std::numbers::pi;
	for (int side = 0; side < 4; ++side) {
		const double a = angle + side * kPi / 2;
		const double b = a + kPi / 2;
		const Vec3 left = center + Vec3{std::cos(a), 0, std::sin(a)} * (radius * 0.7);
		const Vec3 right = center + Vec3{std::cos(b), 0, std::sin(b)} * (radius * 0.7);
		// Cada cara lleva un tono según hacia dónde mira: con eso basta para que parezca sólida.
		const double facing = 0.5 + 0.5 * std::cos(a + kPi / 4 - 0.8);
		for (const double tip : {radius, -radius}) {
			const auto shade = static_cast<float>((tip > 0 ? 0.65 : 0.35) + 0.6 * facing);
			const Color3 faceColor = {color[0] * shade, color[1] * shade, color[2] * shade};
			for (const Vec3& corner : {center + Vec3{0, tip, 0}, left, right}) {
				append(solids, corner);
				append(solids, faceColor);
			}
		}
	}
}

void Scene::addArrow(const Vec3& aim, const Color3& color) {
	constexpr int kSides = 16;
	constexpr double kTilt = 1.3;	 // se ve como desde arriba: de frente y a la altura de los ojos solo se le vería la cola
	constexpr double kLift = 0.45;	// lo que queda por encima del centro de la vista, a una celda de los ojos
	constexpr double kLength = 0.115; // la mitad de lo que mide
	constexpr double kNeck = 0.005;	 // dónde acaba el palo y empieza la punta
	const Basis basis = basisOf(camera.look);
	// La dirección, vista por el jugador: a la derecha, hacia arriba y hacia el fondo.
	const double ahead = dot(aim, basis.forward);
	const double above = dot(aim, basis.up);
	const Vec3 tip = basis.right * dot(aim, basis.right) + basis.up * (above * std::cos(kTilt) + ahead * std::sin(kTilt)) +
					 basis.forward * (ahead * std::cos(kTilt) - above * std::sin(kTilt));
	const Vec3 center = camera.eye + basis.forward + basis.up * kLift;
	// Dos direcciones en ángulo recto con la flecha, para dar la vuelta a su alrededor.
	const Vec3 other = std::abs(dot(tip, basis.right)) < 0.8 ? basis.right : basis.up;
	const Vec3 cross = {tip[1] * other[2] - tip[2] * other[1], tip[2] * other[0] - tip[0] * other[2], tip[0] * other[1] - tip[1] * other[0]};
	const Vec3 u = cross * (1 / length(cross));
	const Vec3 v = {tip[1] * u[2] - tip[2] * u[1], tip[2] * u[0] - tip[0] * u[2], tip[0] * u[1] - tip[1] * u[0]};
	const auto add = [&](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& normal) {
		// La luz viene de arriba y un poco de atrás.
		const auto shade = static_cast<float>(0.62 + 0.3 * dot(normal, basis.up) - 0.2 * dot(normal, basis.forward));
		for (const Vec3& corner : {a, b, c}) {
			append(front, corner);
			append(front, Color3{color[0] * shade, color[1] * shade, color[2] * shade});
		}
	};
	const Vec3 tail = center - tip * kLength;
	const Vec3 neck = center + tip * kNeck;
	const Vec3 point = center + tip * kLength;
	for (int side = 0; side < kSides; ++side) {
		const auto around = [&](double turn) {
			const double angle = 2 * std::numbers::pi * (side + turn) / kSides;
			return u * std::cos(angle) + v * std::sin(angle);
		};
		const Vec3 left = around(0);
		const Vec3 right = around(1);
		const Vec3 middle = around(0.5);
		constexpr double kShaft = 0.026;
		constexpr double kHead = 0.066;
		add(tail + left * kShaft, tail + right * kShaft, neck + right * kShaft, middle);
		add(tail + left * kShaft, neck + right * kShaft, neck + left * kShaft, middle);
		add(tail, tail + left * kShaft, tail + right * kShaft, tip * -1);
		add(neck, neck + left * kHead, neck + right * kHead, tip * -1);
		add(neck + left * kHead, neck + right * kHead, point, middle * 0.86 + tip * 0.5);
	}
}

Renderer::Renderer(ImageLoader images)
	: m_wallProgram(std::string(shaders::kVersion) + shaders::kUnpackLight + shaders::kWallVertex, std::string(shaders::kVersion) + shaders::kLights + shaders::kBlur + shaders::kNoise + shaders::kWallFragment),
	  m_lineProgram(std::string(shaders::kVersion) + shaders::kLineVertex, std::string(shaders::kVersion) + shaders::kLights + shaders::kColorFragment),
	  m_pointProgram(std::string(shaders::kVersion) + shaders::kPointVertex, std::string(shaders::kVersion) + shaders::kLights + shaders::kColorFragment),
	  m_solidProgram(std::string(shaders::kVersion) + shaders::kSolidVertex, std::string(shaders::kVersion) + shaders::kLights + shaders::kColorFragment),
	  m_propProgram(std::string(shaders::kVersion) + shaders::kUnpackLight + shaders::kPropVertex, std::string(shaders::kVersion) + shaders::kLights + shaders::kPropFragment),
	  m_figureProgram(std::string(shaders::kVersion) + shaders::kFigureVertex, std::string(shaders::kVersion) + shaders::kLights + shaders::kFigureFragment),
	  m_paneProgram(std::string(shaders::kVersion) + shaders::kPaneVertex, std::string(shaders::kVersion) + shaders::kLights + shaders::kBlur + shaders::kNoise + shaders::kLandscape + shaders::kPaneFragment),
	  m_mirrorProgram(std::string(shaders::kVersion) + shaders::kMirrorVertex, std::string(shaders::kVersion) + shaders::kLights + shaders::kBlur + shaders::kNoise + shaders::kMirrorFragment),
	  m_screenProgram(std::string(shaders::kVersion) + shaders::kScreenVertex, std::string(shaders::kVersion) + shaders::kBlur + shaders::kScreenFragment),
	  m_walls(m_wallProgram, {{"position", 3}, {"uv", 2}, {"axis", 1}, {"layers", 2}, {"detail", 1}, {"joins", 2}, {"glows", 2}, {"lightLow", 4}, {"lightHigh", 4}, {"bend", 3}}),
	  m_doors(m_wallProgram, {{"position", 3}, {"uv", 2}, {"axis", 1}}),
	  m_lines(m_lineProgram, {{"from", 3}, {"to", 3}, {"color", 4}}, true),
	  m_points(m_pointProgram, {{"position", 3}, {"color", 4}}),
	  m_solids(m_solidProgram, {{"position", 3}, {"color", 3}}),
	  m_props(m_propProgram, {{"position", 3}, {"normal", 3}, {"color", 3}, {"light", 1}}),
	  m_vaults(m_propProgram, {{"position", 3}, {"normal", 3}, {"color", 3}, {"light", 1}}),
	  m_panes(m_paneProgram, {{"position", 3}, {"place", 2}, {"kind", 2}, {"light", 1}}),
	  m_mirrors(m_mirrorProgram, {{"position", 3}, {"place", 2}}),
	  m_boards(m_figureProgram, {{"position", 3}, {"place", 2}, {"frame", 4}, {"light", 2}, {"dye", 3}, {"right", 3}, {"body", 3}}) {
	glEnable(GL_PROGRAM_POINT_SIZE); // deja que el sombreador elija el tamaño de cada punto
	createTextures(images);
	createSheets(images);
	glGenVertexArrays(1, &m_empty);
	glGenTextures(1, &m_fogMap);
	setFog({}, {});
}

void Renderer::createTextures(ImageLoader& images) {
	const int count = static_cast<int>(images.textures.size());
	for (int layer = 0; layer < count; ++layer) {
		const TextureImage image = images.textures[layer].get();
		if (layer == 0) {
			m_colorMap = createTextureStack(image.size, count);
			m_normalMap = createTextureStack(image.size, count);
		}
		fillLayer(m_colorMap, layer, image.size, image.color);
		fillLayer(m_normalMap, layer, image.size, image.normal);
	}
	// Mipmaps: copias cada vez más pequeñas de la imagen. De lejos se usan ellas y no hay parpadeo.
	for (const GLuint texture : {m_colorMap, m_normalMap}) {
		glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
		glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
	}
}

// Las hojas con los dibujos de las figuras.
void Renderer::createSheets(ImageLoader& images) {
	for (int i = 0; i < kSheetCount; ++i) {
		const auto [picture, relief] = images.sheets[i].get();
		SheetTexture& sheet = m_sheets[i];
		const SheetPlan& plan = planOf(static_cast<Sheet>(i));
		sheet.aspect = static_cast<double>(picture.width) / plan.columns / (static_cast<double>(picture.height) / plan.rows);
		glGenTextures(1, &sheet.texture);
		glBindTexture(GL_TEXTURE_2D, sheet.texture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, picture.width, picture.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, picture.pixels.data());
		// Pocas copias reducidas: en las más pequeñas, cada dibujo se mezclaría con el de al lado.
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glGenerateMipmap(GL_TEXTURE_2D);
		if (relief.width > 0) {
			glGenTextures(1, &sheet.relief);
			glBindTexture(GL_TEXTURE_2D, sheet.relief);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, relief.width, relief.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, relief.pixels.data());
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		}
	}
}

void Renderer::setPanels(
	const Maze& layout,
	const std::vector<Panel>& panels,
	const std::vector<PanelLook>& looks,
	const std::vector<PanelLight>& lights,
	const std::vector<PanelGlow>& glows,
	Land land
) {
	std::vector<float> values;
	values.reserve(panels.size() * 6 * 24);
	const auto add = [&](const Panel& panel, std::size_t i) {
		const double u0 = panel.from[0];
		const double v0 = panel.from[1];
		const double u1 = panel.to[0];
		const double v1 = panel.to[1];
		std::array<std::array<double, 2>, 4> around = {{{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}}};
		if (panel.rim >= 0) {
			around = rimCorners(panel.rim);
		}
		// Lo que gira una pared torcida: el seno del ángulo.
		Vec3 along = {0, 0, 0};
		if (panel.axis != 1 && !layout.bends.empty()) {
			Vec3 from = centerOf(panel.corner) - Vec3{0.5, 0.5, 0.5};
			Vec3 to = from;
			++to[2 - panel.axis];
			along = layout.bent(to) - layout.bent(from);
			along = along * (1 / length(along));
		}
		// La tarjeta solo sabe de triángulos: cada panel son dos.
		for (const int corner : {0, 1, 2, 0, 2, 3}) {
			const auto& [u, v] = around[corner];
			Vec3 position;
			for (int axis = 0; axis < 3; ++axis) {
				position[axis] = panel.corner[axis];
			}
			position[panel.axis] += panel.shift;
			position[(panel.axis + 1) % 3] += u;
			position[(panel.axis + 2) % 3] += v;
			std::array<double, 2> uv = {u, v};
			if (panel.slope >= 0) {
				const int run = axisOf(panel.slope);
				const double along = position[run] - panel.corner[run];
				const double height = signOf(panel.slope) > 0 ? along : 1 - along;
				if (panel.axis == 1) {
					position[1] += height;
				} else { // un costado: por arriba acaba en la cuesta
					double& top = uv[panel.axis == 0 ? 0 : 1];
					top = std::min(top, height);
					position[1] = panel.corner[1] + top;
				}
			}
			append(values, position);
			values.push_back(static_cast<float>(uv[0]));
			values.push_back(static_cast<float>(uv[1]));
			values.push_back(static_cast<float>(panel.slope >= 0 && panel.axis == 1 ? 3 + panel.slope : panel.axis));
			values.push_back(layerOf(looks[i].low, panel.axis, land, looks[i].isLowOutside, true));
			values.push_back(layerOf(looks[i].high, panel.axis, land, looks[i].isHighOutside));
			values.push_back(static_cast<float>(looks[i].detail));
			values.push_back(static_cast<float>(looks[i].lowJoins));
			values.push_back(static_cast<float>(looks[i].highJoins));
			values.push_back(static_cast<float>(glows[i].low));
			values.push_back(static_cast<float>(glows[i].high));
			values.insert(values.end(), lights[i].low.begin(), lights[i].low.end());
			values.insert(values.end(), lights[i].high.begin(), lights[i].high.end());
			const bool isFree = panel.rim >= 0 && corner >= 2; // el borde de la trampilla no se mueve
			const Vec3 away = isFree ? Vec3{0, 0, 0} : layout.bent(position) - position;
			values.push_back(static_cast<float>(away[0]));
			values.push_back(static_cast<float>(away[2]));
			values.push_back(static_cast<float>(along[panel.axis]));
		}
	};
	for (std::size_t i = 0; i < panels.size(); ++i) {
		for (const Panel& part : panels[i].hasWindow ? cutPanel(panels[i], windowIn(panels[i])) : std::vector{panels[i]}) {
			add(part, i);
		}
	}
	m_walls.setData(values.data(), values.size());
}

void Renderer::setProps(const Blueprint& plan, const std::vector<Prop>& broken) {
	const std::vector<float> values = buildProps(plan, broken);
	m_props.setData(values.data(), values.size());
	const std::vector<float> vaults = buildVaults(plan);
	m_vaults.setData(vaults.data(), vaults.size());
}

void Renderer::setFog(const Blueprint& plan, const std::vector<Light>& lights, const std::vector<double>& smoke) {
	m_hasDeepWater = plan.hasDeepWater();
	const bool isEmpty = !plan.hasFog() && !plan.hasGas() && !m_hasDeepWater && smoke.empty();
	m_fogSize = isEmpty ? Cell{0, 0, 0} : plan.layout.size;
	const Cell size = isEmpty ? Cell{1, 1, 1} : plan.layout.size;
	// Por celda: lo espesa que es, la luz, si hay agua (255, o la mitad si es tóxica) y si es gas, de qué color.
	std::vector<std::uint8_t> values(4 * static_cast<std::size_t>(size[0]) * size[1] * size[2], 0);
	if (!isEmpty) {
		const std::vector<Mist> fog = thickenFog(plan, smoke);
		for (int cell = 0; cell < plan.layout.cellCount(); ++cell) {
			const Cell place = plan.layout.cellOf(cell);
			const std::size_t at = 4 * (place[0] + size[0] * (place[1] + static_cast<std::size_t>(size[1]) * place[2]));
			values[at] = static_cast<std::uint8_t>(std::lround(255 * fog[cell].thickness));
			values[at + 1] = static_cast<std::uint8_t>(std::lround(255 * brightnessOf(lights[cell])));
			values[at + 2] = plan.waters[cell] == Water::Deep ? 255 : plan.waters[cell] == Water::ToxicDeep ? 128 : 0;
			values[at + 3] = static_cast<std::uint8_t>(255 / (kGasCount - 1) * static_cast<int>(fog[cell].gas));
		}
		// Una pared torcida puede meterse en la roca de al lado: que la niebla no se corte antes de llegar a ella.
		for (int cell = 0; cell < plan.layout.cellCount() && !plan.layout.bends.empty(); ++cell) {
			for (const int side : kSideWays) {
				const int other = plan.layout.neighborOf(cell, side);
				if (!plan.layout.isInUse(cell) && other >= 0 && plan.isMisty(other)) {
					const Cell& size = plan.layout.size;
					const auto placeOf = [&](const Cell& place) { return 4 * (place[0] + size[0] * (place[1] + static_cast<std::size_t>(size[1]) * place[2])); };
					std::copy_n(values.begin() + placeOf(plan.layout.cellOf(other)), 4, values.begin() + placeOf(plan.layout.cellOf(cell)));
				}
			}
		}
	}
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_3D, m_fogMap);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // las filas pueden tener un número impar de celdas
	glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, size[0], size[1], size[2], 0, GL_RGBA, GL_UNSIGNED_BYTE, values.data());
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	for (const GLenum side : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) {
		glTexParameteri(GL_TEXTURE_3D, side, GL_CLAMP_TO_BORDER); // fuera, el color del borde, que es todo ceros
	}
	glActiveTexture(GL_TEXTURE0);
}

double flashlightAt(const Scene& scene, const Vec3& point) {
	const auto lightFrom = [&](const Vec3& from, const Vec3& forward, double strength) {
		const Vec3 way = point - from;
		const double range = std::max(length(way), 1e-4);
		const double aim = std::clamp((dot(way, forward) / range - 0.8) / 0.16, 0.0, 1.0);
		return strength * aim * aim * (3 - 2 * aim) / (1 + 0.05 * range * range);
	};
	double light = lightFrom(scene.camera.eye, basisOf(scene.camera.look).forward, scene.flashlight);
	for (const Scene::Beam& beam : scene.beams) {
		const bool isInside = point[0] >= beam.low[0] && point[1] >= beam.low[1] && point[2] >= beam.low[2] && point[0] <= beam.high[0] && point[1] <= beam.high[1] && point[2] <= beam.high[2];
		light += isInside ? lightFrom(beam.from, beam.aim, beam.strength) : 0;
	}
	return light;
}

// Sube las puertas a la tarjeta gráfica. Va en cada fotograma, porque se mueven al abrirse.
void Renderer::setDoors(const std::vector<Scene::Door>& doors) {
	std::vector<float> values;
	for (const auto& [panel, color, openness, style, light, shape] : doors) {
		// Las hojas se apartan en horizontal. En las paredes de eje x, eso es la v del panel.
		const int slide = panel.axis == 0 ? 1 : 0;
		for (const bool isSecond : {false, true}) {
			// Trozo que se ve de la hoja, y qué parte de su dibujo: el borde de fuera desaparece en la pared.
			const double inner = 0.5 * (1 - openness);
			const std::array<double, 2> place = isSecond ? std::array{1 - inner, 1.0} : std::array{0.0, inner};
			const std::array<double, 2> image = isSecond ? std::array{0.5, 0.5 + inner} : std::array{0.5 - inner, 0.5};
			for (const auto& [along, across] : {std::pair{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}}) {
				std::array<double, 2> at; // en el panel, de 0 a 1
				std::array<double, 2> uv;
				at[slide] = place[along];
				at[1 - slide] = across;
				uv[slide] = image[along];
				uv[1 - slide] = across;
				Vec3 position = {0, 0, 0};
				for (int axis = 0; axis < 3; ++axis) {
					position[axis] = panel.corner[axis];
				}
				for (int side = 0; side < 2; ++side) {
					position[(panel.axis + 1 + side) % 3] += panel.from[side] + at[side] * (panel.to[side] - panel.from[side]);
				}
				append(values, position);
				values.push_back(static_cast<float>(uv[0]));
				values.push_back(static_cast<float>(uv[1]));
				values.push_back(static_cast<float>(panel.axis));
			}
		}
	}
	m_doors.setData(values.data(), values.size());
}

// Lo mismo con las ventanas: el vidrio puede romperse. `place` es el punto del hueco, en celdas y contado desde su centro:
// a lo largo de la pared y hacia arriba.
void Renderer::setPanes(const Scene& scene) {
	std::vector<float> values;
	for (const auto& [hole, isOutside, glass, light] : scene.panes) {
		for (const auto& [right, top] : {std::pair{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}}) {
			const double along = right ? kWindowTo : kWindowFrom;
			const double height = top ? kWindowHigh : kWindowLow;
			Vec3 position = {static_cast<double>(hole.corner[0]), hole.corner[1] + height, static_cast<double>(hole.corner[2])};
			position[2 - hole.axis] += along;
			append(values, position);
			values.push_back(static_cast<float>(along - (kWindowTo + kWindowFrom) / 2));
			values.push_back(static_cast<float>(height - (kWindowHigh + kWindowLow) / 2));
			values.push_back(isOutside ? 1.0f : 0.0f);
			values.push_back(static_cast<float>(glass));
			values.push_back(static_cast<float>(light));
		}
	}
	// Y el cielo, si hay zonas al aire libre: un cubo muy grande alrededor de los ojos, pintado con el mismo paisaje.
	for (int side = 0; side < 6 && scene.hasOutdoors; ++side) {
		const int axis = side / 2;
		for (const auto& [across, along] : {std::pair{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}}) {
			Vec3 way;
			way[axis] = side % 2 == 0 ? 1 : -1;
			way[(axis + 1) % 3] = across;
			way[(axis + 2) % 3] = along;
			append(values, scene.camera.eye + way * kSkySide);
			values.insert(values.end(), {0.0f, 0.0f, 1.0f, 0.0f, 1.0f});
		}
	}
	m_panes.setData(values.data(), values.size());
}

// Y con los espejos y los charcos. `place` es el punto, en celdas y contado desde el centro.
void Renderer::setMirrors(const std::vector<Mirror>& mirrors) {
	std::vector<float> values;
	for (const Mirror& mirror : mirrors) {
		for (const auto& [along, across] : {std::pair{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}}) {
			append(values, pointOn(mirror, along, across));
			values.push_back(static_cast<float>(along * mirror.halfAlong));
			values.push_back(static_cast<float>(across * mirror.halfAcross));
		}
	}
	m_mirrors.setData(values.data(), values.size());
}

// Lo que comparten paredes y objetos: dónde están los ojos, hacia dónde va la linterna, las luces de los vigilantes y la
// niebla.
void Renderer::setLights(const ShaderProgram& program, const Scene& scene, bool hasFog) const {
	const auto toFloat = [](double value) { return static_cast<float>(value); };
	const Vec3& eye = scene.camera.eye;
	program.set("eye", toFloat(eye[0]), toFloat(eye[1]), toFloat(eye[2]));
	const Vec3 aim = basisOf(scene.camera.look).forward;
	program.set("flashlightAim", toFloat(aim[0]), toFloat(aim[1]), toFloat(aim[2]), toFloat(scene.flashlight));
	program.set("flash", toFloat(scene.flash));
	program.set("nightVision", toFloat(scene.nightVision));
	program.set("scope", toFloat(scene.scope));
	program.set("power", toFloat(scene.power));
	std::vector<float> guards;
	for (const auto& [position, strength] : scene.guardLights) {
		append(guards, position);
		guards.push_back(toFloat(strength));
	}
	guards.resize(4 * kMaxRedLights, 0.0f); // las que faltan, con fuerza 0
	program.setList("guards", guards.data(), kMaxRedLights);
	program.set("guardCount", std::min(static_cast<int>(scene.guardLights.size()), kMaxRedLights));
	std::vector<float> lamps;
	std::vector<int> ways;
	for (const Scene::LooseLamp& lamp : scene.looseLamps) {
		append(lamps, lamp.center);
		lamps.push_back(toFloat(lamp.power));
		ways.push_back(lamp.ways);
	}
	const int lampCount = std::min(static_cast<int>(ways.size()), kMaxLooseLamps);
	if (lampCount > 0) {
		program.setList("looseLamps", lamps.data(), lampCount);
		program.setList("looseWays", ways.data(), lampCount);
	}
	program.set("looseCount", lampCount);
	std::vector<float> beams;
	std::vector<float> aims;
	std::vector<float> lows;
	std::vector<float> highs;
	for (const Scene::Beam& beam : scene.beams) {
		for (const auto& [values, point, last] : {std::tuple{&beams, &beam.from, beam.strength}, {&aims, &beam.aim, 0.0}, {&lows, &beam.low, 0.0}, {&highs, &beam.high, 0.0}}) {
			append(*values, *point);
			values->push_back(toFloat(last));
		}
	}
	const int beamCount = std::min(static_cast<int>(scene.beams.size()), kMaxBeams);
	if (beamCount > 0) {
		program.setList("beams", beams.data(), beamCount);
		program.setList("beamAims", aims.data(), beamCount);
		program.setList("beamLows", lows.data(), beamCount);
		program.setList("beamHighs", highs.data(), beamCount);
	}
	program.set("beamCount", beamCount);
	program.set("mode", wallModeOf(scene));
	program.set("sky", static_cast<int>(scene.sky));
	program.set("land", static_cast<int>(scene.land));
	program.set("time", toFloat(scene.time));
	const Cell size = hasFog && scene.walls ? m_fogSize : Cell{0, 0, 0}; // en los mapas no hay
	program.set("fogSize", toFloat(size[0]), toFloat(size[1]), toFloat(size[2]));
	program.set("fog", 2);
	program.set("isFogPlain", m_quality.hasFullFog || m_hasDeepWater ? 0 : 1);
	const auto& [a, b, c, d] = scene.mirrorPlane;
	program.set("mirrorPlane", a, b, c, d);
}

void Renderer::drawProps(const Scene& scene, const Matrix& matrix) {
	m_propProgram.use();
	m_propProgram.setMatrix("viewProjection", matrix.data());
	setLights(m_propProgram, scene);
	m_props.bind();
	glDrawArrays(GL_TRIANGLES, 0, m_props.count());
	if (scene.walls != WallView::Mesh) {
		m_vaults.bind();
		glDrawArrays(GL_TRIANGLES, 0, m_vaults.count());
	}
}

// Primero, el paisaje, que está detrás de todo; después de las figuras, los vidrios.
void Renderer::drawPanes(const Scene& scene, const Matrix& matrix, bool isGlass) {
	m_paneProgram.use();
	m_paneProgram.setMatrix("viewProjection", matrix.data());
	m_paneProgram.set("isGlass", isGlass ? 1 : 0);
	setLights(m_paneProgram, scene);
	m_paneProgram.set("dimness", 0.0f);
	m_paneProgram.set("ground", static_cast<float>(scene.ground));
	const Cell field = scene.hasOutdoors ? scene.mazeSize : Cell{0, 0, 0};
	m_paneProgram.set("fieldSize", static_cast<float>(field[0]), static_cast<float>(field[1]), static_cast<float>(field[2]));
	m_panes.bind();
	if (isGlass) {
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
	}
	const int count = m_panes.count() - (scene.hasOutdoors ? kSkyVertices : 0);
	glDrawArrays(GL_TRIANGLES, 0, count);
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	if (scene.hasOutdoors && !isGlass) { // va después de las paredes: así solo se calcula donde se ve
		if (scene.walls == WallView::Mesh) {
			m_paneProgram.set("dimness", 0.72f);
			glEnable(GL_BLEND);
			glBlendFunc(GL_ONE, GL_ONE);
		}
		glDrawArrays(GL_TRIANGLES, count, kSkyVertices);
		glDisable(GL_BLEND);
	}
}

// Con `isOnFace`, las que van pegadas a la pantalla: el arma y las arañas que lleva encima. Ninguna pared las tapa.
void Renderer::drawFigures(const Scene& scene, const Matrix& matrix, bool isOnFace) {
	std::vector<const Figure*> figures;
	const auto distanceTo = [&](const Figure* figure) { return isOnFace ? 0 : length(figure->stance.position - scene.camera.eye); };
	for (const Figure& figure : scene.figures) {
		if (figure.isOnFace == isOnFace && (scene.cut || distanceTo(&figure) < kFigureRange)) {
			figures.push_back(&figure);
		}
	}
	// De la más lejana a la más cercana: sus bordes, medio transparentes, se mezclan con lo que ya haya detrás. Las que
	// están a la misma distancia, en el orden en que vienen.
	std::stable_sort(figures.begin(), figures.end(), [&](const Figure* a, const Figure* b) { return distanceTo(a) > distanceTo(b); });

	// Los dibujos se tumban hacia quien mira. Desde arriba del todo saldrían cada uno hacia un lado: mejor todos con los pies hacia abajo.
	const Look& look = scene.camera.look;
	const bool isAbove = scene.cut && look.pitch < -1.3;
	const Vec3 eye = scene.camera.eye - Vec3{std::sin(look.yaw), 0, -std::cos(look.yaw)} * (isAbove ? scene.focus * scene.camera.zoom : 0);
	std::vector<float> values;
	for (const Figure* figure : figures) {
		const Sheet sheet = sheetOf(*figure);
		const Board board = placeBoard(*figure, m_sheets[static_cast<int>(sheet)].aspect, eye, look, scene.time);
		const bool isDyed = figure->kind != FigureKind::Guard && figure->kind < FigureKind::Item;
		const Color3 dye = figure->kind == FigureKind::Player ? kPlayerDyes[figure->variant] : figure->kind == FigureKind::Ghost ? kGhostDye : isDyed ? kDyes[figure->variant % kFigureVariants] : kDyes[0];
		const Vec3 across = board.corners[1] - board.corners[0];
		const Vec3 right = across * ((board.isMirrored ? -1 : 1) / length(across));
		const double columns = planOf(sheet).columns;
		const double rows = planOf(sheet).rows; // se cuentan desde arriba
		const double aspect = m_sheets[static_cast<int>(sheet)].aspect;
		addBoard(values, board.corners, board.isMirrored, {board.column / columns, board.row / rows, 1 / columns, 1 / rows}, figure->light, figure->opacity, dye, right, {board.turn, aspect, isRound(sheet) ? 1.0 : 0.0});
	}
	// Y sus sombras en el suelo. En la malla y en los mapas no hay suelo en el que caigan.
	const int boardCount = static_cast<int>(figures.size());
	int shadowCount = 0;
	for (const Figure* figure : figures) {
		if (!isOnFace && !figure->isFloating && isRound(sheetOf(*figure)) && scene.walls && scene.walls != WallView::Mesh) {
			const SheetPlan& plan = planOf(sheetOf(*figure));
			const double reach = kShadowSize * plan.height * (figure->kind == FigureKind::Spiderling ? 0.4 : 1);
			const Vec3 floor = figure->stance.position - Vec3{0, 0.5 - kShadowLift, 0};
			const std::array<Vec3, 4> corners = {floor + Vec3{-reach, 0, reach}, floor + Vec3{reach, 0, reach}, floor + Vec3{reach, 0, -reach}, floor + Vec3{-reach, 0, -reach}};
			addBoard(values, corners, false, {0, 0, 1, 1}, 0, kShadowDarkness * figure->opacity * (figure->kind == FigureKind::Flyer ? 0.6 : 1), kDyes[0], {1, 0, 0}, {0, 1, 2});
			++shadowCount;
		}
	}
	m_boards.setData(values.data(), values.size());

	m_figureProgram.use();
	m_figureProgram.setMatrix("viewProjection", matrix.data());
	m_figureProgram.set("melt", kFigureMelt);
	m_figureProgram.set("sheet", 0);
	m_figureProgram.set("relief", 1);
	setLights(m_figureProgram, scene);
	m_boards.bind();
	glActiveTexture(GL_TEXTURE0);
	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	if (isOnFace) {
		glDisable(GL_DEPTH_TEST);
	}
	glDepthMask(GL_FALSE);
	glDrawArrays(GL_TRIANGLES, 6 * boardCount, 6 * shadowCount);
	glDepthMask(GL_TRUE);
	for (int i = 0; i < boardCount; ++i) {
		const SheetTexture& sheet = m_sheets[static_cast<int>(sheetOf(*figures[i]))];
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, sheet.relief);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, sheet.texture);
		glDrawArrays(GL_TRIANGLES, 6 * i, 6);
	}
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
}

void Renderer::drawWalls(const Scene& scene, const Matrix& matrix, int mode, bool isDepthOnly) {
	const auto toFloat = [](double value) { return static_cast<float>(value); };
	m_wallProgram.use();
	m_wallProgram.setMatrix("viewProjection", matrix.data());
	setLights(m_wallProgram, scene);
	m_wallProgram.set("size", toFloat(scene.mazeSize[0]), toFloat(scene.mazeSize[1]), toFloat(scene.mazeSize[2]));
	m_wallProgram.set("mode", mode);
	m_wallProgram.set("isDepthOnly", isDepthOnly ? 1 : 0);
	m_wallProgram.set("exitCell", toFloat(scene.exitCell[0]), toFloat(scene.exitCell[1]), toFloat(scene.exitCell[2]));
	m_wallProgram.set("exitLight", toFloat(scene.exitLight));
	m_wallProgram.set("secretCell", toFloat(scene.secretCell[0]), toFloat(scene.secretCell[1]), toFloat(scene.secretCell[2]));
	m_wallProgram.set("colorMap", 0);
	m_wallProgram.set("normalMap", 1);
	m_wallProgram.set("hasGrid", m_quality.hasGrid || scene.walls == WallView::Mesh ? 1 : 0);
	m_wallProgram.set("hasTextures", m_quality.wallColors.empty() ? 1 : 0);
	if (!m_quality.wallColors.empty()) {
		std::vector<float> colors;
		for (const Material material : kPatternMaterials) {
			append(colors, m_quality.wallColors[static_cast<int>(material)]);
			colors.push_back(1);
		}
		m_wallProgram.setList("wallColors", colors.data(), kPatternCount);
	}
	m_wallProgram.set("jointReach", toFloat(kJointReach));
	m_wallProgram.set("lineWidth", toFloat(m_quality.scale));
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D_ARRAY, m_normalMap);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D_ARRAY, m_colorMap);
	m_wallProgram.set("door", 0, 0, 0, 0);
	m_wallProgram.set("lift", -1.0f);
	m_wallProgram.set("crack", 0);
	m_walls.bind();
	const int fixed = m_walls.count() - 6 * static_cast<int>(scene.secrets.size()); // seis vértices por panel
	glDrawArrays(GL_TRIANGLES, 0, fixed);
	for (std::size_t i = 0; i < scene.secrets.size(); ++i) {
		const auto& [openness, isCracked] = scene.secrets[i];
		if (isCracked || openness < 1) {
			m_wallProgram.set("lift", isCracked ? -1.0f : toFloat(openness));
			m_wallProgram.set("crack", !isCracked ? 0 : openness < 1 ? 1 : 2);
			glDrawArrays(GL_TRIANGLES, fixed + 6 * static_cast<GLint>(i), 6);
		}
	}
	m_wallProgram.set("lift", -1.0f);
	m_wallProgram.set("crack", 0);

	m_doors.bind();
	for (std::size_t i = 0; i < scene.doors.size(); ++i) {
		const Color3& color = scene.doors[i].color;
		m_wallProgram.set("door", color[0], color[1], color[2], static_cast<float>(scene.doors[i].style));
		m_wallProgram.set("doorLight", toFloat(scene.doors[i].light));
		m_wallProgram.set("doorShape", scene.doors[i].shape);
		glDrawArrays(GL_TRIANGLES, static_cast<GLint>(i) * 12, 12);
	}
}

// Todo lo que no son paredes: líneas, puntos y gemas.
void Renderer::drawGuides(const Scene& scene, const Matrix& matrix, const Viewport& view, float lineScale, bool hasFog) {
	for (const ShaderProgram* program : {&m_lineProgram, &m_pointProgram}) {
		program->use();
		program->setMatrix("viewProjection", matrix.data());
		program->set("viewport", static_cast<float>(view.width), static_cast<float>(view.height));
		program->set("focus", static_cast<float>(scene.focus * scene.camera.zoom)); // lo que se acerca, se ve como si estuviera más cerca
		program->set("fade", static_cast<float>(scene.fade * (1 - 0.8 * scene.scope))); // lo que en las paredes hace fadeLight
		program->set("isRound", program == &m_pointProgram ? 1 : 0);
		setLights(*program, scene, hasFog);
	}
	m_lineProgram.use();
	m_lineProgram.set("width", lineScale);
	m_lines.bind();
	glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, m_lines.count());
	m_pointProgram.use();
	m_pointProgram.set("zoom", static_cast<float>(scene.camera.zoom));
	m_points.bind();
	glDrawArrays(GL_POINTS, 0, m_points.count());

	m_solidProgram.use();
	m_solidProgram.setMatrix("viewProjection", matrix.data());
	m_solidProgram.set("isRound", 0);
	setLights(m_solidProgram, scene, hasFog);
	m_solids.bind();
	glDrawArrays(GL_TRIANGLES, 0, m_solids.count());
}

// Los cristales y el agua. Cada uno con su reflejo, si lo tiene en `reflections`; si no, sin él.
void Renderer::drawMirrors(const Scene& scene, const Matrix& matrix, const std::vector<Reflection>& reflections) {
	const auto toFloat = [](double value) { return static_cast<float>(value); };
	m_mirrorProgram.use();
	m_mirrorProgram.setMatrix("viewProjection", matrix.data());
	setLights(m_mirrorProgram, scene);
	m_mirrorProgram.set("image", 0);
	m_mirrors.bind();
	glActiveTexture(GL_TEXTURE0);
	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	for (int i = 0; i < static_cast<int>(scene.mirrors.size()); ++i) {
		const Mirror& mirror = scene.mirrors[i];
		if (distanceTo(mirror, scene.camera.eye) <= 0) {
			continue; // se vería por detrás
		}
		const auto isIts = [&](const Reflection& reflection) { return std::find(reflection.mirrors.begin(), reflection.mirrors.end(), i) != reflection.mirrors.end(); };
		const auto found = std::find_if(reflections.begin(), reflections.end(), isIts);
		if (found != reflections.end()) {
			glBindTexture(GL_TEXTURE_2D, m_reflections.texture(static_cast<int>(found - reflections.begin())));
			m_mirrorProgram.set("imageSize", toFloat(m_reflections.width()), toFloat(m_reflections.height()));
			const Viewport& zone = found->zone;
			m_mirrorProgram.set("zone", zone.left + 0.5f, zone.bottom + 0.5f, zone.left + zone.width - 0.5f, zone.bottom + zone.height - 0.5f);
		} else {
			glBindTexture(GL_TEXTURE_2D, 0);
			m_mirrorProgram.set("imageSize", 0.0f, 0.0f);
		}
		m_mirrorProgram.set("halfSize", toFloat(mirror.halfAlong), toFloat(mirror.halfAcross));
		m_mirrorProgram.set("isWater", mirror.isWater ? 1 : 0);
		m_mirrorProgram.set("isPond", mirror.isPond ? 1 : 0);
		m_mirrorProgram.set("isToxic", mirror.isToxic ? 1 : 0);
		m_mirrorProgram.set("shores", mirror.shores[0] ? 1.0f : 0.0f, mirror.shores[1] ? 1.0f : 0.0f, mirror.shores[2] ? 1.0f : 0.0f, mirror.shores[3] ? 1.0f : 0.0f);
		m_mirrorProgram.set("isOval", mirror.isOval ? 1 : 0);
		m_mirrorProgram.set("isBroken", mirror.isBroken ? 1 : 0);
		m_mirrorProgram.set("number", toFloat(mirror.variant));
		m_mirrorProgram.set("light", toFloat(mirror.light));
		glDrawArrays(GL_TRIANGLES, 6 * i, 6);
	}
	glDisable(GL_BLEND);
}

// Dibuja lo que se ve en un espejo: el laberinto visto desde el otro lado, con lo que solo se ve ahí.
void Renderer::drawReflection(const Scene& scene, const Reflection& reflection, const Viewport& view, float lineScale) {
	const Mirror& mirror = scene.mirrors[reflection.mirrors[0]];
	Scene other = scene;
	other.camera = reflectCamera(mirror, scene.camera);
	other.mirrorPlane = {0, 0, 0, static_cast<float>(-mirror.side * mirror.center[mirror.axis])};
	other.mirrorPlane[mirror.axis] = static_cast<float>(mirror.side);
	std::erase_if(other.figures, [](const Figure& figure) { return figure.isOnFace; });
	other.figures.insert(other.figures.end(), scene.reflectedFigures.begin(), scene.reflectedFigures.end());
	other.guardLights.insert(other.guardLights.begin(), scene.reflectedLights.begin(), scene.reflectedLights.end());
	glViewport(view.left, view.bottom, view.width, view.height);
	glScissor(reflection.zone.left, reflection.zone.bottom, reflection.zone.width, reflection.zone.height); // lo demás no se va a ver
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	// Un espejo dentro de otro no lleva reflejo: habría que dibujarlo todo otra vez, y otra...
	drawWorld(other, reflectedViewProjection(mirror, scene.camera, static_cast<double>(view.width) / view.height), view, lineScale, {});
}

void Renderer::drawWorld(const Scene& scene, const Matrix& matrix, const Viewport& view, float lineScale, const std::vector<Reflection>& reflections) {
	if (scene.walls == WallView::Mesh) {
		// 1. Rayos X: todo el laberinto en rejilla, sumando colores y sin que nada tape a nada.
		glDisable(GL_DEPTH_TEST);
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE);
		drawWalls(scene, matrix, XRay);
		glDisable(GL_BLEND);
		drawGuides(scene, matrix, view, lineScale, false);
		// 2. Encima, medio opacas, solo las paredes que se ven de verdad. Para saber cuáles son, se
		//    dibujan dos veces: la primera apunta la profundidad y la segunda pinta las más cercanas.
		//    Así un hueco se distingue de una pared.
		glEnable(GL_DEPTH_TEST);
		glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
		drawWalls(scene, matrix, PanelOnly, true);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
		glDepthFunc(GL_LEQUAL);
		drawWalls(scene, matrix, PanelOnly);
		glDepthFunc(GL_LESS);
		glDisable(GL_BLEND);
	} else if (scene.walls) {
		drawWalls(scene, matrix, scene.walls == WallView::Doom ? Doom : Solid);
	}
	if (scene.walls) {
		// En la malla, solo los que se ven de verdad: a través de las paredes serían un lío.
		drawProps(scene, matrix);
		drawMirrors(scene, matrix, reflections);
		drawPanes(scene, matrix, false);
		drawFigures(scene, matrix, false);
		drawPanes(scene, matrix, true);
		drawFigures(scene, plainMatrixOf(scene.camera, view), true);
	}
	drawGuides(scene, matrix, view, lineScale, true);
}

// Primero en una imagen aparte, con los píxeles que se hayan elegido. Luego esa imagen se lleva a su sitio en la ventana, estirada o encogida.
void Renderer::draw(const Scene& scene, const Viewport& place, float lineScale) {
	const auto toPixels = [this](int size) { return std::max(1, static_cast<int>(std::lround(size * m_quality.scale))); };
	const Viewport view = {0, 0, toPixels(place.width), toPixels(place.height)};
	const auto& [left, bottom, width, height] = view;
	lineScale *= static_cast<float>(m_quality.scale);
	m_lines.setData(scene.lines.data(), scene.lines.size());
	m_points.setData(scene.points.data(), scene.points.size());
	m_solids.setData(scene.solids.data(), scene.solids.size());
	setDoors(scene.doors);
	setPanes(scene);
	setMirrors(scene.mirrors);
	glClearColor(0.02f, 0.025f, 0.045f, 1);
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST); // lo cercano tapa a lo lejano

	// Primero, los reflejos, cada uno en su imagen; luego, la vista de verdad, que los usa.
	const std::vector<Reflection> reflections = scene.hasReflections ? listReflections(scene.mirrors, scene.camera, view) : std::vector<Reflection>{};
	glEnable(GL_SCISSOR_TEST);
	for (std::size_t i = 0; i < reflections.size(); ++i) {
		const Viewport& zone = reflections[i].zone;
		m_reflections.start(width, height, m_quality.samples);
		drawReflection(scene, reflections[i], view, lineScale);
		m_reflections.finish(static_cast<int>(i), zone.left, zone.bottom, zone.width, zone.height);
	}
	glDisable(GL_SCISSOR_TEST);

	m_picture.start(width, height, m_quality.samples);
	glViewport(left, bottom, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glScissor(left, bottom, width, height); // nada se sale del trozo
	glEnable(GL_SCISSOR_TEST);
	const double aspect = static_cast<double>(width) / height;
	Matrix matrix = viewProjectionOf(scene.camera, aspect);
	if (scene.cut && scene.camera.eye[scene.cut->axis] > scene.cut->place) {
		clipAt(matrix, scene.camera, aspect, scene.cut->axis, -1, scene.cut->place);
	}
	const Matrix plainMatrix = plainMatrixOf(scene.camera, view);
	drawWorld(scene, matrix, view, lineScale, reflections);
	if (!scene.front.empty()) {
		glClear(GL_DEPTH_BUFFER_BIT); // nada la tapa, pero sus caras se tapan entre ellas
		m_solids.setData(scene.front.data(), scene.front.size());
		m_solidProgram.use();
		m_solidProgram.setMatrix("viewProjection", plainMatrix.data());
		setLights(m_solidProgram, scene, false);
		m_solids.bind();
		glDrawArrays(GL_TRIANGLES, 0, m_solids.count());
	}
	glDisable(GL_SCISSOR_TEST);
	m_picture.finish(0, left, bottom, width, height);

	const bool hasGlow = m_quality.hasGlow && scene.walls; // en los mapas no hay
	const GLuint glow = hasGlow ? m_bloom.blur(m_picture.texture(0), static_cast<double>(width) / height) : 0;
	glClear(GL_COLOR_BUFFER_BIT);
	glViewport(place.left, place.bottom, place.width, place.height);
	glDisable(GL_BLEND);
	glDisable(GL_DEPTH_TEST);
	m_screenProgram.use();
	m_screenProgram.set("gamma", static_cast<float>(m_quality.gamma));
	m_screenProgram.set("glowStrength", hasGlow ? kGlowStrength : 0.0f);
	m_screenProgram.set("dizziness", scene.walls ? static_cast<float>(scene.dizziness) : 0.0f); // en los mapas, tampoco
	m_screenProgram.set("canSway", m_quality.canSway ? 1 : 0);
	m_screenProgram.set("goggles", scene.walls ? static_cast<float>(scene.goggles) : 0.0f);
	m_screenProgram.set("wound", scene.walls ? static_cast<float>(scene.wound) : 0.0f);
	m_screenProgram.set("blackout", scene.walls ? static_cast<float>(scene.blackout) : 0.0f);
	m_screenProgram.set("time", static_cast<float>(scene.time));
	m_screenProgram.set("aspect", static_cast<float>(width) / static_cast<float>(height));
	m_screenProgram.set("picture", 0);
	m_screenProgram.set("glow", 1);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, glow);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, m_picture.texture(0));
	glBindVertexArray(m_empty);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

} // namespace meshmaze
