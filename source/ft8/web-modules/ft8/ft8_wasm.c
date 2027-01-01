/* The page's FT8/FT4 codec over ftx-for-linux (src/ftx, unmodified), built as ft8.wasm by build_ft8_module.sh.
 * GPL-3.0-or-later.
 *
 * ft8.wasm is a reactor: instantiate it with no-op functions for its imports (WASI file calls it never
 * needs, the memory-growth notice), call _initialize once, then the exports. It passes data through its own
 * buffers, so there is nothing to allocate. Take `memory.buffer` again after every call: memory grows.
 *
 *   float *ftw_audio(void)    180000 floats: one period at 12000 S/s, full scale 1.0, from the period's start
 *   char  *ftw_mycall(void)   13 bytes: own callsign, NUL terminated, "" for none
 *   char  *ftw_text(void)     64 bytes: the text to encode, UTF-8, NUL terminated
 *   float *ftw_samples(void)  the encoded over, whole, 48000 S/s, peak 1.0
 *   result *ftw_results(void) the records of the last decode
 *
 *   int ftw_decode(int ft4, int nsamples, int nzhsym, int depth, int lo_hz, int hi_hz, int rx_hz, int utc)
 *     Decodes ftw_audio()[0..nsamples); the rest of the period is silence. Returns the number of records.
 *     depth 1..3. utc is the period's start as the number HHMMSS: FT8 tells even periods from odd ones by it.
 *     FT8 is decoded in up to three passes of one period, as jt9 does: nzhsym 41 (11.8 s of audio is in),
 *     47 (13.5 s) and 50 (all), in that order, each returning what it found; a whole period at once is the
 *     three calls on the same audio. The same message may come from two passes. Depth 1 finds nothing before
 *     50. FT4 takes one call and ignores nzhsym and utc. The decoder lives between calls: callsigns heard are
 *     remembered, FT8 and FT4 each their own.
 *
 *   int ftw_encode(int ft4, float hz, int from)
 *     Encodes ftw_text() with its lowest tone at hz (0..5000). from 0 starts an over. from above 0 changes the
 *     one in ftw_samples(): samples up to and including from stay bit for bit, the phase runs on, hz applies
 *     from there and the new tones from the next symbol. Returns the over's length in samples (FT8 606720,
 *     FT4 241920), -1 for a text the mode cannot send as written (letter case and extra spaces aside),
 *     -2 for a bad frequency, -3 for no memory, -4 for from above 0 with no over of that mode. An error
 *     leaves ftw_samples() as it was.
 *
 * A result is 52 bytes, little endian:
 *   float dt     seconds after the nominal start, 0.5 s into the period
 *   float hz     lowest tone
 *   int32 snr    dB in 2500 Hz
 *   char  text[40]  NUL terminated; a callsign known only by its hash is in <>
 */
#include <emscripten.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ftx_ft4.h"
#include "ftx_ft8.h"

#define TX_RATE     48000.0f
#define FT8_TX_NSPS 7680
#define FT4_TX_NSPS 2304
#define FT8_TX_LEN  (FT8_NN * FT8_TX_NSPS)
#define FT4_TX_LEN  (FT4_NN2 * FT4_TX_NSPS)
#define TEXT_MAX    37
#define RESULTS_MAX FT8_MAX_EARLY

typedef struct {
  float dt, hz;
  int32_t snr;
  char text[40];
} result;
_Static_assert(sizeof(result) == 52, "the record layout above");

static float audio[FT8_NMAX], samples[FT8_TX_LEN];
/* The over in samples[]: its tones and its phase step per sample, kept so that a change can leave the start
 * alone. FT8 has a dummy symbol at each end that is not played, so its dphi is the longer. */
static float dphi[FT8_TX_LEN + 2 * FT8_TX_NSPS], pulse[3 * FT8_TX_NSPS];
static int over_tones[FT4_NN], over_mode = -1;
static int16_t pcm[FT8_NMAX];
static char mycall[13], text[64];
static result results[RESULTS_MAX];
static int nresults;
static ftx_ft8_ctx *ft8_ctx;
static ftx_ft4_ctx *ft4_ctx;

