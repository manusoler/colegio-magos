#!/usr/bin/env bash
# Pruebas del motor en Linux, cada parte en su proceso y todas a la vez.
set -euo pipefail
cd -P "$(dirname "$0")/../.."
juego/tools/host.sh prueba
tasks=()
# Cada casa juega el curso entero en su proceso.
for part in mundo guardado "curso 0" "curso 1" "curso 2" "curso 3" derrotas extras diario aficion azar pantallas sonido; do
    build/host/prueba $part &
    tasks+=("$!")
done
failed=0
for t in "${tasks[@]}"; do wait "$t" || failed=1; done
exit $failed
