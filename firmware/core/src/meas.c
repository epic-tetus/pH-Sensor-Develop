#include "meas.h"

#include <math.h>

#include "fwmath.h"
#include <string.h>

void meas_reset(meas_win_t *w) { memset(w, 0, sizeof(*w)); }

void meas_push(meas_win_t *w, float mv)
{
    w->mv[w->head] = mv;
    w->head = (uint8_t)((w->head + 1) % MEAS_WIN);
    if (w->count < MEAS_WIN) {
        w->count++;
    }
}

bool meas_full(const meas_win_t *w) { return w->count >= MEAS_WIN; }

/* i = 0 이 가장 오래된 샘플 */
static float at(const meas_win_t *w, int i)
{
    int start = (w->head - w->count + MEAS_WIN) % MEAS_WIN;
    return w->mv[(start + i) % MEAS_WIN];
}

float meas_mean_last(const meas_win_t *w, int n)
{
    if (w->count == 0) {
        return NAN;
    }
    if (n > w->count) {
        n = w->count;
    }
    if (n < 1) {
        n = 1;
    }
    float s = 0.0f;
    for (int i = w->count - n; i < w->count; i++) {
        s += at(w, i);
    }
    return s / (float)n;
}

float meas_std(const meas_win_t *w)
{
    if (w->count < 2) {
        return NAN;
    }
    float m = meas_mean_last(w, w->count);
    float s = 0.0f;
    for (int i = 0; i < w->count; i++) {
        float d = at(w, i) - m;
        s += d * d;
    }
    return fw_sqrtf(s / (float)(w->count - 1));
}

float meas_slope_per_sample(const meas_win_t *w)
{
    int n = w->count;
    if (n < 3) {
        return NAN;
    }
    float xm = (float)(n - 1) / 2.0f;
    float ym = meas_mean_last(w, n);
    float sxy = 0.0f, sxx = 0.0f;
    for (int i = 0; i < n; i++) {
        float dx = (float)i - xm;
        sxy += dx * (at(w, i) - ym);
        sxx += dx * dx;
    }
    return sxy / sxx;
}

static void bucket_clear(hbucket_t *b) { memset(b, 0, sizeof(*b)); }

void stats24_reset(stats24_t *s, uint32_t hour)
{
    for (int i = 0; i < 24; i++) {
        bucket_clear(&s->b[i]);
    }
    s->cur_hour = hour;
}

static void advance(stats24_t *s, uint32_t hour)
{
    if (hour == s->cur_hour) {
        return;
    }
    uint32_t k = hour - s->cur_hour;
    if (k >= 24) {
        stats24_reset(s, hour);
        return;
    }
    for (uint32_t h = s->cur_hour + 1; h <= hour; h++) {
        bucket_clear(&s->b[h % 24]);
    }
    s->cur_hour = hour;
}

void stats24_add(stats24_t *s, uint32_t hour, bool ph_ok, float ph, bool t_ok, float t)
{
    advance(s, hour);
    hbucket_t *b = &s->b[hour % 24];
    if (ph_ok) {
        if (b->n_ph == 0 || ph < b->ph_min) b->ph_min = ph;
        if (b->n_ph == 0 || ph > b->ph_max) b->ph_max = ph;
        b->ph_sum += ph;
        b->n_ph++;
    }
    if (t_ok) {
        if (b->n_t == 0 || t < b->t_min) b->t_min = t;
        if (b->n_t == 0 || t > b->t_max) b->t_max = t;
        b->n_t++;
    }
}

void stats24_get(const stats24_t *s, stats24_out_t *o)
{
    memset(o, 0, sizeof(*o));
    float sum = 0.0f;
    uint32_t n = 0;
    for (int i = 0; i < 24; i++) {
        const hbucket_t *b = &s->b[i];
        if (b->n_ph) {
            if (!o->ph_ok || b->ph_min < o->ph_min) o->ph_min = b->ph_min;
            if (!o->ph_ok || b->ph_max > o->ph_max) o->ph_max = b->ph_max;
            o->ph_ok = true;
            sum += b->ph_sum;
            n += b->n_ph;
        }
        if (b->n_t) {
            if (!o->t_ok || b->t_min < o->t_min) o->t_min = b->t_min;
            if (!o->t_ok || b->t_max > o->t_max) o->t_max = b->t_max;
            o->t_ok = true;
        }
    }
    if (n) {
        o->ph_avg = sum / (float)n;
    }
}
