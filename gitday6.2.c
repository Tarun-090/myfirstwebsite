#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BOOKS_FILE "books.txt"
#define TRANSACTIONS_FILE "transactions.txt"
#define MAX_BOOKS 1000
#define TITLE_LENGTH 100
#define AUTHOR_LENGTH 100
#define INPUT_LENGTH 256

typedef struct {
    int id;
    char title[TITLE_LENGTH];
    char author[AUTHOR_LENGTH];
    int total_copies;
    int available_copies;
} Book;

static Book books[MAX_BOOKS];
static size_t book_count = 0;

static int read_line(const char *prompt, char *buffer, size_t size) {
    size_t length;

    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
    } else {
        int character;
        while ((character = getchar()) != '\n' && character != EOF) {
        }
        fprintf(stderr, "Input is too long. Please try again.\n");
        buffer[0] = '\0';
    }

    return 1;
}

static int read_integer(const char *prompt, int *value) {
    char input[INPUT_LENGTH];
    char *end;
    long parsed;

    if (!read_line(prompt, input, sizeof(input))) {
        return 0;
    }

    if (input[0] == '\0') {
        return -1;
    }

    errno = 0;
    parsed = strtol(input, &end, 10);
    if (errno != 0 || end == input || *end != '\0' ||
        parsed < 0 || parsed > 2147483647L) {
        fprintf(stderr, "Please enter a valid non-negative whole number.\n");
        return -1;
    }

    *value = (int)parsed;
    return 1;
}

static int has_delimiter_or_control(const char *text) {
    const unsigned char *character = (const unsigned char *)text;

    while (*character != '\0') {
        if (*character == '|' || *character == '\r' || *character == '\n') {
            return 1;
        }
        character++;
    }

    return 0;
}

static int find_book_index(int id) {
    size_t index;

    for (index = 0; index < book_count; index++) {
        if (books[index].id == id) {
            return (int)index;
        }
    }

    return -1;
}

static int load_books(void) {
    FILE *file = fopen(BOOKS_FILE, "r");
    char line[INPUT_LENGTH];
    unsigned long line_number = 0;

    if (file == NULL) {
        if (errno == ENOENT) {
            return 1;
        }
        perror("Could not open books file");
        return 0;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        Book book;
        int consumed = 0;
        size_t length = strlen(line);

        line_number++;
        if (length > 0 && line[length - 1] == '\n') {
            line[length - 1] = '\0';
        } else if (!feof(file)) {
            fprintf(stderr, "Line %lu is too long.\n", line_number);
            fclose(file);
            return 0;
        }

        if (sscanf(line, "%d|%99[^|]|%99[^|]|%d|%d%n",
                   &book.id, book.title, book.author, &book.total_copies,
                   &book.available_copies, &consumed) != 5 ||
            line[consumed] != '\0' || book.id <= 0 ||
            book.total_copies < 0 || book.available_copies < 0 ||
            book.available_copies > book.total_copies ||
            find_book_index(book.id) >= 0) {
            fprintf(stderr, "Invalid or duplicate book record on line %lu.\n", line_number);
            fclose(file);
            return 0;
        }

        if (book_count >= MAX_BOOKS) {
            fprintf(stderr, "Maximum book capacity reached.\n");
            fclose(file);
            return 0;
        }

        books[book_count++] = book;
    }

    if (ferror(file)) {
        perror("Error reading books file");
        fclose(file);
        return 0;
    }

    if (fclose(file) != 0) {
        perror("Could not close books file");
        return 0;
    }

    return 1;
}

static int save_books(void) {
    FILE *file = fopen(BOOKS_FILE, "w");
    size_t index;

    if (file == NULL) {
        perror("Could not save books file");
        return 0;
    }

    for (index = 0; index < book_count; index++) {
        if (fprintf(file, "%d|%s|%s|%d|%d\n",
                    books[index].id, books[index].title, books[index].author,
                    books[index].total_copies, books[index].available_copies) < 0) {
            perror("Could not write books file");
            fclose(file);
            return 0;
        }
    }

    if (fclose(file) != 0) {
        perror("Could not close books file");
        return 0;
    }

    return 1;
}

static int append_transaction(const char *action, const Book *book, int quantity) {
    FILE *file = fopen(TRANSACTIONS_FILE, "a");
    time_t now;
    struct tm *local_time;
    char timestamp[32];

    if (file == NULL) {
        perror("Could not open transaction log");
        return 0;
    }

    now = time(NULL);
    local_time = localtime(&now);
    if (local_time == NULL ||
        strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", local_time) == 0) {
        fprintf(stderr, "Could not format transaction timestamp.\n");
        fclose(file);
        return 0;
    }

    if (fprintf(file, "%s|%s|%d|%d|%s\n", timestamp, action, book->id,
                quantity, book->title) < 0) {
        perror("Could not write transaction log");
        fclose(file);
        return 0;
    }

    if (fclose(file) != 0) {
        perror("Could not close transaction log");
        return 0;
    }

    return 1;
}

static void print_book(const Book *book) {
    printf("%-6d %-30s %-25s %6d %10d\n",
           book->id, book->title, book->author,
           book->total_copies, book->available_copies);
}

static void print_table_header(void) {
    printf("%-6s %-30s %-25s %6s %10s\n", "ID", "Title", "Author", "Total", "Available");
    printf("---------------------------------------------------------------------------------\n");
}

