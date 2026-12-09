#include "../include/theatre.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static double abs_val(double x) {
    return x < 0.0 ? -x : x;
}

static int count_aisle_crossings(int c_start, int count) {
    int crossings = 0;
    int c_end = c_start + count - 1;
    /* Left aisle is between seat index 2 (col 3) and 3 (col 4) */
    if (c_start <= 2 && c_end >= 3) {
        crossings++;
    }
    /* Right aisle is between seat index 8 (col 9) and 9 (col 10) */
    if (c_start <= 8 && c_end >= 9) {
        crossings++;
    }
    return crossings;
}

const char *get_row_tier_name(int row) {
    if (row >= 0 && row <= 1) {
        return "Silver  ";
    } else if (row >= 2 && row <= 5) {
        return "Gold    ";
    } else if (row >= 6 && row < ROWS) {
        return "Platinum";
    }
    return "Unknown ";
}

int get_seat_price(const Show *show, int row) {
    if (!show || row < 0 || row >= ROWS) {
        return 0;
    }
    return show->row_prices[row];
}

int count_available_seats(const Show *show) {
    int avail = 0;
    if (!show) {
        return 0;
    }
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (show->seats[r][c] == SEAT_AVAILABLE) {
                avail++;
            }
        }
    }
    return avail;
}

static void init_show_prices(Show *show, int silver, int gold, int platinum) {
    for (int r = 0; r < ROWS; r++) {
        if (r <= 1) {
            show->row_prices[r] = silver;
        } else if (r <= 5) {
            show->row_prices[r] = gold;
        } else {
            show->row_prices[r] = platinum;
        }
    }
}

static void clear_seats(Show *show) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            show->seats[r][c] = SEAT_AVAILABLE;
        }
    }
}

static void mark_booked_range(Show *show, int row, int col_start, int col_end) {
    if (row < 0 || row >= ROWS) {
        return;
    }
    for (int c = col_start; c <= col_end; c++) {
        if (c >= 0 && c < COLS) {
            show->seats[row][c] = SEAT_BOOKED;
        }
    }
}

void init_theatre_system(TheatreSystem *sys) {
    if (!sys) {
        return;
    }
    memset(sys, 0, sizeof(*sys));
    sys->show_count = 4;
    sys->next_booking_num = 1001;

    /* Show 1: Mostly open center so suggestion hits exact Gold centre */
    Show *s0 = &sys->shows[0];
    s0->id = 1;
    snprintf(s0->movie_title, sizeof(s0->movie_title), "Interstellar: Horizon");
    snprintf(s0->show_time, sizeof(s0->show_time), "10:30 AM");
    snprintf(s0->screen_name, sizeof(s0->screen_name), "Screen 1");
    snprintf(s0->format, sizeof(s0->format), "IMAX 2D");
    init_show_prices(s0, 180, 280, 380);
    clear_seats(s0);
    mark_booked_range(s0, 0, 0, 2);
    mark_booked_range(s0, 1, 9, 11);
    mark_booked_range(s0, 6, 4, 7);

    /* Show 2: Center row D partially occupied to showcase smart relocation */
    Show *s1 = &sys->shows[1];
    s1->id = 2;
    snprintf(s1->movie_title, sizeof(s1->movie_title), "The Codebreakers");
    snprintf(s1->show_time, sizeof(s1->show_time), "02:15 PM");
    snprintf(s1->screen_name, sizeof(s1->screen_name), "Screen 2");
    snprintf(s1->format, sizeof(s1->format), "Dolby 2D");
    init_show_prices(s1, 150, 250, 350);
    clear_seats(s1);
    mark_booked_range(s1, 3, 4, 7); /* D5-D8 taken */
    mark_booked_range(s1, 4, 5, 6); /* E6-E7 taken */
    mark_booked_range(s1, 2, 0, 1);
    mark_booked_range(s1, 7, 3, 8);

    /* Show 3: Evening prime show */
    Show *s2 = &sys->shows[2];
    s2->id = 3;
    snprintf(s2->movie_title, sizeof(s2->movie_title), "Neon Drift 2099");
    snprintf(s2->show_time, sizeof(s2->show_time), "06:45 PM");
    snprintf(s2->screen_name, sizeof(s2->screen_name), "Screen 1");
    snprintf(s2->format, sizeof(s2->format), "IMAX 3D");
    init_show_prices(s2, 200, 320, 450);
    clear_seats(s2);
    mark_booked_range(s2, 2, 3, 5);
    mark_booked_range(s2, 3, 3, 4);
    mark_booked_range(s2, 4, 6, 8);
    mark_booked_range(s2, 5, 4, 7);
    mark_booked_range(s2, 6, 1, 3);

    /* Show 4: Late night show, nearly full to test fallback/tight seating */
    Show *s3 = &sys->shows[3];
    s3->id = 4;
    snprintf(s3->movie_title, sizeof(s3->movie_title), "Midnight Express");
    snprintf(s3->show_time, sizeof(s3->show_time), "09:50 PM");
    snprintf(s3->screen_name, sizeof(s3->screen_name), "Screen 3");
    snprintf(s3->format, sizeof(s3->format), "2D Digital");
    init_show_prices(s3, 120, 200, 280);
    clear_seats(s3);
    mark_booked_range(s3, 1, 2, 9);
    mark_booked_range(s3, 2, 1, 10);
    mark_booked_range(s3, 3, 0, 9);
    mark_booked_range(s3, 4, 2, 11);
    mark_booked_range(s3, 5, 1, 8);
    mark_booked_range(s3, 6, 3, 10);
}

