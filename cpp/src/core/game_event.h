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
	AxeSwung, AxeStuck, PlasmaFired, RocketFired, DoubleShotgunFired, RifleFired, KnifeLanded, KnifeStuck, Clawed, Gnawed,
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
};

} // namespace meshmaze
