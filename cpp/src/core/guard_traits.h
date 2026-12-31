#pragma once

namespace meshmaze {

// Las clases de vigilante.
enum class GuardKind {
	Plain,	 // persigue al jugador y, si lo toca, lo atrapa
	Spider,	 // una araña grande: pica en vez de atrapar, y lleva a sus hijas detrás
	Shooter, // un tirador: desde lejos, le lanza bolas de fuego (missile.h)
	Hunter,	 // un cazador: cuando otro persigue al jugador, va a cortarle el paso (ver Session::callHunters)
	Boss,	 // un jefe: aguanta mucho, ve de más lejos y lanza las bolas de tres en tres. Mientras vive, la salida está cerrada
	Wraith,	 // un espectro: solo se le ve en los espejos y en los charcos. Quita un corazón
	Flyer,	 // un volador: también va por el hueco de un montacargas, y por él ve y dispara arriba y abajo. Quita un corazón
	Pursuer, // un perseguidor: lento, pero no se lo puede derribar y siempre anda cerca. Hay que oírlo, esconderse o entretenerlo con ruido
	Zombie,	 // un zombi: muy lento y de oído fino. Quita un corazón y, si no se lo remata, vuelve a levantarse (Guard::isDown)
};
inline constexpr int kGuardKindCount = 9;
inline constexpr bool isInvincible(GuardKind kind) { // nada le hace daño: ni los tiros, ni el fuego, ni una prensa
	return kind == GuardKind::Pursuer;
}

// Cómo es uno de ellos. En todo, `Usual` es lo suyo: lo de su clase o, en el ingenio, lo que diga el nivel. Lo demás se elige en el editor.
enum class Wits { Usual, Simple, Clever };			 // los astutos trabajan en equipo (search.h)
enum class Eyes { Usual, Plain, Flashlight, Night }; // a oscuras: solo ve de cerca; lleva una linterna, y ve lo que alumbra; o ve igual que a plena luz
enum class Toughness { Usual, Weak, Tough };		 // aguanta la mitad de golpes, o el doble
enum class Pace { Usual, Slow, Fast };
inline constexpr int kWitsCount = 3;
inline constexpr int kEyesCount = 4;
inline constexpr int kToughnessCount = 3;
inline constexpr int kPaceCount = 3;
struct GuardTraits {
	Wits wits = Wits::Usual;
	Eyes eyes = Eyes::Usual;
	Toughness toughness = Toughness::Usual;
	Pace pace = Pace::Usual;

	bool operator==(const GuardTraits&) const = default;
};

// Los tiros que aguantan: uno de pistola o un perdigón de escopeta quitan uno.
inline constexpr int kGuardHealth = 4;
inline constexpr int kSpiderHealth = 8;
inline constexpr int kBossHealth = 30;
inline constexpr int kFlyerHealth = 6;
inline constexpr int kZombieHealth = 3;
int healthOf(GuardKind kind, Toughness toughness = Toughness::Usual);
// Cómo ve a oscuras: una persona lleva linterna, y las criaturas de la noche no la necesitan. Nunca devuelve `Usual`.
Eyes eyesOf(GuardKind kind, Eyes eyes = Eyes::Usual);
// Lo que corre, contando 1 como lo suyo.
double speedOf(Pace pace);

} // namespace meshmaze
