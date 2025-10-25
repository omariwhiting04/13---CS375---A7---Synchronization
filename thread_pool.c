#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define NUM_THREADS 4
#define QSIZE 32

typedef struct { void (*fn)(int); int arg; } Task;

typedef struct {
    Task buf[QSIZE];
    int head, tail, count;
    pthread_mutex_t lock;
    pthread_cond_t not_empty, not_full;
    int shutting_down;
} TSQueue;

/* ---------- queue ---------- */
void q_init(TSQueue *q){
    q->head=q->tail=q->count=0; q->shutting_down=0;
    pthread_mutex_init(&q->lock,NULL);
    pthread_cond_init(&q->not_empty,NULL);
    pthread_cond_init(&q->not_full,NULL);
}

void q_push(TSQueue *q, Task t){
    pthread_mutex_lock(&q->lock);
    while(q->count==QSIZE && !q->shutting_down) pthread_cond_wait(&q->not_full,&q->lock);
    if(q->shutting_down){ pthread_mutex_unlock(&q->lock); return; }
    q->buf[q->tail]=t; q->tail=(q->tail+1)%QSIZE; q->count++;
    pthread_cond_signal(&q->not_empty);
    pthread_mutex_unlock(&q->lock);
}

int q_pop(TSQueue *q, Task *out){
    pthread_mutex_lock(&q->lock);
    while(q->count==0 && !q->shutting_down) pthread_cond_wait(&q->not_empty,&q->lock);
    if(q->count==0 && q->shutting_down){ pthread_mutex_unlock(&q->lock); return 0; }
    *out=q->buf[q->head]; q->head=(q->head+1)%QSIZE; q->count--;
    pthread_cond_signal(&q->not_full);
    pthread_mutex_unlock(&q->lock);
    return 1;
}

void q_shutdown(TSQueue *q){
    pthread_mutex_lock(&q->lock);
    q->shutting_down=1;
    pthread_cond_broadcast(&q->not_empty);
    pthread_cond_broadcast(&q->not_full);
    pthread_mutex_unlock(&q->lock);
}

/* ---------- worker ---------- */
typedef struct { TSQueue *q; int id; } WArg;

void* worker(void *arg){
    WArg *wa=(WArg*)arg; Task t;
    while(q_pop(wa->q,&t)){
        t.fn(t.arg);
    }
    return NULL;
}


void sample_task(int x){
    usleep(20000);
    printf("Task %d done on thread\n", x);
}


int main(void){
    TSQueue q; q_init(&q);

    pthread_t th[NUM_THREADS];
    WArg wargs[NUM_THREADS];
    for(int i=0;i<NUM_THREADS;i++){
        wargs[i]=(WArg){.q=&q,.id=i};
        pthread_create(&th[i],NULL,worker,&wargs[i]);
    }

    // enqueue some work
    for(int i=1;i<=20;i++){
        Task t={.fn=sample_task,.arg=i};
        q_push(&q,t);
    }

    // let workers finish queued tasks
    usleep(300000);
    q_shutdown(&q);

    for(int i=0;i<NUM_THREADS;i++) pthread_join(th[i],NULL);
    return 0;
}
