"""Prepara las láminas de assets/sprites a partir de los dibujos de Freedoom (https://freedoom.github.io).

Uso: python make_sprites.py <copia del repositorio de Freedoom> <carpeta de salida>
Necesita Pillow. Solo hace falta para cambiar de criaturas o de armas: las láminas ya hechas van en el repositorio.

Cada lámina es una rejilla de celdas iguales.
- Las de las criaturas: a lo ancho, vistas desde cinco lados: de frente, giradas 45°, de lado (mirando a la izquierda),
  casi de espaldas y de espaldas; los otros tres lados son los mismos, en espejo. De arriba abajo, los pasos al andar, el
  gesto y, en las que se pueden herir, el dolor. Sus pies están en medio del borde de abajo.
- Las demás son una sola fila: cómo cae una criatura, lo que hay por el suelo, las chispas o un arma en la mano.
"""

import colorsys
import math
import random
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw

# Nombre de la lámina: criatura de Freedoom y sus fotogramas: al andar, del gesto y del dolor.
CAST = {
	"monster_serpent": ("troo", "abcd" "e" "h"),
	"monster_worm": ("sarg", "abcd" "f" "h"),
	"monster_brute": ("boss", "abcd" "e" "h"),
	"monster_trilobite": ("head", "a" "d" "e"),
	"monster_soldier": ("skel", "abcdef" "h" "l"),
	"character_explorer": ("play", "abcd" "e" "g"),
	"character_robot": ("bspi", "abcdef" "a"),
	"character_critter": ("skul", "ab" "c"),
	"monster_spider": ("spid", "abcdef" "h" "i"),
	"character_friend": ("sswv", "abcd" "f" "g"),  # en vez del dolor, el disparo
	"monster_colossus": ("cybr", "abcd" "f" "g"),
	"monster_wraith": ("vile", "abcdef" "g" "q"),
	"monster_flyer": ("pain", "abcd" "f" "g"),
	"monster_pursuer": ("bos2", "abcd" "e"),  # de negro (CLOTHES), y sin dolor: nada le hace daño
	"monster_guest": ("poss", "abcd" "a" "g"),  # los tres zombis de un hotel, también con otra ropa: un huésped en pijama...
	"monster_bellhop": ("sswv", "abcd" "h" "h"),  # ... un botones...
	"monster_cook": ("sswv", "abcd" "h" "h"),  # ... y un cocinero
	"shot_rocket": ("misl", "a"),
	"character_survivor": ("play", "abcd" "i"),  # con otra ropa (CLOTHES); el gesto es de miedo, encogido
	"character_bystander": ("play", "abcd" "i"),  # e igual, vestido de calle
}
STANDING = 56  # lo que mide de alto quien está de pie
SIDES = "12345"
# Cómo caen las que pueden morir: los fotogramas y lo más ancho que puede ser uno, para que quepa en el pasillo.
DEATHS = {
	"monster_serpent_death": ("troo", "ijklm", 80),
	"monster_worm_death": ("sarg", "ijklmn", 80),
	"monster_brute_death": ("boss", "ijklmno", 78),
	"monster_trilobite_death": ("head", "ghijkl", 80),
	"monster_soldier_death": ("skel", "mnopq", 80),
	"monster_spider_death": ("spid", "jklmnopqr", 235),
	"monster_colossus_death": ("cybr", "hijklmnop", 112),
	"monster_wraith_death": ("vile", "rstuvwxyz", 86),
	"monster_flyer_death": ("pain", "hijklm", 91),
	"monster_guest_death": ("poss", "hijkl", 80),
	"monster_bellhop_death": ("sswv", "ijklm", 80),
	"monster_cook_death": ("sswv", "ijklm", 80),
	"monster_guest_burst": ("poss", "mnopqrstu", 80),  # rematados: así se sabe que no se levantan más
	"monster_bellhop_burst": ("sswv", "nopqrstuv", 80),
	"monster_cook_burst": ("sswv", "nopqrstuv", 80),
	"character_explorer_death": ("play", "hijklmn", 80),
	"character_bystander_death": ("play", "ijklmn", 80),
	"character_explorer_burst": ("play", "opqrstuvw", 80),  # con un cohete, un barril o una prensa
}
# Dibujos sueltos: lo que se coge, en el orden de ItemKind (core/weapon.h) y sin lo que se dibuja aparte; los de una chispa y los de la sangre; un
# barril, con sus luces encendidas y apagadas, y cómo explota; y una bola de fuego, volando y al reventar.
THINGS = {
	"items": ["pista0", "shota0", "ammoa0", "pinsa0", "pvisa0", "pmapa0", "media0", "heart", "arm1a0", "suita0", "pinva0", "axe", "plasa0", "launa0", "bottles", "mask", "pistols", "knife", "sgn2a0", "rifle", "grenades", "smoke_bombs"],
	"impacts": ["puffa0", "puffb0", "puffc0", "puffd0", "bludc0", "bludb0", "bluda0"],
	"barrel": ["bar1a0", "bar1b0", "bexpc0", "mislb0", "mislc0", "misld0"],
	"shot_fireball": ["bal1a0", "bal1b0", "bal1c0", "bal1d0", "bal1e0"],
	"shot_plasma": ["plssa0", "plssb0", "plsea0", "plseb0", "plsec0", "plsed0", "plsee0"],
}
# Cinco cosas no son de Freedoom. Un corazón, del rojo más oscuro al blanco del brillo...
HEART = """
...22222.....22222...
..2333332...2333332..
.234444332.233333322.
23455544332333333321.
234555543333333333221
234555433333333333221
234444333333333333221
233443333333333332221
.2333333333333333221.
.2233333333333332221.
..22333333333332221..
...223333333332221...
....2233333332221....
.....22333332221.....
......223332221......
.......2232221.......
........22221........
.........221.........
..........1..........
"""
HEART_COLORS = {"1": (74, 6, 10), "2": (132, 10, 16), "3": (204, 22, 28), "4": (246, 74, 70), "5": (255, 196, 188)}
# ...un hacha: cada pieza, su color y sus esquinas. La mano la coge por el (0, 0); el filo queda arriba, a la izquierda.
AXE = [
	((58, 36, 20), [(-5, 34), (5, 34), (4, -98), (-4, -98)]),  # el mango
	((116, 74, 40), [(-3, 33), (2, 33), (2, -97), (-3, -97)]),
	((160, 108, 62), [(-2, 32), (-1, 32), (-1, -96), (-2, -96)]),
	((34, 37, 44), [(-7, -94), (-22, -98), (-44, -112), (-52, -98), (-54, -80), (-50, -62), (-41, -49), (-22, -64), (-7, -68), (13, -69), (16, -72), (16, -90), (13, -93)]),
	((92, 98, 110), [(-7, -92), (-22, -96), (-42, -109), (-49, -97), (-51, -80), (-47, -64), (-40, -52), (-22, -66), (-7, -70), (12, -71), (14, -74), (14, -88), (12, -91)]),
	((134, 141, 154), [(-7, -92), (-22, -96), (-42, -109), (-46, -97), (-47, -84), (-22, -84), (12, -84), (14, -88), (12, -91)]),
	((206, 214, 226), [(-42, -109), (-49, -97), (-51, -80), (-47, -64), (-40, -52), (-43, -64), (-46, -80), (-45, -97)]),  # el filo
	((58, 63, 73), [(-9, -93), (7, -93), (7, -69), (-9, -69)]),  # donde entra el mango
	((112, 119, 131), [(-7, -92), (5, -92), (5, -89), (-7, -89)]),
]
# ...un puñal, dibujado igual que el hacha...
KNIFE = [
	((26, 20, 18), [(-6, 20), (6, 20), (6, -12), (-6, -12)]),  # el mango, con sus vueltas de cuero
	((78, 50, 34), [(-4, 18), (4, 18), (4, -12), (-4, -12)]),
	*[((46, 30, 22), [(-4, y), (4, y - 3), (4, y), (-4, y + 3)]) for y in (12, 4, -4)],
	((40, 42, 48), [(-15, -10), (15, -10), (15, -17), (-15, -17)]),  # la guarda
	((150, 132, 84), [(-13, -11), (13, -11), (13, -16), (-13, -16)]),
	((206, 188, 128), [(-13, -14), (13, -14), (13, -16), (-13, -16)]),
	((34, 37, 44), [(-8, -17), (8, -17), (8, -64), (2, -88), (0, -92), (-8, -66)]),  # la hoja
	((128, 136, 150), [(-6, -17), (6, -17), (6, -64), (1, -86), (-6, -65)]),
	((178, 186, 200), [(-6, -17), (0, -17), (0, -84), (-6, -65)]),
	((230, 236, 244), [(-6, -17), (-4, -17), (-4, -69), (-1, -82), (-6, -65)]),  # el filo
]
KNIFE_MIDDLE = -34  # lo que queda su centro por encima de la mano: al volar, gira alrededor de él
KNIFE_TURNS = range(0, 360, 45)
KNIFE_CANVAS = 48
# ...y una botella, alrededor de su centro.
BOTTLE = [
	((10, 44, 24), [(-3, -16), (3, -16), (3, -8), (7, -3), (7, 15), (5, 16), (-5, 16), (-7, 15), (-7, -3), (-3, -8)]),
	((26, 108, 56), [(-2, -15), (2, -15), (2, -7), (6, -2), (6, 14), (-6, 14), (-6, -2), (-2, -7)]),
	((46, 156, 84), [(-1, -12), (1, -12), (1, -7), (4, -2), (4, 13), (-4, 13), (-4, -2), (-1, -7)]),
	((168, 236, 188), [(-4, -1), (-3, -2), (-3, 12), (-4, 12)]),  # el brillo
	((216, 200, 158), [(-6, 2), (6, 2), (6, 9), (-6, 9)]),  # la etiqueta
	((150, 50, 44), [(-3, 5), (3, 5), (3, 6), (-3, 6)]),
	((118, 82, 48), [(-2, -18), (2, -18), (2, -14), (-2, -14)]),  # el corcho
]


