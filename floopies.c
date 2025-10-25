#include <stdio.h>
#include <pthread.h>

typedef struct account {
    pthread_mutex_t lock;
    int balance;
    int id;
} account_t;

void transfer(account_t* donor, account_t* recipient, int amount) {
    // always lock accounts in the same order to avoid deadlock
    account_t* first  = (donor->id < recipient->id) ? donor : recipient;
    account_t* second = (donor->id < recipient->id) ? recipient : donor;

    pthread_mutex_lock(&first->lock);
    pthread_mutex_lock(&second->lock);

    if (donor->balance >= amount) {
        donor->balance    -= amount;
        recipient->balance += amount;
        printf("Transferred %d from Account %d to Account %d\n",
               amount, donor->id, recipient->id);
    } else {
        printf("Transfer failed: insufficient funds in Account %d\n", donor->id);
    }

    pthread_mutex_unlock(&second->lock);
    pthread_mutex_unlock(&first->lock);
}

void* transfer_thread(void* arg) {
    account_t** pair = (account_t**)arg;
    transfer(pair[0], pair[1], 100);
    return NULL;
}

int main(void) {
    account_t a = {PTHREAD_MUTEX_INITIALIZER, 1000, 1};
    account_t b = {PTHREAD_MUTEX_INITIALIZER, 500,  2};

    pthread_t t1, t2;

    // run transfers in opposite directions
    account_t* pair1[] = {&a, &b};
    account_t* pair2[] = {&b, &a};

    pthread_create(&t1, NULL, transfer_thread, pair1);
    pthread_create(&t2, NULL, transfer_thread, pair2);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Final balances:\n");
    printf("Account %d: %d\n", a.id, a.balance);
    printf("Account %d: %d\n", b.id, b.balance);

    return 0;
}
