#include "core/progress.h"
#include "core/session.h"

#include "doctest/doctest.h"

using namespace meshmaze;

TEST_CASE("Lo guardado se lee igual") {
	Progress progress;
	progress.addResult("n01", StarExit | StarTime, 23.45);
	progress.settings.volume = 3;
	progress.settings.music = 0;
	progress.settings.musicStyle = MusicStyle::Thrash;
	progress.settings.effects = 6;
	progress.settings.voices = 2;
	progress.settings.soundCaptions = true;
	progress.settings.textSize = TextSize::VeryLarge;
	progress.settings.mouseSpeed = 8;
	progress.settings.invertMouse = true;
	progress.settings.fullscreen = true;
	progress.settings.keyLights = false;
	progress.settings.crouchToggle = true;
	progress.settings.aimToggle = true;
	progress.settings.rumble = false;
	progress.settings.sightSize = SightSize::Large;
	progress.settings.sightColor = SightColor::Pink;
	progress.settings.sightOpacity = 50;
	progress.settings.view = WallView::Doom;
	progress.settings.exitLabel = true;
	progress.settings.guardLabels = true;
	progress.settings.is3dMap = true;
	progress.settings.showGhost = false;
	progress.settings.reflections = false;
	progress.settings.wallTextures = false;
	progress.settings.cellGrid = true;
	progress.party = {.hasFriendlyFire = false, .mode = PartyMode::Horde, .goal = 20, .minutes = 5, .waves = 0};
	progress.arena = "mi arena";
	progress.arenaSize = ArenaSize::Large;
	progress.settings.windowWidth = 1600;
	progress.settings.windowHeight = 900;
	progress.settings.resolution = 70;
	progress.settings.smoothing = 0;
	progress.settings.brightness = 8;
	progress.settings.fullFog = false;
	progress.settings.glow = false;
	progress.settings.softFlashes = true;
	progress.settings.dizzySway = false;
	progress.settings.lowHealthBlood = false;
	progress.settings.fieldOfView = 90;
	progress.settings.vsync = false;
	progress.settings.frameLimit = 144;
	progress.settings.showFps = true;
	progress.difficulty = Difficulty::Hard;
	progress.freeMaze.size = 9;
	progress.freeMaze.gravity = true;
	progress.freeMaze.material = Material::Metal;
	progress.freeMaze.guards = 2;
	progress.freeMaze.doors = 1;
	progress.freeMaze.lighting = Lighting::Zones;
	progress.freeMaze.plainDoors = 7;
	progress.freeMaze.weapons = 2;
	progress.freeMaze.levers = 1;
	progress.freeMaze.teleports = 2;
	progress.freeMaze.fires = 4;
	progress.freeMaze.lifts = 3;
	progress.freeMaze.hasIdol = true;
	progress.freeMaze.powers = 1;
	progress.freeMaze.supplies = 5;

	const Progress loaded = Progress::fromText(progress.toText());
	CHECK(loaded.toText() == progress.toText());
	CHECK(loaded.recordOf("n01").bestSeconds == doctest::Approx(23.45));
	CHECK(loaded.settings.music == 0);
	CHECK(loaded.settings.musicStyle == MusicStyle::Thrash);
	CHECK(loaded.settings.effects == 6);
	CHECK(loaded.settings.voices == 2);
	CHECK(loaded.settings.soundCaptions);
	CHECK_FALSE(Progress().settings.soundCaptions); // hay que pedirlos
	CHECK(loaded.settings.textSize == TextSize::VeryLarge);
	CHECK(loaded.settings.crouchToggle);
	CHECK(loaded.settings.aimToggle);
	CHECK_FALSE(loaded.settings.rumble);
	CHECK(loaded.settings.sightSize == SightSize::Large);
	CHECK(loaded.settings.sightColor == SightColor::Pink);
	CHECK(loaded.settings.sightOpacity == 50);
	CHECK(Progress::fromText("sightopacity 0\n").settings.sightOpacity == kFaintestSight); // siempre se ve algo
	CHECK(Progress::fromText("sightsize 9\n").settings.sightSize == SightSize::VeryLarge);
	// En los ficheros de antes, las voces solo podían estar puestas o quitadas.
	CHECK(Progress::fromText("voices 0\n").settings.voices == 0);
	CHECK(Progress::fromText("voices 1\n").settings.voices == 10);
	CHECK(Progress::fromText("textsize 9\neffects 99\n").settings.effects == 10);
	CHECK(Progress::fromText("textsize 9\n").settings.textSize == TextSize::VeryLarge);
	CHECK(loaded.party == progress.party);
	CHECK(loaded.arena == "mi arena");
	CHECK(loaded.arenaSize == ArenaSize::Large);
	CHECK(loaded.settings.windowWidth == 1600);
	CHECK(loaded.settings.windowHeight == 900);
	CHECK(loaded.settings.resolution == 70);
	CHECK(loaded.settings.smoothing == 0);
	CHECK(loaded.settings.brightness == 8);
	CHECK_FALSE(loaded.settings.fullFog);
	CHECK_FALSE(loaded.settings.glow);
	CHECK(loaded.settings.softFlashes);
	CHECK_FALSE(loaded.settings.dizzySway);
	CHECK_FALSE(loaded.settings.lowHealthBlood);
	CHECK(loaded.settings.fieldOfView == 90);
	CHECK_FALSE(loaded.settings.vsync);
	CHECK(loaded.settings.frameLimit == 144);
	CHECK(loaded.settings.showFps);
	CHECK(Progress::fromText("music 5\n").settings.musicStyle == MusicStyle::Heavy); // los ficheros de antes de que hubiera estilos
	CHECK(loaded.settings.view == WallView::Doom);
	CHECK(loaded.settings.exitLabel);
	CHECK(loaded.settings.guardLabels);
	CHECK_FALSE(Progress().settings.exitLabel); // hay que pedirlas
	CHECK_FALSE(Progress().settings.guardLabels);
	CHECK(loaded.settings.is3dMap);
	CHECK(!loaded.settings.showGhost);
	CHECK(!loaded.settings.reflections);
	CHECK(!loaded.settings.wallTextures);
	CHECK(loaded.settings.cellGrid);
	CHECK(!Progress().settings.cellGrid);
	CHECK(Progress().settings.wallTextures);
	CHECK(loaded.difficulty == Difficulty::Hard);
	CHECK(loaded.freeMaze.size == 9);
	CHECK(loaded.freeMaze.guards == 2);
	CHECK(loaded.freeMaze.doors == 1);
	CHECK(loaded.freeMaze.lighting == Lighting::Zones);
	CHECK(loaded.freeMaze.plainDoors == 7);
	CHECK(loaded.freeMaze.weapons == 2);
	CHECK(loaded.freeMaze.levers == 1);
	CHECK(loaded.freeMaze.teleports == 2);
	CHECK(loaded.freeMaze.fires == 4);
	CHECK(loaded.freeMaze.lifts == 3);
	CHECK(loaded.freeMaze.hasIdol);
	CHECK(loaded.freeMaze.powers == 1);
	CHECK(loaded.freeMaze.supplies == 5);
	// Ficheros de versiones anteriores, sin luces, sin puertas o sin vigilantes.
	CHECK(Progress::fromText("free 7 1 0 2 3 1\n").freeMaze.lighting == Lighting::Everywhere);
	CHECK(Progress::fromText("free 7 1 0 2 3\n").freeMaze.guards == 3);
	CHECK(Progress::fromText("free 7 1 0 2 3\n").freeMaze.doors == 0);
	CHECK(Progress::fromText("free 7 1 0 2\n").freeMaze.size == 7);
	CHECK(Progress::fromText("free 7 1 0 2\n").difficulty == Difficulty::Medium);
	CHECK(Progress::fromText("difficulty 99\n").difficulty == Difficulty::Extreme);
	CHECK(Progress::fromText("free 7 1 0 2\n").freeMaze.guards == 0);
	CHECK(Progress::fromText("free 7 1 0 2 1 0 0\n").freeMaze.spiders == 0);
	CHECK(Progress::fromText("free 7 1 0 2 1 0 0 3\n").freeMaze.spiders == 2); // con el vigilante, tres
	CHECK(Progress::fromText("free 7 1 0 2 1 0 0 3\n").freeMaze.plainDoors == 0);
	CHECK(Progress::fromText("free 7 1 0 2 1 0 0 3 99\n").freeMaze.plainDoors == kMaxPlainDoors);
	CHECK(Progress::fromText("free 7 1 0 2 1 0 0 3 9 1\n").freeMaze.weapons == 0);
	CHECK(Progress::fromText("free 7 1 0 2 1 0 0 3 9 1 5\n").freeMaze.weapons == kMostWeapons);
	CHECK(Progress::fromText("free 7 1 0 2 1 0 0 3 9 1 5\n").freeMaze.hasWindows);
	CHECK(Progress::fromText("free 7 0 0 2 0 1 0 0 0 0 0 1 3 9 99 2\n").freeMaze.levers == 1); // no más que puertas
	CHECK(Progress::fromText("free 7 0 0 2 0 1 0 0 0 0 0 1 3 9 99 2\n").freeMaze.fires == kMaxFires);
	CHECK(Progress::fromText("free 7 0 0 2 0 1 0 0 0 0 0 1 3 9 99 2\n").freeMaze.lifts == 0); // sin gravedad
}

