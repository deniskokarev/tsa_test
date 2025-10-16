#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "tsa.h"

// Dummy TSA mutex struct - empty but supports CAPABILITY annotation
typedef struct CAPABILITY("mutex") REENTRANT_CAPABILITY {
    // Empty struct - the pthread_mutex_t will be typecast to this
} tsa_mutex_t;

// Global mutexes with enforced ordering
static pthread_mutex_t posix_mutex_a = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t posix_mutex_b = PTHREAD_MUTEX_INITIALIZER;

// Typecast POSIX mutexes to TSA-annotated types
static tsa_mutex_t* mutex_b = (tsa_mutex_t*)&posix_mutex_b;
static tsa_mutex_t* mutex_a ACQUIRED_BEFORE(mutex_b) = (tsa_mutex_t*)&posix_mutex_a;

// Wrapper functions for TSA-safe mutex operations
void tsa_lock(tsa_mutex_t* mutex) ACQUIRE(mutex) NO_THREAD_SAFETY_ANALYSIS {
    pthread_mutex_lock((pthread_mutex_t*)mutex);
}

void tsa_unlock(tsa_mutex_t* mutex) RELEASE(mutex) NO_THREAD_SAFETY_ANALYSIS {
    pthread_mutex_unlock((pthread_mutex_t*)mutex);
}

// Shared data protected by mutexes
static int shared_data_a = 0;
static int shared_data_b = 0;

// CORRECT: Respects locking order (A before B)
void correct_locking_order(void) {
    tsa_lock(mutex_a);  // Lock A first
    tsa_lock(mutex_a);  // Lock A again
    shared_data_a++;
    printf("Thread %p: locked A, data_a = %d\n", (void*)pthread_self(), shared_data_a);
    
    tsa_lock(mutex_b);  // Then lock B
    tsa_lock(mutex_a);  // Lock A again
    shared_data_b++;
    printf("Thread %p: locked B, data_b = %d\n", (void*)pthread_self(), shared_data_b);
    
    // Some work with both resources
    usleep(1000);
    
    tsa_unlock(mutex_a);  // Lock A again
    tsa_unlock(mutex_b); // Unlock in reverse order
    tsa_unlock(mutex_a);
    tsa_unlock(mutex_a);
    printf("Thread %p: unlocked both\n", (void*)pthread_self());
}

// INCORRECT: Violates locking order (B before A) - TSA should warn
void incorrect_locking_order(void) {
    tsa_lock(mutex_b);  // Lock B first - WRONG ORDER!
    shared_data_b++;
    printf("Thread %p: locked B, data_b = %d\n", (void*)pthread_self(), shared_data_b);
    
    tsa_lock(mutex_a);  // Then lock A - TSA WARNING HERE
    shared_data_a++;
    printf("Thread %p: locked A, data_a = %d\n", (void*)pthread_self(), shared_data_a);
    
    // Some work with both resources
    usleep(1000);
    
    tsa_unlock(mutex_a);
    tsa_unlock(mutex_b);
    printf("Thread %p: unlocked both\n", (void*)pthread_self());
}

// INCORRECT: Violates locking order (B before A) - TSA should warn
static void lock_a_after_b(void) REQUIRES(mutex_b) {
    tsa_lock(mutex_a);  // Lock A while B already locked
    shared_data_b++;
    printf("Thread %p: locked B, data_b = %d\n", (void*)pthread_self(), shared_data_b);

    shared_data_a++;
    printf("Thread %p: locked A, data_a = %d\n", (void*)pthread_self(), shared_data_a);

    // Some work with both resources
    usleep(1000);

    tsa_unlock(mutex_a);
    printf("Thread %p: unlocked both\n", (void*)pthread_self());
}

void incorrect_locking_order2(void) REQUIRES(mutex_a)
{
    tsa_lock(mutex_b);
    lock_a_after_b();
    tsa_unlock(mutex_b);
}

// Function that requires both locks to be held
void process_data(void) REQUIRES(mutex_a, mutex_b) {
    shared_data_a += shared_data_b;
    printf("Processing: data_a = %d, data_b = %d\n", shared_data_a, shared_data_b);
}

// CORRECT: Acquire locks in proper order before calling REQUIRES function
void correct_usage_with_requires(void) {
    tsa_lock(mutex_a);
    tsa_lock(mutex_b);
    
    process_data(); // This is safe - we hold both required locks
    
    tsa_unlock(mutex_b);
    tsa_unlock(mutex_a);
}

// INCORRECT: Try to call REQUIRES function without holding locks - TSA should warn
void incorrect_usage_without_locks(void) {
    process_data(); // TSA WARNING: missing required capabilities
}

// Thread function demonstrating correct usage
void* thread_correct(void* arg) {
    for (int i = 0; i < 3; i++) {
        correct_locking_order();
        usleep(10000);
    }
    return NULL;
}

int main(void) {
    pthread_t t1, t2, t3;
    
    printf("=== Thread Safety Analysis Locking Order Demo ===\n");
    printf("Compile with: clang -Wthread-safety -pthread tsa_locking_order.c\n\n");
    
    // Demonstrate correct usage
    printf("1. Correct locking order:\n");
    correct_locking_order();
    
    printf("\n2. Correct usage with REQUIRES:\n");
    correct_usage_with_requires();
    
    printf("\n3. Running threads with correct locking order:\n");
    pthread_create(&t1, NULL, thread_correct, NULL);
    pthread_create(&t2, NULL, thread_correct, NULL);
    
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    
    printf("\n=== INCORRECT USAGE EXAMPLES (will generate TSA warnings) ===\n");
    printf("4. Incorrect locking order (B before A):\n");
    // Uncomment to see TSA warnings:
    // incorrect_locking_order();
    
    printf("5. Missing required locks:\n");
    // Uncomment to see TSA warnings:
    // incorrect_usage_without_locks();
    
    printf("\nDemo completed. Check compiler warnings for TSA analysis results.\n");
    
    return 0;
}