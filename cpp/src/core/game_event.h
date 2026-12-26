#pragma once

namespace meshmaze {

// Cosas que acaban de pasar. La partida no sabe de sonidos: solo avisa, y la app decide qué suena.
enum class GameEvent {
	Step, Landed, CrystalTaken, ExitReached, GuardAlerted, Caught, KeyTaken, DoorOpened, DoorBlocked, FlashlightTaken, Bitten, SpiderlingLanded,
	DoorMoved, SecretFound, WallPushed, WeaponTaken, AmmoTaken, WeaponChanged, PistolFired, ShotgunFired, GunEmpty, EnemyHurt, EnemyKilled,
	GlassBroken, CrackPushed, Exploded, Blasted, BlownUp, LeverPulled, Teleported, Burned, BurnedUp, LiftMoved,
	IdolTaken, ExitBlocked, EscapeTick, TimeOut, InvisibilityTaken, NightVisionTaken, PlanTaken, PowerEnded,
	AmbushSprung, PropBroken, FireballThrown, FireballBurst, Scorched, ShotDown, FriendJoined, FriendFired,
	MedikitTaken, HeartTaken, ArmorTaken, SuitTaken, StrengthTaken, ItemLeft, ArmorBroken,
	GuardsFighting, GuardStruck, NailsStuck, Nailed, NailedDown, Mauled, BossFallen,
	AxeSwung, AxeStuck, PlasmaFired, RocketFired, Clawed,
	Splashed, Surfaced, Drowning, Drowned, Waded, Poisoned, Dissolved,
	BottlesTaken, BottleThrown, BottleBroken, Drank, DoorTick, LightsChanged, Crushed,
	SurvivorJoined, SurvivorScared, CameraSpotted, CameraAlarm,
	MaskTaken, MaskMoved, GasBreathed, Gassed, Suffocated,
	PartnerCaught, PartnerAtExit, ExitWaiting, // en compañía: han atrapado a la otra persona, ha llegado a la salida, o la esperan en ella
};

} // namespace meshmaze
