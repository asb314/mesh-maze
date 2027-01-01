"""Hace fotos del juego y del editor, sin ventana a la vista y sin jugar.

Uso: python take_photos.py
	Renueva las del README, en docs/photos. La lista está aquí abajo.
Uso: python take_photos.py <laberinto.txt> <columna,planta,fila,giro[,inclinación]> <foto>
	Una foto desde esa celda, contando desde 1, como en el fichero. El giro, en grados hacia la derecha, es desde adonde se mira al
	empezar ahí: el primero de este, sur, oeste y norte que esté abierto.
Necesita Pillow, y los programas de build/release. No toca el progreso ni los niveles de nadie: usa una carpeta de datos aparte.
"""

import re
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build/release"
LEVELS = BUILD / "levels/campaign"
PHOTOS = ROOT / "docs/photos"
SIZE = (1280, 720)

# Nombre, laberinto, desde dónde y con qué vista.
GAME = (
	("mesh", "L01M05-four-floors", "1,2,1,30", "mesh"),
	("castle", "L08M01-the-castle", "12,2,11,-120", "doom"),
	("hotel", "hotel-of-the-dead-01-late-arrival", "7,1,9,-90", "doom"),
	("swimming-pool", "hotel-of-the-dead-05-the-health-club", "10,1,6,-140", "doom"),
	("garage", "hotel-of-the-dead-06-valet-parking", "1,1,6,-20", "doom"),
)
# El editor, con ese laberinto abierto, después de esas órdenes (src/base/script.h).
EDITOR = (("editor", "L08M01-the-castle", "key PageUp\nkey PageUp\nkey Tab\nwait 0.4"),)


def start_at(text, column, floor, row):
	"""El mismo laberinto, empezando en esa celda y sin el consejo del principio, que taparía la foto."""
	lines = text.split("\n")
	floors = [i + 1 for i, line in enumerate(lines) if re.fullmatch(r"floor \d+", line)]
	for first in floors:
		for i in range(first + 1, len(lines), 2): # una línea de celdas y una de paredes
			if not lines[i].startswith(("|", "=", ":", "?", "&", " ")):
				break
			# La S va en el hueco de una celda; en el de una pared sería otra cosa.
			lines[i] = "".join(" " if letter == "S" and at % 4 in (1, 2) else letter for at, letter in enumerate(lines[i]))
	place, at = floors[floor - 1] + 2 * row - 1, 4 * column - 3
	lines[place] = lines[place][:at] + "S" + lines[place][at + 1:]
	return "\n".join(line for line in lines if not line.startswith("tip:"))


def run(program, arguments, script, view, photo):
	"""Abre un programa, hace lo que dice el guion y guarda lo que se ve al final."""
	with tempfile.TemporaryDirectory() as folder:
		folder = Path(folder)
		shot = folder / "shot.bmp"
		(folder / "script.txt").write_text(f"size {SIZE[0]} {SIZE[1]}\nwait 0.3\n{script}\nshot {shot.as_posix()}\nclose\n", encoding="utf-8")
		(folder / "progress.txt").write_text(f"player Ana\nlanguage 0\nsetting 1\nview {('mesh', 'solid', 'doom').index(view)}\n", encoding="utf-8")
		for i, argument in enumerate(arguments):
			if isinstance(argument, str) and "\n" in argument: # el texto de un laberinto
				(folder / "level.txt").write_text(argument, encoding="utf-8", newline="\n")
				arguments[i] = folder / "level.txt"
		done = subprocess.run([BUILD / program, *arguments, "--script", folder / "script.txt", "--data", folder / "progress.txt"], capture_output=True, text=True, timeout=60)
		if not shot.exists():
			sys.exit(f"{photo}: {done.stdout}{done.stderr}")
		photo.parent.mkdir(parents=True, exist_ok=True)
		Image.open(shot).convert("RGB").save(photo, quality=88)
		print(photo)


def take(level, place, view, photo):
	column, floor, row, turn, *tilt = (int(part) for part in place.split(","))
	text = start_at(level.read_text(encoding="utf-8"), column, floor, row)
	run("mesh_maze.exe", ["--local", "--test", text], f"turn {turn} {tilt[0] if tilt else 0}\nwait 0.2", view, photo)


if len(sys.argv) == 4:
	take(Path(sys.argv[1]), sys.argv[2], "doom", Path(sys.argv[3]))
elif len(sys.argv) == 1:
	for name, level, place, view in GAME:
		take(LEVELS / f"{level}.txt", place, view, PHOTOS / f"{name}.jpg")
	for name, level, script in EDITOR:
		run("mesh_maze_editor.exe", [LEVELS / f"{level}.txt"], script, "doom", PHOTOS / f"{name}.jpg")
else:
	sys.exit(__doc__)
