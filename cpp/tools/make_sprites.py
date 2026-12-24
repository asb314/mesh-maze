"""Prepara las láminas de assets/sprites a partir de los dibujos de Freedoom (https://freedoom.github.io).

Uso: python make_sprites.py <copia del repositorio de Freedoom> <carpeta de salida>
Necesita Pillow. Solo hace falta para cambiar de criaturas: las láminas ya hechas van en el repositorio.

Cada lámina es una rejilla de celdas iguales. A lo ancho, la criatura vista desde cinco lados: de frente, girada 45°,
de lado (mirando a la izquierda), casi de espaldas y de espaldas; los otros tres lados son los mismos, en espejo. De
arriba abajo, los pasos al andar y, en la última fila, el gesto. Sus pies están en medio del borde de abajo.
"""

import re
import sys
from pathlib import Path

from PIL import Image

# Nombre de la lámina: criatura de Freedoom, fotogramas al andar y fotograma del gesto.
CAST = {
	"serpent": ("troo", "abcd", "e"),
	"worm": ("sarg", "abcd", "f"),
	"brute": ("boss", "abcd", "e"),
	"marine": ("play", "abcd", "e"),
	"walker": ("bspi", "abcdef", "a"),
	"orb": ("skul", "ab", "c"),
	"spider": ("spid", "abcdef", "h"),
}
SIDES = "12345"


def read_anchors(path):
	"""Dónde se apoya cada dibujo: a cuántos píxeles de su izquierda y de su borde de arriba."""
	anchors = {}
	for line in path.read_text(encoding="utf-8").splitlines():
		words = re.match(r"([A-Za-z]{4}[A-Za-z\[\]\\]\d(?:[A-Za-z]\d)?)\s+(-?\d+)\s+(-?\d+)", line)
		if words:
			anchors[words[1].lower()] = (int(words[2]), int(words[3]))
	return anchors


def find_sprite(folder, creature, frame, side):
	"""El dibujo de un fotograma por un lado. Un fichero puede servir para dos: possa2a8 es el 2 y el 8, en espejo."""
	for path in sorted(folder.glob(f"{creature}*.png")):
		name = path.stem.lower()
		if name[4:6] == frame + side:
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


def make_sheet(folder, anchors, creature, walk, gesture):
	rows = [[cut(*find_sprite(folder, creature, frame, side), anchors) for side in SIDES] for frame in walk + gesture]
	images = [cell for row in rows for cell in row]
	half = max(max(-left, left + image.width) for image, left in images) + 1
	height = max(image.height for image, _ in images) + 1
	sheet = Image.new("RGBA", (2 * half * len(SIDES), height * len(rows)))
	for y, row in enumerate(rows):
		for x, (image, left) in enumerate(row):
			sheet.paste(image, ((2 * x + 1) * half + left, (y + 1) * height - image.height))
	return reduce(sheet)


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
	anchors = read_anchors(freedoom / "buildcfg.txt")
	for name, cast in CAST.items():
		sheet = make_sheet(freedoom / "sprites", anchors, *cast)
		sheet.save(output / f"{name}.png", optimize=True)
		print(f"{name}: {sheet.width // len(SIDES)} × {sheet.height // (len(cast[1]) + 1)} por celda")


if __name__ == "__main__":
	main()
