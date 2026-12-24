#include "app/notice_board.h"

#include "app/hud.h"
#include "core/language.h"
#include "core/lock.h"

#include <algorithm>

namespace meshmaze {

namespace {

constexpr double kTipSeconds = 7;
constexpr double kCaughtSeconds = 3;
constexpr double kCodeSeconds = 2.5;
constexpr float kTop = 556;
constexpr float kCodeTop = 84;

// Un aviso se va apagando en su último segundo.
float fade(double left) {
	return static_cast<float>(std::min(1.0, left));
}

} // namespace

void NoticeBoard::start() {
	*this = {};
	m_tipLeft = kTipSeconds;
	m_darkLeft = kTipSeconds;
	m_guideLeft = kTipSeconds;
}

void NoticeBoard::showCaught() {
	m_caughtLeft = kCaughtSeconds;
}

void NoticeBoard::showFlashlight() {
	m_flashlightLeft = kTipSeconds;
}

void NoticeBoard::showCode(const std::string& text) {
	m_code = text;
	m_codeLeft = kCodeSeconds;
}

void NoticeBoard::update(double seconds, const Session& session) {
	if (m_tipLeft <= 0 && session.needsFlashlight()) {
		m_darkLeft -= seconds;
	}
	if (m_tipLeft <= 0 && session.isGuided()) {
		m_guideLeft -= seconds;
	}
	m_tipLeft -= seconds;
	m_caughtLeft -= seconds;
	m_flashlightLeft -= seconds;
	m_codeLeft -= seconds;
}

void NoticeBoard::draw(Canvas& canvas, const Session& session, const std::string& tip, const Gamepad& gamepad, bool useGamepad) const {
	const auto show = [&](const std::string& text, double left) {
		drawNotice(canvas, nameControls(text, gamepad, useGamepad), kTop, fade(left));
	};
	// Del más urgente al menos.
	if (m_caughtLeft > 0) {
		// La pantalla se tiñe de rojo, se aclara en menos de un segundo y queda el aviso.
		const auto flash = static_cast<float>(std::max(0.0, m_caughtLeft - kCaughtSeconds + 0.8) * 0.6);
		canvas.fillRect({0, 0, canvas.width(), Canvas::kHeight}, {0.8f, 0.05f, 0.03f, flash});
		show(tr("You've been caught! Back to the start, with your crystals"), m_caughtLeft);
	} else if (const int lock = session.blockingLock(); lock >= 0) {
		show(tr("Locked: find the {} key", nameLock(session.locks()[lock].color)), 1);
	} else if (m_flashlightLeft > 0) {
		show(tr("You have the flashlight · {light}: turn it on and off"), m_flashlightLeft);
	} else if (m_tipLeft > 0 && !tip.empty()) {
		show(tip, m_tipLeft);
	} else if (m_darkLeft > 0 && session.needsFlashlight()) {
		show(tr("It is dark here · {light}: flashlight"), m_darkLeft);
	} else if (m_guideLeft > 0 && session.isGuided()) {
		show(tr("The explorer points to where you have to go next"), m_guideLeft);
	}
}

void NoticeBoard::drawCode(Canvas& canvas) const {
	if (m_codeLeft > 0) {
		drawNotice(canvas, m_code, kCodeTop, fade(m_codeLeft));
	}
}

} // namespace meshmaze