const Show *find_show_by_id(const TheatreSystem *sys, int show_id) {
    if (!sys) {
        return NULL;
    }
    for (int i = 0; i < sys->show_count; i++) {
        if (sys->shows[i].id == show_id) {
            return &sys->shows[i];
        }
    }
    return NULL;
}

Show *find_show_by_id_mut(TheatreSystem *sys, int show_id) {
    if (!sys) {
        return NULL;
    }
    for (int i = 0; i < sys->show_count; i++) {
        if (sys->shows[i].id == show_id) {
            return &sys->shows[i];
        }
    }
    return NULL;
}

void print_shows_table(const TheatreSystem *sys) {
    if (!sys) {
        return;
    }
    printf("\n+----+------------------------+----------+----------+------------+-----------+----------------------+\n");
    printf("| ID | Movie Title            | Showtime | Screen   | Format     | Available | Row Prices (S/G/P)   |\n");
    printf("+----+------------------------+----------+----------+------------+-----------+----------------------+\n");
    for (int i = 0; i < sys->show_count; i++) {
        const Show *s = &sys->shows[i];
        int avail = count_available_seats(s);
        printf("| %-2d | %-22s | %-8s | %-8s | %-10s | %3d / %-3d | Rs.%-3d / %-3d / %-3d   |\n",
               s->id,
               s->movie_title,
               s->show_time,
               s->screen_name,
               s->format,
               avail,
               ROWS * COLS,
               s->row_prices[0],
               s->row_prices[2],
               s->row_prices[6]);
    }
    printf("+----+------------------------+----------+----------+------------+-----------+----------------------+\n");
    printf("Pricing Tiers: Silver (Rows A-B) | Gold (Rows C-F, Best View) | Platinum (Rows G-H, Balcony)\n");
}

static int is_seat_highlighted(const GroupSuggestion *highlight, int row, int col) {
    if (!highlight || !highlight->suggestion_found) {
        return 0;
    }
    for (int i = 0; i < highlight->count; i++) {
        if (highlight->seats[i].row == row && highlight->seats[i].col == col) {
            return 1;
        }
    }
    return 0;
}

void print_seat_grid(const Show *show, const GroupSuggestion *highlight) {
    if (!show) {
        return;
    }

    printf("\n================================================================================\n");
    printf("  SHOW #%d: %s (%s)  |  %s  |  %s\n",
           show->id, show->movie_title, show->format, show->show_time, show->screen_name);
    printf("================================================================================\n\n");

    printf("                 [================== SCREEN THIS WAY ==================]\n\n");

    /* Column numbers with aisle spacing (1-3 | 4-9 | 10-12) */
    printf("           ");
    for (int c = 0; c < COLS; c++) {
        if (c == 3 || c == 9) {
            printf("  ");
        }
        printf(" %2d ", c + 1);
    }
    printf("   Tier      Price\n");
    printf("           ------------------------------------------------------  --------  -------\n");

    for (int r = 0; r < ROWS; r++) {
        char row_label = (char)('A' + r);
        printf("  Row %c  | ", row_label);
        for (int c = 0; c < COLS; c++) {
            if (c == 3 || c == 9) {
                printf("| ");
            }
            if (is_seat_highlighted(highlight, r, c)) {
                printf("[*] ");
            } else if (show->seats[r][c] == SEAT_BOOKED) {
                printf("[X] ");
            } else {
                printf("[O] ");
            }
        }
        printf("| %s  Rs.%-4d\n", get_row_tier_name(r), show->row_prices[r]);
    }

    printf("           ------------------------------------------------------  --------  -------\n");
    printf("  Legend: [O] Available   [X] Booked");
    if (highlight && highlight->suggestion_found) {
        printf("   [*] Suggested Best Group Seats");
    }
    printf("\n  Available Seats: %d / %d\n", count_available_seats(show), ROWS * COLS);
}

