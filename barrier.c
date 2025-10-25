#include <stdio.h>
#include <pthread.h>

#define NUM_THREADS 4

pthread_mutex_t lock;
pthread_cond_t cv;
int count = 0;

void barrier() {
    pthread_mutex_lock(&lock);
    count++;
    if (count < NUM_THREADS) {
        pthread_cond_wait(&cv, &lock);     // wait until all arrive
    } else {
        count = 0;                         // reset for reuse
        pthread_cond_broadcast(&cv);       // wake everyone
    }
    pthread_mutex_unlock(&lock);
}

void* worker(void* arg) {
    int id = *(int*)arg;
    printf("Thread %d: before barrier\n", id);
    barrier();
    printf("Thread %d: after barrier\n", id);
    return NULL;
}

int main(void) {
    pthread_t threads[NUM_THREADS];
    int ids[NUM_THREADS];

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&cv, NULL);

    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, worker, &ids[i]);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cv);

    return 0;
}
