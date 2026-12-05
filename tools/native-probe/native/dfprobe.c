/*
 * DarkFrame native probe: can a native library run on the a7R, and how fast is libjpeg-turbo there?
 * Plain C99 + pthreads, no Android headers (the JNI glue is in dfprobe_jni.c), so it also builds on a PC/Mac
 * for testing (test_main.c).
 *
 * Each test returns one line of text for the log.
 *   decode_scaled : decode at 1/8 (the halation pre-pass)
 *   decode_full   : full-size decode, rows thrown away
 *   recode_full   : full-size decode -> encode (quality 95, 4:2:0 as the camera), EXIF/XMP markers copied
 *   recode_noise  : same, plus a cheap per-pixel noise on every row (cost of touching every pixel)
 *   parallel      : N threads each decoding the same file at 1/2 scale at once (does it scale over the cores?)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include "jpeglib.h"
#include "dfprobe.h"

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

typedef struct { struct jpeg_error_mgr pub; jmp_buf jump; char msg[JMSG_LENGTH_MAX]; } err_t;

static void on_error(j_common_ptr c)
{
    err_t *e = (err_t *)c->err;
    (*c->err->format_message)(c, e->msg);
    longjmp(e->jump, 1);
}
static void on_message(j_common_ptr c) { (void)c; }

static volatile int g_cancel = 0;
static volatile int g_progress = 0;   /* 0..1000 */
void dfp_cancel(void) { g_cancel = 1; }
int dfp_progress(void) { return g_progress; }

static unsigned int hash(unsigned int x, unsigned int y)
{
    unsigned int h = x * 0x8da6b343u ^ y * 0xd8163841u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h;
}

/* Decode in_path at scale 1/denom; if out_path, encode the rows to it (noise: add a small noise first).
 * Fills w, h, and the times of the stages. Returns 0 or -1 (msg set). */
static int run(const char *in_path, const char *out_path, int denom, int noise,
               int *w, int *h, double *t_total, char *msg, size_t msglen)
{
    struct jpeg_decompress_struct d;
    struct jpeg_compress_struct c;
    err_t de, ce;
    FILE *in = NULL, *out = NULL;
    JSAMPARRAY rows = NULL;
    double t0 = now();
    int encoding = 0, ok = -1;
    char tmp[1024];

    memset(&d, 0, sizeof d);
    memset(&c, 0, sizeof c);
    tmp[0] = 0;
    in = fopen(in_path, "rb");
    if (!in) { snprintf(msg, msglen, "cannot open %s", in_path); return -1; }

    d.err = jpeg_std_error(&de.pub);
    de.pub.error_exit = on_error; de.pub.output_message = on_message;
    if (setjmp(de.jump)) {
        snprintf(msg, msglen, "decode: %s", de.msg);
        goto done;
    }
    jpeg_create_decompress(&d);
    jpeg_stdio_src(&d, in);
    if (out_path) {
        int m;
        jpeg_save_markers(&d, JPEG_COM, 0xFFFF);
        for (m = 0; m < 16; m++) jpeg_save_markers(&d, JPEG_APP0 + m, 0xFFFF);
    }
    jpeg_read_header(&d, TRUE);
    d.scale_num = 1; d.scale_denom = denom;
    d.dct_method = JDCT_ISLOW;
    d.out_color_space = JCS_RGB;
    jpeg_start_decompress(&d);
    *w = (int)d.output_width; *h = (int)d.output_height;
    rows = (*d.mem->alloc_sarray)((j_common_ptr)&d, JPOOL_IMAGE, d.output_width * 3, d.rec_outbuf_height);

    if (out_path) {
        snprintf(tmp, sizeof tmp, "%s.TMP", out_path);
        out = fopen(tmp, "wb");
        if (!out) { snprintf(msg, msglen, "cannot write %s", tmp); goto done; }
        c.err = jpeg_std_error(&ce.pub);
        ce.pub.error_exit = on_error; ce.pub.output_message = on_message;
        if (setjmp(ce.jump)) {
            snprintf(msg, msglen, "encode: %s", ce.msg);
            goto done;
        }
        jpeg_create_compress(&c);
        encoding = 1;
        jpeg_stdio_dest(&c, out);
        c.image_width = d.output_width; c.image_height = d.output_height;
        c.input_components = 3; c.in_color_space = JCS_RGB;
        jpeg_set_defaults(&c);
        jpeg_set_quality(&c, 95, TRUE);
        c.dct_method = JDCT_ISLOW;
        c.write_JFIF_header = FALSE;
        jpeg_start_compress(&c, TRUE);
        {
            jpeg_saved_marker_ptr m;
            for (m = d.marker_list; m; m = m->next)
                if (m->marker != JPEG_APP0) jpeg_write_marker(&c, m->marker, m->data, m->data_length);
        }
    }

    while (d.output_scanline < d.output_height) {
        JDIMENSION y0 = d.output_scanline, n = jpeg_read_scanlines(&d, rows, d.rec_outbuf_height), r;
        if (g_cancel) { snprintf(msg, msglen, "cancelled"); goto done; }
        if (noise)
            for (r = 0; r < n; r++) {
                JSAMPROW p = rows[r];
                JDIMENSION x;
                for (x = 0; x < d.output_width; x++, p += 3) {
                    int v = (int)(hash(x, y0 + r) & 15) - 8, k;
                    for (k = 0; k < 3; k++) {
                        int q = p[k] + v;
                        p[k] = (JSAMPLE)(q < 0 ? 0 : q > 255 ? 255 : q);
                    }
                }
            }
        if (out_path) jpeg_write_scanlines(&c, rows, n);
        g_progress = (int)((long long)d.output_scanline * 1000 / d.output_height);
    }
    if (out_path) { jpeg_finish_compress(&c); }
    jpeg_finish_decompress(&d);
    ok = 0;
done:
    if (encoding) jpeg_destroy_compress(&c);
    jpeg_destroy_decompress(&d);
    if (in) fclose(in);
    if (out) {
        fclose(out);
        if (ok == 0) { remove(out_path); if (rename(tmp, out_path) != 0) { ok = -1; snprintf(msg, msglen, "rename failed"); } }
        else remove(tmp);
    }
    *t_total = now() - t0;
    return ok;
}

