set -e
B=${B:?set B to the bin/linux folder of vscode-amiga-debug}; SDK=${SDK:?set SDK to the AmiSSL Developer/include folder}; export PATH=$PATH:$B/opt/bin
V=${V:-1.4}; DT=${DT:-27.12.2026}
F="-Wa,--register-prefix-optional -funsigned-char -m68000 -Os -nostdlib -ffreestanding -fomit-frame-pointer -fno-builtin -fno-tree-loop-distribute-patterns -w -fpermissive -idirafter stub -idirafter $SDK -DUPD_VERSION=\"$V\" -DUPD_DATE=\"$DT\""
m68k-amiga-elf-as -mcpu=68000 --register-prefix-optional start.s -o start.o
O=; for n in main util arc libdiv; do m68k-amiga-elf-gcc $F -c $n.c -o $n.o; O="$O $n.o"; done
m68k-amiga-elf-gcc $F -Wl,--emit-relocs,-Ttext=0 start.o $O -o upd.elf
$B/elf2hunk upd.elf AmiSnipUpdate >/dev/null; ls -l AmiSnipUpdate
