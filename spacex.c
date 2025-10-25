#include <stdio.h>
#include <pthread.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  cv   = PTHREAD_COND_INITIALIZER;

static int n = 3;   // shared countdown state

void* counter(void* _) {
    pthread_mutex_lock(&lock);

    while (n > 0) {
        printf("%d\n", n);
        n--;                         // update shared state
        pthread_cond_broadcast(&cv); // let waiter re-check the predicate
        // keep the lock; simple, deterministic print -> 3,2,1
    }

    pthread_mutex_unlock(&lock);
    return NULL;
}

void* announcer(void* _) {
    pthread_mutex_lock(&lock);
    while (n > 0) {                  // Mesa semantics: wait in a loop
        pthread_cond_wait(&cv, &lock);
    }
    // n == 0 here
    printf("FALCON HEAVY TOUCH DOWN!\n");
    pthread_mutex_unlock(&lock);
    return NULL;
}

int main(void) {
    pthread_t t_counter, t_announcer;

    // start both threads
    if (pthread_create(&t_counter,   NULL, counter,   NULL) != 0) return 1;
    if (pthread_create(&t_announcer, NULL, announcer, NULL) != 0) return 1;

    pthread_join(t_counter,   NULL);
    pthread_join(t_announcer, NULL);

    return 0;
}
