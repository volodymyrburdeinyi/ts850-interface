/* kiss_fft(), kiss_fftr() and kiss_fftri() all allow in == out, as FFTW's in-place plans require. The
   inverse is unnormalised, as FFTW's is. */
#include <stdlib.h>
#include "kiss_fftr.h"
#include "fftw3.h"

_Static_assert(sizeof(kiss_fft_cpx) == sizeof(fftwf_complex), "kissfft must be float");

enum { R2C, C2R, C2C };
struct fftwf_plan_s { int kind; void *in, *out; kiss_fftr_cfg r; kiss_fft_cfg c; };

void *fftwf_malloc(size_t n) { return malloc(n); }
void fftwf_free(void *p) { free(p); }

static fftwf_plan plan(int kind, int n, int inverse, void *in, void *out) {
  fftwf_plan p = calloc(1, sizeof *p);
  if (!p) abort();
  p->kind = kind;
  p->in = in;
  p->out = out;
  if (kind == C2C) p->c = kiss_fft_alloc(n, inverse, 0, 0);
  else p->r = kiss_fftr_alloc(n, inverse, 0, 0);
  if (!p->c && !p->r) abort();
  return p;
}

fftwf_plan fftwf_plan_dft_r2c_1d(int n, float *in, fftwf_complex *out, unsigned flags) {
  (void)flags;
  return plan(R2C, n, 0, in, out);
}
fftwf_plan fftwf_plan_dft_c2r_1d(int n, fftwf_complex *in, float *out, unsigned flags) {
  (void)flags;
  return plan(C2R, n, 1, in, out);
}
fftwf_plan fftwf_plan_dft_1d(int n, fftwf_complex *in, fftwf_complex *out, int sign, unsigned flags) {
  (void)flags;
  return plan(C2C, n, sign == FFTW_BACKWARD, in, out);
}

void fftwf_execute(const fftwf_plan p) {
  if (p->kind == R2C) kiss_fftr(p->r, p->in, p->out);
  else if (p->kind == C2R) kiss_fftri(p->r, p->in, p->out);
  else kiss_fft(p->c, p->in, p->out);
}

void fftwf_destroy_plan(fftwf_plan p) {
  if (!p) return;
  free(p->r);
  free(p->c);
  free(p);
}
