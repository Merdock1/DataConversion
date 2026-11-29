#!/usr/bin/env bash
# Prueba de integracion: esclavo Modbus TCP en Python + maestro en C++ que usa
# DataConversion. Verifica las tramas reales, no solo la logica.
#
#   ./scripts/sim/run_sim.sh [puerto]

set -u
cd "$(dirname "$0")/../.." || exit 1

PORT="${1:-15020}"
BIN="$(mktemp -t rmw_master.XXXXXX)"
LOG="$(mktemp -t dataconv_slave.XXXXXX)"

echo "Compilando el maestro..."
if ! g++ -std=gnu++17 -Wall -Wextra -I src src/DataConversion.cpp scripts/sim/rmw_master.cpp -o "$BIN"; then
    rm -f "$BIN"
    exit 1
fi

echo "Arrancando el esclavo en el puerto $PORT..."
python3 scripts/sim/modbus_slave.py "$PORT" >"$LOG" 2>&1 &
SLAVE=$!
trap 'kill "$SLAVE" 2>/dev/null; rm -f "$BIN" "$LOG"' EXIT

for _ in $(seq 1 50); do
    if (exec 3<>"/dev/tcp/127.0.0.1/$PORT") 2>/dev/null; then exec 3<&- 3>&-; break; fi
    sleep 0.1
done

echo
"$BIN" 127.0.0.1 "$PORT"
RC=$?

echo
echo "Tramas que recibio el esclavo:"
grep -v "escuchando" "$LOG" | sed 's/^/  /' | head -20

exit $RC
