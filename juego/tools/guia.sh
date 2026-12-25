#!/usr/bin/env bash
# Regenera las imágenes del README en juego/guia. Necesita Python con Pillow.
set -euo pipefail
cd -P "$(dirname "$0")/../.."
juego/tools/host.sh capturas
juego/tools/host.sh avance
build/host/capturas
build/host/avance
python3 - <<'PY'
from pathlib import Path
from PIL import Image
out = Path('juego/guia'); out.mkdir(exist_ok=True)
names = '''portada casas hechizo pocion2 aros partido2 invierno baile pasadizo criaturas coro arbol
sala0 sala1 sala2 sala3 tablon encargos armario chistes llegada album caldero efecto0 carta carrito2 truco cuarto1 marcador duelo'''.split()
for n in names:
    Image.open(f'build/capturas/{n}.png').convert('RGB').resize((960, 540), Image.LANCZOS).save(out/f'{n}.jpg', quality=86, optimize=True, progressive=True)
frames = [Image.open(p).convert('RGB').resize((720, 405), Image.LANCZOS) for p in sorted(Path('build/avance').glob('*.png'))]
frames[0].save(out/'avance.webp', save_all=True, append_images=frames[1:], duration=67, loop=0, quality=58, method=4)
PY
du -sh juego/guia
