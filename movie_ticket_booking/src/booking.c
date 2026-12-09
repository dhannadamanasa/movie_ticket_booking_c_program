#include "../include/theatre.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int str_case_eq(const char *a, const char *b) {
    if (!a || !b) {
        return 0;
    }
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

int parse_seat_code(const char *code, int *out_row, int *out_col) {
    if (!code || !out_row || !out_col) {
        return 0;
    }

    while (*code && isspace((unsigned char)*code)) {
        code++;
    }
    if (*code == '\0') {
        return 0;
    }

    char row_ch = (char)toupper((unsigned char)code[0]);
    if (row_ch < 'A' || row_ch >= 'A' + ROWS) {
        return 0;
    }

    const char *num_ptr = code + 1;
    if (!isdigit((unsigned char)*num_ptr)) {
        return 0;
    }

    char *end_ptr = NULL;
    long col_num = strtol(num_ptr, &end_ptr, 10);
    if (end_ptr == num_ptr) {
        return 0;
    }
    while (*end_ptr && isspace((unsigned char)*end_ptr)) {
        end_ptr++;
    }
    if (*end_ptr != '\0') {
        return 0;
    }

    if (col_num < 1 || col_num > COLS) {
        return 0;
    }

    *out_row = row_ch - 'A';
    *out_col = (int)(col_num - 1);
    return 1;
}

void format_seat_code(int row, int col, char *buf, size_t buf_size) {
    if (!buf || buf_size == 0) {
        return;
    }
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS) {
        snprintf(buf, buf_size, "??");
        return;
    }
    snprintf(buf, buf_size, "%c%d", (char)('A' + row), col + 1);
}

int create_booking(TheatreSystem *sys, int show_id, const char *customer_name,
                   const SeatPos *seats, int seat_count, Booking *out_booking,
                   char *err_msg, size_t err_size) {
    if (!sys || !seats || seat_count <= 0 || seat_count > MAX_SEATS_PER_BOOKING) {
        if (err_msg && err_size > 0) {
            snprintf(err_msg, err_size, "Invalid booking parameters or seat count.");
        }
        return 0;
    }

    Show *show = find_show_by_id_mut(sys, show_id);
    if (!show) {
        if (err_msg && err_size > 0) {
            snprintf(err_msg, err_size, "Show ID %d not found.", show_id);
        }
        return 0;
    }

    if (sys->booking_count >= MAX_BOOKINGS) {
        if (err_msg && err_size > 0) {
            snprintf(err_msg, err_size, "Maximum booking capacity reached.");
        }
        return 0;
    }

    /* Validate all seats before mutating state */
    for (int i = 0; i < seat_count; i++) {
        int r = seats[i].row;
        int c = seats[i].col;
        if (r < 0 || r >= ROWS || c < 0 || c >= COLS) {
            if (err_msg && err_size > 0) {
                snprintf(err_msg, err_size, "Seat position out of bounds.");
            }
            return 0;
        }
        if (show->seats[r][c] == SEAT_BOOKED) {
            char code[8];
            format_seat_code(r, c, code, sizeof(code));
            if (err_msg && err_size > 0) {
                snprintf(err_msg, err_size, "Seat %s is already booked.", code);
            }
            return 0;
        }
        for (int j = i + 1; j < seat_count; j++) {
            if (seats[i].row == seats[j].row && seats[i].col == seats[j].col) {
                char code[8];
                format_seat_code(r, c, code, sizeof(code));
                if (err_msg && err_size > 0) {
                    snprintf(err_msg, err_size, "Duplicate seat %s in selection.", code);
                }
                return 0;
            }
        }
    }

    Booking b;
    memset(&b, 0, sizeof(b));
    snprintf(b.booking_id, sizeof(b.booking_id), "MTB-%d", sys->next_booking_num++);
    b.active = 1;
    b.show_id = show_id;

    if (customer_name && customer_name[0] != '\0') {
        snprintf(b.customer_name, sizeof(b.customer_name), "%s", customer_name);
    } else {
        snprintf(b.customer_name, sizeof(b.customer_name), "Guest");
    }

    b.seat_count = seat_count;
    b.total_amount = 0;
    for (int i = 0; i < seat_count; i++) {
        int r = seats[i].row;
        int c = seats[i].col;
        show->seats[r][c] = SEAT_BOOKED;
        b.seats[i] = seats[i];
        b.seat_prices[i] = get_seat_price(show, r);
        b.total_amount += b.seat_prices[i];
    }

    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    if (tm_info) {
        strftime(b.booked_at, sizeof(b.booked_at), "%Y-%m-%d %H:%M:%S", tm_info);
    } else {
        snprintf(b.booked_at, sizeof(b.booked_at), "N/A");
    }

    sys->bookings[sys->booking_count++] = b;
    if (out_booking) {
        *out_booking = b;
    }
    return 1;
}

