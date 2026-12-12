/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_log.c
 * @brief Host tests of badge_log: repeats are counted, random UIDs are matched by model, the ring keeps the newest 8.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "badge_log.h"

static unsigned s_n;   /**< Checks made. */

/**
 * @brief A tag as the reader gives it.
 * @param id   Its UID text.
 * @param name Its model.
 * @return The tag.
 */
static kode_tag_t tag(const char *id, const char *name)
{
    kode_tag_t t;

    (void)memset(&t, 0, sizeof(t));
    t.ok = true;
    (void)snprintf(t.id, sizeof(t.id), "%s", id);
    (void)snprintf(t.name, sizeof(t.name), "%s", name);
    return t;
}

/**
 * @brief Add a read and require it to be new (or counted).
 * @param band The band.
 * @param id   The UID text.
 * @param name The model.
 * @param add  true when the read must start a new entry.
 */
static void add_is(badge_band_t band, const char *id, const char *name, bool add)
{
    const kode_tag_t t = tag(id, name);

    assert(add == badge_log_add(band, &t));
    s_n++;
}

/**
 * @brief Require the entry of this age to be this badge, read this many times.
 * @param age   0 for the newest.
 * @param id    The UID text wanted.
 * @param reads The reads wanted.
 */
static void entry_is(uint32_t age, const char *id, uint32_t reads)
{
    const badge_log_entry_t *e = badge_log_get(age);

    assert(NULL != e);
    if ( (0 != strcmp(id, e->id)) || (reads != e->reads) )
    {
        (void)fprintf(stderr, "age %u: \"%s\" x%u, wanted \"%s\" x%u\n", (unsigned)age, e->id,
                      (unsigned)e->reads, id, (unsigned)reads);
    }
    assert(0 == strcmp(id, e->id));
    assert(reads == e->reads);
    s_n++;
}

int main(void)
{
    char id[KODE_TAG_ID_MAX];
    uint32_t i;

    /* Empty. */
    badge_log_clear();
    assert(0U == badge_log_count());
    assert(NULL == badge_log_get(0U));
    s_n += 2U;

    /* A badge held on the antenna is counted, not added again. */
    add_is(BADGE_BAND_HF, "04:A2:3B:91", "Mifare Classic 1K", true);
    add_is(BADGE_BAND_HF, "04:A2:3B:91", "Mifare Classic 1K", false);
    add_is(BADGE_BAND_HF, "04:A2:3B:91", "Mifare Classic 1K", false);
    assert(1U == badge_log_count());
    entry_is(0U, "04:A2:3B:91", 3U);
    {
        const badge_log_entry_t *e = badge_log_get(0U);

        assert(BADGE_BAND_HF == e->band);
        assert(!e->random_uid);
        assert(BADGE_RISK_WEAK == e->cls->risk);
        assert(0 == strcmp("Mifare Classic 1K", e->name));
        s_n += 4U;
    }

    /* Another UID, model or band is another badge. */
    add_is(BADGE_BAND_HF, "04:A2:3B:92", "Mifare Classic 1K", true);
    add_is(BADGE_BAND_HF, "04:A2:3B:92", "Mifare Classic 4K", true);
    add_is(BADGE_BAND_LF, "04:A2:3B:92", "Mifare Classic 4K", true);
    assert(4U == badge_log_count());
    entry_is(0U, "04:A2:3B:92", 1U);
    entry_is(3U, "04:A2:3B:91", 3U);
    assert(BADGE_RISK_CLONEABLE == badge_log_get(0U)->cls->risk);
    s_n++;

    /* Only the newest is matched: going back to an older badge adds it again. */
    add_is(BADGE_BAND_HF, "04:A2:3B:91", "Mifare Classic 1K", true);
    assert(5U == badge_log_count());
    s_n++;

    /* A random UID changes at every read: the same model is the same badge, shown as last read. */
    badge_log_clear();
    add_is(BADGE_BAND_HF, "08:11:22:33", "Type-4 (ISO-DEP / DESFire)", true);
    add_is(BADGE_BAND_HF, "08:44:55:66", "Type-4 (ISO-DEP / DESFire)", false);
    entry_is(0U, "08:44:55:66", 2U);
    assert(badge_log_get(0U)->random_uid);
    s_n++;
    /* ...but not another model, nor a fixed UID of the same model. */
    add_is(BADGE_BAND_HF, "08:77:88:99", "Ultralight / NTAG (Type-2)", true);
    add_is(BADGE_BAND_HF, "04:77:88:99", "Ultralight / NTAG (Type-2)", true);
    add_is(BADGE_BAND_HF, "08:01:02:03", "Ultralight / NTAG (Type-2)", true);
    assert(4U == badge_log_count());
    s_n++;

    /* The ring keeps the newest BADGE_LOG_MAX, newest first, through several wraps. */
    badge_log_clear();
    for ( i = 0U; i < (3U * BADGE_LOG_MAX) + 3U; ++i )
    {
        (void)snprintf(id, sizeof(id), "04:00:00:%02X", (unsigned)i);
        add_is(BADGE_BAND_LF, id, "EM4100", true);
        assert(((i + 1U) < BADGE_LOG_MAX ? (i + 1U) : BADGE_LOG_MAX) == badge_log_count());
        s_n++;
    }
    for ( i = 0U; i < BADGE_LOG_MAX; ++i )
    {
        (void)snprintf(id, sizeof(id), "04:00:00:%02X", (unsigned)(((3U * BADGE_LOG_MAX) + 2U) - i));
        entry_is(i, id, 1U);
    }
    assert(NULL == badge_log_get(BADGE_LOG_MAX));
    assert(NULL == badge_log_get(UINT32_MAX));
    s_n += 2U;

    /* A repeat after a wrap still lands on the newest. */
    add_is(BADGE_BAND_LF, id, "EM4100", true);   /* id is now the oldest kept: a new entry. */
    add_is(BADGE_BAND_LF, id, "EM4100", false);
    entry_is(0U, id, 2U);

    /* Clearing empties it again. */
    badge_log_clear();
    assert(0U == badge_log_count());
    assert(NULL == badge_log_get(0U));
    s_n += 2U;

    (void)printf("badge_log: %u checks passed\n", s_n);
    return 0;
}