GroupSuggestion suggest_best_group_seats(const Show *show, int group_size) {
    GroupSuggestion result;
    memset(&result, 0, sizeof(result));

    if (!show || group_size <= 0 || group_size > count_available_seats(show)) {
        return result;
    }

    const double center_r = (ROWS - 1) / 2.0; /* 3.5 -> between D and E */
    const double center_c = (COLS - 1) / 2.0; /* 5.5 -> between 6 and 7 */

    /* Phase 1: Look for contiguous seats together in the same row closest to hall centre */
    if (group_size <= COLS) {
        int found_contiguous = 0;
        double best_score = 1e18;
        int best_row = -1;
        int best_col_start = -1;

        for (int r = 0; r < ROWS; r++) {
            for (int c_start = 0; c_start <= COLS - group_size; c_start++) {
                int all_free = 1;
                for (int k = 0; k < group_size; k++) {
                    if (show->seats[r][c_start + k] != SEAT_AVAILABLE) {
                        all_free = 0;
                        break;
                    }
                }
                if (!all_free) {
                    continue;
                }

                double dr = (double)r - center_r;
                double block_mid_c = (double)c_start + (double)(group_size - 1) / 2.0;
                double dc = block_mid_c - center_c;
                int aisle_crossings = count_aisle_crossings(c_start, group_size);

                /* Prefer central rows (Gold zone) & central columns without crossing aisles */
                double score = (dr * dr) * 2.2 + (dc * dc) + (double)aisle_crossings * 6.0;

                if (!found_contiguous ||
                    score < best_score - 1e-9 ||
                    (abs_val(score - best_score) <= 1e-9 && r > best_row)) {
                    found_contiguous = 1;
                    best_score = score;
                    best_row = r;
                    best_col_start = c_start;
                }
            }
        }

        if (found_contiguous) {
            result.suggestion_found = 1;
            result.is_split = 0;
            result.count = group_size;
            result.score = best_score;
            for (int k = 0; k < group_size; k++) {
                result.seats[k].row = best_row;
                result.seats[k].col = best_col_start + k;
                result.total_price += get_seat_price(show, best_row);
            }
            int pct = 100 - (int)(best_score * 2.5);
            if (pct > 100) pct = 100;
            if (pct < 20) pct = 20;
            result.match_percent = pct;
            return result;
        }
    }

    /* Phase 2: No single-row contiguous block available; pick closest cluster to hall centre */
    typedef struct {
        int row;
        int col;
        double dist;
    } CandidateSeat;

    CandidateSeat candidates[ROWS * COLS];
    int cand_count = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (show->seats[r][c] == SEAT_AVAILABLE) {
                double dr = (double)r - center_r;
                double dc = (double)c - center_c;
                candidates[cand_count].row = r;
                candidates[cand_count].col = c;
                candidates[cand_count].dist = (dr * dr) * 2.2 + (dc * dc);
                cand_count++;
            }
        }
    }

    if (cand_count < group_size) {
        return result;
    }

    /* Sort candidates by proximity to hall centre */
    for (int i = 0; i < cand_count - 1; i++) {
        for (int j = i + 1; j < cand_count; j++) {
            if (candidates[j].dist < candidates[i].dist) {
                CandidateSeat tmp = candidates[i];
                candidates[i] = candidates[j];
                candidates[j] = tmp;
            }
        }
    }

    result.suggestion_found = 1;
    result.is_split = 1;
    result.count = group_size;
    double sum_dist = 0.0;
    for (int k = 0; k < group_size; k++) {
        result.seats[k].row = candidates[k].row;
        result.seats[k].col = candidates[k].col;
        result.total_price += get_seat_price(show, candidates[k].row);
        sum_dist += candidates[k].dist;
    }
    result.score = sum_dist / group_size;
    int pct = 85 - (int)(result.score * 2.5);
    if (pct > 95) pct = 95;
    if (pct < 15) pct = 15;
    result.match_percent = pct;

    return result;
}
