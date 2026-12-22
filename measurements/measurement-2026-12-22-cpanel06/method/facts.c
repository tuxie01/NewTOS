/* What the machine reports, asked independently of the panel: written to C:\FACTS.TXT. */
#include <gem.h>
#include <mint/osbind.h>
#include <stdio.h>
int main(void)
{
    short in[11], out[57], h, i, u, w, hh, col, planes;
    unsigned short v = Sversion();
    FILE *f;
    appl_init();
    for (i = 0; i < 10; i++) in[i] = 1;
    in[10] = 2;
    h = graf_handle(&u, &u, &u, &u);
    v_opnvwk(in, &h, out);
    w = out[0] + 1; hh = out[1] + 1; col = out[13];
    vq_extnd(h, 1, out); planes = out[4];
    v_clsvwk(h);
    f = fopen("C:\\FACTS.TXT", "w");
    fprintf(f, "AES 0x%04x\nSversion 0x%04x\nMxalloc(-1,0) %ld\nMxalloc(-1,1) %ld\nphystop %ld\n"
               "vdi %d x %d planes %d colours %d\n",
            (unsigned)_AESversion, v, (long)Mxalloc(-1L, 0), (long)Mxalloc(-1L, 1),
            (long)0, w, hh, planes, col);
    fclose(f);
    appl_exit();
    return 0;
}
