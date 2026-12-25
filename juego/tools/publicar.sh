#!/usr/bin/env bash
# Publica el APK desde CI: prueba, compila, valida y lo deja en las versiones de la forja.
#
#   juego/tools/publicar.sh v1.0.1    publica la etiqueta v1.0.1
#   juego/tools/publicar.sh ultima    renueva la versión «ultima» con el código de main
#   juego/tools/publicar.sh ensayo    hace todo con una clave desechable y no publica
#
# Variables al publicar:
#   TORREALBA_FIRMA_P12, TORREALBA_FIRMA_CLAVE  clave (torrealba.p12 en base64 y su contraseña)
#   FORJA_API, FORJA_TOKEN                      API de Forgejo (…/api/v1) y token de escritura
#   GITHUB_REPOSITORY                           «usuario/repositorio» en la forja
#   ESPEJO_GITHUB_REPO, ESPEJO_GITHUB_TOKEN     opcionales: repite las versiones en GitHub
set -euo pipefail
source "$(dirname "$0")/env.sh"
etiqueta="${1:?Indica la etiqueta (vX.Y.Z) o «ultima» o «ensayo»}"
if [[ "$etiqueta" == ultima && -z "${TORREALBA_FIRMA_P12:-}" ]]; then
    echo "::warning::Falta el secreto TORREALBA_FIRMA_P12: se prueba y compila, pero no se publica el APK."
    etiqueta=ensayo
fi
version="$(python3 - <<'PY'
import xml.etree.ElementTree as ET
print(ET.parse('juego/android/AndroidManifest.xml').getroot().get('{http://schemas.android.com/apk/res/android}versionName'))
PY
)"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
export TORREALBA_FIRMA="$tmp/firma"
(umask 077; mkdir -p "$TORREALBA_FIRMA")
if [[ "$etiqueta" == ensayo ]]; then
    # El ensayo deja en la raíz un APK firmado con otra clave: solo en CI o en un clon limpio.
    [[ ! -e .firma ]] || { echo "El ensayo no se hace en la carpeta de trabajo (existe .firma)." >&2; exit 1; }
    echo "Ensayo de la versión $version: clave desechable, no se publica nada."
else
    if [[ "$etiqueta" != ultima && "$etiqueta" != "v$version" ]]; then
        echo "La etiqueta $etiqueta no coincide con la versión $version del manifiesto." >&2
        exit 1
    fi
    for nombre in TORREALBA_FIRMA_P12 TORREALBA_FIRMA_CLAVE FORJA_API FORJA_TOKEN GITHUB_REPOSITORY; do
        [[ -n "${!nombre:-}" ]] || { echo "Falta $nombre" >&2; exit 1; }
    done
    # Sin la clave de siempre no se publica: un APK con otra firma no actualiza las instalaciones.
    (umask 077
     printf '%s' "$TORREALBA_FIRMA_P12" | base64 -d > "$TORREALBA_FIRMA/torrealba.p12"
     printf '%s\n' "$TORREALBA_FIRMA_CLAVE" > "$TORREALBA_FIRMA/clave")
fi
unset TORREALBA_FIRMA_P12 TORREALBA_FIRMA_CLAVE

juego/tools/comprobar.sh
juego/tools/compilar.sh
juego/tools/validar.sh > "$tmp/validar.txt" || { cat "$tmp/validar.txt"; exit 1; }
tail -6 "$tmp/validar.txt"
rm -rf "$TORREALBA_FIRMA"

huella="$(grep -i 'certificate SHA-256 digest' "$tmp/validar.txt" | head -1 | awk '{print $NF}')"
if [[ "$etiqueta" == ensayo ]]; then
    echo "Ensayo correcto. No se ha publicado nada."
    exit 0
fi
if [[ "$huella" != "$(tr -d '[:space:]' < juego/tools/firma.sha256)" ]]; then
    echo "El APK no está firmado con la clave de Torrealba (huella $huella)." >&2
    exit 1
fi

# Lista de cambios: los commits desde la etiqueta anterior (o todos, en la primera versión).
punto="$etiqueta"
if [[ "$etiqueta" == ultima ]]; then punto=HEAD; fi
anterior="$(git describe --tags --abbrev=0 --match 'v*' "$punto^" 2>/dev/null || true)"
if [[ -n "$anterior" ]]; then rango="$anterior..$punto"; else rango="$punto"; fi
git log --reverse --format='%x1e%s%x1f%b' "$rango" > "$tmp/commits.txt"

ETIQUETA="$etiqueta" VERSION="$version" ANTERIOR="$anterior" TMP="$tmp" \
COMMIT="$(git rev-parse "$punto^{commit}")" python3 - <<'PY'
import hashlib, json, os, sys, urllib.error, urllib.request, uuid
from pathlib import Path

etiqueta, version, tmp = os.environ['ETIQUETA'], os.environ['VERSION'], Path(os.environ['TMP'])
apk = Path('Torrealba.apk').read_bytes()

