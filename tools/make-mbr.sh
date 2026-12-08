#!/bin/sh
# make-mbr.sh IMG START_LBA TIPO_HEX
# Escribe una entrada MBR en los bytes 446..461: partición de tipo TIPO que
# empieza en START_LBA y ocupa hasta el final de la imagen. Solo sh, printf y dd.
set -eu
IMG=$1; START=$2; TYPE=$((0x$3))
TOTAL=$(( $(wc -c < "$IMG" | tr -d ' ') / 512 ))
COUNT=$(( TOTAL - START ))
[ "$COUNT" -gt 0 ] || { echo "make-mbr: la partición no cabe" >&2; exit 1; }
# un byte: printf emite el valor octal como byte crudo (incluido 0x00)
b() { printf "\\$(printf %03o "$1")"; }
le32() { b $(( $1 & 255 )); b $(( ($1 >> 8) & 255 )); b $(( ($1 >> 16) & 255 )); b $(( ($1 >> 24) & 255 )); }
TMP=$(mktemp)
{
    printf '\000\376\377\377'
    b "$TYPE"
    printf '\376\377\377'
    le32 "$START"
    le32 "$COUNT"
} > "$TMP"
[ "$(wc -c < "$TMP" | tr -d ' ')" -eq 16 ] || { echo "make-mbr: entrada de 16 bytes esperada" >&2; rm -f "$TMP"; exit 1; }
dd if="$TMP" of="$IMG" bs=1 seek=446 conv=notrunc status=none
rm -f "$TMP"
sig=$(od -An -tx1 -j510 -N2 "$IMG" | tr -d ' \n')
[ "$sig" = "55aa" ] || { echo "make-mbr: falta la firma 55aa" >&2; exit 1; }
echo "MBR: partición tipo 0x$3 en LBA $START, $COUNT sectores"
