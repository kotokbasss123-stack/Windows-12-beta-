#pragma once

/* Tag-based promo validation: a code body is valid iff
 * fnv1a64(PROMO_SECRET body) & PROMO_TAG_MASK == PROMO_TAG.
 * Rotate by regenerating with tools/promos/gen_promos.py. */
#define PROMO_SECRET "24T6HVTAZ8SMXYQN"
#define PROMO_TAG 0xDAC64EULL
#define PROMO_TAG_MASK 0xFFFFFFULL
