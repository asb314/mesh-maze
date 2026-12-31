"""Prepara las grabaciones de assets/sounds: las voces de las personas, los gritos de los monstruos y el ruido de las cosas.

Uso: python make_sounds.py <carpeta con los ds*.wav de Freedoom> <carpeta con los bfh1_*.ogg> <carpeta con las voces de Piper>
	<carpeta de salida>
Necesita ffmpeg y piper-tts (https://github.com/OHF-Voice/piper1-gpl). Solo hace falta para cambiar una frase o un grito:
las grabaciones ya hechas van en el repositorio.

- Los gritos, los disparos, las puertas y los ascensores son los de Freedoom (https://freedoom.github.io), algunos más graves
  o más agudos.
- El siseo del humo lo hace este mismo guion.
- Lo que se rompe es de «75 CC0 breaking / falling / hit sfx», de rubberduck
  (https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx).
- Las voces no son de nadie que haya grabado estas frases: las dice un programa, Piper, con voces de uso libre. Las frases
  se leen de src/core/talk.cpp y su traducción, de src/core/language.cpp.
"""

import ctypes
import re
import subprocess
import sys
from pathlib import Path

import numpy as np

RATE = 22050
ROOT = Path(__file__).resolve().parent.parent

# Quién habla en cada idioma: la voz de Piper, lo deprisa que va (menos de 1, más deprisa) y a qué velocidad se toca después:
# con más de 1, más aguda. Así, dos personas pueden tener la misma voz sin que se note.
SPEAKERS = {
	("en", "friend"): ("en_US-joe-medium", 1.1, 1),
	("es", "friend"): ("es_ES-davefx-medium", 0.95, 1),
	("en", "explorer"): ("en_US-john-medium", 0.95, 1),
	("es", "explorer"): ("es_MX-ald-medium", 0.95, 1),
	("en", "survivor"): ("en_US-joe-medium", 1.2, 1.22),
	("es", "survivor"): ("es_ES-davefx-medium", 1.1, 1.2),
	("en", "bystander"): ("en_US-john-medium", 0.9, 1.18),
	("es", "bystander"): ("es_MX-ald-medium", 0.9, 1.18),
}
# Fichero de salida: el de Freedoom y a qué velocidad se toca: con más de 1, más agudo y más corto.
CRIES = {
	"serpent_sight": ("dsbgsit1", 1), "serpent_idle": ("dsbgact", 1), "serpent_pain": ("dspopain", 1), "serpent_death": ("dsbgdth1", 1),
	"worm_sight": ("dssgtsit", 1), "worm_idle": ("dsdmact", 1.15), "worm_pain": ("dsdmpain", 1.15), "worm_death": ("dssgtdth", 1),
	"brute_sight": ("dsbrssit", 1), "brute_idle": ("dsdmact", 0.8), "brute_pain": ("dsdmpain", 0.8), "brute_death": ("dsbrsdth", 1),
	"trilobite_sight": ("dscacsit", 1), "trilobite_idle": ("dsdmact", 1), "trilobite_pain": ("dsdmpain", 1), "trilobite_death": ("dscacdth", 1),
	"soldier_sight": ("dsskesit", 1), "soldier_idle": ("dsskeact", 1.3), "soldier_pain": ("dspopain", 0.8), "soldier_death": ("dsskedth", 1),
	"spider_sight": ("dsspisit", 1), "spider_idle": ("dsbspact", 1), "spider_pain": ("dsdmpain", 0.9), "spider_death": ("dsspidth", 1),
	"spiderling_death": ("dsbspdth", 1.7),
	"colossus_sight": ("dscybsit", 1), "colossus_idle": ("dsdmact", 0.6), "colossus_pain": ("dsdmpain", 0.6), "colossus_death": ("dscybdth", 1.1),
	"wraith_sight": ("dskntsit", 0.8), "wraith_idle": ("dsvilact", 1), "wraith_pain": ("dspopain", 0.65), "wraith_death": ("dspedth", 0.9),
	"flyer_sight": ("dspesit", 1), "flyer_idle": ("dsdmact", 1.3), "flyer_pain": ("dspepain", 1), "flyer_death": ("dspedth", 1.25),
	"pursuer_sight": ("dsmansit", 0.75), "pursuer_idle": ("dsdmact", 0.7),
	"guest_sight": ("dsbgsit2", 0.6), "guest_idle": ("dsposact", 0.8), "guest_pain": ("dspopain", 0.75), "guest_death": ("dsbgdth2", 0.7),
	"bellhop_sight": ("dsbgsit1", 0.55), "bellhop_idle": ("dsposact", 0.65), "bellhop_pain": ("dspopain", 0.9), "bellhop_death": ("dsbgdth1", 0.65),
	"cook_sight": ("dsbgsit2", 0.5), "cook_idle": ("dsposact", 0.55), "cook_pain": ("dspopain", 0.6), "cook_death": ("dsbgdth2", 0.6),
	"player_hurt": ("dsplpain", 1), "player_caught": ("dspldeth", 1), "bystander_death": ("dspldeth", 1.18),
}
# Lo mismo con el ruido de las cosas, más lo fuerte que suena cada uno. Un nombre repetido se toca varias veces seguidas.
NOISES = {
	"pistol": ("dspistol", 1, 0.32), "shotgun": ("dsshotgn", 1, 0.4), "shotgun_double": ("dsdshtgn dsdbopn dsdbload dsdbcls", 1, 0.42), "rifle": ("dsshotgn", 0.8, 0.45), "explosion": ("dsbarexp", 1, 0.45),
	"door_open": ("dsbdopn", 1, 0.16), "door_close": ("dsbdcls", 1, 0.16), "gate_open": ("dsdoropn", 1, 0.22),
	"lift_start": ("dspstart", 1, 0.22), "lift_stop": ("dspstop", 1, 0.22), "lever": ("dsswtchn", 1, 0.25),
	"wall_slide": ("dsstnmov dsstnmov dsstnmov dsstnmov", 1, 0.25), "wall_fall": ("bfh1_rock_breaking_02", 0.8, 0.35),
	"wood_break": ("bfh1_wood_breaking_04 bfh1_wood_falling_01", 0.9, 0.3), "vase_break": ("bfh1_breaking_01", 1, 0.28),
	"glass_break": ("bfh1_glass_breaking_06", 1, 0.28),
	"trap_click": ("dstink dstink", 0.8, 0.14), "nails_fly": ("dsskeswg", 0.9, 0.2), "nails_hit": ("dstink dstink dstink", 1.5, 0.16),
	"blow": ("dspunch", 1, 0.3), "crusher_shake": ("dspstart", 0.7, 0.14), "crusher_fall": ("dspstop", 0.6, 0.4),
	"grenade_bounce": ("dsmetal", 1.5, 0.2), "heavy_step": ("dshoof", 0.85, 0.32),
	"axe_swing": ("dsskeswg", 1.25, 0.16), "axe_hit": ("dstink dstink", 0.55, 0.2),
	"plasma": ("dsplasma", 1.15, 0.2), "rocket": ("dsrlaunc", 1, 0.34),
	"fireball_throw": ("dsfirsht", 1.2, 0.2), "fireball_burst": ("dsfirxpl", 1, 0.25), "flame": ("dsflamst", 1, 0.25),
}
LONGEST = 2.4  # segundos; lo que sobra se apaga poco a poco
SHORT = {"plasma": 0.4, "crusher_shake": 0.75}  # y estos, menos: en una ráfaga se pisarían unos a otros, y la prensa ya habría caído


