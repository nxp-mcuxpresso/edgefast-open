/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * Random number porting layer for EdgeFast Open.
 *
 * Implements the Zephyr random APIs declared in <zephyr/random/random.h>:
 *   - sys_rand_get()   : general purpose (non cryptographically secure) random
 *   - sys_csrand_get() : cryptographically secure random
 *
 * When PSA Crypto is enabled (CONFIG_PSA_CRYPTO), both APIs are backed by
 * psa_generate_random(). Otherwise sys_rand_get() falls back to the C library
 * PRNG seeded with the kernel uptime, and sys_csrand_get() reports -ENOSYS
 * because no real entropy source is available.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include <zephyr/autoconf.h>
#include <zephyr/types.h>
#include <zephyr/kernel.h>
#include <zephyr/random/random.h>

#if defined(CONFIG_PSA_CRYPTO)
#include <psa/crypto.h>
#endif /* CONFIG_PSA_CRYPTO */

#if defined(CONFIG_PSA_CRYPTO)
/*
 * Fill dst with len bytes from the PSA random generator.
 *
 * psa_crypto_init() is idempotent, so it is safe to call it before each
 * request; this covers callers that run before bt_crypto_init().
 *
 * Returns 0 on success, -EIO on failure.
 */
static int random_psa_get(void *dst, size_t len)
{
    psa_status_t status;

    status = psa_crypto_init();
    if (status != PSA_SUCCESS)
    {
        return -EIO;
    }

    status = psa_generate_random((uint8_t *)dst, len);
    if (status != PSA_SUCCESS)
    {
        return -EIO;
    }

    return 0;
}
#endif /* CONFIG_PSA_CRYPTO */

/*
 * Fill dst with len bytes taken from the C library PRNG.
 *
 * The PRNG is seeded on the first call using the kernel uptime so that
 * different runs do not produce the same sequence.
 */
static void random_prng_get(void *dst, size_t len)
{
    static bool rand_seeded;
    uint8_t *out = (uint8_t *)dst;
    size_t i;

    if (!rand_seeded)
    {
        rand_seeded = true;
        srand((unsigned int)k_uptime_get_32());
    }

    for (i = 0U; i < len; i++)
    {
        out[i] = (uint8_t)(((unsigned int)rand()) & 0xFFU);
    }
}

void sys_rand_get(void *dst, size_t len)
{
    if ((dst == NULL) || (len == 0U))
    {
        return;
    }

#if defined(CONFIG_PSA_CRYPTO)
    if (random_psa_get(dst, len) == 0)
    {
        return;
    }
    /* PSA failed, fall back to the software PRNG. */
#endif /* CONFIG_PSA_CRYPTO */

    random_prng_get(dst, len);
}

int sys_csrand_get(void *dst, size_t len)
{
    if ((dst == NULL) || (len == 0U))
    {
        return -EINVAL;
    }

#if defined(CONFIG_PSA_CRYPTO)
    return random_psa_get(dst, len);
#else
    /*
     * No cryptographically secure source is available. Do not silently
     * downgrade to the software PRNG for key material.
     */
    return -ENOSYS;
#endif /* CONFIG_PSA_CRYPTO */
}
