#include "core/level.h"

#include "core/handmade_levels.h"
#include "core/language.h"

#include <algorithm>
#include <iterator>

namespace meshmaze {

const char* nameMaterial(Material material) {
	const char* names[] = {tr("Plain"), tr("Brick"), tr("Stone"), tr("Metal"), tr("Wood"), tr("Tile"), tr("By zones"), tr("Castle"), tr("Field"), tr("Open air"), tr("Hotel"), tr("Marble"), tr("Kitchen"), tr("Pool"), tr("Garage"), tr("Gym")};
	static_assert(std::size(names) == kMaterialCount);
	return names[static_cast<int>(material)];
}

Material facadeOf(Material material) {
	return isRoom(material) ? Material::Brick : material;
}

const char* nameLand(Land land) {
	const char* names[] = {tr("Meadow"), tr("Coast"), tr("Farmland"), tr("Jungle"), tr("Snow"), tr("Outer space")};
	static_assert(std::size(names) == kLandCount);
	return names[static_cast<int>(land)];
}

const char* const kStrollTip = "Nobody is after you here. Look around as long as you like, and get to the exit when you want.";

const std::vector<Level>& campaignLevels() {
	// id, nombre, consejo, tamaño, semilla, gravedad, pasillos largos, material, cristales, vigilantes,
	// puertas, luz, arañas, puertas sin llave, secretas y armas. Los hechos a mano (h01...) solo llevan su dibujo. El
	// nombre y el consejo se traducen en language.cpp.
	static const std::vector<Level> levels = {
		{"n01", "First steps", "You fly here. Look for the golden light: it is the exit.", 3, "n01", false, false, Material::Brick, 2},
		{"n02", "The ladder", "You have weight here. {up} climbs the ladders; {down} goes down.", 3, "n02", true, false, Material::Brick, 2},
		{"n03", "Three dimensions", "The keys below light up where there is a way.", 4, "n03", false, false, Material::Stone, 3},
		{.id = "h01", .name = "Six ways", .tip = "The exit is right there, behind a wall. One of the six ways goes around it.", .drawing = kSixWaysDrawing},
		{"n04", "Four floors", "Step on a hatch and you fall. It doesn't hurt.", 4, "n04", true, false, Material::Stone, 3},
		{.id = "h02", .name = "The well", .tip = "Falling is the shortcut. Hold {up} in the air to grab the ladder.", .drawing = kWellDrawing},
		{"n05", "The duct", "{map} opens the map. Each zone has its own walls and, there, its own color.", 5, "n05", false, true, Material::Mixed, 3},
		{"n06", "The basement", "The crystals are in the dead ends.", 5, "n06", true, false, Material::Mixed, 4},
		{.id = "h09", .name = "The blackout", .tip = "Something shines at the end of the corridor. It will come in handy.", .drawing = kBlackoutDrawing},
		{"n07", "The factory", "{hint} shows the way for a moment, but adds 15 seconds.", 6, "n07", true, true, Material::Mixed, 4},
		{"n08", "The swarm", "Change how you see the walls with {view}.", 6, "n08", false, false, Material::Mixed, 4},
		{"n09", "Catacombs", "Each star can be won in a different run.", 7, "n09", true, false, Material::Mixed, 5, 0, 0, Lighting::Zones},
		{"n10", "Straight line", "The corridor narrows in the distance: try the DOOM view.", 8, "n10", false, true, Material::Mixed, 5},
		{"n11", "The tower", "Look at the map before you climb.", 8, "n11", true, false, Material::Mixed, 5},
		{"n12", "The cube", "The biggest one: a thousand cells.", 10, "n12", false, false, Material::Mixed, 6},
		{.id = "n13", .name = "The patrol", .tip = "A red light is on patrol. If it sees you in a straight line, it follows you. Run!", .size = 5, .seed = "n132", .material = Material::Mixed, .crystals = 3, .guards = 1, .isTipOnGuards = true},
		{.id = "h03", .name = "The museum", .tip = "This guard always makes the same round. Wait in a corner until it passes.", .drawing = kMuseumDrawing, .isTipOnGuards = true},
		{.id = "n14", .name = "The night watch", .tip = "Listen: the hum comes from the side it would reach you from.", .size = 6, .seed = "n14f", .gravity = true, .material = Material::Mixed, .crystals = 3, .guards = 2, .lighting = Lighting::Zones, .isTipOnGuards = true},
		{.id = "h04", .name = "The avenue", .tip = "Three streets, three guards. Cross when each one is at the far end.", .drawing = kAvenueDrawing, .exposedFrom = Skill::Nightmare, .isTipOnGuards = true},
		{.id = "h10", .name = "The shadows", .tip = "In the dark they only see you up close, unless your flashlight is on: {light}.", .drawing = kShadowsDrawing, .isTipOnGuards = true},
		{.id = "n19", .name = "The nest", .tip = "A big spider bites. The little ones only slow you down, and fear your light: {light}.", .size = 6, .seed = "n19", .gravity = true, .material = Material::Mixed, .crystals = 3, .spiders = 1, .supplies = 1, .isTipOnGuards = true},
		{.id = "h11", .name = "The web", .tip = "Your light scares the little ones, but it shows you to their mother.", .drawing = kWebDrawing, .isTipOnGuards = true},
		{"n20", "Closed doors", "Doors without a key open by themselves. Once closed, they hide you.", 6, "n20", false, false, Material::Mixed, 3, 1, 0, Lighting::Everywhere, 0, 8},
		{.id = "h12", .name = "The sewers", .tip = "The street is cut: go underneath. They see you from afar under a lit lamp.", .drawing = kSewersDrawing, .isTipOnGuards = true},
		{.id = "h13", .name = "The manor", .tip = "Some walls don't quite fit. Push them with {push}.", .drawing = kManorDrawing},
		{.id = "n21", .name = "Self-defense", .tip = "A pistol at last: {fire}. Four hits bring a guard down, but every shot calls the others.", .size = 6, .seed = "n21", .gravity = true, .material = Material::Mixed, .crystals = 3, .guards = 2, .weapons = 1, .supplies = 1, .isTipOnGuards = true},
		{.id = "h15", .name = "The lookout", .tip = "The exit is behind two windows. Look through them: the guard does too.", .drawing = kLookoutDrawing, .isTipOnGuards = true},
		{.id = "n15", .name = "The escape", .tip = "In long corridors they see you from afar. Turn corners.", .size = 8, .seed = "n15", .longCorridors = true, .material = Material::Mixed, .crystals = 4, .guards = 3, .secrets = 2, .isTipOnGuards = true},
		{.id = "h14", .name = "The barracks", .tip = "They sleep in the dark. One shot wakes up the whole barracks.", .drawing = kBarracksDrawing, .isTipOnGuards = true},
		{.id = "h16", .name = "The powder keg", .tip = "Shoot the barrels, never up close. They also bring down cracked walls.", .drawing = kPowderDrawing},
		{"n16", "The key", "The violet door opens with the violet key. Find it.", 5, "n16e", false, false, Material::Mixed, 3, 0, 1, Lighting::Everywhere, 0, 0, 1},
		{.id = "h05", .name = "The sentries", .tip = "They only move if they see you. Get one to chase you and run around the block.", .drawing = kSentriesDrawing, .exposedFrom = Skill::Calm, .isTipOnGuards = true},
		{"n17", "Two locks", "Each key is before its door. {hint} leads to the next one.", 6, "n17i", true, false, Material::Mixed, 3, 0, 2, Lighting::Everywhere, 0, 0, 1},
		{.id = "h06", .name = "The lobby", .tip = "Three doors in one room. Each floor brings you back with the next key.", .drawing = kLobbyDrawing},
		{.id = "h17", .name = "The control room", .tip = "Three levers open doors from afar. Watch through the windows: {push} pulls them.", .drawing = kControlDrawing},
		{.id = "h18", .name = "The islands", .tip = "Nothing joins the four islands but the teleporters. Each one leads to the other of its color.", .drawing = kIslandsDrawing},
		{.id = "h19", .name = "The forge", .tip = "The floor burns: keep moving, or jump. The lifts come to your floor on their own.", .drawing = kForgeDrawing},
		{.id = "h20", .name = "The temple", .tip = "The exit is closed. The idol opens it, but then you have to run: learn the way there.", .drawing = kTempleDrawing},
		{.id = "h21", .name = "The archive", .tip = "The sphere hides you for a while, and the goggles see in the dark. Don't waste them.", .drawing = kArchiveDrawing, .isTipOnGuards = true},
		{.id = "h22", .name = "The bait", .tip = "Some things are bait: a wall opens when you take them. Look for the walls that don't quite fit.", .drawing = kBaitDrawing, .isTipOnGuards = true},
		{.id = "h23", .name = "Crossfire", .tip = "They glow before they shoot. Step aside, or wait in a corner for the ball to go by.", .drawing = kCrossfireDrawing, .exposedFrom = Skill::Calm, .isTipOnGuards = true},
		{.id = "h24", .name = "The pincer", .tip = "When one chases you, the hunters wait for you up ahead. Turn back, or go around the block.", .drawing = kPincerDrawing, .isTipOnGuards = true},
		{.id = "h25", .name = "The marsh", .tip = "Nobody sees far through the fog. The guard in the middle watches both streets: cross where it is thick.", .drawing = kMarshDrawing, .exposedFrom = Skill::Nightmare, .isTipOnGuards = true},
		{.id = "h27", .name = "Good company", .tip = "Pick up your friend first. They stun whoever chases you, and then you can walk past; wait for them to reload.", .drawing = kCompanyDrawing, .exposedFrom = Skill::Calm, .isTipOnGuards = true},
		{.id = "h28", .name = "The furnace", .tip = "The floor burns almost all the way. A suit lasts thirty seconds: put it on when you are ready, and don't stop.", .drawing = kFurnaceDrawing},
		{.id = "h29", .name = "The charge", .tip = "Ten bullets are not enough for three guards. With the violet sphere each one counts for four, but not for long.", .drawing = kChargeDrawing, .isTipOnGuards = true},
		{.id = "h30", .name = "The gallery", .tip = "The nails sweep the whole corridor. They glow red first: go from niche to niche, right behind them.", .drawing = kGalleryDrawing},
		{.id = "h31", .name = "Bad neighbors", .tip = "There is no way around these two. But if a ball of fire hits the other one, they will fight each other.", .drawing = kNeighborsDrawing, .exposedFrom = Skill::Calm, .isTipOnGuards = true},
		{.id = "h33", .name = "The woodcutter", .tip = "The axe makes no noise. Get close in the dark, with the light off, and strike first: whoever isn't ready falls in one blow.", .drawing = kWoodcutterDrawing, .exposedFrom = Skill::Calm, .isTipOnGuards = true},
		{.id = "h34", .name = "The demolition", .tip = "The long way is full of nails. The short one is behind cracked walls: a rocket opens them. Never fire it up close.", .drawing = kDemolitionDrawing},
		{.id = "h26", .name = "The alarm", .tip = "These call each other, and look for you when they lose you. While they look in one place, there is nobody in the others.", .drawing = kAlarmDrawing, .exposedFrom = Skill::Calm, .isTipOnGuards = true},
		{.id = "n18", .name = "The vault", .tip = "If they catch you, you keep the keys and the doors stay open.", .size = 7, .seed = "n18b", .material = Material::Mixed, .crystals = 4, .guards = 2, .doors = 3, .secrets = 3, .cleverGuards = true, .isTipOnGuards = true},
		{.id = "h07", .name = "The mirror", .tip = "Upstairs is the same as downstairs. Learn the way where nobody is watching.", .drawing = kMirrorDrawing, .isTipOnGuards = true},
		{.id = "h08", .name = "The heist", .tip = "A bit of everything. The white door is optional: it hides a crystal.", .drawing = kHeistDrawing},
		{.id = "h35", .name = "The hall of mirrors", .tip = "Two wraiths walk here, and only the mirrors and the puddles show them. That one in white is you.", .drawing = kHallDrawing, .exposedFrom = Skill::Calm, .isTipOnGuards = true},
		{.id = "h36", .name = "The cistern", .tip = "The key is in a room with no doors. Dive in through the hatch: the guards won't follow you, but your air runs out.", .drawing = kCisternDrawing},
		{.id = "h37", .name = "The wine cellar", .tip = "The guards go where a bottle breaks. In the dark, keep the light off, step aside and let them walk past.", .drawing = kCellarDrawing, .isTipOnGuards = true},
		{.id = "h39", .name = "The gardens", .tip = "Splash on one side of the pond and go in by the other. The green water takes hearts, and fountains give them back.", .drawing = kGardensDrawing},
		{.id = "h40", .name = "The factory", .tip = "When the lights go out, cross. When a crusher goes up, run. And whoever runs after you never looks up.", .drawing = kFactoryDrawing, .exposedFrom = Skill::Nightmare},
		{.id = "h41", .name = "The mine", .tip = "The river goes round and round: ride it, and count your air. Nobody gets out until everybody is with you.", .drawing = kMineDrawing},
		{.id = "h42", .name = "The prison", .tip = "The cameras take turns to look down each corridor. Wait inside a cell until they look away, and don't leave without the prisoner.", .drawing = kPrisonDrawing, .isTipOnGuards = true},
		{.id = "h43", .name = "The laboratory", .tip = "The gas chokes you, not the guards, but nobody sees through it. Hold your breath to reach the mask, and hide in the clouds.", .drawing = kLaboratoryDrawing},
		{.id = "h44", .name = "The train", .tip = "If somebody walks the corridor, go over the roof. If somebody walks the roof, go in. The engine driver's key is in the dining car.", .drawing = kTrainDrawing},
		{.id = "n22", .name = "The ventilation", .tip = "There is more than air in these ducts. One of the two does not chase you: it waits for you up ahead.", .size = 8, .seed = "n22e", .longCorridors = true, .material = Material::Mixed, .crystals = 4, .guards = 2, .doors = 2, .plainDoors = 4, .secrets = 1, .levers = 1, .hunters = 1, .fogs = 2, .cleverGuards = true, .supplies = 1, .cameras = 2, .gases = 3, .cables = 2, .isTipOnGuards = true},
		{.id = "h45", .name = "The lighthouse", .tip = "The exit is right there, behind the glass, and its key, on the eighth floor. There is a much shorter way down.", .drawing = kLighthouseDrawing},
		{.id = "h46", .name = "The clockwork", .tip = "Nobody is after you here, except the time: every lever opens its door only for a while. Learn the way back before you pull.", .drawing = kClockworkDrawing},
		{.id = "n23", .name = "The reservoir", .tip = "Two people are trapped down here. Before you dive, look which way the water goes.", .size = 7, .seed = "n23p", .gravity = true, .material = Material::Mixed, .crystals = 4, .guards = 2, .lighting = Lighting::Zones, .lifts = 2, .cleverGuards = true, .supplies = 1, .pools = 3, .ponds = 2, .toxicPonds = 1, .fountains = 2, .currents = 2, .survivors = 2},
		{.id = "h47", .name = "The pyramid", .tip = "Nobody has been in here for four thousand years, and yet somebody is waiting for you to take the idol. Learn the way out first.", .drawing = kPyramidDrawing},
		{.id = "h48", .name = "The reactor", .tip = "The exit is the core, behind four windows, and you go in from above. One lever is under the cameras, and the other, in the gas.", .drawing = kReactorDrawing, .exposedFrom = Skill::Nightmare},
		{.id = "h32", .name = "The lair", .tip = "The exit is closed until the colossus falls. Take cover behind the pillars: it throws three in a row.", .drawing = kLairDrawing, .isTipOnGuards = true},
		{.id = "h49", .name = "The castle", .tip = "The gate is closed. Look for an old well among the trees: the way out is at the top of the highest tower.", .drawing = kCastleDrawing},
		{.id = "h50", .name = "The village", .tip = "Every house has two doors. Look through the windows before you go out: three guards walk these streets. The gate opens from the bell tower.", .drawing = kVillageDrawing, .isTipOnGuards = true},
		{.id = "h51", .name = "The cemetery", .tip = "The crypts are joined under the ground, and what lives there is afraid of the light. Not all the graves are asleep.", .drawing = kCemeteryDrawing, .isTipOnGuards = true},
		{.id = "h52", .name = "The ravine", .tip = "The bridge is broken: go down one side of the ravine and up the other. The shooters only see you from the ledge right across; step into a cave.", .drawing = kRavineDrawing, .isTipOnGuards = true},
		{.id = "h53", .name = "The monastery", .tip = "Two guards walk around the cloister, always one across from the other. Walk between them, at their pace, and wait in the cells.", .drawing = kMonasteryDrawing, .isTipOnGuards = true},
		{.id = "h54", .name = "The tournament", .tip = "Every weapon in the ring has a rival: when you take it, a gate opens. The last one is the champion, and nobody leaves until it falls.", .drawing = kTournamentDrawing, .isTipOnGuards = true},
		{.id = "h55", .name = "The harbor", .tip = "The key is on the deck of the wreck, and the only way to it is under the water. To board the galleon, the crane has to be opened first.", .drawing = kHarborDrawing},
		{.id = "h56", .name = "The mill", .tip = "From the top of the mill you can see the whole cornfield: learn the way to the exit before you go down. And mind the millstones.", .drawing = kMillDrawing},
		{.id = "h57", .name = "The ski station", .tip = "An avalanche has cut the village in two. The only way round is over the mountain: up in the chairlift, across the blizzard and down the ice cave.", .drawing = kSkiDrawing},
		{.id = "h58", .name = "The jungle ruins", .tip = "Two explorers are lost, and the temple stays closed without its key. The front of the pyramid is sealed, but the pool goes a long way under it.", .drawing = kRuinsDrawing, .exposedFrom = Skill::Nightmare},
		{.id = "h59", .name = "The bunker", .tip = "The hatch to the exit opens from inside, from the control room. Get in through the ventilation: the guards don't fit in the ducts.", .drawing = kBunkerDrawing},
		{.id = "h60", .name = "The building site", .tip = "The only way to the top is the freight lift. Call it, and look before you step in: falling hurts here.", .drawing = kSiteDrawing},
		{.id = "h61", .name = "The oil rig", .tip = "The rig has no stairs to the sea: dive, and come up through the pool in the middle. The key to the cabins is on top of the derrick.", .drawing = kRigDrawing},
		{.id = "h62", .name = "The subway", .tip = "A train is stopped at each platform: crawl under the first and walk through the second. The gate at the way out needs the key from the office.", .drawing = kSubwayDrawing},
		{.id = "h63", .name = "The amusement park", .tip = "At night the rides run by themselves. In the house of mirrors, trust only the mirrors; and from the top of the big wheel you see it all.", .drawing = kFairDrawing, .exposedFrom = Skill::Calm},
		{.id = "h64", .name = "The power station", .tip = "The turbine hall is flooded and has broken cables: cross right after the shock. Each lever opens the way to the next.", .drawing = kPowerDrawing},
		{.id = "h65", .name = "The burning tower", .tip = "Three people are trapped by the fire, and the helicopter won't leave without them. Never stop on the embers.", .drawing = kFireDrawing},
		{.id = "h66", .name = "The zoo", .tip = "Some cages open by themselves when you take what is in front of them. One key is in the reptile house, and the other, behind the big fish tank.", .drawing = kZooDrawing},
		{.id = "h67", .name = "The silo", .tip = "The launch codes are at the very bottom. Once you take them, there is little time to get out: leave the freight lift waiting for you.", .drawing = kSiloDrawing},
		{.id = "h68", .name = "The volcano", .tip = "Whatever lives in the crater guards the way out. Get the rocket launcher before you go down, and keep the pillars between you and it.", .drawing = kVolcanoDrawing, .isTipOnGuards = true},
		{.id = "h69", .name = "The steelworks", .tip = "Wait for each platform, and don't step off halfway. The targets open the gates: shoot them as you go by.", .drawing = kSteelworksDrawing, .exposedFrom = Skill::Calm},
		{.id = "h70", .name = "The cathedral", .tip = "The key is down in the crypt, across the lake. Then go up the bell tower: the target over the roof opens the other one.", .drawing = kCathedralDrawing},
		{.id = "h71", .name = "The haunted house", .tip = "There is a light in the attic, and no stairs that go up to it. Walk around: the house opens its own walls. And whatever you take, the owners will notice.", .drawing = kHauntedDrawing},
		{.id = "h72", .name = "The city museum", .tip = "The golden idol is upstairs. When you take it, the museum locks itself up: find another way out before you touch it.", .drawing = kCityMuseumDrawing},
		{.id = "h73", .name = "The ocean liner", .tip = "The sea is coming into the hold. Climb, deck by deck: the bridge is at the very top, and its key is in one of the first class cabins.", .drawing = kLinerDrawing, .exposedFrom = Skill::Nightmare},
		{.id = "h74", .name = "The flooded mine", .tip = "The key is at the very bottom, and the mine is full of water. The pumps still work: there is a lever for each one.", .drawing = kFloodedMineDrawing},
		{.id = "h75", .name = "The theater", .tip = "To get to the stage door you have to cross the stage. The key is under it. And they say that only the mirrors see who lives down there.", .drawing = kTheaterDrawing},
		{.id = "h76", .name = "The hospital", .tip = "Nobody has worked here for years, and there is light. The ambulance is at the back, but its door is electric.", .drawing = kHospitalDrawing},
		{.id = "h77", .name = "The space station", .tip = "Nobody answers on the radio. The escape pod is under the hub, but it needs power. Start in the laboratory.", .drawing = kStationDrawing, .exposedFrom = Skill::Calm},
		{.id = "h78", .name = "The fortress", .tip = "The gate only opens inwards. Start with the pump, in the tower on the right, and remember: what is too big does not fit through low places.", .drawing = kFortressDrawing},
		{.id = "h79", .name = "The police station", .tip = "Somebody bent the bars of cell two, from the inside. It walks slowly, but nothing stops it. It does not fit through the ducts.", .drawing = kPoliceDrawing, .exposedFrom = Skill::Calm},
		{.id = "h80", .name = "The hotel", .tip = "Room 207 is ready, but nobody has come out of it. If something heavy walks down the corridor, go through the rooms: they are joined by the service ducts.", .drawing = kHotelDrawing, .exposedFrom = Skill::Calm},
		{.id = "h38", .name = "The screen saver", .tip = "Bricks, one floor and a rat, like on the computers of 1995. Nobody is after you here.", .drawing = kSaverDrawing, .hiddenBehind = "h36"},
	};
	return levels;
}

int levelAfter(int levelIndex, bool byTheSecretExit) {
	const std::vector<Level>& all = campaignLevels();
	const auto find = [&](auto isIt) {
		const auto found = std::find_if(all.begin(), all.end(), isIt);
		return found == all.end() ? -1 : static_cast<int>(found - all.begin());
	};
	if (byTheSecretExit) {
		if (const int hidden = find([&](const Level& level) { return level.isHidden() && level.hiddenBehind == all[levelIndex].id; }); hidden >= 0) {
			return hidden;
		}
	}
	const int last = all[levelIndex].isHidden() ? find([&](const Level& level) { return level.id == all[levelIndex].hiddenBehind; }) : levelIndex;
	const int next = last + 1;
	return next < static_cast<int>(all.size()) && !all[next].isHidden() ? next : -1;
}

std::string numberOf(int levelIndex) {
	return tr("L{}M{:02}", chapterOf(levelIndex) + 1, levelIndex % kMazesPerChapter + 1);
}

} // namespace meshmaze