def round_shape(x, y, half_width, half_height):
	"""Las esquinas de un óvalo."""
	return [(x + half_width * math.cos(math.radians(turn)), y + half_height * math.sin(math.radians(turn))) for turn in range(0, 360, 15)]


# ...y una careta antigás, también alrededor de su centro.
MASK = [
	((44, 42, 34), [(-23, -11), (23, -11), (23, -7), (-23, -7)]),  # las correas
	((44, 42, 34), [(-21, 2), (21, 2), (19, 6), (-19, 6)]),
	((24, 28, 18), [(-9, -20), (9, -20), (16, -13), (17, -2), (13, 9), (7, 14), (-7, 14), (-13, 9), (-17, -2), (-16, -13)]),  # la goma
	((74, 84, 50), [(-8, -18), (8, -18), (14, -12), (15, -2), (11, 8), (6, 12), (-6, 12), (-11, 8), (-15, -2), (-14, -12)]),
	((104, 116, 72), [(-7, -17), (6, -17), (11, -13), (0, -14), (-12, -9), (-13, -12)]),  # la luz de arriba
	*[
		part
		for x in (-7, 7)
		for part in (
			((30, 32, 30), round_shape(x, -4, 7, 7)),  # el aro y el cristal, con su brillo
			((156, 160, 150), round_shape(x, -4, 6.2, 6.2)),
			((18, 30, 34), round_shape(x, -4, 4.8, 4.8)),
			((58, 96, 104), round_shape(x, -3, 3.6, 3)),
			((196, 226, 228), round_shape(x - 2, -6.2, 1.4, 1.2)),
		)
	],
	((22, 24, 22), round_shape(0, 12, 8.6, 8.2)),  # el filtro, con sus rejillas
	((126, 130, 118), round_shape(0, 12, 7.6, 7.2)),
	((82, 86, 78), round_shape(0, 13, 6.2, 5.6)),
	*[((26, 28, 26), [(-4.4, y), (4.4, y), (4.4, y + 1.3), (-4.4, y + 1.3)]) for y in (9.6, 12.4, 15.2)],
]


