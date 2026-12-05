#ifndef DFPROBE_H
#define DFPROBE_H
#include <stddef.h>
enum { DFP_DECODE_SCALED = 0, DFP_DECODE_FULL = 1, DFP_RECODE_FULL = 2, DFP_RECODE_NOISE = 3 };
void dfp_info(char *out, size_t outlen);
void dfp_test(int test, const char *in_path, const char *out_path, char *out, size_t outlen);
void dfp_parallel(const char *in_path, int threads, char *out, size_t outlen);
void dfp_cancel(void);
int dfp_progress(void);
#endif