static void line(char *out, size_t outlen, const char *name, int ok, int w, int h, double t, const char *msg)
{
    if (ok == 0)
        snprintf(out, outlen, "%s: %dx%d (%.1f MP) in %.2f s = %.0f ns/px", name, w, h, w * (double)h / 1e6, t,
                 t * 1e9 / ((double)w * h));
    else
        snprintf(out, outlen, "%s: FAILED after %.2f s: %s", name, t, msg);
}

void dfp_info(char *out, size_t outlen)
{
    long cpus = sysconf(_SC_NPROCESSORS_ONLN);
    snprintf(out, outlen, "native ok, libjpeg-turbo %d, %ld online cpus, sizeof(long) %d, built %s %s",
             LIBJPEG_TURBO_VERSION_NUMBER, cpus, (int)sizeof(long), __DATE__, __TIME__);
}

void dfp_test(int test, const char *in_path, const char *out_path, char *out, size_t outlen)
{
    char msg[256] = "";
    int w = 0, h = 0, ok;
    double t = 0;
    g_cancel = 0; g_progress = 0;
    switch (test) {
    case DFP_DECODE_SCALED:
        ok = run(in_path, NULL, 8, 0, &w, &h, &t, msg, sizeof msg);
        line(out, outlen, "decode 1/8", ok, w, h, t, msg);
        break;
    case DFP_DECODE_FULL:
        ok = run(in_path, NULL, 1, 0, &w, &h, &t, msg, sizeof msg);
        line(out, outlen, "decode full", ok, w, h, t, msg);
        break;
    case DFP_RECODE_FULL:
        ok = run(in_path, out_path, 1, 0, &w, &h, &t, msg, sizeof msg);
        line(out, outlen, "decode + encode full", ok, w, h, t, msg);
        break;
    case DFP_RECODE_NOISE:
        ok = run(in_path, out_path, 1, 1, &w, &h, &t, msg, sizeof msg);
        line(out, outlen, "decode + noise + encode full", ok, w, h, t, msg);
        break;
    default:
        snprintf(out, outlen, "unknown test %d", test);
    }
}

/* ---- parallel decodes ---- */
typedef struct { const char *path; int w, h, ok; double t; char msg[128]; } par_job;

static void *par_run(void *arg)
{
    par_job *j = (par_job *)arg;
    j->ok = run(j->path, NULL, 2, 0, &j->w, &j->h, &j->t, j->msg, sizeof j->msg);
    return NULL;
}

void dfp_parallel(const char *in_path, int threads, char *out, size_t outlen)
{
    pthread_t th[8];
    par_job jobs[8];
    int i, started = 0, fails = 0;
    double t0 = now(), tmax = 0, tsum = 0;
    if (threads < 1) threads = 1;
    if (threads > 8) threads = 8;
    g_cancel = 0;
    for (i = 0; i < threads; i++) {
        memset(&jobs[i], 0, sizeof jobs[i]);
        jobs[i].path = in_path;
        if (pthread_create(&th[i], NULL, par_run, &jobs[i]) == 0) started++;
        else break;
    }
    for (i = 0; i < started; i++) {
        pthread_join(th[i], NULL);
        if (jobs[i].ok != 0) fails++;
        if (jobs[i].t > tmax) tmax = jobs[i].t;
        tsum += jobs[i].t;
    }
    snprintf(out, outlen, "parallel: %d threads started of %d, %d failed, 1/2-scale decodes, wall %.2f s, each %.2f s on average (%s)",
             started, threads, fails, now() - t0, started ? tsum / started : 0.0, fails ? jobs[0].msg : "ok");
}