# --- Lista de cambios -------------------------------------------------------
cambios = []
for bloque in (tmp / 'commits.txt').read_text(encoding='utf-8').split('\x1e'):
    asunto = bloque.partition('\x1f')[0].strip()
    if asunto:
        cambios.append('- ' + asunto)
titulo = f'### Cambios desde {os.environ["ANTERIOR"]}\n\n' if os.environ['ANTERIOR'] else ''
partes = [titulo + ('\n'.join(cambios) or 'Sin cambios registrados.')]
partes.append(
    '### Instalación\n\n'
    'Descarga **Torrealba.apk** y ábrelo en el móvil (Android 6.0 o posterior). '
    'Si ya tienes una versión anterior, elige **Actualizar**: la partida se conserva.\n\n'
    f'SHA-256: `{hashlib.sha256(apk).hexdigest()}`')
notas = '\n\n'.join(partes) + '\n'
print(notas)

# --- Publicación ------------------------------------------------------------
def pedir(metodo, url, cabeceras, datos=None, tipo='application/json'):
    cuerpo = json.dumps(datos).encode() if tipo == 'application/json' and datos is not None else datos
    peticion = urllib.request.Request(url, data=cuerpo, method=metodo, headers={
        'User-Agent': 'publicar-ci', 'Accept': 'application/json', **cabeceras,
        **({'Content-Type': tipo} if cuerpo is not None else {})})
    try:
        with urllib.request.urlopen(peticion, timeout=300) as respuesta:
            texto = respuesta.read()
            return respuesta.status, json.loads(texto) if texto else None
    except urllib.error.HTTPError as error:
        if error.code == 404 and metodo in ('GET', 'DELETE'):
            return 404, None
        sys.exit(f'{metodo} {url.split("?")[0]}: HTTP {error.code} {error.read()[:300]!r}')

def publicar(nombre, base, cabeceras, subir):
    """Crea la versión si no existe y le adjunta el APK si no lo tiene (se puede repetir)."""
    if etiqueta == 'ultima':
        # Se rehace entera para que la etiqueta apunte al código de este APK.
        estado, vieja = pedir('GET', f'{base}/releases/tags/ultima', cabeceras)
        if estado != 404:
            pedir('DELETE', f'{base}/releases/{vieja["id"]}', cabeceras)
        pedir('DELETE', f'{base}/tags/ultima', cabeceras)
    estado, version_publicada = pedir('GET', f'{base}/releases/tags/{etiqueta}', cabeceras)
    if estado == 404:
        _, version_publicada = pedir('POST', f'{base}/releases', cabeceras, {
            'tag_name': etiqueta, 'target_commitish': os.environ['COMMIT'],
            'name': f'Torrealba {version}' + (' (último cambio)' if etiqueta == 'ultima' else ''),
            'prerelease': etiqueta == 'ultima', 'body': notas})
    if any(a['name'] == 'Torrealba.apk' for a in version_publicada.get('assets') or []):
        print(f'{nombre}: la versión {etiqueta} ya tenía el APK.')
    else:
        subir(version_publicada)
        print(f'{nombre}: publicada la versión {etiqueta} con el APK.')

def subir_forja(v):
    limite = uuid.uuid4().hex
    cuerpo = (f'--{limite}\r\nContent-Disposition: form-data; name="attachment"; filename="Torrealba.apk"\r\n'
              'Content-Type: application/vnd.android.package-archive\r\n\r\n').encode() + apk + f'\r\n--{limite}--\r\n'.encode()
    pedir('POST', f'{forja}/releases/{v["id"]}/assets?name=Torrealba.apk', cabeceras_forja, cuerpo,
          f'multipart/form-data; boundary={limite}')

forja = f'{os.environ["FORJA_API"].rstrip("/")}/repos/{os.environ["GITHUB_REPOSITORY"]}'
cabeceras_forja = {'Authorization': 'token ' + os.environ['FORJA_TOKEN']}
publicar('Forja', forja, cabeceras_forja, subir_forja)

espejo, token = os.environ.get('ESPEJO_GITHUB_REPO', ''), os.environ.get('ESPEJO_GITHUB_TOKEN', '')
if etiqueta == 'ultima':
    print('GitHub: solo se copian las versiones con etiqueta.')
elif espejo and token:
    cabeceras_gh = {'Authorization': 'Bearer ' + token, 'Accept': 'application/vnd.github+json',
                    'X-GitHub-Api-Version': '2022-11-28'}
    def subir_github(v):
        pedir('POST', f'https://uploads.github.com/repos/{espejo}/releases/{v["id"]}/assets?name=Torrealba.apk',
              cabeceras_gh, apk, 'application/vnd.android.package-archive')
    publicar('GitHub', f'https://api.github.com/repos/{espejo}', cabeceras_gh, subir_github)
else:
    print('GitHub: espejo sin configurar (ESPEJO_GITHUB_REPO y ESPEJO_GITHUB_TOKEN); se omite.')
PY