const Booking *find_booking_by_id(const TheatreSystem *sys, const char *booking_id) {
    if (!sys || !booking_id) {
        return NULL;
    }
    for (int i = 0; i < sys->booking_count; i++) {
        if (str_case_eq(sys->bookings[i].booking_id, booking_id)) {
            return &sys->bookings[i];
        }
    }
    return NULL;
}

int cancel_booking(TheatreSystem *sys, const char *booking_id, char *err_msg, size_t err_size) {
    if (!sys || !booking_id) {
        if (err_msg && err_size > 0) {
            snprintf(err_msg, err_size, "Invalid cancellation request.");
        }
        return 0;
    }

    for (int i = 0; i < sys->booking_count; i++) {
        Booking *b = &sys->bookings[i];
        if (str_case_eq(b->booking_id, booking_id)) {
            if (!b->active) {
                if (err_msg && err_size > 0) {
                    snprintf(err_msg, err_size, "Booking %s is already cancelled.", b->booking_id);
                }
                return 0;
            }
            Show *show = find_show_by_id_mut(sys, b->show_id);
            if (show) {
                for (int s = 0; s < b->seat_count; s++) {
                    int r = b->seats[s].row;
                    int c = b->seats[s].col;
                    if (r >= 0 && r < ROWS && c >= 0 && c < COLS) {
                        show->seats[r][c] = SEAT_AVAILABLE;
                    }
                }
            }
            b->active = 0;
            return 1;
        }
    }

    if (err_msg && err_size > 0) {
        snprintf(err_msg, err_size, "Booking ID '%s' not found.", booking_id);
    }
    return 0;
}

static void write_ticket_stream(FILE *fp, const TheatreSystem *sys, const Booking *booking) {
    if (!fp || !sys || !booking) {
        return;
    }
    const Show *show = find_show_by_id(sys, booking->show_id);
    const char *title = show ? show->movie_title : "Unknown Movie";
    const char *show_time = show ? show->show_time : "N/A";
    const char *screen = show ? show->screen_name : "N/A";
    const char *format = show ? show->format : "N/A";

    fprintf(fp, "\n");
    fprintf(fp, "+==============================================================+\n");
    fprintf(fp, "|                   CINEPLEX MOVIE TICKET                      |\n");
    fprintf(fp, "+==============================================================+\n");
    fprintf(fp, "| Booking ID : %-16s  Status : %-19s  |\n",
            booking->booking_id, booking->active ? "CONFIRMED" : "CANCELLED");
    fprintf(fp, "| Movie      : %-47s |\n", title);
    fprintf(fp, "| Showtime   : %-16s  Screen : %-19s  |\n", show_time, screen);
    fprintf(fp, "| Format     : %-47s |\n", format);
    fprintf(fp, "| Guest Name : %-47s |\n", booking->customer_name);
    fprintf(fp, "| Booked At  : %-47s |\n", booking->booked_at);
    fprintf(fp, "+--------------------------------------------------------------+\n");
    fprintf(fp, "| Seat Breakdown:                                              |\n");
    for (int i = 0; i < booking->seat_count; i++) {
        char code[8];
        format_seat_code(booking->seats[i].row, booking->seats[i].col, code, sizeof(code));
        fprintf(fp, "|   %-4s  |  Tier: %s  |  Price: Rs.%-5d                |\n",
                code, get_row_tier_name(booking->seats[i].row), booking->seat_prices[i]);
    }
    fprintf(fp, "+--------------------------------------------------------------+\n");
    fprintf(fp, "| Total Seats: %-3d               TOTAL PAID: Rs.%-6d        |\n",
            booking->seat_count, booking->total_amount);
    fprintf(fp, "+==============================================================+\n");
    fprintf(fp, "|  ||||| || |||| ||| |||| || |||||   Enjoy Your Movie!         |\n");
    fprintf(fp, "+==============================================================+\n\n");
}

void print_ticket(const TheatreSystem *sys, const Booking *booking) {
    write_ticket_stream(stdout, sys, booking);
}

int save_ticket_to_file(const TheatreSystem *sys, const Booking *booking,
                        const char *dir_path, char *out_path, size_t out_path_size) {
    if (!sys || !booking || !dir_path || !out_path || out_path_size == 0) {
        return 0;
    }
    snprintf(out_path, out_path_size, "%s/%s.txt", dir_path, booking->booking_id);
    FILE *fp = fopen(out_path, "w");
    if (!fp) {
        return 0;
    }
    write_ticket_stream(fp, sys, booking);
    fclose(fp);
    return 1;
}
