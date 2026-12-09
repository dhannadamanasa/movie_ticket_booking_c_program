#include "../include/theatre.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MAKE_DIR(path) mkdir((path), 0755)
#endif

static void trim_newline(char *s) {
    if (!s) return;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

static void trim_whitespace(char *s) {
    if (!s) return;
    trim_newline(s);
    char *start = s;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
}

static int read_line(const char *prompt, char *buf, size_t size) {
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (!fgets(buf, (int)size, stdin)) {
        return 0;
    }
    trim_whitespace(buf);
    return 1;
}

static int read_int(const char *prompt, int *out_val) {
    char buf[64];
    if (!read_line(prompt, buf, sizeof(buf))) {
        return 0;
    }
    if (buf[0] == '\0') {
        return 0;
    }
    char *end = NULL;
    long val = strtol(buf, &end, 10);
    if (end == buf || *end != '\0') {
        return 0;
    }
    *out_val = (int)val;
    return 1;
}

static int read_yes_no(const char *prompt) {
    char buf[32];
    if (!read_line(prompt, buf, sizeof(buf))) {
        return 0;
    }
    return (buf[0] == 'y' || buf[0] == 'Y');
}

static const Show *prompt_choose_show(const TheatreSystem *sys) {
    print_shows_table(sys);
    int show_id = 0;
    if (!read_int("\nEnter Show ID (or 0 to go back): ", &show_id)) {
        printf("Invalid input. Please enter a numeric Show ID.\n");
        return NULL;
    }
    if (show_id == 0) {
        return NULL;
    }
    const Show *show = find_show_by_id(sys, show_id);
    if (!show) {
        printf("Show ID %d does not exist.\n", show_id);
        return NULL;
    }
    return show;
}

static void save_and_notify_ticket(const TheatreSystem *sys, const Booking *booking) {
    MAKE_DIR("tickets");
    char path[128];
    if (save_ticket_to_file(sys, booking, "tickets", path, sizeof(path))) {
        printf("Ticket saved to: %s\n", path);
    }
}

static void handle_view_seat_grid(const TheatreSystem *sys) {
    const Show *show = prompt_choose_show(sys);
    if (!show) {
        return;
    }
    print_seat_grid(show, NULL);
}

static void handle_group_suggestion_booking(TheatreSystem *sys) {
    const Show *show = prompt_choose_show(sys);
    if (!show) {
        return;
    }
    print_seat_grid(show, NULL);

    int avail = count_available_seats(show);
    if (avail == 0) {
        printf("\nSorry, this show is completely sold out.\n");
        return;
    }

    int group_size = 0;
    if (!read_int("\nEnter group size (number of seats needed, e.g. 2-6): ", &group_size)) {
        printf("Invalid group size.\n");
        return;
    }
    if (group_size <= 0 || group_size > MAX_SEATS_PER_BOOKING) {
        printf("Please enter a valid group size between 1 and %d.\n", MAX_SEATS_PER_BOOKING);
        return;
    }
    if (group_size > avail) {
        printf("Only %d seats are available in this show.\n", avail);
        return;
    }

    GroupSuggestion sug = suggest_best_group_seats(show, group_size);
    if (!sug.suggestion_found) {
        printf("Could not find suitable seats for a group of %d.\n", group_size);
        return;
    }

    print_seat_grid(show, &sug);

    printf("\n--- Smart Centre-of-Hall Suggestion ---\n");
    printf("Status      : %s\n",
           sug.is_split ? "Closest Cluster (no single-row block available)"
                        : "Contiguous Seats Together in Optimal Row");
    printf("Centre Match: %d%%\n", sug.match_percent);
    printf("Seats       : ");
    for (int i = 0; i < sug.count; i++) {
        char code[8];
        format_seat_code(sug.seats[i].row, sug.seats[i].col, code, sizeof(code));
        printf("%s (Rs.%d)%s",
               code,
               get_seat_price(show, sug.seats[i].row),
               (i + 1 < sug.count) ? ", " : "\n");
    }
    printf("Total Price : Rs.%d\n", sug.total_price);

    if (!read_yes_no("\nBook these suggested seats? (y/n): ")) {
        printf("Suggestion not booked. Returning to menu.\n");
        return;
    }

    char name[MAX_NAME_LEN];
    if (!read_line("Enter Customer Name: ", name, sizeof(name)) || name[0] == '\0') {
        snprintf(name, sizeof(name), "Guest");
    }

    Booking booking;
    char err[128];
    if (!create_booking(sys, show->id, name, sug.seats, sug.count, &booking, err, sizeof(err))) {
        printf("Booking failed: %s\n", err);
        return;
    }

    print_ticket(sys, &booking);
    save_and_notify_ticket(sys, &booking);
}

static int parse_seat_tokens(const char *input, SeatPos *out_seats, int max_seats,
                             int *out_count, char *err_msg, size_t err_size) {
    char buf[512];
    snprintf(buf, sizeof(buf), "%s", input);

    /* Replace commas with spaces so both "D5, D6" and "D5 D6" work */
    for (size_t i = 0; buf[i] != '\0'; i++) {
        if (buf[i] == ',') {
            buf[i] = ' ';
        }
    }

    int count = 0;
    char *token = strtok(buf, " \t");
    while (token) {
        char *dash = strchr(token, '-');
        if (dash) {
            /* Support range like D5-D8 */
            *dash = '\0';
            int r1 = 0, c1 = 0, r2 = 0, c2 = 0;
            if (!parse_seat_code(token, &r1, &c1) || !parse_seat_code(dash + 1, &r2, &c2)) {
                snprintf(err_msg, err_size, "Invalid seat range '%s-%s'.", token, dash + 1);
                return 0;
            }
            if (r1 != r2 || c2 < c1) {
                snprintf(err_msg, err_size, "Seat range must be left-to-right in the same row (e.g. D5-D8).");
                return 0;
            }
            for (int c = c1; c <= c2; c++) {
                if (count >= max_seats) {
                    snprintf(err_msg, err_size, "Too many seats selected.");
                    return 0;
                }
                out_seats[count].row = r1;
                out_seats[count].col = c;
                count++;
            }
        } else {
            int r = 0, c = 0;
            if (!parse_seat_code(token, &r, &c)) {
                snprintf(err_msg, err_size, "Invalid seat code '%s'. Use format like D5 or A12.", token);
                return 0;
            }
            if (count >= max_seats) {
                snprintf(err_msg, err_size, "Too many seats selected.");
                return 0;
            }
            out_seats[count].row = r;
            out_seats[count].col = c;
            count++;
        }
        token = strtok(NULL, " \t");
    }

    if (count == 0) {
        snprintf(err_msg, err_size, "No seats entered.");
        return 0;
    }

    *out_count = count;
    return 1;
}

static void handle_manual_booking(TheatreSystem *sys) {
    const Show *show = prompt_choose_show(sys);
    if (!show) {
        return;
    }
    print_seat_grid(show, NULL);

    if (count_available_seats(show) == 0) {
        printf("\nSorry, this show is completely sold out.\n");
        return;
    }

    char input[512];
    printf("\nEnter seat codes separated by spaces or ranges (e.g. D5 D6 D7 or D5-D7): ");
    fflush(stdout);
    if (!fgets(input, sizeof(input), stdin)) {
        return;
    }
    trim_whitespace(input);
    if (input[0] == '\0') {
        printf("No seats entered. Booking cancelled.\n");
        return;
    }

    SeatPos selected[MAX_SEATS_PER_BOOKING];
    int seat_count = 0;
    char err[128];
    if (!parse_seat_tokens(input, selected, MAX_SEATS_PER_BOOKING, &seat_count, err, sizeof(err))) {
        printf("Selection error: %s\n", err);
        return;
    }

    /* Preview price breakdown and verify availability before confirmation */
    int total = 0;
    for (int i = 0; i < seat_count; i++) {
        int r = selected[i].row;
        int c = selected[i].col;
        if (show->seats[r][c] == SEAT_BOOKED) {
            char code[8];
            format_seat_code(r, c, code, sizeof(code));
            printf("Seat %s is already booked. Please choose available [O] seats.\n", code);
            return;
        }
        for (int j = i + 1; j < seat_count; j++) {
            if (selected[i].row == selected[j].row && selected[i].col == selected[j].col) {
                char code[8];
                format_seat_code(r, c, code, sizeof(code));
                printf("Duplicate seat %s in selection.\n", code);
                return;
            }
        }
        total += get_seat_price(show, r);
    }

    printf("\n--- Selection Summary ---\n");
    for (int i = 0; i < seat_count; i++) {
        char code[8];
        format_seat_code(selected[i].row, selected[i].col, code, sizeof(code));
        printf("  Seat %-4s | %s | Rs.%d\n",
               code,
               get_row_tier_name(selected[i].row),
               get_seat_price(show, selected[i].row));
    }
    printf("Total Amount: Rs.%d (%d seat%s)\n",
           total, seat_count, seat_count == 1 ? "" : "s");

    if (!read_yes_no("Confirm booking? (y/n): ")) {
        printf("Booking cancelled.\n");
        return;
    }

    char name[MAX_NAME_LEN];
    if (!read_line("Enter Customer Name: ", name, sizeof(name)) || name[0] == '\0') {
        snprintf(name, sizeof(name), "Guest");
    }

    Booking booking;
    if (!create_booking(sys, show->id, name, selected, seat_count, &booking, err, sizeof(err))) {
        printf("Booking failed: %s\n", err);
        return;
    }

    print_ticket(sys, &booking);
    save_and_notify_ticket(sys, &booking);
}

static void list_existing_bookings(const TheatreSystem *sys) {
    if (sys->booking_count == 0) {
        printf("\nNo bookings made in this session yet.\n");
        return;
    }
    printf("\nRecent Bookings:\n");
    for (int i = 0; i < sys->booking_count; i++) {
        const Booking *b = &sys->bookings[i];
        const Show *s = find_show_by_id(sys, b->show_id);
        printf("  %-10s | %-18s | %-22s | %d seats | Rs.%-5d | %s\n",
               b->booking_id,
               b->customer_name,
               s ? s->movie_title : "Unknown",
               b->seat_count,
               b->total_amount,
               b->active ? "CONFIRMED" : "CANCELLED");
    }
}

static void handle_lookup_ticket(const TheatreSystem *sys) {
    if (sys->booking_count == 0) {
        printf("\nNo tickets booked yet. Book seats first to print a ticket.\n");
        return;
    }
    list_existing_bookings(sys);
    char id[32];
    if (!read_line("\nEnter Booking ID to print (e.g. MTB-1001): ", id, sizeof(id)) || id[0] == '\0') {
        return;
    }
    const Booking *b = find_booking_by_id(sys, id);
    if (!b) {
        printf("Booking ID '%s' not found.\n", id);
        return;
    }
    print_ticket(sys, b);
}

static void handle_cancel_booking(TheatreSystem *sys) {
    if (sys->booking_count == 0) {
        printf("\nNo bookings available to cancel.\n");
        return;
    }
    list_existing_bookings(sys);
    char id[32];
    if (!read_line("\nEnter Booking ID to cancel (e.g. MTB-1001): ", id, sizeof(id)) || id[0] == '\0') {
        return;
    }
    char err[128];
    if (cancel_booking(sys, id, err, sizeof(err))) {
        printf("Booking %s cancelled. Seats have been released back to the show grid.\n", id);
    } else {
        printf("Cancellation failed: %s\n", err);
    }
}

static void print_banner(void) {
    printf("\n");
    printf("================================================================\n");
    printf("         CINEPLEX - MOVIE TICKET BOOKING SYSTEM (C11)           \n");
    printf("================================================================\n");
}

static void print_menu(void) {
    printf("\n---------------------- MAIN MENU ----------------------\n");
    printf("  1. View All Shows & Row Pricing\n");
    printf("  2. Show Seat Grid for a Show\n");
    printf("  3. [LEVEL UP] Suggest Best Group Seats (Centre of Hall)\n");
    printf("  4. Book Seats Manually (Price by Row)\n");
    printf("  5. Print / View Ticket by Booking ID\n");
    printf("  6. Cancel a Booking\n");
    printf("  0. Exit\n");
    printf("-------------------------------------------------------\n");
}

int main(void) {
    TheatreSystem sys;
    init_theatre_system(&sys);

    print_banner();

    int running = 1;
    while (running) {
        print_menu();
        int choice = -1;
        if (!read_int("Select an option (0-6): ", &choice)) {
            printf("Invalid input. Please enter a number from 0 to 6.\n");
            continue;
        }

        switch (choice) {
            case 1:
                print_shows_table(&sys);
                break;
            case 2:
                handle_view_seat_grid(&sys);
                break;
            case 3:
                handle_group_suggestion_booking(&sys);
                break;
            case 4:
                handle_manual_booking(&sys);
                break;
            case 5:
                handle_lookup_ticket(&sys);
                break;
            case 6:
                handle_cancel_booking(&sys);
                break;
            case 0:
                printf("\nThank you for using Cineplex Movie Ticket Booking! Goodbye.\n");
                running = 0;
                break;
            default:
                printf("Unknown option '%d'. Choose 0-6.\n", choice);
                break;
        }
    }

    return 0;
}
