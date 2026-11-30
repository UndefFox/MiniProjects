# Implementation

The implementation is simple: a ParticleEngine that generates a simple snowfall animation. AVX2 is used to optimize the calculation of larger numbers of particles. Structures are properly aligned to minimize cache misses.

### Points of interest

- src/avx2prng.zig: AVX2_PRNG_Generator — pure AVX2 random generator without using slow module functions.
- src/particleengine.zig: ParticleEngine::tick function — AVX2-accelerated processing of particles.

# Comment

This project was mainly my own introduction to Zig. This version is almost an exact one-to-one copy of the C++ variant, minus a few small changes. Overall, the language is quite refreshing since it doesn't carry the weight of old paradigms. A few things I've enjoyed: vector primitives and loop tags that allow you to easily break out of nested loops without a separate bool flag. The first one actually made me notice an error in C++ while rewriting the engine; __m256i doesn't say what values are in there, so I passed 8 * 32-bit values while using it like 16 * 16-bit ones... Making code way more readable is also a plus, since I can use usual operators instead of a whole cascade of function calls. The dereference also allows for more nuanced control of memory, but it's definitely more error-prone, though built-in memory leak detection allows you to notice issues quite quickly.

After a few performance tests, both languages showed basically the exact same performance, with C++ slightly slower by a margin of error. I'll probably pay more attention to the language as it gets more mature and easier to use in a production environment.
