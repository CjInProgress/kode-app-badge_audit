/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_class.c
 * @brief Host tests of badge_class: every model name the SDK gives, the catch-alls, the random-UID check.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "badge_class.h"

static unsigned s_n;   /**< Checks made. */

/**
 * @brief Classify a badge and require this risk and family.
 * @param band   The band.
 * @param name   The model the reader named.
 * @param risk   The risk wanted.
 * @param family The family wanted.
 */
static void class_is(badge_band_t band, const char *name, badge_risk_t risk, const char *family)
{
    const badge_class_t *c = badge_class_find(band, name);

    assert(NULL != c);
    if ( (risk != c->risk) || (0 != strcmp(family, c->family)) )
    {
        (void)fprintf(stderr, "band %d \"%s\": risk %d \"%s\", wanted %d \"%s\"\n", (int)band,
                      (NULL != name) ? name : "(null)", (int)c->risk, c->family, (int)risk, family);
    }
    assert(risk == c->risk);
    assert(0 == strcmp(family, c->family));
    assert((NULL != c->verdict) && ('\0' != c->verdict[0]));
    assert((NULL != c->tip) && ('\0' != c->tip[0]));
    s_n++;
}

/**
 * @brief Require badge_class_uid_random() to answer @p want for @p id.
 * @param id   The UID text.
 * @param want The answer wanted.
 */
static void random_is(const char *id, bool want)
{
    assert(want == badge_class_uid_random(id));
    s_n++;
}

int main(void)
{
    /* Every name kode-sdk v0.1.6 gives: knfc_tag_model(), kode_nfc.c's card_name(), kode_rfid.c. */
    class_is(BADGE_BAND_HF, "Type-4 (ISO-DEP / DESFire)", BADGE_RISK_STRONG_IF, "DESFire / ISO-DEP");
    class_is(BADGE_BAND_HF, "Ultralight / NTAG (Type-2)", BADGE_RISK_OPEN, "Ultralight / NTAG");
    class_is(BADGE_BAND_HF, "Mifare Mini", BADGE_RISK_WEAK, "Mifare Mini");
    class_is(BADGE_BAND_HF, "Mifare Classic 1K", BADGE_RISK_WEAK, "Mifare Classic");
    class_is(BADGE_BAND_HF, "Mifare Classic 4K", BADGE_RISK_WEAK, "Mifare Classic");
    class_is(BADGE_BAND_HF, "Mifare Classic 1K (TNP3xxx)", BADGE_RISK_WEAK, "Mifare Classic");
    class_is(BADGE_BAND_HF, "Mifare Classic", BADGE_RISK_WEAK, "Mifare Classic");
    class_is(BADGE_BAND_HF, "NFC-A", BADGE_RISK_UNKNOWN, "Unknown 13.56 MHz card");
    class_is(BADGE_BAND_LF, "EM4100", BADGE_RISK_CLONEABLE, "EM4100");

    /* Catch-alls: an unknown name, an empty one, NULL, a name of the other band. */
    class_is(BADGE_BAND_LF, "HID Prox", BADGE_RISK_CLONEABLE, "125 kHz badge");
    class_is(BADGE_BAND_LF, "", BADGE_RISK_CLONEABLE, "125 kHz badge");
    class_is(BADGE_BAND_LF, NULL, BADGE_RISK_CLONEABLE, "125 kHz badge");
    class_is(BADGE_BAND_LF, "Mifare Classic 1K", BADGE_RISK_CLONEABLE, "125 kHz badge");
    class_is(BADGE_BAND_HF, "EM4100", BADGE_RISK_UNKNOWN, "Unknown 13.56 MHz card");
    class_is(BADGE_BAND_HF, "", BADGE_RISK_UNKNOWN, "Unknown 13.56 MHz card");
    class_is(BADGE_BAND_HF, NULL, BADGE_RISK_UNKNOWN, "Unknown 13.56 MHz card");

    /* A prefix is matched from the start only, and case counts. */
    class_is(BADGE_BAND_HF, "Not Mifare Classic", BADGE_RISK_UNKNOWN, "Unknown 13.56 MHz card");
    class_is(BADGE_BAND_HF, "mifare classic 1k", BADGE_RISK_UNKNOWN, "Unknown 13.56 MHz card");
    class_is(BADGE_BAND_HF, "Mifare", BADGE_RISK_UNKNOWN, "Unknown 13.56 MHz card");

    /* A band out of range still gets a row, the unknown one. */
    class_is(BADGE_BAND_COUNT, "EM4100", BADGE_RISK_UNKNOWN, "Unknown 13.56 MHz card");
    class_is((badge_band_t)99, NULL, BADGE_RISK_UNKNOWN, "Unknown 13.56 MHz card");

    /* Random UIDs: four bytes, first 0x08. */
    random_is("08:A2:3B:91", true);
    random_is("08:00:00:00", true);
    random_is("04:A2:3B:91", false);
    random_is("80:A2:3B:91", false);
    random_is("08:A2:3B:91:5C:80:00", false);   /* A 7-byte UID is never random. */
    random_is("08:A2:3B", false);
    random_is("08", false);
    random_is("", false);
    random_is(NULL, false);

    assert(0 == strcmp("13.56 MHz", badge_class_band_name(BADGE_BAND_HF)));
    assert(0 == strcmp("125 kHz", badge_class_band_name(BADGE_BAND_LF)));
    assert(0 == strcmp("?", badge_class_band_name(BADGE_BAND_COUNT)));
    assert(0 == strcmp("?", badge_class_band_name((badge_band_t)99)));
    s_n += 4U;

    (void)printf("badge_class: %u checks passed\n", s_n);
    return 0;
}
