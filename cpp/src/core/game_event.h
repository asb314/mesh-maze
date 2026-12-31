#pragma once

namespace meshmaze {

// Cosas que acaban de pasar. La partida no sabe de sonidos: solo avisa, y la app decide qué suena.
enum class GameEvent {
	Step, Landed, CrystalTaken, ExitReached, GuardAlerted, Caught, KeyTaken, DoorOpened, DoorBlocked, FlashlightTaken, Bitten, SpiderlingLanded,
	DoorMoved, SecretFound, WallPushed, WeaponTaken, AmmoTaken, WeaponChanged, PistolFired, ShotgunFired, GunEmpty, EnemyHurt, EnemyKilled,
	GlassBroken, CrackPushed, Exploded, Blasted, BlownUp, LeverPulled, Teleported, Burned, BurnedUp, LiftMoved, HoistCalled,
	IdolTaken, ExitBlocked, EscapeTick, TimeOut, InvisibilityTaken, NightVisionTaken, GogglesMoved, PlanTaken, PowerEnded,
	AmbushSprung, WallOpened, WallClosing, FloodStarted, DrainStarted, WaterMoved, LightsSwitched, GuardCame, PropBroken, FireballThrown, FireballBurst, Scorched, ShotDown, FriendJoined, FriendFired,
	MedikitTaken, HeartTaken, ArmorTaken, SuitTaken, StrengthTaken, ItemLeft, ArmorBroken,
	GuardsFighting, GuardStruck, NailsStuck, Nailed, NailedDown, FallHurt, FallEnded, Mauled, BossFallen,
	AxeSwung, AxeStuck, PlasmaFired, RocketFired, DoubleShotgunFired, RifleFired, KnifeLanded, KnifeStuck, Clawed, Gnawed, Grabbed,
	Splashed, Surfaced, Drowning, Drowned, Waded, Poisoned, Dissolved,
	ArmsBack, BottlesTaken, GrenadesTaken, SmokeBombsTaken, ThrowableChanged, BottleThrown, BottleBroken, GrenadeBounced, SmokeReleased, Drank, DoorTick, LightsChanged, Crushed,
	SurvivorJoined, SurvivorScared, BystanderSeen, BystanderKilled, CameraSpotted, CameraAlarm,
	MaskTaken, MaskMoved, GasBreathed, Gassed, Suffocated, Shocked, Electrocuted,
	PartnerCaught, PartnerAtExit, PartnerGone, // en compañía: han atrapado a otra persona, ha llegado a la salida o se ha ido (ver Player::newsFrom)
	ExitWaiting,							   // y ha llegado a la salida, pero falta alguien
	HurtByPartner, DownedByPartner, PartnerHurt, PartnerDowned, // otra persona le ha dado, o la ha derribado; y al revés
	MatchOver, // ha terminado lo que se jugaba en una arena
	Struck, WaveStarted, WaveCleared, // aguantando oleadas: un vigilante le ha pegado, empieza una y no queda nadie de ella
	Returned, // ha vuelto al inicio porque ha querido (Session::returnToStart)
	EnemyUnharmed, // le ha dado a uno al que nada le hace daño
	Chalked, ChalkErased, ChalkMissed, PartnerChalked, // ha hecho una marca, la ha borrado, no tiene pared cerca, o la ha hecho otra persona
};

// ¿Lo ha derribado? No cuenta quedarse sin tiempo.
constexpr bool isDowning(GameEvent event) {
	switch (event) {
	case GameEvent::Caught:
	case GameEvent::BlownUp:
	case GameEvent::BurnedUp:
	case GameEvent::ShotDown:
	case GameEvent::NailedDown:
	case GameEvent::FallEnded:
	case GameEvent::Drowned:
	case GameEvent::Dissolved:
	case GameEvent::Suffocated:
	case GameEvent::Electrocuted:
	case GameEvent::DownedByPartner:
		return true;
	default:
		return false;
	}
}

// ¿Le ha hecho daño, sin derribarlo?
constexpr bool isWound(GameEvent event) {
	switch (event) {
	case GameEvent::Bitten:
	case GameEvent::Blasted:
	case GameEvent::Burned:
	case GameEvent::Scorched:
	case GameEvent::Nailed:
	case GameEvent::FallHurt:
	case GameEvent::Mauled:
	case GameEvent::Clawed:
	case GameEvent::Gnawed:
	case GameEvent::Grabbed:
	case GameEvent::Poisoned:
	case GameEvent::Gassed:
	case GameEvent::Shocked:
	case GameEvent::HurtByPartner:
		return true;
	default:
		return false;
	}
}

} // namespace meshmaze
