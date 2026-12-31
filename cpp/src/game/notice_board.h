#pragma once

#include "base/canvas.h"
#include "core/session.h"
#include "core/talk.h"
#include "game/control_names.h"

#include <string>

namespace meshmaze {

// Lo que le ha hecho daño.
enum class Harm { Guard, Spider, Blast, Fire, Toxic, Gas, Fireball, Nails, Boss, Wraith, Flyer, Zombie, Water, Crusher, Cable, Fall, Clock, Partner }; // Clock: se le ha acabado el tiempo con el ídolo; Partner: le ha dado otra persona

// Los avisos que salen durante la partida: el consejo del nivel, una puerta cerrada, la linterna, un truco...
// Lleva la cuenta de cuánto le queda a cada uno y enseña solo el más urgente.
class NoticeBoard {
public:
	// Al empezar un nivel: quita lo que hubiera y enseña su consejo.
	void start();
	void showCaught(Harm harm); // lo ha mandado al principio
	void showFall(const std::string& text); // o, en un todos contra todos, quién lo ha derribado
	void showHurt(Harm harm);	// le ha quitado corazones
	void showPartner(const std::string& name) { m_partner = name; } // de quién habla Harm::Partner
	void showAmbush();
	void showWall(); // un disparador ha abierto una pared
	void showShutter(); // o la está cerrando
	void showFlood();
	void showDrain();
	void showCrack();			   // ha empujado una pared agrietada
	void showFlashlight(); // acaba de coger la linterna
	void showSecret();	   // ha encontrado una puerta secreta
	void showWeapon(Weapon weapon); // un arma nueva
	void showEmpty();				// ha apretado el gatillo sin munición
	void showLever(int color);		// ha tirado de la palanca que abre la puerta de ese color, o le ha dado a su diana
	void showArmsBack();			// ha vuelto a salir algo que disparar
	void showItem(ItemKind kind);	// ha cogido el ídolo, un poder, una armadura...
	void showLeftItem();			// está encima de algo que ahora no le hace falta
	void showBrokenArmor();
	void showClosedExit();			// ha llegado a la salida sin el ídolo, o con un jefe en pie
	void showScared(); // a una de las personas rescatadas
	void showBystander(bool isKilled); // un vigilante ha visto a una inocente, o la ha matado
	void showCamera(bool isAlarm);	// lo está viendo una cámara, o ya ha dado la alarma
	void showFight();				// dos monstruos se pelean
	void showFallenBoss();
	void showTeleport();			// acaba de aparecer en otro sitio
	void showSpeech(Phrase phrase);	// lo que acaba de decir alguien; sale aparte, encima de los avisos
	void showNews(const std::string& text); // lo que ha hecho el código que ha escrito, o lo que le ha pasado a otra persona
	void update(double seconds, const Session& session);

	// `tip` es el consejo del nivel, ya en el idioma del jugador; vacío, si no tiene.
	void draw(Canvas& canvas, const Session& session, const std::string& tip, const ControlNames& names, float bottom) const;
	// Va aparte, arriba, porque también sale en el mapa.
	void drawNews(Canvas& canvas) const;

private:
	// Segundos que le quedan a cada uno en pantalla.
	double m_tipLeft = 0;
	double m_caughtLeft = 0;
	double m_hurtLeft = 0;
	Harm m_caughtBy = Harm::Guard;
	std::string m_fallText;
	Harm m_hurtBy = Harm::Spider;
	std::string m_partner;
	double m_fireLeft = 0;
	bool m_hasBurned = false; // el suelo que quema, también solo la primera vez
	double m_toxicLeft = 0;
	bool m_hasBeenPoisoned = false; // y el agua tóxica, los estanques y la que llega al techo, igual
	double m_gasLeft = 0;	 // qué hacer con el gas: solo se gasta con él al lado y sin la careta puesta
	double m_dizzyLeft = 0;	 // y que el mareo se pasa: solo se gasta mientras dura, ya fuera
	double m_cleanAir = 0;	 // segundos que lleva con ella donde no lo hay
	double m_unmaskLeft = 0; // y que se la puede quitar: solo se gasta entonces
	double m_pondLeft = 0;
	bool m_hasWaded = false;
	double m_crusherLeft = 0;
	double m_lowLeft = 0;
	double m_platformLeft = 0;
	double m_hoistLeft = 0;
	double m_raftLeft = 0;
	double m_cameraLeft = 0;
	double m_cableLeft = 0;
	double m_spottedLeft = 0;
	double m_alarmLeft = 0;
	double m_flickerLeft = 0;
	bool m_hasFlickered = false; // donde fallan las lámparas
	double m_waterLeft = 0;
	bool m_hasDived = false;
	double m_currentLeft = 0;
	bool m_hasDrifted = false;
	double m_crackLeft = 0;
	double m_ambushLeft = 0;
	double m_wallLeft = 0;
	double m_shutterLeft = 0;
	double m_floodLeft = 0;
	double m_drainLeft = 0;
	double m_flashlightLeft = 0;
	double m_secretLeft = 0;
	double m_weaponLeft = 0;
	Weapon m_weapon = Weapon::Pistol;
	double m_itemLeft = 0;
	ItemKind m_item = ItemKind::Idol;
	double m_leftLeft = 0;
	bool m_hasLeft = false; // también se explica solo la primera vez
	double m_armorLeft = 0;
	double m_closedLeft = 0;
	double m_scaredLeft = 0;
	double m_huntLeft = 0;
	double m_killedLeft = 0;
	double m_hiddenLeft = 0;
	double m_fightLeft = 0;
	bool m_hasFought = false; // se explica solo la primera vez
	double m_bossLeft = 0;
	double m_emptyLeft = 0;
	double m_leverLeft = 0;
	double m_armsLeft = 0;
	int m_leverColor = 0;
	double m_teleportLeft = 0;
	bool m_hasTeleported = false; // solo se explica la primera vez
	double m_darkLeft = 0;	// cómo se enciende la linterna: solo se gasta estando a oscuras
	double m_guideLeft = 0; // qué señala un explorador: solo se gasta mientras lo hace
	double m_barrelLeft = 0; // qué hace un barril: solo se gasta con uno a la vista
	double m_trapLeft = 0;	 // y un lanzaclavos, igual
	double m_broodLeft = 0; // qué hacen las arañas pequeñas: solo se gasta con alguna encima
	double m_speechLeft = 0;
	Phrase m_phrase = Phrase::FriendHere;
	double m_newsLeft = 0;
	std::string m_news;
};

} // namespace meshmaze
