#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <stdbool.h>

typedef struct {
    pthread_mutex_t m;        // protects the fields below
    pthread_cond_t  cv;
    int             held;     // 0 free, 1 held
    pthread_t       owner;
    int             owner_eff_prio; // effective priority of the owner
} plock_t;

typedef struct account {
    plock_t        lock;
    int            balance;
    int            id;
} account_t;

typedef struct {
    account_t *donor, *recipient;
    int amount;
    int prio;                
} xfer_args_t;


void plock_init(plock_t *L) {
    pthread_mutex_init(&L->m, NULL);
    pthread_cond_init(&L->cv, NULL);
    L->held = 0; L->owner_eff_prio = -1;
}

void plock_lock(plock_t *L, int requester_prio) {
    pthread_mutex_lock(&L->m);
    while (L->held) {
        // Priority donation: boost the owner if requester's prio is higher
        if (requester_prio > L->owner_eff_prio) {
            L->owner_eff_prio = requester_prio;
            printf("[donate] boosted owner to prio %d\n", L->owner_eff_prio);
        }
        pthread_cond_wait(&L->cv, &L->m);
    }
    L->held = 1;
    L->owner = pthread_self();
    L->owner_eff_prio = requester_prio; // owner inherits 
    pthread_mutex_unlock(&L->m);
}

void plock_unlock(plock_t *L) {
    pthread_mutex_lock(&L->m);
    L->held = 0;
    L->owner_eff_prio = -1;
    pthread_cond_broadcast(&L->cv);
    pthread_mutex_unlock(&L->m);
}


static void lock_accounts_in_order(account_t *a, account_t *b, int prio) {
    if (a->id < b->id) {
        plock_lock(&a->lock, prio);
        plock_lock(&b->lock, prio);
    } else {
        plock_lock(&b->lock, prio);
        plock_lock(&a->lock, prio);
    }
}

static void unlock_accounts(account_t *a, account_t *b) {
    plock_unlock(&a->lock);
    plock_unlock(&b->lock);
}

void *transfer_thread(void *arg) {
    xfer_args_t *x = (xfer_args_t *)arg;

    
    lock_accounts_in_order(x->donor, x->recipient, x->prio);

    
    if (x->donor->balance >= x->amount) {
        // simulate variable speed: higher priority -> shorter “work”
        int work_us = (x->donor->lock.owner_eff_prio >= x->prio) ? 20000 : 80000;
        usleep(work_us);

        x->donor->balance    -= x->amount;
        x->recipient->balance += x->amount;
        printf("[xfer p=%d] %d -> %d, amount=%d | balances: A%d=%d A%d=%d\n",
               x->prio, x->donor->id, x->recipient->id, x->amount,
               x->donor->id, x->donor->balance, x->recipient->id, x->recipient->balance);
    } else {
        printf("[xfer p=%d] insufficient funds in A%d\n", x->prio, x->donor->id);
    }

    unlock_accounts(x->donor, x->recipient);
    return NULL;
}

int main(void) {
    account_t A = {.balance = 1000, .id = 1};
    account_t B = {.balance = 500,  .id = 2};
    plock_init(&A.lock); plock_init(&B.lock);

    
    pthread_t low, mid, high;

    xfer_args_t low_args  = {&A, &B, 100, 10}; // low prio
    xfer_args_t mid_args  = {&B, &A,  50, 20}; // medium prio (does unrelated work)
    xfer_args_t high_args = {&A, &B, 200, 99}; // high prio

    // Start low: grabs A then waits for B; high will donate later.
    pthread_create(&low,  NULL, transfer_thread, &low_args);
    usleep(15000); // stagger

    // Medium runs and could otherwise starve the low thread (classic inversion)
    pthread_create(&mid,  NULL, transfer_thread, &mid_args);
    usleep(15000); // stagger

    // High arrives, wants the same locks; donates to speed up the low owner
    pthread_create(&high, NULL, transfer_thread, &high_args);

    pthread_join(low,  NULL);
    pthread_join(mid,  NULL);
    pthread_join(high, NULL);

    printf("Final: A%d=%d, B%d=%d\n", A.id, A.balance, B.id, B.balance);
    return 0;
}
