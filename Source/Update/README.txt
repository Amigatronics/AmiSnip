AmiSnipUpdate - the updater started by "Check for updates..." in AmiSnipPrefs.

Written in C. The network, LHA and text helpers (net.inc, arc.c, util.c,
ssl.h, core.h) come from DemoScout, also by Amigatronics.

Build (Linux): m68k-amiga-elf-gcc and elf2hunk from
BartmanAbyss/vscode-amiga-debug (bin/linux), plus the AmiSSL 6.2 SDK:
  B=<.../bin/linux> SDK=<.../AmiSSL/Developer/include> V=1.4 bash build.sh
