/*
 * Bus Reservation System
 * A menu-driven C program with persistent passenger bookings.
 */

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOTAL_SEATS 32
#define NAME_LENGTH 80
#define DATA_FILE "bookings.txt"
#define TEMP_DATA_FILE "bookings.tmp"

typedef struct {
    int busNumber;
    char source[40];
    char destination[40];
    int totalSeats;
} Bus;

typedef struct {
    int bookingId;
    int seatNumber;
    char name[NAME_LENGTH];
    int age;
    char gender; /* M, F, or O */
} Passenger;

/* Dynamic array used to keep all active bookings in memory. */
typedef struct {
    Passenger *items;
    int count;
    int capacity;
    int nextBookingId;
} BookingList;

void displayMenu(void);
void displayBusDetails(const Bus *bus, const BookingList *bookings);
void displaySeats(const BookingList *bookings);
void bookSeat(BookingList *bookings);
void cancelBooking(BookingList *bookings);
void displayPassengers(const BookingList *bookings);
void searchPassenger(const BookingList *bookings);
int saveData(const BookingList *bookings);
void loadData(BookingList *bookings);
void freeBookings(BookingList *bookings);

static void printHeading(const char *title);
static void readLine(char *buffer, size_t size);
static void trimWhitespace(char *text);
static int readInt(const char *prompt, int min, int max);
static void readName(char *name, size_t size);
static char readGender(void);
static int ensureCapacity(BookingList *bookings);
static int findBookingBySeat(const BookingList *bookings, int seatNumber);
static int findBookingById(const BookingList *bookings, int bookingId);
static int availableSeats(const BookingList *bookings);
static void printPassenger(const Passenger *passenger);
static int containsIgnoreCase(const char *text, const char *query);

int main(void) {
    Bus bus = {1024, "Bengaluru", "Chennai", TOTAL_SEATS};
    BookingList bookings = {NULL, 0, 0, 1001};
    int choice;

    loadData(&bookings);

    for (;;) {
        displayMenu();
        choice = readInt("Enter your choice: ", 1, 7);

        switch (choice) {
            case 1:
                displayBusDetails(&bus, &bookings);
                break;
            case 2:
                displaySeats(&bookings);
                break;
            case 3:
                bookSeat(&bookings);
                break;
            case 4:
                cancelBooking(&bookings);
                break;
            case 5:
                displayPassengers(&bookings);
                break;
            case 6:
                searchPassenger(&bookings);
                break;
            case 7:
                /* Data is saved immediately after every successful change. */
                printf("\nThank you for using the Bus Reservation System.\n");
                freeBookings(&bookings);
                return 0;
        }
    }
}

void displayMenu(void) {
    printHeading("BUS RESERVATION SYSTEM");
    printf("1. View Bus Details\n");
    printf("2. View Available Seats\n");
    printf("3. Book a Seat\n");
    printf("4. Cancel Booking\n");
    printf("5. View Passenger Details\n");
    printf("6. Search Passenger\n");
    printf("7. Exit\n\n");
}

void displayBusDetails(const Bus *bus, const BookingList *bookings) {
    printHeading("BUS DETAILS");
    printf("Bus Number      : %d\n", bus->busNumber);
    printf("Source          : %s\n", bus->source);
    printf("Destination     : %s\n", bus->destination);
    printf("Total Seats     : %d\n", bus->totalSeats);
    printf("Available Seats : %d\n", availableSeats(bookings));
}

void displaySeats(const BookingList *bookings) {
    int seat;

    printHeading("SEAT LAYOUT");
    printf("Legend: A = Available, B = Booked\n\n");
    printf("                 [ DRIVER ]\n\n");

    for (seat = 1; seat <= TOTAL_SEATS; seat++) {
        printf("[ %02d %c ]", seat,
               findBookingBySeat(bookings, seat) == -1 ? 'A' : 'B');

        if (seat % 4 == 2) {
            printf("   ");
        } else if (seat % 4 == 0) {
            printf("\n");
        } else {
            printf(" ");
        }
    }

    printf("\nAvailable seats: %d of %d\n", availableSeats(bookings), TOTAL_SEATS);
}