static void add_book(void) {
    Book book;
    int result;

    if (book_count >= MAX_BOOKS) {
        fprintf(stderr, "The library has reached its book-record limit.\n");
        return;
    }

    result = read_integer("Book ID: ", &book.id);
    if (result == 0) {
        return;
    }
    if (result < 0 || book.id == 0) {
        fprintf(stderr, "Book ID must be a positive whole number.\n");
        return;
    }

    if (find_book_index(book.id) >= 0) {
        fprintf(stderr, "A book with that ID already exists.\n");
        return;
    }

    if (!read_line("Title: ", book.title, sizeof(book.title)) ||
        !read_line("Author: ", book.author, sizeof(book.author))) {
        return;
    }

    if (book.title[0] == '\0' || book.author[0] == '\0' ||
        has_delimiter_or_control(book.title) ||
        has_delimiter_or_control(book.author)) {
        fprintf(stderr, "Title and author are required and cannot contain '|'.\n");
        return;
    }

    result = read_integer("Total copies: ", &book.total_copies);
    if (result == 0) {
        return;
    }
    if (result < 0) {
        return;
    }

    book.available_copies = book.total_copies;
    books[book_count++] = book;

    if (!save_books()) {
        book_count--;
        return;
    }

    printf("Book added.\n");
}

static void list_books(void) {
    size_t index;

    if (book_count == 0) {
        printf("No books in the library.\n");
        return;
    }

    print_table_header();
    for (index = 0; index < book_count; index++) {
        print_book(&books[index]);
    }
}

static int contains_case_insensitive(const char *text, const char *query) {
    size_t text_index;

    for (text_index = 0; text[text_index] != '\0'; text_index++) {
        size_t query_index = 0;
        while (query[query_index] != '\0' &&
               text[text_index + query_index] != '\0' &&
               tolower((unsigned char)text[text_index + query_index]) ==
               tolower((unsigned char)query[query_index])) {
            query_index++;
        }
        if (query[query_index] == '\0') {
            return 1;
        }
    }

    return 0;
}

static void search_books(void) {
    char query[INPUT_LENGTH];
    size_t index;
    int matches = 0;

    if (!read_line("Search title or author: ", query, sizeof(query))) {
        return;
    }

    if (query[0] == '\0') {
        fprintf(stderr, "Search text cannot be empty.\n");
        return;
    }

    for (index = 0; index < book_count; index++) {
        if (contains_case_insensitive(books[index].title, query) ||
            contains_case_insensitive(books[index].author, query)) {
            if (!matches) {
                print_table_header();
            }
            print_book(&books[index]);
            matches = 1;
        }
    }

    if (!matches) {
        printf("No matching books found.\n");
    }
}

static void update_copies(const char *action) {
    int id;
    int quantity;
    int index;
    int result;
    int previous_available;
    const char *log_action;

    result = read_integer("Book ID: ", &id);
    if (result == 0) {
        return;
    }
    if (result < 0 || id == 0) {
        fprintf(stderr, "Book ID must be a positive whole number.\n");
        return;
    }

    index = find_book_index(id);
    if (index < 0) {
        printf("Book not found.\n");
        return;
    }

    result = read_integer("Quantity: ", &quantity);
    if (result == 0) {
        return;
    }
    if (result < 0) {
        fprintf(stderr, "Quantity must be a positive whole number.\n");
        return;
    }

    if (quantity == 0) {
        fprintf(stderr, "Quantity must be greater than zero.\n");
        return;
    }

    previous_available = books[index].available_copies;

    if (strcmp(action, "BORROW") == 0) {
        if (quantity > books[index].available_copies) {
            fprintf(stderr, "Not enough available copies.\n");
            return;
        }
        books[index].available_copies -= quantity;
        log_action = "BORROW";
    } else {
        if (quantity > books[index].total_copies - books[index].available_copies) {
            fprintf(stderr, "Return quantity exceeds the number currently borrowed.\n");
            return;
        }
        books[index].available_copies += quantity;
        log_action = "RETURN";
    }

    if (!save_books()) {
        books[index].available_copies = previous_available;
        return;
    }

    if (!append_transaction(log_action, &books[index], quantity)) {
        return;
    }

    printf("%s recorded. %d copies now available.\n",
           strcmp(log_action, "BORROW") == 0 ? "Borrow" : "Return",
           books[index].available_copies);
}

static void show_transactions(void) {
    FILE *file = fopen(TRANSACTIONS_FILE, "r");
    char line[INPUT_LENGTH];

    if (file == NULL) {
        if (errno == ENOENT) {
            printf("No transactions have been recorded.\n");
            return;
        }
        perror("Could not open transaction log");
        return;
    }

    printf("Timestamp           | Action | ID | Qty | Title\n");
    printf("------------------------------------------------------------\n");
    while (fgets(line, sizeof(line), file) != NULL) {
        fputs(line, stdout);
    }

    if (ferror(file)) {
        perror("Could not read transaction log");
    }

    fclose(file);
}

int main(void) {
    int choice;
    int result;

    if (!load_books()) {
        return EXIT_FAILURE;
    }

    for (;;) {
        printf("\n=== Library Management System ===\n");
        printf("1. Add book\n");
        printf("2. List books\n");
        printf("3. Search books\n");
        printf("4. Borrow copies\n");
        printf("5. Return copies\n");
        printf("6. View transaction log\n");
        printf("0. Exit\n");

        result = read_integer("Choose an option: ", &choice);
        if (result == 0) {
            printf("\nGoodbye.\n");
            break;
        }
        if (result < 0) {
            continue;
        }

        switch (choice) {
            case 1:
                add_book();
                break;
            case 2:
                list_books();
                break;
            case 3:
                search_books();
                break;
            case 4:
                update_copies("BORROW");
                break;
            case 5:
                update_copies("RETURN");
                break;
            case 6:
                show_transactions();
                break;
            case 0:
                printf("Goodbye.\n");
                return EXIT_SUCCESS;
            default:
                printf("Unknown option. Please choose from the menu.\n");
                break;
        }
    }

    return EXIT_SUCCESS;
}