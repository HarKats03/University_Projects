cmake_minimum_required(VERSION 3.20)
project(University_Projects C)

set(CMAKE_C_STANDARD 11)

# 1. Σύστημα Βιβλιοπωλείου
add_executable(Bookstore Bookstore_System/main.c)

# 2. OS & Network Projects (Εδώ βάζουμε και το Shell και την Τράπεζα)
add_executable(Shell OS_Network_Projects/C_Shell/main.c)

# Η τράπεζα λογικά έχει 2 προγράμματα: ένα για τον client και ένα για τον server
add_executable(Bank_Server OS_Network_Projects/Bank_Client_Server/server.c)
add_executable(Bank_Client OS_Network_Projects/Bank_Client_Server/client.c)

# 3. Σύστημα Δημοπρασίας (Auction)
add_executable(Auctioneer Auction_System/auctioneer.c)
add_executable(Bidder Auction_System/bidder.c)
