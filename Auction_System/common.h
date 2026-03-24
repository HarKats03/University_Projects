#ifndef PROJECT3_2026_COMMON_H
#define PROJECT3_2026_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/types.h>
#include <time.h>
#include <string.h>

// IPC Keys
#define SHM_KEY 1234
#define SEM_KEY 5678

// Auction Constants
#define MAX_BIDS 100
#define NUM_ROUNDS 5
#define ROUND_DURATION 10

// Shared Memory Structure
typedef struct {
    int highest_bid;
    int highest_bidder_id;
    int bid_history[MAX_BIDS];
    int bid_count;
    int current_round;
    int round_active;
} auction_data_t;

// Union definition for semctl (Renamed to 'my_semun' to avoid conflicts)
union my_semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

// Semaphore Helper Functions
void sem_lock(int sem_id, int sem_num) {
    struct sembuf sb = {sem_num, -1, 0};
    semop(sem_id, &sb, 1);
}

void sem_unlock(int sem_id, int sem_num) {
    struct sembuf sb = {sem_num, 1, 0};
    semop(sem_id, &sb, 1);
}

#endif //PROJECT3_2026_COMMON_H