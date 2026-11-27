module;

#include <immintrin.h>
#include <cstdint>

export module avx2prng;
import std;



/** @brief AVX2 optimized PRNG.
 *
 *  The implimentation is based on Xorshift random generator
 *  with rounding done by cool trick that I've found at
 *  \link https://stackoverflow.com/a/70565649 stackoverflow \endlink.
 */
export class AVX2_PRNG_Generator {
private:
    __m256i seed;

public:
    AVX2_PRNG_Generator() :
        seed(_mm256_set_epi32(
            static_cast<uint32_t>(std::rand()),
            static_cast<uint32_t>(std::rand()),
            static_cast<uint32_t>(std::rand()),
            static_cast<uint32_t>(std::rand()),
            static_cast<uint32_t>(std::rand()),
            static_cast<uint32_t>(std::rand()),
            static_cast<uint32_t>(std::rand()),
            static_cast<uint32_t>(std::rand())
        ))
    {};

    /** @brief Generates 32 bit x 8 random nubers.
     *
     * @param max Maximum value that line can be.
     *
     * @return 32 bit x 8 random nubers stored in __m256i.
     */
    __m256i newRanged32(uint32_t max) {
        const __m256i left = newRanged32(max);
        const __m256i right = newRanged32(max);

        return _mm256_packus_epi32(left, right);
    }

    /** @brief Generates 16 bit x 16 random nubers.
     *
     * @param max Maximum value that line can be.
     *
     * @return 16 bit x 16 random nubers stored in __m256i.
     */
    __m256i newRanged16(uint16_t max) {
        __m256i temp = _mm256_setzero_si256();

        temp = _mm256_slli_epi32(seed, 13);
        seed = _mm256_xor_si256(seed, temp);

        temp = _mm256_srai_epi32(seed, 7);
        seed = _mm256_xor_si256(seed, temp);

        temp = _mm256_slli_epi32(seed, 17);
        seed = _mm256_xor_si256(seed, temp);

        const __m256i mantissaMask = _mm256_set1_epi32(0x7FFFFF);
        const __m256i mantissa = _mm256_and_si256(seed, mantissaMask);
        const __m256 one = _mm256_set1_ps(1);
        __m256 val = _mm256_or_ps(_mm256_castsi256_ps(mantissa), one);

        const __m256 rf = _mm256_set1_ps((float)max);
        val = _mm256_sub_ps(_mm256_mul_ps(val, rf), rf);

        return _mm256_cvttps_epi32(val);
    }
};