def read_sound(path, speed):
	"""Lee un sonido cualquiera, a RATE muestras por segundo y tocado a esa velocidad."""
	command = ["ffmpeg", "-v", "error", "-i", str(path), "-af", f"aresample=48000,asetrate={round(48000 * speed)},aresample={RATE}", "-ac", "1", "-f", "f32le", "-"]
	return np.frombuffer(subprocess.run(command, check=True, capture_output=True).stdout, np.float32)


def polish(samples, loudness=0.3, longest=LONGEST):
	"""Quita el silencio de los lados, iguala el volumen y suaviza los bordes, para que no chasqueen."""
	samples = samples - np.mean(samples)
	# Con margen: una «s» o una «c» del principio suenan muy flojas, y sin ellas la frase no se entiende.
	loud = np.flatnonzero(np.abs(samples) > 0.01 * np.max(np.abs(samples)))
	samples = samples[max(0, loud[0] - RATE // 25) : loud[-1] + RATE // 50]
	limit = int(longest * RATE)
	fade = RATE // 4 if len(samples) > limit else RATE // 50
	samples = samples[:limit].copy()
	samples[-fade:] *= np.linspace(1, 0, fade)
	samples[:60] *= np.linspace(0, 1, 60)
	# El volumen se mide en el trozo más fuerte, de una décima. Los picos que aun así sobresalen se aplastan.
	window = np.ones(RATE // 10) / (RATE // 10)
	strongest = np.sqrt(np.max(np.convolve(samples**2, window, "same")))
	return 0.9 * np.tanh(samples * (loudness / strongest) / 0.9)


def write_wav(path, samples):
	"""En IMA ADPCM: ocupa la cuarta parte, y SDL lo lee."""
	command = ["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(RATE), "-ac", "1", "-i", "-", "-c:a", "adpcm_ima_wav", "-bitexact", str(path)]
	subprocess.run(command, check=True, input=samples.astype(np.float32).tobytes())


def make_hiss():
	"""El siseo de una bomba de humo: un chasquido y aire a presión, que se va apagando. Siempre igual."""
	seconds = np.arange(int(2.2 * RATE)) / RATE
	noise = np.random.default_rng(3).normal(size=len(seconds))
	air = np.convolve(np.diff(noise, prepend=0), np.ones(3) / 3, "same")  # sin graves
	pop = np.convolve(noise, np.ones(24) / 24, "same") * np.exp(-seconds * 45) * 6
	return air * np.minimum(seconds / 0.04, 1) * np.exp(-seconds * 1.7) + pop


def read_phrases():
	"""Las frases: fichero, texto en inglés y texto en español."""
	talk = (ROOT / "src/core/talk.cpp").read_text(encoding="utf-8")
	language = (ROOT / "src/core/language.cpp").read_text(encoding="utf-8")
	table = talk[talk.index("kPhrases[] = {") : talk.index("static_assert")]
	spanish = dict(re.findall(r'^\t\{"(.*?)", "(.*?)"\},$', language, re.M))
	return [(file, english, spanish[english]) for file, english in re.findall(r'\{"(\w+)", "(.*?)"\}', table)]


def load_piper():
	if sys.platform == "win32":
		# El Python de anaconda trae un msvcp140.dll viejo, con el que onnxruntime se cae: se carga antes el de Windows.
		for name in ("vcruntime140", "vcruntime140_1", "msvcp140"):
			ctypes.WinDLL(f"C:/Windows/System32/{name}.dll")
	import piper_tts

	return piper_tts


def main():
	doom, breaks, voices, output = map(Path, sys.argv[1:5])
	output.mkdir(parents=True, exist_ok=True)
	for name, (source, speed) in CRIES.items():
		write_wav(output / f"{name}.wav", polish(read_sound(doom / f"{source}.wav", speed)))
	for name, (sources, speed, loudness) in NOISES.items():
		files = [doom / f"{source}.wav" if source.startswith("ds") else breaks / f"{source}.ogg" for source in sources.split()]
		write_wav(output / f"{name}.wav", polish(np.concatenate([read_sound(file, speed) for file in files]), loudness, SHORT.get(name, LONGEST)))

	write_wav(output / "smoke_hiss.wav", polish(make_hiss(), 0.16))

	piper = load_piper()
	loaded = {}
	for file, *texts in read_phrases():
		for language, text in zip(("en", "es"), texts):
			voice, pace, pitch = SPEAKERS[language, file.split("_")[0]]
			if voice not in loaded:
				loaded[voice] = piper.PiperVoice.load(str(voices / f"{voice}.onnx"))
			# Sin azar: así, la misma frase sale siempre igual.
			settings = piper.SynthesisConfig(length_scale=pace, noise_scale=0, noise_w_scale=0)
			chunks = [chunk.audio_float_array for chunk in loaded[voice].synthesize(text, settings)]
			samples = np.concatenate(chunks)
			samples = samples if pitch == 1 else np.interp(np.arange(0, len(samples) - 1, pitch), np.arange(len(samples)), samples)
			write_wav(output / f"{language}_{file}.wav", polish(samples))
			print(language, file, text)


main()
