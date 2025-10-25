#include <stdio.h>
#include <pthread.h>

static pthread_mutex_t lock;
static pthread_cond_t  cv;
static int subaru = 0;  // shared variable

void* helper(void* _) {
    pthread_mutex_lock(&lock);

    subaru = 1;                          // update shared variable
    pthread_cond_signal(&cv);            // notify main thread
    pthread_mutex_unlock(&lock);

    return NULL;
}

int main(void) {
    pthread_t thread;

    // initialize mutex and condition variable
    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&cv, NULL);

    // start helper thread
    pthread_create(&thread, NULL, helper, NULL);

    pthread_mutex_lock(&lock);
    while (subaru == 0) {                // Mesa semantics: check in loop
        pthread_cond_wait(&cv, &lock);   // releases lock while waiting
    }

    // when signaled, subaru == 1
    if (subaru == 1)
        printf("I love Emilia!\n");
    else
        printf("I love Ram!\n");

    pthread_mutex_unlock(&lock);

    pthread_join(thread, NULL);

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cv);

    return 0;
}