void bookSeat(BookingList *bookings) {
    Passenger passenger;
    int index;

    if (bookings->count == TOTAL_SEATS) {
        printf("\nAll seats are booked. No new booking can be made.\n");
        return;
    }

    printHeading("BOOK A SEAT");
    readName(passenger.name, sizeof(passenger.name));
    passenger.age = readInt("Enter passenger age (1-120): ", 1, 120);
    passenger.gender = readGender();

    displaySeats(bookings);
    passenger.seatNumber = readInt("Choose an available seat number (1-32): ",
                                   1, TOTAL_SEATS);
    index = findBookingBySeat(bookings, passenger.seatNumber);
    if (index != -1) {
        printf("\nSeat %d is already booked by %s. Please choose another seat.\n",
               passenger.seatNumber, bookings->items[index].name);
        return;
    }

    if (!ensureCapacity(bookings)) {
        printf("\nBooking failed: unable to allocate memory.\n");
        return;
    }

    passenger.bookingId = bookings->nextBookingId;
    bookings->items[bookings->count++] = passenger;
    bookings->nextBookingId++;

    if (!saveData(bookings)) {
        bookings->count--;
        bookings->nextBookingId--;
        printf("\nBooking was not saved because the data file could not be updated.\n");
        return;
    }

    printf("\nBooking successful.\n");
    printf("Booking ID: %d | Seat Number: %d | Passenger: %s\n",
           passenger.bookingId, passenger.seatNumber, passenger.name);
    printf("Available seats remaining: %d\n", availableSeats(bookings));
}

void cancelBooking(BookingList *bookings) {
    int choice;
    int index;
    int value;
    Passenger cancelled;
    int i;

    if (bookings->count == 0) {
        printf("\nThere are no bookings to cancel.\n");
        return;
    }

    printHeading("CANCEL BOOKING");
    printf("1. Cancel using booking ID\n");
    printf("2. Cancel using seat number\n\n");
    choice = readInt("Choose cancellation method: ", 1, 2);

    if (choice == 1) {
        value = readInt("Enter booking ID: ", 1, INT_MAX);
        index = findBookingById(bookings, value);
        if (index == -1) {
            printf("\nNo active booking was found for booking ID %d.\n", value);
            return;
        }
    } else {
        value = readInt("Enter seat number (1-32): ", 1, TOTAL_SEATS);
        index = findBookingBySeat(bookings, value);
        if (index == -1) {
            printf("\nSeat %d is already available; it cannot be cancelled.\n", value);
            return;
        }
    }

    cancelled = bookings->items[index];
    for (i = index; i < bookings->count - 1; i++) {
        bookings->items[i] = bookings->items[i + 1];
    }
    bookings->count--;

    if (!saveData(bookings)) {
        for (i = bookings->count; i > index; i--) {
            bookings->items[i] = bookings->items[i - 1];
        }
        bookings->items[index] = cancelled;
        bookings->count++;
        printf("\nCancellation was not saved because the data file could not be updated.\n");
        return;
    }

    printf("\nBooking %d for %s (seat %d) has been cancelled.\n",
           cancelled.bookingId, cancelled.name, cancelled.seatNumber);
    printf("Available seats remaining: %d\n", availableSeats(bookings));
}

void displayPassengers(const BookingList *bookings) {
    int i;

    printHeading("BOOKED PASSENGERS");
    if (bookings->count == 0) {
        printf("No seats have been booked yet.\n");
        return;
    }

    printf("%-12s %-6s %-24s %-5s %-6s\n",
           "Booking ID", "Seat", "Name", "Age", "Gender");
    printf("--------------------------------------------------------------\n");
    for (i = 0; i < bookings->count; i++) {
        printf("%-12d %-6d %-24s %-5d %-6c\n",
               bookings->items[i].bookingId,
               bookings->items[i].seatNumber,
               bookings->items[i].name,
               bookings->items[i].age,
               bookings->items[i].gender);
    }
    printf("\nTotal booked seats: %d\n", bookings->count);
}

