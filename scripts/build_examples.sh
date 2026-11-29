#!/usr/bin/env bash
# Compila todos los ejemplos de DataConversion con PlatformIO.
#
#   ./scripts/build_examples.sh              # todos los ejemplos
#   ./scripts/build_examples.sh BitTo16bitRegister   # solo uno
#
# Los ejemplos que usan ModbusIP_ESP8266 se compilan para ESP32. Los tres que
# no lo usan (NewBitManipulation, BitStatesInRegister y ArrayOverloads) se
# compilan ademas para Arduino Uno, que es la unica placa sin WiFi.

set -u
cd "$(dirname "$0")/.." || exit 1

BOARD_ESP32="esp32doit-devkit-v1"
BOARD_AVR="uno"
MODBUS_DEPS="lib_deps=https://github.com/emelianov/modbus-esp8266.git#4.1.0"

LOG="$(mktemp -t dataconv_ci.XXXXXX)"
trap 'rm -f "$LOG"' EXIT

filtro="${1:-}"
pasan=0
fallan=0
fallidos=()

compilar() {
    local ejemplo="$1"
    local board="$2"
    shift 2
    local extra=("$@")
    local ruta="examples/$ejemplo/$ejemplo.ino"

    printf '  %-40s %-22s ' "$ejemplo" "$board"
    if pio ci --board="$board" --lib=. "${extra[@]}" "$ruta" >"$LOG" 2>&1; then
        echo "OK"
        pasan=$((pasan + 1))
    else
        echo "FALLO"
        fallan=$((fallan + 1))
        fallidos+=("$ejemplo ($board)")
        tail -15 "$LOG" | sed 's/^/      /'
    fi
}

echo "Compilando ejemplos de DataConversion"
echo "-------------------------------------"

for dir in examples/*/; do
    ejemplo=$(basename "$dir")

    if [ -n "$filtro" ] && [ "$ejemplo" != "$filtro" ]; then
        continue
    fi

    if grep -q "ModbusIP_ESP8266.h" "$dir/$ejemplo.ino" 2>/dev/null; then
        compilar "$ejemplo" "$BOARD_ESP32" --project-option="$MODBUS_DEPS"
    else
        compilar "$ejemplo" "$BOARD_ESP32"
        compilar "$ejemplo" "$BOARD_AVR"
    fi
done

echo "-------------------------------------"
echo "OK: $pasan | Fallos: $fallan"
if [ "$fallan" -ne 0 ]; then
    printf '  %s\n' "${fallidos[@]}"
    exit 1
fi
