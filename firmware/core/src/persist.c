#include "persist.h"

#include <stddef.h>
#include <string.h>

#include "crc.h"
#include "hal.h"

typedef char persist_size_must_be_8_aligned[(sizeof(persist_t) % 8u) == 0 ? 1 : -1];

static uint32_t calc_crc(const persist_t *p) { return crc32_calc(p, offsetof(persist_t, crc)); }

void persist_cal_defaults(calib_t *c)
{
    memset(c, 0, sizeof(*c));
    ph_cal_default(&c->cur);
    ph_cal_default(&c->prev);
    c->buffer_set = 0;
    c->buffer_tcomp = 1;
    c->last_temp_x10 = 0x7FFF;
    c->last_buffer_x100 = 0x7FFF;
}

void persist_defaults(persist_t *p)
{
    memset(p, 0, sizeof(*p));
    p->magic = PERSIST_MAGIC;
    p->layout = PERSIST_LAYOUT;
    p->size = (uint16_t)sizeof(persist_t);
    settings_defaults(p->g);
    persist_cal_defaults(&p->cal);
    p->dev.install_time = 0xFFFFFFFFu;
}

static bool valid(const persist_t *p)
{
    return p->magic == PERSIST_MAGIC && p->layout == PERSIST_LAYOUT && p->size == sizeof(persist_t) &&
           p->crc == calc_crc(p);
}

int persist_load(persist_t *p)
{
    static persist_t a, b;
    bool ra = hal_storage_read(0, &a, sizeof(a));
    bool rb = hal_storage_read(1, &b, sizeof(b));
    bool va = ra && valid(&a);
    bool vb = rb && valid(&b);
    if (va && vb) {
        *p = ((int32_t)(a.seq - b.seq) >= 0) ? a : b;
    } else if (va) {
        *p = a;
    } else if (vb) {
        *p = b;
    } else {
        bool blank = (!ra || a.magic == 0xFFFFFFFFu) && (!rb || b.magic == 0xFFFFFFFFu);
        persist_defaults(p);
        return blank ? PERSIST_BLANK : PERSIST_CORRUPT;
    }
    return PERSIST_OK;
}

bool persist_save(persist_t *p)
{
    p->seq++;
    p->flash_write_count++;
    p->magic = PERSIST_MAGIC;
    p->layout = PERSIST_LAYOUT;
    p->size = (uint16_t)sizeof(persist_t);
    p->crc = calc_crc(p);
    return hal_storage_write((int)(p->seq & 1u), p, sizeof(*p));
}
