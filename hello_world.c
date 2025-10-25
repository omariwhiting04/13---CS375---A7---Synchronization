#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

static pthread_mutex_t lock;
static pthread_cond_t  cv;
static int hello = 0;

void* print_hello(void* arg) {
    pthread_mutex_lock(&lock);

    hello = 1;                                      // update shared state
    printf("First line (hello=%d)\n", hello);       // child prints first
    pthread_cond_signal(&cv);                       // wake main

    pthread_mutex_unlock(&lock);
    return NULL;
}

int main(void) {
    pthread_t thread;

    // init sync primitives
    if (pthread_mutex_init(&lock, NULL) != 0) { perror("mutex_init"); return 1; }
    if (pthread_cond_init(&cv, NULL) != 0)   { perror("cond_init");  return 1; }

    // start child
    if (pthread_create(&thread, NULL, print_hello, NULL) != 0) {
        perror("pthread_create"); return 1;
    }

    // wait until child sets hello = 1
    pthread_mutex_lock(&lock);
    while (hello < 1) {
        pthread_cond_wait(&cv, &lock);              // releases lock while waiting
    }
    printf("Second line (hello=%d)\n", hello);      // runs after child
    pthread_mutex_unlock(&lock);

    pthread_join(thread, NULL);

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cv);
    return 0;
}
