# Bus Reservation System | C

A complete, menu-driven command-line application for a single 32-seat bus. It lets the user view the bus and seat layout, create reservations, cancel them, list passengers, and search active bookings. Booking data is saved locally and restored when the program is launched again.

## Folder structure

```text
BusReservationSystem/
├── bus_reservation.c    # Complete C source code
├── README.md            # Build instructions, explanations, tests, and interview preparation
└── bookings.txt         # Created automatically after the first booking
```

`bookings.txt` is deliberately not included initially. Start with an empty project, and the program will create the file after a successful booking. To reset the demo data, close the program and delete `bookings.txt`.

## Compile and run

Open a terminal in this project folder.

### GCC / MinGW (Windows, Linux, or macOS)

```bash
gcc -std=c11 -Wall -Wextra -pedantic bus_reservation.c -o bus_reservation
```

On Windows, run:

```powershell
.\bus_reservation.exe
```

On Linux or macOS, run:

```bash
./bus_reservation
```

### Microsoft Visual C compiler (Developer PowerShell)

```powershell
cl /W4 /TC bus_reservation.c /Febus_reservation.exe
.\bus_reservation.exe
```

## Main features

1. View fixed bus details: number, route, total seats, and remaining seats.
2. Show all 32 seats in a 2 + aisle + 2 layout. `A` means available and `B` means booked.
3. Book one available seat with a name, age, gender, and automatically generated booking ID.
4. Cancel an active booking by booking ID or by seat number.
5. List every active passenger booking in a clean table.
6. Search by a full or partial passenger name (case-insensitive), booking ID, or seat number.
7. Keep data after closing the program using a text file.

## Data structures

`Bus` stores the basic, fixed information for the bus: number, source, destination, and total seats.

`Passenger` stores one reservation: booking ID, selected seat number, name, age, and gender.

`BookingList` is a wrapper around a dynamic `Passenger` array. It tracks the number of active bookings, allocated capacity, and the next booking ID. The program expands the array with `realloc` when necessary, up to the 32-seat limit.

Seat availability is calculated from the passenger list. A seat is booked if a passenger record has that seat number. This keeps the display and the saved records consistent without duplicating state in a second array.

## Major functions

| Function | Responsibility |
| --- | --- |
| `displayMenu()` | Prints the seven user actions. |
| `displayBusDetails()` | Shows the bus route, capacity, and calculated availability. |
| `displaySeats()` | Draws the 32-seat layout and labels each seat `A` or `B`. |
| `bookSeat()` | Validates passenger input, rejects occupied seats, creates the booking ID, and saves the record. |
| `cancelBooking()` | Finds an active booking by ID or seat, removes it, and saves the change. |
| `displayPassengers()` | Prints all active bookings in a table. |
| `searchPassenger()` | Searches by case-insensitive name, booking ID, or seat number. |
| `saveData()` | Writes current bookings to a temporary file and replaces the data file after a successful write. |
| `loadData()` | Reads records at startup, validates them, and rebuilds the dynamic list. |
| `ensureCapacity()` | Uses `realloc` to grow the dynamic passenger array safely. |

## File handling and persistence

The program stores data in `bookings.txt` in the directory from which you run it. It is a simple text file so it is easy to inspect. Its first lines contain a format label, the next booking ID, and the record count. Each remaining line holds one passenger record using tab-separated fields.

At startup, `loadData()` opens the file in read mode. It accepts valid records only, rejects duplicate seat numbers or malformed data, and sets the next booking ID after the highest saved ID.

After every successful booking or cancellation, `saveData()` first writes all current records to `bookings.tmp`. Once that write is complete, it replaces `bookings.txt`. This avoids treating a partially written file as a successful save. If saving fails, the in-memory booking/cancellation is rolled back and the user is told it was not saved.

## Input validation

The program validates all menu choices and numeric input with `strtol`, rather than trusting `scanf`. It handles non-numbers, decimals, blank input, and out-of-range numbers without crashing. It also rejects:

- empty passenger names;
- age outside 1–120;
- gender other than M, F, or O;
- seat numbers outside 1–32;
- an already booked seat;
- cancellation of an available seat;
- a booking ID that is not active.

## C concepts demonstrated

- **Structures:** `Bus`, `Passenger`, and `BookingList` group related information.
- **Arrays:** a dynamically allocated `Passenger` array holds active reservations; character arrays hold text.
- **Functions:** each menu action and supporting task is separated into a focused function.
- **Pointers:** functions receive pointers to structures, and the booking array is accessed through a `Passenger *` pointer.
- **Strings:** names are read with `fgets`, trimmed, displayed, persisted, and searched case-insensitively.
- **Conditionals and loops:** validate inputs, find a booking, draw the seat layout, and process menu actions.
- **Dynamic memory:** `realloc` increases the booking list capacity as bookings are added; `free` releases it on exit.
- **File handling:** `fopen`, `fgets`, `fprintf`, `fclose`, `rename`, and `remove` maintain persistent data.

