# Normas del proyecto
- Motor propio en C++17 y OpenGL ES 3.0 (`juego/motor`), con una actividad Java mínima. Sin Gradle ni dependencias.
- Procede de Tony Kart e Isla Turbo. Esos proyectos solo se leen: ni sus archivos ni sus claves se tocan.
- X este, Y arriba, Z sur; el frente local es -Z y las piezas de fachada miran a +Z. Unidades en metros.
- `Key` en `juego.h` y las constantes de `Colegio.java` deben coincidir.
- El guardado va por bloques con etiqueta: se añaden bloques nuevos, no se cambia el significado de los viejos.
- Nombres y personajes propios, nada de Harry Potter. Textos cortos, neutros para quien juega y sin castigos.
- El tipo de letra solo tiene los caracteres de `juego/tools/letras.py`.
- Antes de entregar: `comprobar.sh`, `sanitizar.sh`, revisar capturas, `compilar.sh` y `validar.sh`.
- Nunca borrar, sustituir ni subir `.firma/`.

# Pasos
1-5. Hecho: curso completo, encargos, retos y premios (1.0.0); día a día (1.1.0); mascota, habitación, liga y duelos (1.2.0). Pendiente de probar en un móvil real.
- `trama.cpp` es la historia, `encargos.cpp` los encargos y retos, `juegos.cpp` los minijuegos y `vuelo.cpp` la escoba, la barca y los partidos.
- Las actividades se empiezan yendo a su sitio, nunca desde un menú: los carteles y la carta solo marcan el camino (`Game::guideTo`).
- `dia.cpp`: pociones libres, carta diaria, carrito y monedas. El día sale del reloj del móvil; las pruebas lo fijan con `fixedDay`.
- `aficion.cpp`: mascota, habitación, liga y duelos (bloque 11 del guardado).
- `medir` usa un dibujante por software que varía un 20 % entre tandas: comparar versiones siempre intercaladas.
- Sombreadores: nunca indexar listas con una variable. Con `lamp[i]` el emulador de Android se cerraba de forma intermitente.
- Imágenes del README: `guia.sh`. Publicación: `.forgejo/workflows/publicar.yml` y `publicar.sh`. Commit y push al cerrar cada iteración.
