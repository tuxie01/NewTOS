# m68k objects of the tested build plus noowner.c (-Wl,--wrap=mt_wind_get); OLD.ACC with panel.c of cd016df11
C=/opt/cross-mint/bin/m68k-atari-mint-; O=wt/sdk/cpanel/build/m68k
${C}gcc -m68000 -Os -c noowner/noowner.c -o noowner/noowner.o
${C}gcc -m68000 -s $(find $O -name '*.o') noowner/noowner.o -Wl,--wrap=mt_wind_get -lgem -o noowner/NEW.ACC
${C}gcc -m68000 -Os -Wall -Iwt/sdk/cpanel/core -c base/sdk/cpanel/core/panel.c -o noowner/panel-old.o
${C}gcc -m68000 -s $(find $O -name '*.o' ! -name panel.o) noowner/panel-old.o noowner/noowner.o -Wl,--wrap=mt_wind_get -lgem -o noowner/OLD.ACC
