#ifndef PROJECT2_2026_COMMON_H
#define PROJECT2_2026_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>

#define PORT 8080
#define FILENAME "bank_data.txt"  // Data storage file
#define MAX_ACCOUNTS 100          // Max number of accounts in memory

// Request types
typedef enum {
    LOGIN,
    DEPOSIT,
    WITHDRAW,
    EXCHANGE,
    GET_BALANCE,
    EXIT
} RequestType;

// Request structure (Client -> Server)
typedef struct {
    RequestType type;
    int account_id;
    float amount;
    char currency[4];        // "EUR" or "USD"
    char target_currency[4]; // Target for exchange
} Request;

// Response structure (Server -> Client)
typedef struct {
    int success;            // 1 = Success, 0 = Error
    char message[256];      // Success or error message
    float balance_eur;
    float balance_usd;
} Response;

// Account structure (internal server use)
typedef struct {
    int id;
    float eur;
    float usd;
} Account;

#endif