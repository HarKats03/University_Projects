// bidder.c
#include "common.h"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <bidder_id>\n", argv[0]);
        exit(1);
    }
    int my_id = atoi(argv[1]);
    srand(time(NULL) ^ (getpid() << 16)); // Random seed generation

    // Connect to existing Shared Memory and Semaphores
    int shm_id = shmget(SHM_KEY, sizeof(auction_data_t), 0666);
    if (shm_id < 0) { printf("Auctioneer not running.\n"); exit(1); }

    auction_data_t *shared_data = (auction_data_t *)shmat(shm_id, NULL, 0);
    int sem_id = semget(SEM_KEY, 2, 0666);

    printf("Bidder %d connected.\n", my_id);

    while (1) {
        // Main loop: check auction status

        // Critical Section (Read-only): Check round status
        sem_lock(sem_id, 0);
        int active = shared_data->round_active;
        int round = shared_data->current_round;
        sem_unlock(sem_id, 0);

        // Exit loop if auction is over
        if (round > NUM_ROUNDS && active == 0) break;

        if (active) {
            // Wait randomly (1-3 seconds) before bidding
            int sleep_time = (rand() % 3) + 1;
            sleep(sleep_time);

            // Generate a random bid (1-100)
            int my_bid = (rand() % 100) + 1;

            // Enter Critical Section to place a bid
            sem_lock(sem_id, 0);

            // Re-check if round is still active after waking up
            if (shared_data->round_active) {
                // Check if my bid is higher than the current max
                if (my_bid > shared_data->highest_bid) {
                    shared_data->highest_bid = my_bid;
                    shared_data->highest_bidder_id = my_id;

                    // Record bid in history
                    if (shared_data->bid_count < MAX_BIDS) {
                        shared_data->bid_history[shared_data->bid_count++] = my_bid;
                    }

                    printf("[Bidder %d] placed a new highest bid of %d (Round %d)\n", my_id, my_bid, round);
                } else {
                    printf("[Bidder %d] bid of %d was too low (Current max: %d)\n", my_id, my_bid, shared_data->highest_bid);
                }
            }
            sem_unlock(sem_id, 0);
        } else {
            // Round inactive: Sleep briefly to reduce CPU usage
            usleep(100000);
        }
    }

    shmdt(shared_data);
    printf("Bidder %d finished.\n", my_id);
    return 0;
}