void searchPassenger(const BookingList *bookings) {
    int choice;
    int value;
    int index;
    char name[NAME_LENGTH];
    int i;
    int matches = 0;

    printHeading("SEARCH PASSENGER");
    if (bookings->count == 0) {
        printf("No active bookings are available to search.\n");
        return;
    }

    printf("1. Search by name\n");
    printf("2. Search by booking ID\n");
    printf("3. Search by seat number\n\n");
    choice = readInt("Choose search method: ", 1, 3);

    if (choice == 1) {
        readName(name, sizeof(name));
        for (i = 0; i < bookings->count; i++) {
            if (containsIgnoreCase(bookings->items[i].name, name)) {
                printPassenger(&bookings->items[i]);
                matches++;
            }
        }
        if (matches == 0) {
            printf("\nNo passenger name matching \"%s\" was found.\n", name);
        }
        return;
    }

    if (choice == 2) {
        value = readInt("Enter booking ID: ", 1, INT_MAX);
        index = findBookingById(bookings, value);
    } else {
        value = readInt("Enter seat number (1-32): ", 1, TOTAL_SEATS);
        index = findBookingBySeat(bookings, value);
    }

    if (index == -1) {
        printf("\nNo matching active booking was found.\n");
    } else {
        printPassenger(&bookings->items[index]);
    }
}

/* Save all current active bookings in a simple tab-separated text file. */
int saveData(const BookingList *bookings) {
    FILE *file;
    int i;

    file = fopen(TEMP_DATA_FILE, "w");
    if (file == NULL) {
        return 0;
    }

    if (fprintf(file, "BUS_RESERVATION_SYSTEM_V1\n%d\n%d\n",
                bookings->nextBookingId, bookings->count) < 0) {
        fclose(file);
        remove(TEMP_DATA_FILE);
        return 0;
    }

    for (i = 0; i < bookings->count; i++) {
        const Passenger *passenger = &bookings->items[i];
        if (fprintf(file, "%d\t%d\t%d\t%c\t%s\n",
                    passenger->bookingId, passenger->seatNumber,
                    passenger->age, passenger->gender, passenger->name) < 0) {
            fclose(file);
            remove(TEMP_DATA_FILE);
            return 0;
        }
    }

    if (fclose(file) != 0) {
        remove(TEMP_DATA_FILE);
        return 0;
    }

    /* On Windows, rename cannot replace an existing file, so remove it first. */
    if (remove(DATA_FILE) != 0 && errno != ENOENT) {
        remove(TEMP_DATA_FILE);
        return 0;
    }
    if (rename(TEMP_DATA_FILE, DATA_FILE) != 0) {
        return 0;
    }
    return 1;
}

/* Read saved records at startup and rebuild the in-memory seat status. */
void loadData(BookingList *bookings) {
    FILE *file;
    char line[256];
    char header[64];
    long savedNextId;
    Passenger passenger;
    int highestId = 1000;

    file = fopen(DATA_FILE, "r");
    if (file == NULL) {
        return; /* First run: there is no data file yet. */
    }

    if (fgets(header, sizeof(header), file) == NULL) {
        fclose(file);
        return;
    }
    trimWhitespace(header);
    if (strcmp(header, "BUS_RESERVATION_SYSTEM_V1") != 0 ||
        fgets(line, sizeof(line), file) == NULL) {
        fclose(file);
        return;
    }

    errno = 0;
    savedNextId = strtol(line, NULL, 10);
    if (errno == ERANGE || savedNextId < 1001 || savedNextId > INT_MAX) {
        savedNextId = 1001;
    }

    /* The third line is record count. Reading until EOF is safer if it is stale. */
    if (fgets(line, sizeof(line), file) == NULL) {
        fclose(file);
        return;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        int fields;
        trimWhitespace(line);
        fields = sscanf(line, "%d\t%d\t%d\t%c\t%79[^\n]",
                        &passenger.bookingId, &passenger.seatNumber,
                        &passenger.age, &passenger.gender, passenger.name);

        if (fields != 5 || passenger.bookingId < 1 ||
            passenger.seatNumber < 1 || passenger.seatNumber > TOTAL_SEATS ||
            passenger.age < 1 || passenger.age > 120 ||
            (passenger.gender != 'M' && passenger.gender != 'F' &&
             passenger.gender != 'O')) {
            continue; /* Ignore an invalid or damaged record. */
        }
        trimWhitespace(passenger.name);
        if (passenger.name[0] == '\0' ||
            findBookingBySeat(bookings, passenger.seatNumber) != -1 ||
            !ensureCapacity(bookings)) {
            continue;
        }

        bookings->items[bookings->count++] = passenger;
        if (passenger.bookingId > highestId) {
            highestId = passenger.bookingId;
        }
    }
    fclose(file);

    bookings->nextBookingId = (int)savedNextId;
    if (bookings->nextBookingId <= highestId) {
        bookings->nextBookingId = highestId + 1;
    }
}

