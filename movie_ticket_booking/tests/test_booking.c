#include "../include/theatre.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_seat_parsing(void) {
    int r = -1, c = -1;
    assert(parse_seat_code("A1", &r, &c) == 1 && r == 0 && c == 0);
    assert(parse_seat_code("h12", &r, &c) == 1 && r == 7 && c == 11);
    assert(parse_seat_code(" D05 ", &r, &c) == 1 && r == 3 && c == 4);

    assert(parse_seat_code("A0", &r, &c) == 0);
    assert(parse_seat_code("A13", &r, &c) == 0);
    assert(parse_seat_code("I1", &r, &c) == 0);
    assert(parse_seat_code("", &r, &c) == 0);
    assert(parse_seat_code("5D", &r, &c) == 0);

    char buf[8];
    format_seat_code(3, 4, buf, sizeof(buf));
    assert(strcmp(buf, "D5") == 0);
    printf("[PASS] test_seat_parsing\n");
}

static void test_row_pricing_and_booking(void) {
    TheatreSystem sys;
    init_theatre_system(&sys);

    const Show *s1 = find_show_by_id(&sys, 1);
    assert(s1 != NULL);
    assert(get_seat_price(s1, 0) == 180); /* Row A: Silver */
    assert(get_seat_price(s1, 3) == 280); /* Row D: Gold */
    assert(get_seat_price(s1, 7) == 380); /* Row H: Platinum */

    int avail_before = count_available_seats(s1);

    /* Mixed-row booking: A4 (180), D5 (280), H1 (380) -> Total 840 */
    SeatPos picks[3] = { {0, 3}, {3, 4}, {7, 0} };
    Booking b;
    char err[128];
    assert(create_booking(&sys, 1, "Alice", picks, 3, &b, err, sizeof(err)) == 1);
    assert(b.active == 1);
    assert(b.seat_count == 3);
    assert(b.total_amount == 180 + 280 + 380);
    assert(count_available_seats(s1) == avail_before - 3);

    /* Double booking prevention */
    Booking b_dup;
    assert(create_booking(&sys, 1, "Bob", picks, 1, &b_dup, err, sizeof(err)) == 0);

    /* Duplicate seat within single booking */
    SeatPos dup_sel[2] = { {2, 2}, {2, 2} };
    assert(create_booking(&sys, 1, "Bob", dup_sel, 2, &b_dup, err, sizeof(err)) == 0);

    /* Cancel booking restores seats */
    assert(cancel_booking(&sys, b.booking_id, err, sizeof(err)) == 1);
    assert(count_available_seats(s1) == avail_before);
    assert(cancel_booking(&sys, b.booking_id, err, sizeof(err)) == 0);

    printf("[PASS] test_row_pricing_and_booking\n");
}

static void test_centre_group_suggestion(void) {
    TheatreSystem sys;
    init_theatre_system(&sys);

    /* Show 1 has completely open centre rows C, D, E, F */
    const Show *s1 = find_show_by_id(&sys, 1);
    GroupSuggestion g4 = suggest_best_group_seats(s1, 4);
    assert(g4.suggestion_found == 1);
    assert(g4.is_split == 0);
    assert(g4.count == 4);
    /* Centre row tie between D(3) and E(4) selects E (row 4), cols 4..7 (E5..E8) */
    assert(g4.seats[0].row == 4);
    assert(g4.seats[0].col == 4);
    assert(g4.seats[3].col == 7);
    assert(g4.total_price == 4 * 280);

    /* Book E5..E8, then ask for 4 again -> should pick D5..D8 */
    Booking b1;
    char err[128];
    assert(create_booking(&sys, 1, "Group1", g4.seats, g4.count, &b1, err, sizeof(err)) == 1);

    GroupSuggestion g4_next = suggest_best_group_seats(s1, 4);
    assert(g4_next.suggestion_found == 1);
    assert(g4_next.is_split == 0);
    assert(g4_next.seats[0].row == 3);
    assert(g4_next.seats[0].col == 4);
    assert(g4_next.seats[3].col == 7);

    /* Show 2 has D5-D8 and E6-E7 pre-booked -> should avoid split and pick F5-F8 or C5-C8 */
    const Show *s2 = find_show_by_id(&sys, 2);
    GroupSuggestion s2_g4 = suggest_best_group_seats(s2, 4);
    assert(s2_g4.suggestion_found == 1);
    assert(s2_g4.is_split == 0);
    assert(s2_g4.seats[0].row == 5 || s2_g4.seats[0].row == 2);
    assert(s2_g4.seats[0].col == 4);
    assert(s2_g4.seats[3].col == 7);

    /* Fallback split test: block centre seats in rows A and H on Show 4 so max contiguous < 10 */
    SeatPos block_ah[2] = { {0, 5}, {7, 5} };
    assert(create_booking(&sys, 4, "Blocker", block_ah, 2, &b1, err, sizeof(err)) == 1);

    const Show *s4 = find_show_by_id(&sys, 4);
    GroupSuggestion s4_g10 = suggest_best_group_seats(s4, 10);
    assert(s4_g10.suggestion_found == 1);
    assert(s4_g10.is_split == 1);
    assert(s4_g10.count == 10);

    printf("[PASS] test_centre_group_suggestion\n");
}

static void test_ticket_export(void) {
    TheatreSystem sys;
    init_theatre_system(&sys);

    SeatPos seats[2] = { {2, 4}, {2, 5} }; /* C5, C6 */
    Booking b;
    char err[128];
    assert(create_booking(&sys, 2, "Test User", seats, 2, &b, err, sizeof(err)) == 1);

    char out_path[128];
    assert(save_ticket_to_file(&sys, &b, ".", out_path, sizeof(out_path)) == 1);
    FILE *fp = fopen(out_path, "r");
    assert(fp != NULL);
    fclose(fp);
    remove(out_path);

    printf("[PASS] test_ticket_export\n");
}

int main(void) {
    test_seat_parsing();
    test_row_pricing_and_booking();
    test_centre_group_suggestion();
    test_ticket_export();
    printf("\nAll movie_ticket_booking tests passed!\n");
    return 0;
}
