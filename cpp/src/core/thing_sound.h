#pragma once

#include "core/hearing.h"
#include "core/session.h"

#include <vector>

namespace meshmaze {

// Lo que suena al moverse, romperse o arder. Cada uno tiene su grabación en assets/sounds.
enum class ThingSound {
	DoorOpen, DoorClose, // las que no llevan llave
	GateOpen, GateClose, // una de color; se cierran las que tienen tiempo
	LiftStart, LiftStop,
	WallSlide, WallFall, // una pared secreta que sube y una agrietada que cae
	WoodBreak, VaseBreak, GlassBreak,
	Explosion, FireballThrow, FireballBurst,
	TrapClick, NailsFly, NailsHit, // un lanzaclavos: al ponerse al rojo, al disparar y al dar en la pared de enfrente
	Blow,						   // un monstruo pega a otro
	CrusherShake, CrusherFall,
	GrenadeBounce, SmokeHiss,
	HeavyStep, // un perseguidor, al andar: es lo que avisa de por dónde viene
};
inline constexpr int kThingSoundCount = 23;
const char* thingFile(ThingSound sound);

struct HeardThing {
	ThingSound sound = ThingSound::DoorOpen;
	Hearing hearing;
};

// Escucha las cosas del laberinto: compara cómo están ahora con cómo estaban, igual que CryListener con los monstruos.
class ThingListener {
public:
	explicit ThingListener(const Session& session) : m_known(look(session)) {}

	// Hay que llamarla en cada fotograma, con lo que acaba de pasar. Devuelve los sonidos que empiezan ahora y llegan hasta
	// el jugador.
	std::vector<HeardThing> listen(const Session& session, const std::vector<GameEvent>& events);

private:
	struct Known {
		std::vector<bool> openDoors;
		std::vector<bool> openLocks;
		std::vector<bool> movingLifts;
		std::vector<bool> movingHoists;
		std::vector<bool> movingRafts;
		std::vector<bool> openSecrets;
		std::vector<bool> movingShutters;
		std::vector<bool> closedShutters;
		std::vector<bool> brokenProps;
		std::vector<bool> brokenWindows;
		std::vector<bool> blownBarrels;
		std::vector<double> trapWaits;
		std::vector<bool> shakingCrushers;
		std::vector<bool> lowCrushers;
		std::vector<bool> brokenCameras;
		std::vector<Vec3> pursuers; // por dónde van
	};
	static Known look(const Session& session);

	Known m_known;
	std::vector<double> m_strides; // lo que ha andado cada perseguidor desde su última pisada
};

} // namespace meshmaze
