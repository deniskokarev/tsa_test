//
// Created by Denis Kokarev on 10/16/25.
//

#ifndef TSA_H
#define TSA_H

// Clang Thread Safety Analysis attributes
#define CAPABILITY(x) __attribute__((capability(x)))
#define REENTRANT_CAPABILITY(x) __attribute__((reentrant_capability(x)))
#define ACQUIRE(...) __attribute__((acquire_capability(__VA_ARGS__)))
#define RELEASE(...) __attribute__((release_capability(__VA_ARGS__)))
#define REQUIRES(...) __attribute__((requires_capability(__VA_ARGS__)))
#define ACQUIRED_BEFORE(...) __attribute__((acquired_before(__VA_ARGS__)))
#define NO_THREAD_SAFETY_ANALYSIS __attribute__((no_thread_safety_analysis))


#endif //TSA_H