TEST_CASE("Un fichero estropeado no rompe nada") {
	const Progress progress = Progress::fromText("volume 99\nview -4\nfree 500 1\nlevel n01\nlevel\n\n¿qué?\nmouse x\n");
	CHECK(progress.settings.volume == 10);
	CHECK(progress.settings.view == WallView::Mesh);
	CHECK(progress.freeMaze.size == 5);
	CHECK(progress.settings.mouseSpeed == 5);
	CHECK(progress.levels.empty());
}

TEST_CASE("Las medallas se suman entre partidas y se guardan") {
	Progress progress;
	progress.addResult("n01", StarExit, 50, MedalUnseen);
	progress.addResult("n01", StarExit, 60, MedalByHeart);
	progress.addDailyResult("2026-12-26", StarExit, 40, MedalUnhurt);
	CHECK(progress.medalTotal() == 2); // las del laberinto del día van aparte
	const Progress loaded = Progress::fromText(progress.toText());
	CHECK(loaded.recordOf("n01").medals == (MedalUnseen | MedalByHeart));
	CHECK(loaded.dailyRecordOf("2026-12-26").medals == MedalUnhurt);
	CHECK(loaded.toText() == progress.toText());
	// Los ficheros de antes no las llevan, y lo que no es una medalla se quita.
	CHECK(Progress::fromText("level n01 7 23.4\n").recordOf("n01").stars == 7);
	CHECK(Progress::fromText("level n01 7 23.4\n").recordOf("n01").medals == 0);
	CHECK(Progress::fromText("level n01 7 23.4 255\n").recordOf("n01").medals == 7);
}

