#!/bin/bash
# compila e grava.  Com a tela encaixada: ./gravar.sh
# Sem a tela (primeira vez, ou se o firmware travar): ./gravar.sh --sem-tela
cd "$(dirname "$0")" || exit 1
PIO=~/.platformio/penv/bin; B=.pio/build/cyberdeck
$PIO/pio run 2>&1 | grep -E "error|SUCCESS|FAILED"; [ "${PIPESTATUS[0]}" = 0 ] || exit 1
[ "$1" = "--sem-tela" ] || exec $PIO/python enviar.py $B/firmware.bin
A=$(find ~/.platformio/packages/framework-arduinoespressif32 -name boot_app0.bin | head -1)
~/.platformio/packages/tool-esptool/esptool --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 \
  write-flash 0x0 $B/bootloader.bin 0x8000 $B/partitions.bin 0xe000 "$A" 0x10000 $B/firmware.bin 2>&1 | grep -E "verified|rror|Hard"
exit "${PIPESTATUS[0]}"