def ring_shape(x, y, outer, inner):
	"""Un aro: el borde de fuera y, al revés, el de dentro."""
	return round_shape(x, y, outer, outer) + round_shape(x, y, outer, outer)[:1] + round_shape(x, y, inner, inner)[:1] + round_shape(x, y, inner, inner)[::-1]


# ...una granada: la bola con sus surcos, el cuello, la palanca y la anilla.
GRENADE = [
	((20, 28, 14), round_shape(0, 3, 10, 12)),
	((58, 78, 38), round_shape(0, 3, 9, 11)),
	((86, 110, 56), round_shape(-1.5, 1.5, 6.6, 8.6)),
	((128, 154, 86), round_shape(-3.5, -2, 2.4, 3)),
	*[((32, 44, 22), [(-half, y), (half, y), (half, y + 1.4), (-half, y + 1.4)]) for y, half in ((-2.5, 8), (3, 9), (8.5, 7.6))],
	*[((32, 44, 22), [(x, -7), (x + 1.4, -7), (x + 1.4, 13), (x, 13)]) for x in (-4.2, 2.8)],
	((34, 36, 40), [(-5, -14), (5, -14), (5, -7), (-5, -7)]),  # el cuello
	((132, 136, 142), [(-4, -13), (4, -13), (4, -8), (-4, -8)]),
	((34, 36, 40), [(2, -16), (9, -15), (13, -2), (10, 0), (6, -11), (2, -12)]),  # la palanca
	((168, 172, 178), [(3, -15), (8, -14), (12, -2), (10, -1), (6.5, -12), (3, -13)]),
	((196, 168, 74), ring_shape(-8, -14, 4.4, 2.6)),
]
# ...y una bomba de humo, que es un bote.
SMOKE_BOMB = [
	((26, 30, 38), [(-8, -12), (8, -12), (8, 14), (-8, 14)]),
	((112, 122, 136), [(-7, -11), (7, -11), (7, 13), (-7, 13)]),
	((164, 174, 188), [(-5, -11), (-1, -11), (-1, 13), (-5, 13)]),
	((76, 84, 96), [(4, -11), (7, -11), (7, 13), (4, 13)]),
	((236, 238, 242), [(-7, -3), (7, -3), (7, 5), (-7, 5)]),  # la franja
	((180, 186, 196), [(4, -3), (7, -3), (7, 5), (4, 5)]),
	((26, 30, 38), [(-5, -17), (5, -17), (5, -11), (-5, -11)]),
	((132, 136, 142), [(-4, -16), (4, -16), (4, -12), (-4, -12)]),
	((26, 30, 38), [(2, -18), (9, -17), (13, -3), (10, -2), (6, -14), (2, -15)]),
	((168, 172, 178), [(3, -17), (8, -16), (12, -4), (10, -3), (6.5, -14), (3, -15)]),
	((196, 168, 74), ring_shape(-8, -16, 4.4, 2.6)),
]
LOB_TURNS = range(0, 360, 45)
LOB_CANVAS = 30
BOTTLE_TURNS = (0, 90, 180, 270)  # al volar da vueltas
BOTTLE_BURSTS = 4  # y al romperse, salta en trozos
BOTTLE_CANVAS = 48
# Lo más ancho que puede ser uno: una explosión tiene que caber en el pasillo.
WIDEST_THING = 80
# El arma en la mano. Cada fotograma puede llevar otro encima: el fogonazo.
HELD = {
	"weapon_pistol": ["pisga0", "pisgb0+pisfa0", "pisgd0", "pisgc0", "pisgb0"],
	"weapon_shotgun": ["shtga0", "shtga0+shtfa0", "shtga0+shtfb0", "shtgb0", "shtgc0", "shtgd0"],
	"weapon_plasma": ["plsga0", "plsfa0", "plsfb0", "plsgb0"],
	"weapon_launcher": ["misga0", "misgb0+misfa0", "misgb0+misfb0", "misgb0+misfc0", "misgb0+misfd0"],
	"weapon_shotgun_double": ["sht2a0", "sht2a0+sht2i0", "sht2a0+sht2j0", "sht2b0", "sht2c0", "sht2d0", "sht2e0", "sht2f0", "sht2g0", "sht2h0"],
}
PISTOLS_APART = 52  # con dos pistolas, a cuánto del centro va cada una
# El rifle de precisión es la escopeta, pintada de verde y con una mira telescópica encima, que no es de Freedoom. Con cada dibujo, dónde
# acaba la mira por delante y por detrás, sus dos radios, y si se ve redonda o de lado.
SCOPES = {
	"shtga0": ((160, 121), (160, 138), 5.5, 11, 1),
	"shtgb0": ((128, 90), (117, 136), 7, 8.5, 0.5),
	"shtgc0": ((82, 54), (71, 108), 7.5, 9, 0.5),
	"shtgd0": ((64, 78), (64, 130), 7.5, 9, 0.5),
}
# El hacha, en cada fotograma: dónde está la mano, cuánto se inclina, en grados, y qué puño la coge.
SWINGS = [
	((232, 158), -6, "fist"),
	((214, 142), -40, "arm"),
	((178, 146), -78, "arm"),
	((150, 172), -112, "arm"),
	((236, 196), -14, "fist"),
]
# Y el puñal: la guardia y la puñalada, de abajo a la derecha hacia el medio.
STABS = [
	((226, 152), -24, "fist"),
	((206, 138), -34, "arm"),
	((182, 116), -30, "arm"),
	((220, 164), -28, "fist"),
]
# En la pantalla de DOOM, de 320 de ancho, las armas van en medio y las tapa por debajo la barra de estado.
SCREEN_MIDDLE = 160
SCREEN_BOTTOM = 168


