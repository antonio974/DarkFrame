/* Host test: cc ... test_main.c dfprobe.c + libjpeg-turbo sources; ./a.out in.jpg out.jpg */
#include <stdio.h>
#include "dfprobe.h"
int main(int argc, char **argv)
{
    char out[512];
    int t;
    if (argc < 3) { fprintf(stderr, "usage: %s in.jpg out.jpg\n", argv[0]); return 2; }
    dfp_info(out, sizeof out); puts(out);
    for (t = 0; t <= 3; t++) { dfp_test(t, argv[1], argv[2], out, sizeof out); puts(out); }
    dfp_parallel(argv[1], 4, out, sizeof out); puts(out);
    return 0;
}
