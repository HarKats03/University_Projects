#include "common.h"

void print_menu() {
    printf("\n=== BANKING SYSTEM ===\n");
    printf("1. Deposit\n");
    printf("2. Withdraw\n");
    printf("3. Exchange\n");
    printf("4. Refresh Balance\n");
    printf("5. Exit\n");
    printf("Select option: ");
}

int main() {
    int sock;
    struct sockaddr_in server_addr;
    Request req;
    Response res;
    int my_id;

    // Create Socket
    sock = socket(AF_INET, SOCK_STREAM, 0);
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // Localhost

    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection to server failed");
        return 1;
    }

    printf("Enter your Account ID: ");
    scanf("%d", &my_id);

    // Send LOGIN request
    req.type = LOGIN;
    req.account_id = my_id;
    send(sock, &req, sizeof(req), 0);
    recv(sock, &res, sizeof(res), 0);

    printf("Server: %s\n", res.message);
    printf("Balance: %.2f EUR | %.2f USD\n", res.balance_eur, res.balance_usd);

    int choice;
    while (1) {
        print_menu();
        scanf("%d", &choice);
        req.account_id = my_id;

        if (choice == 1) { // Deposit
            req.type = DEPOSIT;
            printf("Amount: "); scanf("%f", &req.amount);
            printf("Currency (EUR or USD): "); scanf("%s", req.currency);
        }
        else if (choice == 2) { // Withdraw
            req.type = WITHDRAW;
            printf("Amount: "); scanf("%f", &req.amount);
            printf("Currency (EUR or USD): "); scanf("%s", req.currency);
        }
        else if (choice == 3) { // Exchange
            req.type = EXCHANGE;
            printf("Amount to SELL: "); scanf("%f", &req.amount);
            printf("Currency to SELL (EUR or USD): "); scanf("%s", req.currency);

            // Automatically determine target currency
            if(strcmp(req.currency, "EUR") == 0) strcpy(req.target_currency, "USD");
            else strcpy(req.target_currency, "EUR");
        }
        else if (choice == 4) { // Balance
            req.type = GET_BALANCE;
        }
        else if (choice == 5) { // Exit
            req.type = EXIT;
            send(sock, &req, sizeof(req), 0);
            break;
        }
        else {
            printf("Invalid selection.\n");
            continue;
        }

        // Send and Receive
        send(sock, &req, sizeof(req), 0);
        recv(sock, &res, sizeof(res), 0);

        if (res.success) printf("\n>> SUCCESS: %s\n", res.message);
        else printf("\n>> ERROR: %s\n", res.message);

        printf(">> NEW BALANCE: %.2f EUR | %.2f USD\n", res.balance_eur, res.balance_usd);
    }

    close(sock);
    return 0;
}