EMSCRIPTEN_KEEPALIVE float *ftw_audio(void) { return audio; }
EMSCRIPTEN_KEEPALIVE char *ftw_mycall(void) { return mycall; }
EMSCRIPTEN_KEEPALIVE char *ftw_text(void) { return text; }
EMSCRIPTEN_KEEPALIVE float *ftw_samples(void) { return samples; }
EMSCRIPTEN_KEEPALIVE result *ftw_results(void) { return results; }

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static int have_ctx(int ft4) {
  if (ft4 && !ft4_ctx) ft4_ctx = ftx_ft4_ctx_new();
  if (!ft4 && !ft8_ctx) ft8_ctx = ftx_ft8_ctx_new();
  return ft4 ? ft4_ctx != NULL : ft8_ctx != NULL;
}

static void keep(void *user, float sync, int snr, float dt, float freq, const char *decoded, int nap,
                 float qual) {
  (void)user, (void)sync, (void)nap, (void)qual;
  if (nresults == RESULTS_MAX) return;
  result *r = &results[nresults++];
  r->dt = dt;
  r->hz = freq;
  r->snr = snr;
  snprintf(r->text, sizeof r->text, "%s", decoded);
}

/* NaN and infinity become silence: converting one to an integer traps. */
static void to_pcm(int n, int size) {
  for (int i = 0; i < size; i++) {
    float v = i < n ? audio[i] * 32768.0f : 0.0f;
    pcm[i] = v >= 32767.0f ? 32767 : v <= -32768.0f ? -32768 : v == v ? (int16_t)v : 0;
  }
}

EMSCRIPTEN_KEEPALIVE int ftw_decode(int ft4, int nsamples, int nzhsym, int depth, int lo_hz, int hi_hz,
                                    int rx_hz, int utc) {
  if (!have_ctx(ft4)) return -1;
  nresults = 0;
  mycall[sizeof mycall - 1] = '\0';
  depth = clamp(depth, 1, 3);
  lo_hz = clamp(lo_hz, 100, 4900);
  hi_hz = clamp(hi_hz, lo_hz, 4900);
  int n = clamp(nsamples, 0, FT8_NMAX);

  if (ft4) {
    ftx_ft4_params p = { .nfa = lo_hz, .nfb = hi_hz, .nfqso = rx_hz, .ndepth = depth };
    memcpy(p.mycall, mycall, sizeof p.mycall);
    to_pcm(n, FT4_NMAX);
    ftx_ft4_decode(ft4_ctx, pcm, &p, keep, NULL);
  } else {
    ftx_ft8_params p = { .nfa = lo_hz, .nfb = hi_hz, .nfqso = rx_hz, .ndepth = depth, .nzhsym = nzhsym,
                         .napwid = 75, .lapon = true };
    memcpy(p.mycall, mycall, sizeof p.mycall);
    /* jt9 gives each pass only the samples it has by then. */
    to_pcm(clamp(nzhsym * 3456, 0, n), FT8_NMAX);
    /* ldiskdat true: the decoder's live mode gives up by the wall clock; lag is the page's to watch. */
    ftx_ft8_decode(ft8_ctx, pcm, &p, utc, true, true, 0.0f, keep, NULL);
  }
  return nresults;
}

/* Upper case, one space between words, none at the ends, no angle brackets: what two spellings of one message
 * share. False when it is empty or longer than a message can be. */
static int normalise(const char *in, char out[TEXT_MAX + 1]) {
  int n = 0, gap = 0;
  for (; *in; in++) {
    char c = *in;
    if (c == ' ') { gap = n > 0; continue; }
    if (c == '<' || c == '>') continue;
    if (n + gap >= TEXT_MAX) return 0;
    if (gap) out[n++] = ' ', gap = 0;
    out[n++] = c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c;
  }
  out[n] = '\0';
  return n > 0;
}

/* The library's GFSK (gen_ft8wave_dphi, gen_ft4wave_dphi and the ramps of the tx_wave pair) restated, because
 * it only ever makes a whole over from the start: rewrites dphi from `first` on for over_tones at hz, then
 * runs the phase through the whole over again. Same sums in the same order, so what is not rewritten and
 * what is made of it come out bit for bit. */
