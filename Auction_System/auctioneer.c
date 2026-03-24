#include "common.h"

int main() {
    // 1. Create Shared Memory
    int shm_id = shmget(SHM_KEY, sizeof(auction_data_t), 0666 | IPC_CREAT);
    if (shm_id < 0) { perror("shmget"); exit(1); }

    auction_data_t *shared_data = (auction_data_t *)shmat(shm_id, NULL, 0);
    if (shared_data == (void *)-1) { perror("shmat"); exit(1); }

    // Initialize shared data
    shared_data->highest_bid = 0;
    shared_data->highest_bidder_id = -1;
    shared_data->bid_count = 0;
    shared_data->current_round = 0;
    shared_data->round_active = 0;

    // 2. Create Semaphores
    int sem_id = semget(SEM_KEY, 2, 0666 | IPC_CREAT);
    if (sem_id < 0) { perror("semget"); exit(1); }

    // Use union for semaphore initialization
    union my_semun arg;

    // Sem 0: Mutex (binary semaphore)
    arg.val = 1;
    semctl(sem_id, 0, SETVAL, arg);

    // Sem 1: Round Synchronization
    arg.val = 0;
    semctl(sem_id, 1, SETVAL, arg);

    printf("Auctioneer initialized. Starting auction with %d rounds.\n", NUM_ROUNDS);

    for (int r = 1; r <= NUM_ROUNDS; r++) {
        printf("\n--- Round %d starting! You have %d seconds. ---\n", r, ROUND_DURATION);

        // Start round: update status and reset bid info
        sem_lock(sem_id, 0);
        shared_data->current_round = r;
        shared_data->round_active = 1;
        shared_data->highest_bid = 0;
        shared_data->highest_bidder_id = -1;
        sem_unlock(sem_id, 0);

        // Signal round start (unlock sync sem)
        sem_unlock(sem_id, 1);

        // Wait for round duration
        sleep(ROUND_DURATION);

        // End round: disable bidding
        sem_lock(sem_id, 0);
        shared_data->round_active = 0;

        // Reset sync semaphore if open
        struct sembuf sb = {1, -1, 0};
        if(semctl(sem_id, 1, GETVAL) > 0) semop(sem_id, &sb, 1);

        int winner_id = shared_data->highest_bidder_id;
        int win_bid = shared_data->highest_bid;
        sem_unlock(sem_id, 0);

        if (winner_id != -1) {
            printf("Round %d ended. Winner: Bidder %d with Bid: %d\n", r, winner_id, win_bid);
        } else {
            printf("Round %d ended. No bids placed.\n", r);
        }
    }

    // Print final bid history
    printf("\n=== Auction Finished. Final History ===\n");
    for(int i=0; i < shared_data->bid_count; i++) {
        printf("Bid History [%d]: %d\n", i+1, shared_data->bid_history[i]);
    }

    // Cleanup resources (SHM and Semaphores)
    shmdt(shared_data);
    shmctl(shm_id, IPC_RMID, NULL);
    semctl(sem_id, 0, IPC_RMID);

    return 0;
}