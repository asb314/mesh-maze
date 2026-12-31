#include "core/thing_sound.h"

#include <algorithm>
#include <iterator>
#include <limits>
#include <utility>

namespace meshmaze {

namespace {

// Hasta dónde se oyen. Una puerta o un ascensor, por los pasillos; un golpe fuerte llega en línea recta, aunque haya paredes.
constexpr double kDoorRange = 8;
constexpr double kBreakRange = 10;
constexpr double kStepRange = 14; // las pisadas de un perseguidor, también por los pasillos: se tiene que oír antes de verlo
constexpr double kStride = 0.6;
constexpr double kBlastRange = 16;
constexpr double kNever = std::numeric_limits<double>::infinity();

// El centro de una puerta o de una pared, un poco del lado de su celda.
Vec3 centerOfPanel(const Session& session, int cell, int direction) {
	Vec3 center = centerOf(session.layout().cellOf(cell));
	center[axisOf(direction)] += 0.45 * signOf(direction);
	return center;
}

std::vector<double> listWaits(const Session& session) {
	std::vector<double> waits;
	std::transform(session.traps().begin(), session.traps().end(), std::back_inserter(waits), [](const Trap& trap) { return trap.wait; });
	return waits;
}

std::vector<Vec3> listPursuers(const Session& session) {
	std::vector<Vec3> places;
	for (const Guard& guard : session.guards()) {
		if (guard.kind() == GuardKind::Pursuer) {
			places.push_back(guard.position());
		}
	}
	return places;
}

template <typename Things, typename Test>
std::vector<bool> check(const Things& things, Test test) {
	std::vector<bool> marks;
	std::transform(things.begin(), things.end(), std::back_inserter(marks), test);
	return marks;
}

} // namespace

const char* thingFile(ThingSound sound) {
	static constexpr const char* kFiles[] = {
		"door_open", "door_close", "gate_open", "door_close", "lift_start", "lift_stop", "wall_slide", "wall_fall", "wood_break", "vase_break", "glass_break",
		"explosion", "fireball_throw", "fireball_burst", "trap_click", "nails_fly", "nails_hit", "blow", "crusher_shake", "crusher_fall", "grenade_bounce", "smoke_hiss", "heavy_step",
	};
	static_assert(std::size(kFiles) == kThingSoundCount);
	return kFiles[static_cast<int>(sound)];
}

ThingListener::Known ThingListener::look(const Session& session) {
	return {
		.openDoors = check(session.doors(), [](const Door& door) { return door.isOpen; }),
		.openLocks = check(session.locks(), [](const Lock& lock) { return lock.isOpen; }),
		.movingLifts = check(session.lifts(), [](const Lift& lift) { return lift.isMoving(); }),
		.movingHoists = check(session.hoists(), [](const Hoist& hoist) { return hoist.isMoving(); }),
		.movingRafts = check(session.rafts(), [](const Raft& raft) { return raft.isMoving; }),
		.openSecrets = check(session.secrets(), [](const Secret& secret) { return secret.openness > 0; }),
		.movingShutters = check(session.shutters(), [](const Shutter& shutter) { return shutter.openness > 0 && shutter.openness < 1; }),
		.closedShutters = check(session.shutters(), [](const Shutter& shutter) { return shutter.openness <= 0; }),
		.brokenProps = check(session.fragileProps(), [](const FragileProp& prop) { return prop.isBroken; }),
		.brokenWindows = check(session.windows(), [](const Window& window) { return window.glass == Window::Glass::Broken; }),
		.blownBarrels = check(session.barrels(), [](const Barrel& barrel) { return barrel.state == Barrel::State::Gone; }),
		.trapWaits = listWaits(session),
		.shakingCrushers = check(session.crushers(), [](const Crusher& crusher) { return crusher.isShaking(); }),
		.lowCrushers = check(session.crushers(), [](const Crusher& crusher) { return crusher.isLow(); }),
		.brokenCameras = check(session.cameras(), [](const SecurityCamera& camera) { return camera.isBroken(); }),
		.pursuers = listPursuers(session),
	};
}

std::vector<HeardThing> ThingListener::listen(const Session& session, const std::vector<GameEvent>& events) {
	const Known before = std::exchange(m_known, look(session));
	std::vector<HeardThing> sounds;
	const auto add = [&](ThingSound sound, const Hearing& hearing) {
		if (!isSilent(hearing)) {
			sounds.push_back({sound, hearing});
		}
	};
	const auto addNear = [&](ThingSound sound, const Vec3& point) { add(sound, hearPoint(session, session.layout(), point, kDoorRange)); };
	const auto addLoud = [&](ThingSound sound, const Vec3& point, double range) { add(sound, hearStraight(session, point, range)); };

	for (std::size_t i = 0; i < before.openDoors.size(); ++i) {
		if (before.openDoors[i] != m_known.openDoors[i]) {
			const Door& door = session.doors()[i];
			addNear(door.isOpen ? ThingSound::DoorOpen : ThingSound::DoorClose, centerOfPanel(session, door.cell, door.direction));
		}
	}
	for (std::size_t i = 0; i < before.openLocks.size(); ++i) {
		if (before.openLocks[i] != m_known.openLocks[i]) {
			const Lock& lock = session.locks()[i];
			const Hearing hearing = hearPoint(session, session.layout(), centerOfPanel(session, lock.cell, lock.direction), kDoorRange);
			// Con una palanca se abre desde lejos: algo se tiene que oír, para saber que ha funcionado.
			add(lock.isOpen ? ThingSound::GateOpen : ThingSound::GateClose, {std::max(hearing.left, 0.3), std::max(hearing.right, 0.3), hearing.way});
		}
	}
	for (std::size_t i = 0; i < before.movingLifts.size(); ++i) {
		if (before.movingLifts[i] != m_known.movingLifts[i]) {
			const Lift& lift = session.lifts()[i];
			const Vec3 bottom = centerOf(session.layout().cellOf(lift.cell));
			addNear(lift.isMoving() ? ThingSound::LiftStart : ThingSound::LiftStop, bottom + Vec3{0, lift.height, 0});
		}
	}
	for (std::size_t i = 0; i < before.movingHoists.size(); ++i) {
		if (before.movingHoists[i] != m_known.movingHoists[i]) {
			const Hoist& hoist = session.hoists()[i];
			addNear(hoist.isMoving() ? ThingSound::LiftStart : ThingSound::LiftStop, centerOf(session.layout().cellOf(hoist.cell)) + Vec3{0, hoist.height, 0});
		}
	}
	for (std::size_t i = 0; i < before.movingRafts.size(); ++i) {
		const Raft& raft = session.rafts()[i];
		if (before.movingRafts[i] != m_known.movingRafts[i] && session.blueprint().burning[raft.row[0]]) { // las del agua son de madera, y no suenan
			addNear(raft.isMoving ? ThingSound::LiftStart : ThingSound::LiftStop, raft.center + Vec3{0, 0.5, 0});
		}
	}
	for (std::size_t i = 0; i < before.openSecrets.size(); ++i) {
		if (!before.openSecrets[i] && m_known.openSecrets[i]) {
			const Secret& secret = session.secrets()[i];
			addLoud(secret.isCracked ? ThingSound::WallFall : ThingSound::WallSlide, centerOfPanel(session, secret.cell, secret.direction), kBreakRange);
		}
	}
	for (std::size_t i = 0; i < before.movingShutters.size(); ++i) {
		const Shutter& shutter = session.shutters()[i];
		const Vec3 place = centerOfPanel(session, shutter.cell, shutter.direction);
		if (!before.movingShutters[i] && m_known.movingShutters[i]) {
			addLoud(ThingSound::WallSlide, place, kBreakRange);
		} else if (!before.closedShutters[i] && m_known.closedShutters[i]) {
			addLoud(ThingSound::CrusherFall, place, kBreakRange);
		}
	}
	for (std::size_t i = 0; i < before.brokenProps.size(); ++i) {
		if (!before.brokenProps[i] && m_known.brokenProps[i]) {
			const FragileProp& broken = session.fragileProps()[i];
			const PropKind kind = broken.prop.kind;
			addLoud(kind == PropKind::Vase ? ThingSound::VaseBreak : kind == PropKind::Mirror ? ThingSound::GlassBreak : ThingSound::WoodBreak, broken.position, kBreakRange);
		}
	}
	for (std::size_t i = 0; i < before.brokenWindows.size(); ++i) {
		if (!before.brokenWindows[i] && m_known.brokenWindows[i]) {
			const Window& window = session.windows()[i];
			addLoud(ThingSound::GlassBreak, centerOfPanel(session, window.cell, window.direction), kBreakRange);
		}
	}
	for (std::size_t i = 0; i < before.blownBarrels.size(); ++i) {
		if (!before.blownBarrels[i] && m_known.blownBarrels[i]) {
			addLoud(ThingSound::Explosion, session.barrels()[i].position, kBlastRange);
		}
	}
	for (std::size_t i = 0; i < before.trapWaits.size(); ++i) {
		const Trap& trap = session.traps()[i];
		const Vec3 place = centerOfPanel(session, trap.cell, oppositeOf(trap.direction));
		if (trap.wait > before.trapWaits[i]) { // vuelve a empezar la cuenta
			addNear(ThingSound::NailsFly, place);
		} else if (trap.isGlowing() && before.trapWaits[i] >= kTrapWarning) {
			addNear(ThingSound::TrapClick, place);
		}
	}
	for (std::size_t i = 0; i < before.lowCrushers.size(); ++i) {
		const Vec3 place = centerOf(session.layout().cellOf(session.crushers()[i].cell));
		if (!before.lowCrushers[i] && m_known.lowCrushers[i]) {
			addNear(ThingSound::CrusherFall, place);
		} else if (!before.shakingCrushers[i] && m_known.shakingCrushers[i]) {
			addNear(ThingSound::CrusherShake, place);
		}
	}
	for (std::size_t i = 0; i < before.brokenCameras.size(); ++i) {
		if (!before.brokenCameras[i] && m_known.brokenCameras[i]) {
			addLoud(ThingSound::GlassBreak, session.cameras()[i].position(), kBreakRange);
		}
	}
	m_strides.resize(m_known.pursuers.size());
	for (std::size_t i = 0; i < before.pursuers.size(); ++i) {
		const double way = length(m_known.pursuers[i] - before.pursuers[i]);
		m_strides[i] += way < 1 ? way : 0; // al volver a su sitio no anda
		if (m_strides[i] >= kStride) {
			m_strides[i] = 0;
			add(ThingSound::HeavyStep, hearPoint(session, session.layout(), m_known.pursuers[i], kStepRange));
		}
	}
	const auto has = [&](GameEvent event) { return std::find(events.begin(), events.end(), event) != events.end(); };
	if (has(GameEvent::BottleBroken)) {
		for (const Missile& missile : session.missiles()) {
			if (missile.kind == MissileKind::Bottle && missile.burstAge >= 0 && missile.burstAge < 0.05) {
				addLoud(ThingSound::GlassBreak, missile.position, kBreakRange);
			}
		}
	}
	if (has(GameEvent::NailsStuck)) {
		for (const Volley& volley : session.volleys()) {
			if (volley.stuckAge >= 0 && volley.stuckAge < 0.05) {
				addNear(ThingSound::NailsHit, centerOfPanel(session, volley.cell, volley.direction));
			}
		}
	}
	if (has(GameEvent::GuardStruck)) {
		for (const Guard& guard : session.guards()) {
			if (guard.isFighting() && guard.isInPain()) {
				addNear(ThingSound::Blow, guard.position());
			}
		}
	}
	// Lo que vuela aparece y desaparece: lo que pasa se sabe por los sucesos, y dónde, por el más reciente.
	const auto addMissile = [&](GameEvent event, ThingSound sound, double range, auto ageOf) {
		if (!has(event)) {
			return;
		}
		const std::vector<Missile>& missiles = session.missiles();
		const auto newest = std::min_element(missiles.begin(), missiles.end(), [&](const Missile& a, const Missile& b) { return ageOf(a) < ageOf(b); });
		if (newest != missiles.end() && ageOf(*newest) < kNever) {
			addLoud(sound, newest->position, range);
		}
	};
	const auto burstAgeOf = [](const Missile& missile) { return missile.isFlying() ? kNever : missile.burstAge; };
	addMissile(GameEvent::FireballThrown, ThingSound::FireballThrow, kBreakRange, [](const Missile& missile) { return missile.isFlying() && missile.thrower ? missile.age : kNever; });
	addMissile(GameEvent::FireballBurst, ThingSound::FireballBurst, kBreakRange, [&](const Missile& missile) { return missile.kind == MissileKind::Rocket || missile.kind == MissileKind::Knife || missile.isLobbed() ? kNever : burstAgeOf(missile); });
	const auto knifeAgeOf = [&](const Missile& missile) { return missile.kind == MissileKind::Knife ? burstAgeOf(missile) : kNever; };
	addMissile(GameEvent::KnifeLanded, ThingSound::NailsHit, kDoorRange, knifeAgeOf);
	addMissile(GameEvent::KnifeStuck, ThingSound::Blow, kDoorRange, knifeAgeOf);
	addMissile(GameEvent::GrenadeBounced, ThingSound::GrenadeBounce, kDoorRange, [](const Missile& missile) { return missile.isLobbed() ? missile.bounceAge : kNever; });
	addMissile(GameEvent::SmokeReleased, ThingSound::SmokeHiss, kDoorRange, [&](const Missile& missile) { return missile.kind == MissileKind::SmokeBomb ? burstAgeOf(missile) : kNever; });
	// Un cohete recién reventado, o una granada; si la explosión es de un barril, ya ha sonado.
	addMissile(GameEvent::Exploded, ThingSound::Explosion, kBlastRange, [&](const Missile& missile) {
		return (missile.kind == MissileKind::Rocket || missile.kind == MissileKind::Grenade) && burstAgeOf(missile) < 0.1 ? missile.burstAge : kNever;
	});
	return sounds;
}

} // namespace meshmaze
