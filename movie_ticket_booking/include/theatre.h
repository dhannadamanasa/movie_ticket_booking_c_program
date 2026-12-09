#ifndef THEATRE_H
#define THEATRE_H

#include <stddef.h>

#define MAX_SHOWS 5
#define ROWS 8
#define COLS 12
#define MAX_TITLE_LEN 64
#define MAX_TIME_LEN 32
#define MAX_SCREEN_LEN 24
#define MAX_NAME_LEN 48
#define MAX_BOOKINGS 128
#define MAX_SEATS_PER_BOOKING (ROWS * COLS)

typedef enum {
    SEAT_AVAILABLE = 0,
    SEAT_BOOKED = 1
} SeatStatus;

typedef struct {
    int row;
    int col;
} SeatPos;

typedef struct {
    int id;
    char movie_title[MAX_TITLE_LEN];
    char show_time[MAX_TIME_LEN];
    char screen_name[MAX_SCREEN_LEN];
    char format[16];
    int row_prices[ROWS];
    SeatStatus seats[ROWS][COLS];
} Show;

typedef struct {
    int suggestion_found;
    int is_split;
    int count;
    SeatPos seats[MAX_SEATS_PER_BOOKING];
    int total_price;
    double score;
    int match_percent;
} GroupSuggestion;

typedef struct {
    char booking_id[16];
    int active;
    int show_id;
    char customer_name[MAX_NAME_LEN];
    int seat_count;
    SeatPos seats[MAX_SEATS_PER_BOOKING];
    int seat_prices[MAX_SEATS_PER_BOOKING];
    int total_amount;
    char booked_at[32];
} Booking;

typedef struct {
    Show shows[MAX_SHOWS];
    int show_count;
    Booking bookings[MAX_BOOKINGS];
    int booking_count;
    int next_booking_num;
} TheatreSystem;

/* Initialization and display */
void init_theatre_system(TheatreSystem *sys);
const char *get_row_tier_name(int row);
int get_seat_price(const Show *show, int row);
int count_available_seats(const Show *show);
void print_shows_table(const TheatreSystem *sys);
void print_seat_grid(const Show *show, const GroupSuggestion *highlight);
const Show *find_show_by_id(const TheatreSystem *sys, int show_id);
Show *find_show_by_id_mut(TheatreSystem *sys, int show_id);

/* Level-up group seat suggestion in the centre of the hall */
GroupSuggestion suggest_best_group_seats(const Show *show, int group_size);

/* Seat parsing and booking management */
int parse_seat_code(const char *code, int *out_row, int *out_col);
void format_seat_code(int row, int col, char *buf, size_t buf_size);
int create_booking(TheatreSystem *sys, int show_id, const char *customer_name,
                   const SeatPos *seats, int seat_count, Booking *out_booking,
                   char *err_msg, size_t err_size);
const Booking *find_booking_by_id(const TheatreSystem *sys, const char *booking_id);
int cancel_booking(TheatreSystem *sys, const char *booking_id, char *err_msg, size_t err_size);
void print_ticket(const TheatreSystem *sys, const Booking *booking);
int save_ticket_to_file(const TheatreSystem *sys, const Booking *booking,
                        const char *dir_path, char *out_path, size_t out_path_size);

#endif /* THEATRE_H */
