#!/bin/sh
# Gera pulo_selvagem.iso a partir do PULO.ELF (rode depois de compilar).
set -e
[ -f PULO.ELF ] || { echo "Compile primeiro (make) para gerar PULO.ELF"; exit 1; }
rm -rf iso_root && mkdir iso_root
cp PULO.ELF iso_root/SLUS_999.99
printf 'BOOT2 = cdrom0:\\SLUS_999.99;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n' > iso_root/SYSTEM.CNF
if command -v mkisofs >/dev/null; then MK=mkisofs; elif command -v genisoimage >/dev/null; then MK=genisoimage; else MK=""; fi
if [ -n "$MK" ]; then $MK -o pulo_selvagem.iso -V PULO_SELVAGEM -iso-level 1 -sysid PLAYSTATION iso_root
else xorriso -as mkisofs -o pulo_selvagem.iso -V PULO_SELVAGEM -iso-level 1 iso_root; fi
echo "Pronto: pulo_selvagem.iso"