TEST_CASE("Las estrellas se suman entre partidas y queda el mejor tiempo") {
	Progress progress;
	CHECK(progress.addResult("n01", StarExit | StarCrystals, 50));
	CHECK(progress.addResult("n01", StarExit | StarTime, 20));
	CHECK_FALSE(progress.addResult("n01", StarExit, 30));
	CHECK(progress.recordOf("n01").stars == (StarExit | StarCrystals | StarTime));
	CHECK(progress.recordOf("n01").bestSeconds == 20);
	CHECK(progress.starTotal() == 3);
}

TEST_CASE("Terminar un nivel abre el siguiente") {
	Progress progress;
	CHECK(progress.isUnlocked(0));
	CHECK_FALSE(progress.isUnlocked(1));
	CHECK(progress.nextLevel() == 0);
	progress.addResult(campaignLevels()[0].id, StarExit, 40);
	CHECK(progress.isUnlocked(1));
	CHECK_FALSE(progress.isUnlocked(2));
	CHECK(progress.nextLevel() == 1);
}

TEST_CASE("Los niveles hechos a mano no cierran el paso a los que van detrás") {
	const std::vector<Level>& levels = campaignLevels();
	Progress progress;
	for (int i = 0; i < static_cast<int>(levels.size()); ++i) {
		CAPTURE(levels[i].id);
		if (levels[i].isHidden()) {
			CHECK_FALSE(progress.isUnlocked(i)); // esos hay que encontrarlos
		} else if (!levels[i].drawing) {
			CHECK(progress.isUnlocked(i)); // terminando solo los generados se llega a todos
			progress.addResult(levels[i].id, StarExit, 40);
		}
	}
	// Los del final, uno detrás del otro, se abren a la vez.
	CHECK(progress.isUnlocked(static_cast<int>(levels.size()) - 2));
}

TEST_CASE("Los gráficos que no valen se cambian por lo más parecido") {
	const Settings settings = Progress::fromText("resolution 3\nsmoothing 7\nframelimit 9999\nfieldofview 400\nbrightness -4\nwindow 12\n").settings;
	CHECK(settings.resolution == 50);
	CHECK(settings.smoothing == 8);
	CHECK(settings.frameLimit == 240);
	CHECK(settings.fieldOfView == kWidestView);
	CHECK(settings.brightness == 0);
	CHECK(settings.windowWidth == 1280); // hacen falta los dos números

	CHECK(stepIn(kResolutions, 100, -1) == 90);
	CHECK(stepIn(kResolutions, 50, -1) == 50); // no da la vuelta
	CHECK(stepIn(kFrameLimits, 0, 1) == 30);
}

TEST_CASE("La calidad cambia de una vez los ajustes que más pesan") {
	Settings settings;
	CHECK(qualityOf(settings) == Quality::High); // la de fábrica
	settings.brightness = 7;
	settings.frameLimit = 60;
	for (const Quality quality : {Quality::Low, Quality::Medium, Quality::High}) {
		setQuality(settings, quality);
		CHECK(qualityOf(settings) == quality);
	}
	setQuality(settings, Quality::Low);
	CHECK(settings.resolution < 100);
	CHECK_FALSE(settings.reflections);
	CHECK(settings.brightness == 7); // lo que es de gustos no lo toca
	CHECK(settings.frameLimit == 60);

	settings.glow = !settings.glow;
	CHECK(qualityOf(settings) == Quality::Custom);
	const std::string before = std::to_string(settings.resolution) + ' ' + std::to_string(settings.smoothing);
	setQuality(settings, Quality::Custom); // y esta no cambia nada
	CHECK(std::to_string(settings.resolution) + ' ' + std::to_string(settings.smoothing) == before);
}
