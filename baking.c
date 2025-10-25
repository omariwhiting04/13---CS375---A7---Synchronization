#include <stdio.h>
#include <pthread.h>
#include <stdbool.h>

int numBatterInBowl = 0;
bool readyToBake = false;
bool readyToEat = false;

pthread_mutex_t lock;
pthread_cond_t needIngredients, readyToBakeCV, startingEat;

// Adds batter (two batches needed)
void* batterAdder(void* _) {
    pthread_mutex_lock(&lock);
    while (numBatterInBowl >= 2 || readyToBake)
        pthread_cond_wait(&needIngredients, &lock);
    numBatterInBowl++;
    printf("Added batter to bowl (%d/2)\n", numBatterInBowl);
    if (numBatterInBowl == 2) {
        readyToBake = true;
        pthread_cond_signal(&readyToBakeCV);
    }
    pthread_mutex_unlock(&lock);
    return NULL;
}

// Breaks eggs (two needed)
void* eggBreaker(void* _) {
    pthread_mutex_lock(&lock);
    while (numBatterInBowl < 2 || readyToBake)
        pthread_cond_wait(&needIngredients, &lock);
    printf("Broke eggs and mixed batter!\n");
    pthread_cond_signal(&readyToBakeCV);
    pthread_mutex_unlock(&lock);
    return NULL;
}

// Bakes the cake
void* baker(void* _) {
    pthread_mutex_lock(&lock);
    while (!readyToBake)
        pthread_cond_wait(&readyToBakeCV, &lock);
    printf("Baking the cake...\n");
    readyToBake = false;
    readyToEat = true;
    pthread_cond_signal(&startingEat);
    pthread_mutex_unlock(&lock);
    return NULL;
}

// Eats the cake
void* eater(void* _) {
    pthread_mutex_lock(&lock);
    while (!readyToEat)
        pthread_cond_wait(&startingEat, &lock);
    printf("Cake is ready! Eating now.\n");
    readyToEat = false;
    numBatterInBowl = 0;
    pthread_cond_broadcast(&needIngredients);
    pthread_mutex_unlock(&lock);
    return NULL;
}

int main(void) {
    pthread_t adder1, adder2, breaker, bakerT, eaterT;

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&needIngredients, NULL);
    pthread_cond_init(&readyToBakeCV, NULL);
    pthread_cond_init(&startingEat, NULL);

    pthread_create(&adder1, NULL, batterAdder, NULL);
    pthread_create(&adder2, NULL, batterAdder, NULL);
    pthread_create(&breaker, NULL, eggBreaker, NULL);
    pthread_create(&bakerT, NULL, baker, NULL);
    pthread_create(&eaterT, NULL, eater, NULL);

    pthread_join(adder1, NULL);
    pthread_join(adder2, NULL);
    pthread_join(breaker, NULL);
    pthread_join(bakerT, NULL);
    pthread_join(eaterT, NULL);

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&needIngredients);
    pthread_cond_destroy(&readyToBakeCV);
    pthread_cond_destroy(&startingEat);

    return 0;
}