static int synthesise(int ft4, float hz, int first) {
  const float twopi = 8.0f * atanf(1.0f), pi = 4.0f * atanf(1.0f);
  const int nsym = ft4 ? FT4_NN : FT8_NN;
  const int nsps = ft4 ? FT4_TX_NSPS : FT8_TX_NSPS;
  const int len = ft4 ? FT4_TX_LEN : FT8_TX_LEN;
  const int ndphi = (nsym + 2) * nsps;
  const float bt = ft4 ? 1.0f : 2.0f, c = pi * sqrtf(2.0f / logf(2.0f));
  const float peak = twopi / (float)nsps;

  for (int i = 1; i <= 3 * nsps; i++) {
    float t = (i - 1.5f * nsps) / (float)nsps;
    pulse[i - 1] = 0.5f * (erff(c * bt * (t + 0.5f)) - erff(c * bt * (t - 0.5f)));
  }
  for (int i = first; i < ndphi; i++) dphi[i] = 0.0f;
  for (int j = 0; j < nsym; j++) {
    int ib = j * nsps;
    for (int i = first > ib ? first - ib : 0; i < 3 * nsps; i++)
      dphi[ib + i] = dphi[ib + i] + peak * pulse[i] * over_tones[j];
  }
  if (!ft4) {
    for (int i = first; i < 2 * nsps; i++) dphi[i] = dphi[i] + peak * over_tones[0] * pulse[nsps + i];
    int ib = nsym * nsps;
    for (int i = first > ib ? first - ib : 0; i < 2 * nsps; i++)
      dphi[ib + i] = dphi[ib + i] + peak * over_tones[nsym - 1] * pulse[i];
  }
  for (int i = first; i < ndphi; i++) dphi[i] = dphi[i] + twopi * hz * (1.0f / TX_RATE);

  float phi = 0.0f;
  const float *step = dphi + (ft4 ? 0 : nsps);
  for (int k = 0; k < len; k++) {
    samples[k] = sinf(phi);
    phi = fmodf(phi + step[k], twopi);
  }
  const int nramp = ft4 ? nsps : (int)lroundf(nsps / 8.0f);
  for (int i = 0; i < nramp; i++) samples[i] = samples[i] * ((1.0f - cosf(twopi * i / (2.0f * nramp))) / 2.0f);
  for (int i = 0; i < nramp; i++) {
    int at = len - nramp + i;
    samples[at] = samples[at] * ((1.0f + cosf(twopi * i / (2.0f * nramp))) / 2.0f);
  }
  return len;
}

EMSCRIPTEN_KEEPALIVE int ftw_encode(int ft4, float hz, int from) {
  if (!(hz >= 0.0f && hz <= 5000.0f)) return -2;
  ft4 = ft4 != 0;
  if (from > 0 && over_mode != ft4) return -4;
  if (!have_ctx(ft4)) return -3;
  text[sizeof text - 1] = '\0';

  char asked[TEXT_MAX + 1], sent[38], sent_plain[TEXT_MAX + 1], packed[38];
  if (!normalise(text, asked)) return -1;
  /* The packer gets the brackets, which choose how a callsign is packed. */
  const char *start = text + strspn(text, " ");
  int len = 0;
  for (; *start && len < TEXT_MAX; start++) {
    if (*start == ' ' && (len == 0 || packed[len - 1] == ' ')) continue;
    packed[len++] = *start >= 'a' && *start <= 'z' ? (char)(*start - 'a' + 'A') : *start;
  }
  if (len && packed[len - 1] == ' ') len--;
  packed[len] = '\0';

  int tones[FT4_NN];
  bool ok = ft4 ? ftx_ft4_tx_tones(ft4_ctx, packed, sent, tones) : ftx_ft8_tx_tones(ft8_ctx, packed, sent, tones);
  /* Anything the packer cannot hold it cuts or rewrites; sending that would not be what was asked. */
  if (!ok || !normalise(sent, sent_plain) || strcmp(asked, sent_plain) != 0) return -1;

  const int nsym = ft4 ? FT4_NN : FT8_NN;
  const int nsps = ft4 ? FT4_TX_NSPS : FT8_TX_NSPS;
  /* Symbol 0 starts one symbol into dphi; for FT8 that symbol is the dummy the wave skips. */
  const int skipped = ft4 ? 0 : nsps;
  const int wave_len = ft4 ? FT4_TX_LEN : FT8_TX_LEN;
  int first = 0, symbol = 0;
  if (from > 0) {
    first = skipped + clamp(from, 0, wave_len);
    symbol = clamp((first + nsps - 1) / nsps - 1, 0, nsym);
  }
  for (int i = symbol; i < nsym; i++) over_tones[i] = tones[i];
  over_mode = ft4;
  return synthesise(ft4, hz, first);
}