void freeBookings(BookingList *bookings) {
    free(bookings->items);
    bookings->items = NULL;
    bookings->count = 0;
    bookings->capacity = 0;
}

static void printHeading(const char *title) {
    printf("\n========================================\n");
    printf("%s\n", title);
    printf("========================================\n");
}

static void readLine(char *buffer, size_t size) {
    int character;

    if (fgets(buffer, (int)size, stdin) == NULL) {
        printf("\nInput ended. The program will now close.\n");
        exit(EXIT_SUCCESS);
    }

    if (strchr(buffer, '\n') == NULL) {
        while ((character = getchar()) != '\n' && character != EOF) {
            /* Discard the remaining characters of an overlong line. */
        }
    }
    trimWhitespace(buffer);
}

static void trimWhitespace(char *text) {
    char *start = text;
    size_t length;

    while (isspace((unsigned char)*start)) {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }

    length = strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
}

static int readInt(const char *prompt, int min, int max) {
    char input[100];
    char *end;
    long value;

    for (;;) {
        printf("%s", prompt);
        readLine(input, sizeof(input));
        errno = 0;
        value = strtol(input, &end, 10);

        if (input[0] != '\0' && *end == '\0' && errno != ERANGE &&
            value >= min && value <= max) {
            return (int)value;
        }
        printf("Invalid input. Enter a whole number from %d to %d.\n", min, max);
    }
}

static void readName(char *name, size_t size) {
    for (;;) {
        printf("Enter passenger name: ");
        readLine(name, size);
        if (name[0] == '\0') {
            printf("Passenger name cannot be empty.\n");
        } else if (strchr(name, '\t') != NULL) {
            printf("Passenger name cannot contain a tab character.\n");
        } else {
            return;
        }
    }
}

static char readGender(void) {
    char input[20];

    for (;;) {
        printf("Enter gender (M/F/O): ");
        readLine(input, sizeof(input));
        if (strlen(input) == 1) {
            char gender = (char)toupper((unsigned char)input[0]);
            if (gender == 'M' || gender == 'F' || gender == 'O') {
                return gender;
            }
        }
        printf("Invalid gender. Enter M, F, or O.\n");
    }
}

static int ensureCapacity(BookingList *bookings) {
    Passenger *newItems;
    int newCapacity;

    if (bookings->count < bookings->capacity) {
        return 1;
    }

    newCapacity = bookings->capacity == 0 ? 8 : bookings->capacity * 2;
    if (newCapacity > TOTAL_SEATS) {
        newCapacity = TOTAL_SEATS;
    }
    if (newCapacity <= bookings->capacity) {
        return 0;
    }

    newItems = realloc(bookings->items, (size_t)newCapacity * sizeof(*newItems));
    if (newItems == NULL) {
        return 0;
    }
    bookings->items = newItems;
    bookings->capacity = newCapacity;
    return 1;
}

static int findBookingBySeat(const BookingList *bookings, int seatNumber) {
    int i;
    for (i = 0; i < bookings->count; i++) {
        if (bookings->items[i].seatNumber == seatNumber) {
            return i;
        }
    }
    return -1;
}

static int findBookingById(const BookingList *bookings, int bookingId) {
    int i;
    for (i = 0; i < bookings->count; i++) {
        if (bookings->items[i].bookingId == bookingId) {
            return i;
        }
    }
    return -1;
}

static int availableSeats(const BookingList *bookings) {
    return TOTAL_SEATS - bookings->count;
}

static void printPassenger(const Passenger *passenger) {
    printf("\nBooking ID : %d\n", passenger->bookingId);
    printf("Seat Number: %d\n", passenger->seatNumber);
    printf("Name       : %s\n", passenger->name);
    printf("Age        : %d\n", passenger->age);
    printf("Gender     : %c\n", passenger->gender);
}

static int containsIgnoreCase(const char *text, const char *query) {
    size_t queryLength = strlen(query);
    size_t i;
    size_t j;

    for (i = 0; text[i] != '\0'; i++) {
        for (j = 0; j < queryLength; j++) {
            if (text[i + j] == '\0' ||
                tolower((unsigned char)text[i + j]) !=
                    tolower((unsigned char)query[j])) {
                break;
            }
        }
        if (j == queryLength) {
            return 1;
        }
    }
    return 0;
}
