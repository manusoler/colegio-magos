# Torrealba

Juego 3D para Android: un primer año en un colegio de magia. Sin conexión, anuncios, compras ni permisos.

**Versión 1.0.0:** el curso completo.
- 24 misiones: casa, varita, clases, pociones, vuelo, partidos, baile, bosque, exámenes y Copa de las Casas.
- 12 encargos de personajes y 6 retos con medallas en el tablón del patio, fuera de la historia.
- 40 cromos; capas, sombreros, escobas y mascotas que se ganan y se cambian en el armario de la sala común.

## Instalar
Copia `Torrealba.apk` al móvil (Android 6 o posterior), ábrelo y permite instalar desde esa aplicación.
Las versiones siguientes se instalan encima y conservan la partida.

## Jugar
- Pulgar izquierdo: caminar. Pulgar derecho: girar la cámara.
- Flechas: saltar. Botón dorado: hablar, entrar, sentarse o encender. Estrella: luz de la varita.
- Los hechizos se dibujan siguiendo la línea sin levantar el dedo. Fallar no quita nada.

## Desarrollo
| Orden | Para qué |
|---|---|
| `juego/tools/comprobar.sh` | Pruebas del motor, con el curso completo jugado con toques |
| `juego/tools/sanitizar.sh [parte]` | Lo mismo buscando errores de memoria |
| `juego/tools/host.sh capturas && build/host/capturas [-ancha\|-tableta] [nombre...]` | Imágenes en `build/` |
| `juego/tools/host.sh medir && build/host/medir` | Tiempo por imagen, triángulos y llamadas de cada lugar |
| `juego/tools/compilar.sh` | `Torrealba.apk` firmado |
| `juego/tools/validar.sh` | Revisa el APK |

`.firma/` contiene la clave de firma. **Haz una copia y no la publiques:** sin ella no se puede actualizar el juego instalado sin perder la partida.
