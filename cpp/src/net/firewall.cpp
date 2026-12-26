#include "net/firewall.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <netfw.h>

#include <memory>
#include <string>
#endif

namespace meshmaze {

#ifdef _WIN32

namespace {

constexpr long kAnyProtocol = 256;

struct Releaser {
	void operator()(IUnknown* object) const { object->Release(); }
};
template <typename Interface>
using Held = std::unique_ptr<Interface, Releaser>;

// Windows habla con sus servicios por COM: hay que encenderlo en cada hilo.
struct ComLibrary {
	ComLibrary() : isMine(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {}
	~ComLibrary() {
		if (isMine) {
			CoUninitialize();
		}
	}
	ComLibrary(const ComLibrary&) = delete;
	ComLibrary& operator=(const ComLibrary&) = delete;

	bool isMine;
};

std::wstring pathOfProgram() {
	std::wstring path(32768, L'\0');
	path.resize(GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size())));
	return path;
}

// ¿Es de entrada, está en uso, vale para UDP y habla de este programa?
bool isAbout(INetFwRule& rule, const std::wstring& program) {
	NET_FW_RULE_DIRECTION direction = NET_FW_RULE_DIR_OUT;
	VARIANT_BOOL isEnabled = VARIANT_FALSE;
	long protocol = 0;
	rule.get_Direction(&direction);
	rule.get_Enabled(&isEnabled);
	rule.get_Protocol(&protocol);
	if (direction != NET_FW_RULE_DIR_IN || isEnabled == VARIANT_FALSE || (protocol != NET_FW_IP_PROTOCOL_UDP && protocol != kAnyProtocol)) {
		return false;
	}
	BSTR name = nullptr;
	if (FAILED(rule.get_ApplicationName(&name)) || !name) {
		return false;
	}
	wchar_t whole[1024] = {}; // puede venir como «%ProgramFiles%\...»
	const DWORD size = ExpandEnvironmentStringsW(name, whole, static_cast<DWORD>(std::size(whole)));
	SysFreeString(name);
	return size > 0 && size <= std::size(whole) && _wcsicmp(whole, program.c_str()) == 0;
}

// En qué clases de red deja entrar a este programa, y en cuáles no.
struct Rules {
	long allowing = 0;
	long blocking = 0;
};

Rules readRules(INetFwPolicy2& policy) {
	Rules found;
	INetFwRules* list = nullptr;
	if (FAILED(policy.get_Rules(&list))) {
		return found;
	}
	const Held<INetFwRules> rules(list);
	IUnknown* start = nullptr;
	if (FAILED(rules->get__NewEnum(&start))) {
		return found;
	}
	const Held<IUnknown> starting(start);
	IEnumVARIANT* next = nullptr;
	if (FAILED(starting->QueryInterface(__uuidof(IEnumVARIANT), reinterpret_cast<void**>(&next)))) {
		return found;
	}
	const Held<IEnumVARIANT> each(next);
	const std::wstring program = pathOfProgram();
	VARIANT item;
	VariantInit(&item);
	while (each->Next(1, &item, nullptr) == S_OK) {
		INetFwRule* one = nullptr;
		if (item.vt == VT_DISPATCH && SUCCEEDED(item.pdispVal->QueryInterface(__uuidof(INetFwRule), reinterpret_cast<void**>(&one)))) {
			const Held<INetFwRule> rule(one);
			if (isAbout(*rule, program)) {
				long profiles = 0;
				NET_FW_ACTION action = NET_FW_ACTION_BLOCK;
				rule->get_Profiles(&profiles);
				rule->get_Action(&action);
				(action == NET_FW_ACTION_ALLOW ? found.allowing : found.blocking) |= profiles;
			}
		}
		VariantClear(&item);
	}
	return found;
}

} // namespace

FirewallReport checkFirewall() {
	const ComLibrary library;
	INetFwPolicy2* found = nullptr;
	if (FAILED(CoCreateInstance(__uuidof(NetFwPolicy2), nullptr, CLSCTX_INPROC_SERVER, __uuidof(INetFwPolicy2), reinterpret_cast<void**>(&found)))) {
		return {};
	}
	const Held<INetFwPolicy2> policy(found);
	long networks = 0; // de qué clases son las redes a las que está conectado
	if (FAILED(policy->get_CurrentProfileTypes(&networks))) {
		return {};
	}
	FirewallReport report;
	report.isPublic = (networks & NET_FW_PROFILE2_PUBLIC) != 0;
	const Rules rules = readRules(*policy);
	report.state = FirewallReport::State::Open;
	for (const NET_FW_PROFILE_TYPE2 network : {NET_FW_PROFILE2_DOMAIN, NET_FW_PROFILE2_PRIVATE, NET_FW_PROFILE2_PUBLIC}) {
		VARIANT_BOOL isOn = VARIANT_TRUE;
		VARIANT_BOOL isShut = VARIANT_FALSE; // no deja entrar a nadie, diga lo que diga cada permiso
		if (!(networks & network) || FAILED(policy->get_FirewallEnabled(network, &isOn)) || isOn == VARIANT_FALSE) {
			continue;
		}
		policy->get_BlockAllInboundTraffic(network, &isShut);
		if (isShut != VARIANT_FALSE || (rules.blocking & network) || (rules.allowing != 0 && !(rules.allowing & network))) {
			report.state = FirewallReport::State::Blocked; // con dos redes, manda la peor
			break;
		}
		if (rules.allowing == 0) {
			report.state = FirewallReport::State::Unasked;
		}
	}
	return report;
}

#else

FirewallReport checkFirewall() {
	return {};
}

#endif

} // namespace meshmaze
