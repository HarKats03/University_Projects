#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ----- Structs -----

// Represents a book entity
typedef struct book {
    char *title;
    int release_date;
    float price;
} book;

// Represents an author entity
typedef struct author {
    int writer_id;
    char *surname;
    char *name;
    int num_of_books;
} author;

// Join table (Associative entity) linking books to authors
typedef struct writes {
    char *title;
    int writer_id;
} writes;

// ----- Global Variables -----
// Dynamic arrays used as in-memory database
book *book_arr = NULL;
int book_count = 0;

author *author_arr = NULL;
int author_count = 0;

writes *writes_arr = NULL;
int writes_count = 0;

// ----- Helper Functions -----

// Safely allocates memory and copies a string
char *start_string(const char *src) {
    if (!src) return NULL;
    char *dest = malloc(strlen(src) + 1);
    if (dest) strcpy(dest, src);
    return dest;
}

// Reads input safely, removing the trailing newline
void read_string(char *buffer, int size) {
    fgets(buffer, size, stdin);
    buffer[strcspn(buffer, "\n")] = 0;
}

// ----- Search Functions -----

// Binary Search for Author by ID (Requires sorted array)
int binary_search_author_id(int id) {
    int left = 0, right = author_count - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (author_arr[mid].writer_id == id) return mid;
        if (author_arr[mid].writer_id < id) left = mid + 1;
        else right = mid - 1;
    }
    return -1;
}

// Binary Search for Book by Title (Requires sorted array)
int binary_search_book_title(char *title) {
    int left = 0, right = book_count - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        int res = strcmp(book_arr[mid].title, title);
        if (res == 0) return mid;
        if (res < 0) left = mid + 1;
        else right = mid - 1;
    }
    return -1;
}

// Search author by Surname (Linear search) and display their books
void search_author_by_surname() {
    char surname[100];
    printf("Enter Author Surname: ");
    read_string(surname, 100);

    int found = 0;
    for (int i = 0; i < author_count; i++) {
        if (strcmp(author_arr[i].surname, surname) == 0) {
            found = 1;
            printf("\n--- Author Found ---\n");
            printf("ID: %d | Name: %s %s | Books: %d\n",
                   author_arr[i].writer_id, author_arr[i].name, author_arr[i].surname, author_arr[i].num_of_books);

            // Find and display books linked to this author
            printf("Books written:\n");
            for (int j = 0; j < writes_count; j++) {
                if (writes_arr[j].writer_id == author_arr[i].writer_id) {
                    // Retrieve book details
                    int b_idx = binary_search_book_title(writes_arr[j].title);
                    if (b_idx != -1) {
                        printf("\t- %s (Year: %d, Price: %.2f)\n",
                               book_arr[b_idx].title, book_arr[b_idx].release_date, book_arr[b_idx].price);
                    }
                }
            }
        }
    }
    if (!found) printf("No author found with surname: %s\n", surname);
}

// Search for a book and display its details and authors
void search_book_display() {
    char title[100];
    printf("Enter Book Title: ");
    read_string(title, 100);

    int idx = binary_search_book_title(title);
    if (idx == -1) {
        printf("Book not found.\n");
        return;
    }

    printf("\n--- Book Details ---\n");
    printf("Title: %s\nYear: %d\nPrice: %.2f\n",
           book_arr[idx].title, book_arr[idx].release_date, book_arr[idx].price);

    printf("Authors:\n");
    for (int i = 0; i < writes_count; i++) {
        if (strcmp(writes_arr[i].title, title) == 0) {
            int a_idx = binary_search_author_id(writes_arr[i].writer_id);
            if (a_idx != -1) {
                printf("\t- %s %s\n", author_arr[a_idx].name, author_arr[a_idx].surname);
            }
        }
    }
}

// ----- Insert Functions -----

// Insert into 'writes' array maintaining sort order (by ID, then Title)
void insert_into_writes(int writer_id, char *title) {
    writes_arr = realloc(writes_arr, (writes_count + 1) * sizeof(writes));

    int i = writes_count - 1;
    // Shift elements to find correct insertion spot
    while (i >= 0) {
        if (writes_arr[i].writer_id > writer_id) {
            writes_arr[i + 1] = writes_arr[i];
            i--;
        } else if (writes_arr[i].writer_id == writer_id) {
            if (strcmp(writes_arr[i].title, title) > 0) {
                writes_arr[i + 1] = writes_arr[i];
                i--;
            } else {
                break;
            }
        } else {
            break;
        }
    }

    writes_arr[i + 1].writer_id = writer_id;
    writes_arr[i + 1].title = start_string(title);
    writes_count++;
}

