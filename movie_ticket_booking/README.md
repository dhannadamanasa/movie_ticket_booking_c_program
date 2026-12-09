# Movie Ticket Booking System (C Program Hackathon)

A clean, modular, menu-driven **Movie Ticket Booking System** written in C11. It visualizes theatre seating in a structured grid per show, calculates ticket prices dynamically by row tier, prints formatted tickets (and saves `.txt` receipts), and features a **smart Centre-of-Hall Group Seat Suggestion** engine.

## Features

1. **Show & Pricing Overview**: Lists multiple scheduled shows with showtimes, screens, formats (`IMAX 2D`, `Dolby 2D`, `IMAX 3D`, `2D Digital`), real-time seat availability, and row-tier pricing.
2. **Theatre Seat Grid per Show**: Displays an `8 x 12` hall (`Rows A-H`, `Seats 1-12`) with left, centre, and right aisle dividers, seat availability markers (`[O]` available, `[X]` booked, `[*]` suggested), and row-by-row pricing:
   - **Silver (Rows A-B)**: Front rows
   - **Gold (Rows C-F)**: Middle / Optimal viewing rows
   - **Platinum (Rows G-H)**: Balcony rows
3. **Level Up — Smart Centre-of-Hall Group Suggestion**:
   - Evaluates all contiguous blocks of size `N` across the hall using weighted squared distance to the hall's geometric centre (`Row D/E`, `Seats 6/7`) plus an aisle-crossing penalty so groups aren't split across aisles.
   - Highlights the recommended seats (`[*]`) directly on the seat grid with a **Centre Match %** and itemized price before one-step confirmation.
   - Automatically falls back to the closest cluster around the centre if no single row can hold the entire group.
4. **Manual Seat Selection**: Book individual seats (`D5 E5`) or horizontal ranges (`D5-D7`) with instant validation against double-booking and itemized row pricing.
5. **Ticket Printing & Export**: Prints an ASCII movie ticket with Booking ID (`MTB-1001`, etc.), show metadata, seat-by-seat tier pricing, and total amount, and saves a copy under `tickets/<booking_id>.txt`.
6. **Booking Lookup & Cancellation**: Reprint any ticket by Booking ID or cancel a booking to release seats back onto the grid.

## Project Structure

```text
movie_ticket_booking/
├── include/
│   └── theatre.h          # Data structures & public API
├── src/
│   ├── main.c             # Interactive CLI menu & input handling
│   ├── theatre.c          # Show init, seat grid display, centre suggestion algorithm
│   └── booking.c          # Seat parsing, booking/cancellation, ticket printing & export
├── tests/
│   └── test_booking.c     # Automated unit & integration tests
├── Makefile
└── README.md
```

## Build & Run

### Using GCC directly (Windows / Linux / macOS)

```bash
gcc -Wall -Wextra -std=c11 -Iinclude src/main.c src/theatre.c src/booking.c -o movie_ticket_booking.exe
./movie_ticket_booking.exe
```

*(On Linux/macOS, omit `.exe`.)*

### Using Make

```bash
make
./movie_ticket_booking.exe
```

### Run Automated Tests

```bash
gcc -Wall -Wextra -std=c11 -Iinclude tests/test_booking.c src/theatre.c src/booking.c -o test_booking.exe
./test_booking.exe
```
