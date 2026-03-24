# University Projects Portfolio 🎓

Welcome to my university projects repository! This repository contains a collection of academic projects developed in **C**, demonstrating my understanding of core computer science concepts, including Operating Systems, Network Programming, Inter-Process Communication (IPC), and Data Structures.

## 📂 Repository Structure

All projects are organized into their respective folders and are configured to build easily using **CMake**.

### 1. Bookstore Management System (`/Bookstore_System`)
An in-memory relational database system for managing a bookstore's inventory and authors.
* **Key Concepts:** Dynamic Memory Allocation, Many-to-Many Relationships, Binary Search, File I/O (Persistence), CRUD Operations.

### 2. Custom C Shell (`/OS_Network_Projects/C_Shell`)
A custom command-line interpreter that mimics the basic behavior of standard UNIX shells.
* **Key Concepts:** Process Creation (`fork`, `execvp`), I/O Redirection (`>`, `<`, `>>`), Piping (`|`), and Process Synchronization (`waitpid`).

### 3. Client-Server Banking System (`/OS_Network_Projects/Bank_Client_Server`)
A concurrent network banking system that allows multiple clients to connect and perform transactions simultaneously.
* **Key Concepts:** Network Sockets (TCP/IP), Concurrent Servers (forking), POSIX File Locking (`fcntl`), avoiding Zombie Processes.

### 4. Auction System (`/Auction_System`)
A multi-process auction simulation where bidders compete for items managed by an auctioneer.
* **Key Concepts:** Inter-Process Communication (IPC), Shared Memory (`shmget`, `shmat`), and Process Synchronization using Semaphores.

## 🚀 How to Build and Run

This entire repository is set up as a single CMake project. To run any of the tools:

1. Open the root folder (`University_Projects`) in an IDE like **CLion**.
2. The IDE will automatically read the `CMakeLists.txt` file.
3. Select the desired executable (e.g., `Shell`, `Bookstore`, `Auctioneer`, `Bidder`, `Bank_Server`, `Bank_Client`) from the run configurations dropdown.
4. Build and Run!