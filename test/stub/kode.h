/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file kode.h
 * @brief Host-test stand-in for kode-sdk's kode.h: only what badge_log.h uses.
 *
 * The values and the struct are copied from kode-sdk v0.1.6
 * (components/kode/include/kode.h); keep them in step with the pin in
 * main/idf_component.yml.
 */
#ifndef KODE_H_
#define KODE_H_

#include <stdbool.h>

#define KODE_TAG_ID_MAX    32U   /**< Bytes of a tag's ID text, NUL included. */
#define KODE_TAG_NAME_MAX  32U   /**< Bytes of a tag's model or protocol name, NUL included. */

/** @brief One tag that was found. */
typedef struct {
    bool ok;                       /**< A tag was found. */
    char id[KODE_TAG_ID_MAX];      /**< Its ID as hex bytes, "04:A2:3B:91". */
    char name[KODE_TAG_NAME_MAX];  /**< Its model, such as "Ultralight / NTAG (Type-2)". */
} kode_tag_t;

#endif /* KODE_H_ */