// Insert new author and generate ID
int insert_author(char *name, char *surname) {
    char temp_name[100], temp_surname[100];
    // Prompt user if arguments are NULL
    if (name == NULL || surname == NULL) {
        printf("Enter Surname: "); read_string(temp_surname, 100);
        printf("Enter Name: "); read_string(temp_name, 100);
        name = temp_name;
        surname = temp_surname;
    }

    // Generate Auto-Increment ID
    int new_id = 1;
    if (author_count > 0) new_id = author_arr[author_count - 1].writer_id + 1;

    author_arr = realloc(author_arr, (author_count + 1) * sizeof(author));

    // Append to end (ID is always increasing)
    author_arr[author_count].writer_id = new_id;
    author_arr[author_count].name = start_string(name);
    author_arr[author_count].surname = start_string(surname);
    author_arr[author_count].num_of_books = 0;

    author_count++;
    printf("Author %s %s inserted with ID: %d\n", name, surname, new_id);
    return new_id;
}

// Insert new book and link to authors
void insert_book() {
    char title[100];
    int year;
    float price;
    int num_authors;

    printf("Enter Title: "); read_string(title, 100);

    if (binary_search_book_title(title) != -1) {
        printf("Book already exists!\n");
        return;
    }

    printf("Enter Release Date (Year): "); scanf("%d", &year);
    printf("Enter Price: "); scanf("%f", &price);
    printf("How many authors? "); scanf("%d", &num_authors);
    getchar(); // Consume newline

    // Insert into book_arr (maintain sort order by title)
    book_arr = realloc(book_arr, (book_count + 1) * sizeof(book));
    int i = book_count - 1;
    while (i >= 0 && strcmp(book_arr[i].title, title) > 0) {
        book_arr[i + 1] = book_arr[i];
        i--;
    }
    book_arr[i + 1].title = start_string(title);
    book_arr[i + 1].release_date = year;
    book_arr[i + 1].price = price;
    book_count++;

    // Handle Authors
    for (int k = 0; k < num_authors; k++) {
        char auth_surname[100];
        printf("Enter Surname for author %d: ", k + 1);
        read_string(auth_surname, 100);

        // Check if author exists
        int found_id = -1;
        for (int a = 0; a < author_count; a++) {
            if (strcmp(author_arr[a].surname, auth_surname) == 0) {
                found_id = author_arr[a].writer_id;
                author_arr[a].num_of_books++;
                break;
            }
        }

        // If not found, create new author
        if (found_id == -1) {
            printf("Author not found. Creating new entry.\n");
            char auth_name[100];
            printf("Enter Name for new author: ");
            read_string(auth_name, 100);
            found_id = insert_author(auth_name, auth_surname);
            author_arr[author_count-1].num_of_books = 1; // Update count for new author
        }

        // Link book to author in 'writes'
        insert_into_writes(found_id, title);
    }
    printf("Book added successfully!\n");
}

// ----- Delete Functions -----

// Remove specific index from 'writes' array
void remove_from_writes(int index) {
    free(writes_arr[index].title);
    for (int i = index; i < writes_count - 1; i++) {
        writes_arr[i] = writes_arr[i+1];
    }
    writes_count--;
    writes_arr = realloc(writes_arr, writes_count * sizeof(writes));
}

// Delete Book and clean up relationships
void delete_book() {
    char title[100];
    printf("Enter Book Title to delete: "); read_string(title, 100);

    int idx = binary_search_book_title(title);
    if (idx == -1) {
        printf("Book not found.\n");
        return;
    }

    // Remove from book_arr
    free(book_arr[idx].title);
    for (int i = idx; i < book_count - 1; i++) {
        book_arr[i] = book_arr[i+1];
    }
    book_count--;
    book_arr = realloc(book_arr, book_count * sizeof(book));

    // Remove from writes_arr and update author stats
    for (int i = 0; i < writes_count; i++) {
        if (strcmp(writes_arr[i].title, title) == 0) {
            // Decrement book count for the author
            int a_idx = binary_search_author_id(writes_arr[i].writer_id);
            if (a_idx != -1) author_arr[a_idx].num_of_books--;

            remove_from_writes(i);
            i--; // Adjust index after deletion
        }
    }
    printf("Book deleted.\n");
}

// Delete Author and handle monographs (books with only this author)
void delete_author() {
    int id;
    printf("Enter Author ID to delete: "); scanf("%d", &id);
    getchar();

    int idx = binary_search_author_id(id);
    if (idx == -1) {
        printf("Author not found.\n");
        return;
    }

    // Check books written by this author
    for (int i = 0; i < writes_count; i++) {
        if (writes_arr[i].writer_id == id) {
            char *current_title = writes_arr[i].title;

            // Check if this book has OTHER authors
            int is_monograph = 1;
            for (int k = 0; k < writes_count; k++) {
                if (strcmp(writes_arr[k].title, current_title) == 0 && writes_arr[k].writer_id != id) {
                    is_monograph = 0;
                    break;
                }
            }

            // If it's a monograph, delete the book entirely from book_arr
            if (is_monograph) {
                int b_idx = binary_search_book_title(current_title);
                if (b_idx != -1) {
                    printf("Deleting monograph: %s\n", current_title);
                    free(book_arr[b_idx].title);
                    for (int m = b_idx; m < book_count - 1; m++) book_arr[m] = book_arr[m+1];
                    book_count--;
                    book_arr = realloc(book_arr, book_count * sizeof(book));
                }
            }
        }
    }

    // Remove author entries from 'writes'
    for (int i = 0; i < writes_count; i++) {
        if (writes_arr[i].writer_id == id) {
            remove_from_writes(i);
            i--;
        }
    }

    // Remove from author_arr
    free(author_arr[idx].name);
    free(author_arr[idx].surname);
    for (int i = idx; i < author_count - 1; i++) {
        author_arr[i] = author_arr[i+1];
    }
    author_count--;
    author_arr = realloc(author_arr, author_count * sizeof(author));

    printf("Author deleted.\n");
}

