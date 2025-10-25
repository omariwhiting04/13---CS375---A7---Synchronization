#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

pthread_mutex_t lock;
pthread_cond_t  reader_cv, writer_cv;

int active_readers = 0;
int waiting_writers = 0;
int writer_active = 0;
int shared_data = 0;

void* reader(void* arg) {
    int id = *(int*)arg;

    pthread_mutex_lock(&lock);
    while (writer_active || waiting_writers > 0) {
        pthread_cond_wait(&reader_cv, &lock);
    }
    active_readers++;
    pthread_mutex_unlock(&lock);

    // read section
    printf("Reader %d reads: %d\n", id, shared_data);
    usleep(10000);

    pthread_mutex_lock(&lock);
    active_readers--;
    if (active_readers == 0 && waiting_writers > 0) {
        pthread_cond_signal(&writer_cv);
    }
    pthread_mutex_unlock(&lock);
    return NULL;
}

void* writer(void* arg) {
    int id = *(int*)arg;

    pthread_mutex_lock(&lock);
    waiting_writers++;
    while (writer_active || active_readers > 0) {
        pthread_cond_wait(&writer_cv, &lock);
    }
    waiting_writers--;
    writer_active = 1;
    pthread_mutex_unlock(&lock);

    // write section
    shared_data += 1;
    printf("Writer %d writes: %d\n", id, shared_data);
    usleep(15000);

    pthread_mutex_lock(&lock);
    writer_active = 0;
    if (waiting_writers > 0) {
        pthread_cond_signal(&writer_cv);     // give priority to waiting writers
    } else {
        pthread_cond_broadcast(&reader_cv);  // otherwise let all readers in
    }
    pthread_mutex_unlock(&lock);
    return NULL;
}

int main(void) {
    pthread_t r[6], w[3];
    int ri[6], wi[3];

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&reader_cv, NULL);
    pthread_cond_init(&writer_cv, NULL);

    for (int i = 0; i < 6; i++) {
        ri[i] = i;
        pthread_create(&r[i], NULL, reader, &ri[i]);
        if (i % 2 == 0) {
            int idx = i / 2;
            if (idx < 3) {
                wi[idx] = idx;
                pthread_create(&w[idx], NULL, writer, &wi[idx]);
            }
        }
    }

    for (int i = 0; i < 6; i++) pthread_join(r[i], NULL);
    for (int i = 0; i < 3; i++) pthread_join(w[i], NULL);

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&reader_cv);
    pthread_cond_destroy(&writer_cv);
    return 0;
}