## Sample session

```text
========================================
BUS RESERVATION SYSTEM
========================================
1. View Bus Details
2. View Available Seats
3. Book a Seat
4. Cancel Booking
5. View Passenger Details
6. Search Passenger
7. Exit

Enter your choice: 3
Enter passenger name: Ananya Sharma
Enter passenger age (1-120): 22
Enter gender (M/F/O): F
Choose an available seat number (1-32): 5

Booking successful.
Booking ID: 1001 | Seat Number: 5 | Passenger: Ananya Sharma
Available seats remaining: 31
```

## Manual test cases

Run each test from a clean program session. For the first test, remember the displayed booking ID (normally `1001` on a fresh data file).

| Test | Steps / input | Expected result |
| --- | --- | --- |
| Successful booking | `3`, `Ananya Sharma`, `22`, `F`, `5` | Booking ID is generated; seat 5 becomes `B`; available count becomes 31. |
| Occupied-seat protection | Book seat 5, then try `3`, `Rahul`, `24`, `M`, `5` | Second booking is rejected and original passenger remains unchanged. |
| Invalid seat selection | Choose booking, enter seat `0`, `33`, or `abc`, then enter `6` | Invalid input message appears; program stays running and accepts 6. |
| Cancellation by booking ID | `4`, `1`, `1001` | The saved passenger is removed; seat 5 becomes `A`; available count increases. |
| Cancellation of empty seat | `4`, `2`, `5` after the above cancellation | Reports that seat 5 is already available. |
| Search by name | Book `Ananya Sharma`, then `6`, `1`, `ananya` | Displays Ananya's booking; case does not matter. |
| Search by seat | `6`, `3`, `5` | Displays the passenger booked in seat 5, if one exists. |
| Persistence | Make a booking, exit with `7`, restart, choose `5` | The booking is still listed from `bookings.txt`. |

## Resume bullet points

- Built a menu-driven Bus Reservation System in C to book and cancel seats, display a 32-seat layout, and track passenger details with unique booking IDs.
- Used C structures, functions, dynamic memory allocation, pointers, arrays, and string handling to manage active reservations reliably.
- Implemented validated file-based persistence that reloads bookings at startup and saves each successful booking or cancellation.

## Interview questions and simple answers

1. **What problem does this project solve?**  
   It manages reservations for one bus: it shows seat availability, stores passenger details, creates booking IDs, and supports cancellation.

2. **Why did you use structures?**  
   A passenger has related fields such as name, age, seat number, and booking ID. A structure keeps those fields together as one record. A separate `Bus` structure keeps the bus information together.

3. **How do you prevent double booking?**  
   Before adding a passenger, `bookSeat()` searches the active booking list for the selected seat. If that seat already exists, the booking is rejected.

4. **How is the available-seat count maintained?**  
   It is calculated as total seats minus the number of active passenger records. I do not maintain a separate mutable counter, so the value cannot get out of sync with the bookings.

5. **Why use dynamic memory if the bus has only 32 seats?**  
   It demonstrates how a list can grow only when needed. The program starts with no passenger array and expands it using `realloc`, with a maximum of 32 records.

6. **How does data persist after the program exits?**  
   After each successful change, the program writes active bookings to `bookings.txt`. At startup, it reads that file and rebuilds the in-memory booking list.

7. **Why did you use `fgets` and `strtol` instead of `scanf`?**  
   `fgets` reads a whole input line safely, and `strtol` lets me check that a number is valid and in range. This prevents invalid input from leaving `stdin` in a bad state.

8. **How does cancellation work internally?**  
   The program finds the passenger by booking ID or seat number, shifts later array records left by one position, reduces the booking count, and saves the updated list.

9. **What happens if the saved file contains invalid data?**  
   The loader validates each record and ignores malformed records, duplicate seats, invalid ages, and invalid seat numbers instead of crashing.

10. **How would you improve this project later?**  
    I could add multiple buses and routes, dates and fares, password-protected administration, booking history, or a graphical/web interface. I would then use a database instead of one text file.

## 1-minute project explanation

“My Bus Reservation System is a command-line application written in C for managing seats on a single 32-seat bus. The user can view bus details and a visual seat layout, book an available seat, cancel using either a booking ID or seat number, list passengers, and search them by name, ID, or seat. I used structures for the bus and passenger records, and I stored active bookings in a dynamically allocated array. I separated the program into functions such as booking, cancellation, display, search, save, and load, which made the code easier to maintain. For reliability, I validate every user input and prevent duplicate bookings or cancellation of empty seats. I also used file handling to save data after every successful change and load it again when the program starts, so bookings are not lost after exit. This project helped me practice core C concepts like structures, pointers, arrays, strings, dynamic memory, functions, and file handling in one practical application.”
