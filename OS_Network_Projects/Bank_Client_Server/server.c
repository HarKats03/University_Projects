#include "common.h"
#include <signal.h>
#include <sys/wait.h>

const float RATE_EUR_TO_USD = 1.1; // 1 EUR = 1.1 USD

// Clean up zombie processes
void sigchld_handler(int s) {
    while(waitpid(-1, NULL, WNOHANG) > 0);
}

// Function to handle File Locking
int file_lock(int fd, int cmd, int type) {
    struct flock lock;
    lock.l_type = type;
    lock.l_whence = SEEK_SET;
    lock.l_start = 0;
    lock.l_len = 0; // 0 means lock the entire file
    return fcntl(fd, cmd, &lock);
}

// Transaction processing (Read -> Modify -> Rewrite pattern)
void process_transaction(Request req, Response *res) {
    FILE *fp;
    int fd;
    Account accounts[MAX_ACCOUNTS];
    int count = 0;
    int found_index = -1;

    // 1. Open file
    // 'r+' allows reading and writing.
    // If it fails (doesn't exist), use 'w+' to create it.
    fp = fopen(FILENAME, "r+");
    if (fp == NULL) {
        fp = fopen(FILENAME, "w+");
    }

    if (fp == NULL) {
        res->success = 0;
        strcpy(res->message, "Server Error: Cannot open database.");
        return;
    }

    fd = fileno(fp); // Convert FILE* to file descriptor for locking

    // --- CRITICAL SECTION: ACQUIRE LOCK (WAIT) ---
    file_lock(fd, F_SETLKW, F_WRLCK);

    // 2. Load all data into memory (Parsing Text)
    rewind(fp);
    while (count < MAX_ACCOUNTS && fscanf(fp, "%d %f %f", &accounts[count].id, &accounts[count].eur, &accounts[count].usd) == 3) {
        if (accounts[count].id == req.account_id) {
            found_index = count;
        }
        count++;
    }

    // 3. Processing Logic
    // LOGIN Case (Register new or Log in)
    if (req.type == LOGIN) {
        if (found_index == -1) {
            // New user
            if (count < MAX_ACCOUNTS) {
                accounts[count].id = req.account_id;
                accounts[count].eur = 0.0;
                accounts[count].usd = 0.0;
                found_index = count;
                count++;
                sprintf(res->message, "Welcome! New account created (ID: %d).", req.account_id);
            } else {
                res->success = 0;
                strcpy(res->message, "Server database is full.");
                file_lock(fd, F_SETLK, F_UNLCK);
                fclose(fp);
                return;
            }
        } else {
            sprintf(res->message, "Welcome back (ID: %d).", req.account_id);
        }
    }
    else if (found_index == -1) {
        // ID not found during a transaction attempt
        res->success = 0;
        strcpy(res->message, "Account ID not found.");
        file_lock(fd, F_SETLK, F_UNLCK);
        fclose(fp);
        return;
    }

    // Pointer to current account for convenience
    Account *acc = &accounts[found_index];
    res->success = 1;

    // Execute Operations
    if (req.type == DEPOSIT) {
        if (strcmp(req.currency, "EUR") == 0) acc->eur += req.amount;
        else if (strcmp(req.currency, "USD") == 0) acc->usd += req.amount;
        sprintf(res->message, "Deposit successful.");
    }
    else if (req.type == WITHDRAW) {
        if (strcmp(req.currency, "EUR") == 0) {
            if (acc->eur >= req.amount) acc->eur -= req.amount;
            else { res->success = 0; strcpy(res->message, "Insufficient EUR."); }
        } else {
            if (acc->usd >= req.amount) acc->usd -= req.amount;
            else { res->success = 0; strcpy(res->message, "Insufficient USD."); }
        }
    }
    else if (req.type == EXCHANGE) {
        if (strcmp(req.currency, "EUR") == 0 && strcmp(req.target_currency, "USD") == 0) {
            if (acc->eur >= req.amount) {
                acc->eur -= req.amount;
                acc->usd += req.amount * RATE_EUR_TO_USD;
                sprintf(res->message, "Exchanged %.2f EUR to USD.", req.amount);
            } else { res->success = 0; strcpy(res->message, "Insufficient EUR."); }
        }
        else if (strcmp(req.currency, "USD") == 0 && strcmp(req.target_currency, "EUR") == 0) {
            if (acc->usd >= req.amount) {
                acc->usd -= req.amount;
                acc->eur += req.amount / RATE_EUR_TO_USD;
                sprintf(res->message, "Exchanged %.2f USD to EUR.", req.amount);
            } else { res->success = 0; strcpy(res->message, "Insufficient USD."); }
        }
    }

    // Update response with new balances
    res->balance_eur = acc->eur;
    res->balance_usd = acc->usd;

    // 4. Rewrite the ENTIRE file
    // Unless it's just a GET_BALANCE, we must save changes
    if (req.type != GET_BALANCE || req.type == LOGIN) {
        rewind(fp);       // Go to start
        ftruncate(fd, 0); // Clear file contents

        for (int i = 0; i < count; i++) {
            fprintf(fp, "%d %.2f %.2f\n", accounts[i].id, accounts[i].eur, accounts[i].usd);
        }
        fflush(fp); // Ensure data is written to disk
    }

    // --- END CRITICAL SECTION: UNLOCK ---
    file_lock(fd, F_SETLK, F_UNLCK);
    fclose(fp);
}

void handle_client(int client_sock) {
    Request req;
    Response res;

    while (recv(client_sock, &req, sizeof(req), 0) > 0) {
        if (req.type == EXIT) break;
        process_transaction(req, &res);
        send(client_sock, &res, sizeof(res), 0);
    }

    close(client_sock);
    exit(0);
}

int main() {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size;
    int opt = 1;

    // Create Socket
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_sock, 10);

    // Signal handling to prevent zombies
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &sa, NULL);

    printf("Server running on port %d... (Data file: %s)\n", PORT, FILENAME);

    while (1) {
        addr_size = sizeof(client_addr);
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &addr_size);

        // Fork for each client
        if (fork() == 0) {
            close(server_sock); // Child does not need the listener
            handle_client(client_sock);
        }
        close(client_sock); // Parent closes client socket
    }
    return 0;
}