// ----- File I/O -----

// Load database from text files
void load_data() {
    FILE *fp;
    char buffer[256];

    // Load Authors
    fp = fopen("authors.txt", "r");
    if (fp) {
        if (fscanf(fp, "%d", &author_count) == 1 && author_count > 0) {
            author_arr = malloc(author_count * sizeof(author));
            for (int i = 0; i < author_count; i++) {
                fscanf(fp, "%d %s %s %d", &author_arr[i].writer_id, buffer, buffer+128, &author_arr[i].num_of_books);
                author_arr[i].surname = start_string(buffer);
                author_arr[i].name = start_string(buffer+128);
            }
        }
        fclose(fp);
    }

    // Load Books
    fp = fopen("books.txt", "r");
    if (fp) {
        if (fscanf(fp, "%d", &book_count) == 1 && book_count > 0) {
            book_arr = malloc(book_count * sizeof(book));
            for (int i = 0; i < book_count; i++) {
                fgetc(fp); // skip newline
                fgets(buffer, 256, fp);
                buffer[strcspn(buffer, "\n")] = 0; // trim newline
                book_arr[i].title = start_string(buffer);
                fscanf(fp, "%d %f", &book_arr[i].release_date, &book_arr[i].price);
            }
        }
        fclose(fp);
    }

    // Load Writes
    fp = fopen("writes.txt", "r");
    if (fp) {
        if (fscanf(fp, "%d", &writes_count) == 1 && writes_count > 0) {
            writes_arr = malloc(writes_count * sizeof(writes));
            for (int i = 0; i < writes_count; i++) {
                fscanf(fp, "%d ", &writes_arr[i].writer_id);
                fgets(buffer, 256, fp);
                buffer[strcspn(buffer, "\n")] = 0;
                writes_arr[i].title = start_string(buffer);
            }
        }
        fclose(fp);
    }
}

// Save database to text files
void save_data() {
    FILE *fp;

    // Save Authors
    fp = fopen("authors.txt", "w");
    fprintf(fp, "%d\n", author_count);
    for (int i = 0; i < author_count; i++) {
        fprintf(fp, "%d %s %s %d\n", author_arr[i].writer_id, author_arr[i].surname, author_arr[i].name, author_arr[i].num_of_books);
    }
    fclose(fp);

    // Save Books
    fp = fopen("books.txt", "w");
    fprintf(fp, "%d\n", book_count);
    for (int i = 0; i < book_count; i++) {
        fprintf(fp, "%s\n%d %f\n", book_arr[i].title, book_arr[i].release_date, book_arr[i].price);
    }
    fclose(fp);

    // Save Writes
    fp = fopen("writes.txt", "w");
    fprintf(fp, "%d\n", writes_count);
    for (int i = 0; i < writes_count; i++) {
        fprintf(fp, "%d %s\n", writes_arr[i].writer_id, writes_arr[i].title);
    }
    fclose(fp);
}

// ----- Main -----

int main()
{

    load_data();
    int choice;

    do {
        printf("\n--- Bookstore Menu ---\n");
        printf("1. Insert new writer record\n");
        printf("2. Insert new book record\n");
        printf("3. Search a writer record\n");
        printf("4. Search a book record\n");
        printf("5. Delete a writer record\n");
        printf("6. Delete a book record\n");
        printf("7. Exit\n");
        printf("Choice: ");
        scanf("%d", &choice);
        getchar(); // consume newline

        switch (choice) {
            case 1: insert_author(NULL, NULL); break;
            case 2: insert_book(); break;
            case 3: search_author_by_surname(); break;
            case 4: search_book_display(); break;
            case 5: delete_author(); break;
            case 6: delete_book(); break;
            case 7: save_data(); printf("Data saved. Exiting...\n"); break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 7);

    // Free all allocated memory
    for(int i=0; i<book_count; i++) free(book_arr[i].title);
    free(book_arr);
    for(int i=0; i<author_count; i++) { free(author_arr[i].name); free(author_arr[i].surname); }
    free(author_arr);
    for(int i=0; i<writes_count; i++) free(writes_arr[i].title);
    free(writes_arr);

    return 0;
    }