def read_anchors(path):
	"""Dónde se apoya cada dibujo: a cuántos píxeles de su izquierda y de su borde de arriba."""
	anchors = {}
	for line in path.read_text(encoding="utf-8").splitlines():
		words = re.match(r"([A-Za-z][A-Za-z0-9]{3}[A-Za-z\[\]\\]\d(?:[A-Za-z]\d)?)\s+(-?\d+)\s+(-?\d+)", line)
		if words:
			anchors[words[1].lower()] = (int(words[2]), int(words[3]))
	return anchors


def find_sprite(folder, creature, frame, side):
	"""El dibujo de un fotograma por un lado. Un fichero puede servir para dos: possa2a8 es el 2 y el 8, en espejo. Y si solo
	hay uno para todos los lados, el 0, vale para cualquiera."""
	for path in sorted(folder.glob(f"{creature}*.png")):
		name = path.stem.lower()
		if name[4:6] in (frame + side, frame + "0"):
			return path, False
		if name[6:8] == frame + side:
			return path, True
	raise SystemExit(f"No está {creature} {frame}{side}")


def cut(path, is_mirrored, anchors):
	"""El dibujo sin bordes vacíos, y a cuánto queda su izquierda del punto de apoyo."""
	image = Image.open(path).convert("RGBA")
	left = -anchors.get(path.stem.lower(), (image.width // 2, 0))[0]
	if is_mirrored:
		image = image.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
		left = -left - image.width
	box = image.getchannel("A").point(lambda value: 255 if value > 127 else 0).getbbox()
	return image.crop(box), left + box[0]


def dress_worker(cell):
	"""El mismo dibujo con ropa de trabajo: el verde pasa a naranja y el gris de la cabeza, a un casco amarillo."""
	image, left = cell
	image = image.copy()
	for y in range(image.height):
		for x in range(image.width):
			red, green, blue, alpha = image.getpixel((x, y))
			hue, strength, light = colorsys.rgb_to_hsv(red / 255, green / 255, blue / 255)
			if alpha < 128:
				continue
			if 0.2 < hue < 0.5 and strength > 0.25:
				hue, strength, light = 0.065, 0.9, min(1, 1.55 * light)
			elif strength < 0.2 and y < 0.17 * STANDING:
				hue, strength, light = 0.135, 0.85, min(1, 1.35 * light)
			else:
				continue
			image.putpixel((x, y), (*(round(255 * part) for part in colorsys.hsv_to_rgb(hue, strength, light)), alpha))
	return image, left


def dress_plain(cell):
	"""El mismo dibujo de alguien de la calle: sin casco, sin antena ni arma, con camisa blanca y pantalón azul."""
	image, left = cell
	image = image.copy()
	is_lying = image.height < 26
	head, waist, shoe = 0.23 * image.height, 0.56 * image.height, image.height - 5
	parts = {}  # de cada punto, su tono, su fuerza y su luz
	for y in range(image.height):
		for x in range(image.width):
			red, green, blue, alpha = image.getpixel((x, y))
			if alpha > 127:
				parts[x, y] = colorsys.rgb_to_hsv(red / 255, green / 255, blue / 255)
	# El arma asoma por los lados: una fila de puntos oscuros antes de llegar a la mano. Y lo que quede suelto, tampoco.
	for y in range(round(0.35 * image.height), round(0.55 * image.height)) if image.height > 45 else ():
		for step in (1, -1):
			row = [x for x in range(image.width)[::step] if (x, y) in parts]
			dark = next((count for count, x in enumerate(row) if parts[x, y][1] > 0.25 or parts[x, y][2] > 0.45), 0)
			for x in row[:dark] if 3 < dark < 0.45 * len(row) else ():  # si es media fila, es el cinturón
				del parts[x, y]
	largest = []
	left_over = set(parts)
	while left_over:
		piece = [left_over.pop()]
		for x, y in piece:
			beside = {(x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)} & left_over
			left_over -= beside
			piece += beside
		largest = max(largest, piece, key=len)
	parts = {place: parts[place] for place in largest}
	top = [x for x, y in parts if y < 0.07 * image.height and parts[x, y][1] < 0.25]
	for y in range(image.height):
		for x in range(image.width):
			if (x, y) not in parts:
				image.putpixel((x, y), (0, 0, 0, 0))
				continue
			hue, strength, light = parts[x, y]
			is_green, is_gray, is_visor = 0.2 < hue < 0.5 and strength > 0.25, strength < 0.25, 0.55 < hue < 0.75 and strength > 0.5
			is_head = not is_lying and y < head and min(top) - 1 <= x <= max(top) + 1
			if is_green and light > 0.45 and (y < 5 or not is_lying and y < head):
				image.putpixel((x, y), (0, 0, 0, 0))  # la antena
				continue
			if is_visor:
				hue, strength, light = 0.065, 0.45, min(1, 0.45 + 0.6 * light)  # la cara
			elif not is_green and not is_gray:
				continue
			elif is_head:
				hue, strength, light = 0.07, 0.62, 0.72 * light
			elif is_lying and is_green or not is_lying and waist <= y < shoe:
				hue, strength, light = 0.6, 0.5, min(1, (1.1 if is_green else 0.75) * light)
			elif not is_lying and y >= shoe:
				hue, strength, light = 0.07, 0.6, 0.6 * light
			else:
				hue, strength, light = 0.11, 0.12, min(1, (1.75 if is_green else 1.45) * light)
			image.putpixel((x, y), (*(round(255 * part) for part in colorsys.hsv_to_rgb(hue, strength, light)), 255))
	return image.crop((0, 0, image.width, image.getchannel("A").getbbox()[3])), left  # si se ha quitado algo de abajo, que no flote


def dress_dark(cell):
	"""El mismo dibujo con la armadura negra, el rojo encendido y lo demás, apagado."""
	image, left = cell
	image = image.copy()
	for y in range(image.height):
		for x in range(image.width):
			red, green, blue, alpha = image.getpixel((x, y))
			if alpha < 128:
				continue
			hue, strength, light = colorsys.rgb_to_hsv(red / 255, green / 255, blue / 255)
			if strength < 0.25:
				dark = 0.62 * light * light
				parts = (0.92 * dark, 0.97 * dark, 1.12 * dark)
			elif hue < 0.05 or hue > 0.93:
				parts = colorsys.hsv_to_rgb(0.01, min(1, 1.1 * strength), min(1, 1.35 * light))
			else:
				parts = colorsys.hsv_to_rgb(0.05, 0.35 * strength, 0.5 * light)
			image.putpixel((x, y), (*(min(255, round(255 * part)) for part in parts), alpha))
	return image, left


def dress_dead(cell, paint):
	"""El mismo dibujo, con cada punto pintado como diga `paint`, que recibe lo que está a un lado y a qué altura, y su tono, su
	fuerza y su luz. Donde no devuelve nada, se queda transparente; y lo que quede suelto al lado de quien está de pie, también."""
	image, left = cell
	image = image.copy()
	is_lying = image.height < 40
	for y in range(image.height):
		for x in range(image.width):
			red, green, blue, alpha = image.getpixel((x, y))
			parts = paint(x + left, y / image.height, is_lying, *colorsys.rgb_to_hsv(red / 255, green / 255, blue / 255)) if alpha > 127 else None
			image.putpixel((x, y), (*(round(255 * min(1, part)) for part in colorsys.hsv_to_rgb(*parts)), 255) if parts else (0, 0, 0, 0))
	box = image.getchannel("A").getbbox()
	return image.crop(box), left + box[0]


def is_blood(hue, strength):
	return (hue < 0.03 or hue > 0.95) and strength > 0.6


def paint_skin(light):
	return 0.24, 0.27, 0.92 * light  # verdosa, de muerto


def dress_guest(cell):
	"""Un huésped: sin casco ni pistola, con el pijama a rayas y los pies descalzos."""

	def paint(side, height, is_lying, hue, strength, light):
		is_gray = strength < 0.25
		if 0.55 < hue < 0.75 and strength > 0.5:  # el visor del casco son los ojos
			return (0.14, 0.9, 0.55 + 0.6 * light) if height < 0.2 and not is_lying else (0.6, 0.3, 0.6 * light)
		if is_blood(hue, strength):
			return hue, strength, 0.8 * light
		if not is_lying and is_gray and light < 0.45 and 0.05 < height < 0.62 and abs(side) > 9:
			return None  # la pistola
		if 0.14 < hue < 0.5 and strength > 0.25 or is_gray and (is_lying or 0.42 < height < 0.93):
			return 0.6, 0.38, (0.72 if side // 2 % 2 else 1) * (0.12 + 0.95 * light)
		if is_gray and height < 0.07:
			return 0.07, 0.5, 0.5 * light  # el pelo
		return paint_skin(0.15 + 0.95 * light if is_gray else light)

	return dress_dead(cell, paint)


def dress_staff(cell, jacket, trousers):
	"""Alguien que trabajaba en el hotel: la chaqueta azul y la gorra pasan a ser de otro color, y los pantalones también."""

	def paint(side, height, is_lying, hue, strength, light):
		is_cap = is_blood(hue, strength) and height < 0.14 and not is_lying
		if 0.55 < hue < 0.72 and strength > 0.35 or is_cap:
			return *jacket[:2], jacket[2] * light
		if is_blood(hue, strength):
			return 0.985, 0.9, 0.8 * light
		if not is_lying and strength < 0.3 and light < 0.35 and 0.55 < height < 0.8 and abs(side) > 9:
			return None  # la pistola
		if 0.09 < hue < 0.16 and strength > 0.6:
			return hue, strength, light  # las hombreras
		if strength < 0.12:
			return (0, 0.55, 0.6 * light) if 0.25 < height < 0.55 else (0.13, 0.3, light)  # la camisa, manchada
		if height > 0.58 and not is_lying:
			return *trousers[:2], trousers[2] * light
		return (0.07, 0.4, 0.7 * light) if light < 0.35 else paint_skin(0.85 * light)

	return dress_dead(cell, paint)


def dress_bellhop(cell):
	return dress_staff(cell, (0.985, 0.85, 0.72), (0.62, 0.2, 0.42))


def dress_cook(cell):
	return dress_staff(cell, (0.12, 0.08, 1), (0.6, 0.12, 0.75))


# Las láminas que llevan otra ropa.
ZOMBIES = {"guest": dress_guest, "bellhop": dress_bellhop, "cook": dress_cook}
CLOTHES = {f"monster_{name}{ending}": dress for name, dress in ZOMBIES.items() for ending in ("", "_death", "_burst")}
CLOTHES |= {"monster_pursuer": dress_dark, "character_survivor": dress_worker, "character_bystander": dress_plain, "character_bystander_death": dress_plain}


def paint_green(image):
	"""El mismo dibujo, con el metal gris pintado de verde oliva. La mano se queda como estaba."""
	image = image.copy()
	for y in range(image.height):
		for x in range(image.width):
			red, green, blue, alpha = image.getpixel((x, y))
			_, strength, light = colorsys.rgb_to_hsv(red / 255, green / 255, blue / 255)
			if alpha > 127 and strength < 0.3:
				image.putpixel((x, y), (*(round(255 * part) for part in colorsys.hsv_to_rgb(0.2, 0.36, 0.92 * light)), alpha))
	return image


def add_scope(image, front, back, front_radius, back_radius, roundness):
	"""Una mira telescópica entre esos dos puntos: el tubo, sus dos abrazaderas, la rueda y, detrás, el cristal por el que se mira."""
	detail = 4
	large = Image.new("RGBA", (image.width * detail, image.height * detail))
	pen = ImageDraw.Draw(large)
	size = math.dist(front, back)
	along = ((back[0] - front[0]) / size, (back[1] - front[1]) / size)
	across = (-along[1], along[0])

	def at(share, side):  # `share` va de 0, delante, a 1, detrás
		return tuple(detail * (front[i] + (back[i] - front[i]) * share + across[i] * side) for i in range(2))

	def radius_at(share):  # más ancha por los dos extremos
		middle = 0.62 * min(front_radius, back_radius)
		if share < 0.3:
			return front_radius if share < 0.2 else front_radius + (middle - front_radius) * (share - 0.2) / 0.1
		return middle if share < 0.7 else middle + (back_radius - middle) * min(1, (share - 0.7) / 0.12)

	def band(start, end, extra, light):
		steps = 10
		for step in range(steps):
			low, high = 2 * step / steps - 1, 2 * (step + 1) / steps - 1
			shade = light * (0.35 + 0.65 * math.cos(1.3 * (low + 0.1 + 0.35)) ** 2)
			shares = [start + (end - start) * part / 12 for part in range(13)]
			corners = [at(share, low * (radius_at(share) + extra)) for share in shares] + [at(share, high * (radius_at(share) + extra)) for share in reversed(shares)]
			pen.polygon(corners, fill=(round(70 * shade), round(74 * shade), round(80 * shade)))

	def disc(share, radius, color, shift=(0, 0)):
		turn = math.atan2(along[1], along[0])
		corners = []
		for part in range(40):
			angle = math.tau * part / 40
			x, y = roundness * radius * math.cos(angle), radius * math.sin(angle)
			corners.append(tuple(detail * (front[i] + (back[i] - front[i]) * share + shift[i]) + detail * value for i, value in enumerate((x * math.cos(turn) - y * math.sin(turn), x * math.sin(turn) + y * math.cos(turn)))))
		pen.polygon(corners, fill=color)

	disc(0, front_radius + 0.8, (12, 13, 15))
	band(0, 1, 0.8, 0.25)  # el borde oscuro
	band(0, 1, 0, 1.5)
	for share in (0.38, 0.62):
		band(share - 0.03, share + 0.03, 0.8, 0.8)
	knob = 0.55 * back_radius
	pen.polygon([at(0.45, radius_at(0.5) - 1), at(0.45, radius_at(0.5) + knob), at(0.55, radius_at(0.5) + knob), at(0.55, radius_at(0.5) - 1)], fill=(44, 46, 50))
	disc(1, back_radius + 0.8, (10, 11, 13))
	disc(1, back_radius, (74, 78, 84))
	disc(1, 0.84 * back_radius, (22, 24, 28))
	disc(1, 0.72 * back_radius, (26, 44, 72))
	disc(1, 0.45 * back_radius, (52, 86, 128), (-0.16 * back_radius, -0.2 * back_radius))
	disc(1, 0.16 * back_radius, (190, 214, 236), (-0.3 * back_radius, -0.34 * back_radius))
	small = large.resize(image.size, Image.Resampling.BOX)
	small.putalpha(small.getchannel("A").point(lambda value: 255 if value > 127 else 0))
	image = image.copy()
	image.alpha_composite(small)
	return image


def cut_thing(folder, name):
	"""Un dibujo suelto, centrado."""
	if name == "axe":
		image = draw_shape(AXE, (160, 160), (28, 90), 78, 0.42)
		image = image.crop(image.getchannel("A").getbbox())
		return image, -(image.width // 2)
	if name == "knife":
		image = draw_shape(KNIFE, (80, 80), (24, 54), 66, 0.42)
		image = image.crop(image.getchannel("A").getbbox())
		return image, -(image.width // 2)
	if name == "pistols":  # una mirando a cada lado
		one = cut_thing(folder, "pista0")[0]
		image = Image.new("RGBA", (one.width + 14, one.height + 9))
		image.alpha_composite(one.transpose(Image.Transpose.FLIP_LEFT_RIGHT), (0, 0))
		image.alpha_composite(one, (14, 9))
		return image, -(image.width // 2)
	if name == "rifle":  # la escopeta del suelo, con el cañón más largo y la mira
		gun = paint_green(cut(folder / "shota0.png", False, {})[0])
		image = Image.new("RGBA", (gun.width + 9, gun.height + 5))
		barrel = gun.crop((gun.width - 11, 0, gun.width - 2, gun.height))
		image.alpha_composite(gun.crop((0, 0, gun.width - 2, gun.height)), (0, 5))
		image.alpha_composite(barrel, (gun.width - 2, 5))
		image.alpha_composite(gun.crop((gun.width - 2, 0, gun.width, gun.height)), (gun.width + 7, 5))
		image = add_scope(image, (28, 3), (9, 3), 2, 2.4, 0.4)
		return image, -(image.width // 2)
	if name == "bottles":  # van de dos en dos
		image = draw_shape(BOTTLE, (64, 64), (26, 30), -6, 0.75)
		image.alpha_composite(draw_shape(BOTTLE, (64, 64), (37, 33), 8, 0.75))
		image = image.crop(image.getchannel("A").getbbox())
		return image, -(image.width // 2)
	if name in ("grenades", "smoke_bombs"):  # también de dos en dos
		shape = GRENADE if name == "grenades" else SMOKE_BOMB
		image = draw_shape(shape, (72, 64), (26, 30), -10, 0.95)
		image.alpha_composite(draw_shape(shape, (72, 64), (45, 34), 12, 0.95))
		image = image.crop(image.getchannel("A").getbbox())
		return image, -(image.width // 2)
	if name == "mask":
		image = draw_shape(MASK, (64, 64), (32, 32), 0, 0.62)
		image = image.crop(image.getchannel("A").getbbox())
		return image, -(image.width // 2)
	if name != "heart":
		return shrink(cut(folder / f"{name}.png", False, {}), WIDEST_THING)
	rows = HEART.split()
	image = Image.new("RGBA", (max(map(len, rows)), len(rows)))
	for y, row in enumerate(rows):
		for x, shade in enumerate(row):
			if shade != ".":
				image.putpixel((x, y), (*HEART_COLORS[shade], 255))
	return image, -(image.width // 2)


def draw_shape(parts, size, middle, angle, scale):
	"""Un dibujo hecho de piezas, como el hacha o la botella, con su (0, 0) en ese punto e inclinada esos grados a la derecha."""
	detail = 4  # se dibuja más grande y se encoge: así los bordes inclinados salen limpios
	image = Image.new("RGBA", (size[0] * detail, size[1] * detail))
	pen = ImageDraw.Draw(image)
	turn = math.radians(angle)
	for color, corners in parts:
		pen.polygon(
			[
				((middle[0] + scale * (x * math.cos(turn) - y * math.sin(turn))) * detail, (middle[1] + scale * (x * math.sin(turn) + y * math.cos(turn))) * detail)
				for x, y in corners
			],
			fill=color,
		)
	small = image.resize(size, Image.Resampling.BOX)
	small.putalpha(small.getchannel("A").point(lambda value: 255 if value > 127 else 0))
	return small


def draw_burst(step):
	"""La botella, rota: sus trozos, cada vez más lejos, más abajo y más pequeños. Son los mismos en todos los pasos."""
	luck = random.Random(7)
	parts = []
	for number in range(16):
		way, speed, spin = luck.uniform(0, 2 * math.pi), luck.uniform(2.5, 6), luck.uniform(0, 2 * math.pi)
		x, y = speed * (step + 0.6) * math.cos(way), speed * (step + 0.6) * math.sin(way) + 0.9 * step * step
		size = luck.uniform(2.5, 4.5) * (1 - 0.17 * step)
		color = BOTTLE[number % 4][0] if number % 5 else BOTTLE[4][0]
		parts.append((color, [(x + size * stretch * math.cos(spin + turn), y + size * stretch * math.sin(spin + turn)) for turn, stretch in ((0, 1.3), (2.2, 0.8), (4.1, 0.9))]))
	return draw_shape(parts, (BOTTLE_CANVAS, BOTTLE_CANVAS), (BOTTLE_CANVAS / 2, BOTTLE_CANVAS / 2), 0, 1)


def cut_swing(folder, shape, hand, angle, grip):
	"""El hacha o el puñal en la mano, tal como sale en la pantalla."""
	screen = draw_shape(shape, (2 * SCREEN_MIDDLE, SCREEN_BOTTOM), hand, angle, 0.9)
	if grip == "fist":  # el derecho, de los dos que hay en el dibujo
		both = Image.open(folder / "pungb0.png").convert("RGBA")
		fist, middle = both.crop((both.width // 2, 0, both.width, both.height)), (44, 24)
		fist = fist.crop(fist.getchannel("A").getbbox())
	else:
		fist, middle = Image.open(folder / "pungc0.png").convert("RGBA"), (30, 28)
	screen.alpha_composite(fist.crop((0, 0, min(fist.width, screen.width - hand[0] + middle[0]), max(1, SCREEN_BOTTOM - hand[1] + middle[1]))), (hand[0] - middle[0], hand[1] - middle[1]))
	box = screen.getchannel("A").getbbox()
	return screen.crop(box), box[0] - SCREEN_MIDDLE


def cut_held(folder, anchors, names, is_rifle=False):
	"""Un arma, con su fogonazo si lo lleva, tal como sale en la pantalla de DOOM."""
	screen = Image.new("RGBA", (2 * SCREEN_MIDDLE, SCREEN_BOTTOM))
	parts = names.split("+")
	for name in parts:
		left, top = anchors[name]
		image = Image.open(folder / f"{name}.png").convert("RGBA")
		image = paint_green(image) if is_rifle and name in SCOPES else image
		screen.alpha_composite(image.crop((0, 0, image.width, min(image.height, SCREEN_BOTTOM + top))), (-left, -top))
	screen = add_scope(screen, *SCOPES[parts[0]]) if is_rifle else screen
	box = screen.getchannel("A").getbbox()
	return screen.crop(box), box[0] - SCREEN_MIDDLE


def join_pistols(folder, anchors):
	"""Las dos en alto y, después, cómo dispara la derecha y cómo dispara la izquierda, que es la misma en espejo."""
	shots = [cut_held(folder, anchors, name) for name in HELD["weapon_pistol"]]
	rest = shots[0]

	def join(right, left):
		tall = max(right[0].height, left[0].height)
		image = Image.new("RGBA", (2 * SCREEN_MIDDLE, tall))
		mirrored = left[0].transpose(Image.Transpose.FLIP_LEFT_RIGHT)
		image.alpha_composite(right[0], (SCREEN_MIDDLE + PISTOLS_APART + right[1], tall - right[0].height))
		image.alpha_composite(mirrored, (SCREEN_MIDDLE - PISTOLS_APART - left[1] - mirrored.width, tall - mirrored.height))
		box = image.getchannel("A").getbbox()
		return image.crop(box), box[0] - SCREEN_MIDDLE

	return [join(rest, rest)] + [join(shot, rest) for shot in shots[1:]] + [join(rest, shot) for shot in shots[1:]]


def shrink(cell, widest):
	image, left = cell
	if image.width <= widest:
		return cell
	scale = widest / image.width
	return image.resize((widest, round(image.height * scale)), Image.Resampling.NEAREST), round(left * scale)


def make_sheet(rows):
	images = [cell for row in rows for cell in row]
	columns = len(rows[0])
	half = max(max(-left, left + image.width) for image, left in images) + 1
	height = max(image.height for image, _ in images) + 1
	sheet = Image.new("RGBA", (2 * half * columns, height * len(rows)))
	for y, row in enumerate(rows):
		for x, (image, left) in enumerate(row):
			sheet.paste(image, ((2 * x + 1) * half + left, (y + 1) * height - image.height))
	return reduce(sheet), columns


def reduce(sheet):
	"""El mismo dibujo con una paleta de 256 colores, como en DOOM: ocupa la mitad. El 0 es el transparente."""
	colors = sheet.convert("RGB").quantize(255, dither=Image.Dither.NONE)
	small = Image.new("P", sheet.size, 0)
	small.putpalette([0, 0, 0] + colors.getpalette()[: 3 * 255])
	small.paste(colors.point(lambda index: min(index + 1, 255)), mask=sheet.getchannel("A").point(lambda value: 255 if value > 127 else 0))
	small.info["transparency"] = 0
	return small


def main():
	freedoom, output = map(Path, sys.argv[1:3])
	folder = freedoom / "sprites"
	anchors = read_anchors(freedoom / "buildcfg.txt")
	sheets = {}
	for name, (creature, frames) in CAST.items():
		sheets[name] = [[cut(*find_sprite(folder, creature, frame, side), anchors) for side in SIDES] for frame in frames]
	for name, (creature, frames, widest) in DEATHS.items():
		sheets[name] = [[shrink(cut(*find_sprite(folder, creature, frame, "0"), anchors), widest) for frame in frames]]
	for name, dress in CLOTHES.items():
		sheets[name] = [[dress(cell) for cell in row] for row in sheets[name]]
	for name, files in THINGS.items():
		sheets[name] = [[cut_thing(folder, file) for file in files]]
	for name, files in HELD.items():
		sheets[name] = [[cut_held(folder, anchors, file) for file in files]]
	sheets["weapon_axe"] = [[cut_swing(folder, AXE, *swing) for swing in SWINGS]]
	sheets["weapon_knife"] = [[cut_swing(folder, KNIFE, *stab) for stab in STABS]]
	sheets["weapon_pistols"] = [join_pistols(folder, anchors)]
	sheets["weapon_rifle"] = [[cut_held(folder, anchors, names, True) for names in HELD["weapon_shotgun"]]]
	center = [(color, [(x, y - KNIFE_MIDDLE) for x, y in corners]) for color, corners in KNIFE]
	sheets["shot_knife"] = [[(draw_shape(center, (KNIFE_CANVAS, KNIFE_CANVAS), (KNIFE_CANVAS / 2, KNIFE_CANVAS / 2), turn, 0.4), -KNIFE_CANVAS // 2) for turn in KNIFE_TURNS]]
	middle = BOTTLE_CANVAS // 2
	flying = [draw_shape(BOTTLE, (BOTTLE_CANVAS, BOTTLE_CANVAS), (middle, middle), turn, 0.95) for turn in BOTTLE_TURNS]
	sheets["shot_bottle"] = [[(image, -middle) for image in flying + [draw_burst(step) for step in range(BOTTLE_BURSTS)]]]
	for name, shape in (("shot_grenade", GRENADE), ("shot_smoke", SMOKE_BOMB)):
		sheets[name] = [[(draw_shape(shape, (LOB_CANVAS, LOB_CANVAS), (LOB_CANVAS / 2, LOB_CANVAS / 2), turn, 0.72), -LOB_CANVAS // 2) for turn in LOB_TURNS]]
	for name, rows in sheets.items():
		sheet, columns = make_sheet(rows)
		sheet.save(output / f"{name}.png", optimize=True)
		print(f"{name}: {columns} × {len(rows)} celdas de {sheet.width // columns} × {sheet.height // len(rows)}")


if __name__ == "__main__":
	main()
