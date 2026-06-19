/*
 * hangman-c — Classic Hangman word guessing game for the terminal
 *
 * Features:
 *   - Random word selection from hand-picked categories
 *   - ASCII art gallows progression (7 stages)
 *   - Color-coded feedback for correct/incorrect guesses
 *   - Tracks score across multiple rounds
 *   - Clean, portable C99
 *
 * Compile:  gcc -o hangman hangman.c
 * Run:      ./hangman
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ── ANSI color codes ─────────────────────────────────────── */
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"
#define BOLD    "\033[1m"

/* ── Constants ─────────────────────────────────────────────── */
#define MAX_WORD_LEN   32
#define MAX_WORDS      80
#define MAX_MISTAKES    6
#define ALPHABET_SIZE  26

/* ── Gallows ASCII art (7 stages: 0 = full health … 6 = dead) ── */
const char *gallows[] = {
    /* 0 — empty */
    "     +-----+\n"
    "     |     |\n"
    "           |\n"
    "           |\n"
    "           |\n"
    "           |\n"
    "    =========\n",
    /* 1 — head */
    "     +-----+\n"
    "     |     |\n"
    "     O     |\n"
    "           |\n"
    "           |\n"
    "           |\n"
    "    =========\n",
    /* 2 — head + torso */
    "     +-----+\n"
    "     |     |\n"
    "     O     |\n"
    "     |     |\n"
    "           |\n"
    "           |\n"
    "    =========\n",
    /* 3 — head + torso + one arm */
    "     +-----+\n"
    "     |     |\n"
    "     O     |\n"
    "    /|     |\n"
    "           |\n"
    "           |\n"
    "    =========\n",
    /* 4 — head + torso + both arms */
    "     +-----+\n"
    "     |     |\n"
    "     O     |\n"
    "    /|\\    |\n"
    "           |\n"
    "           |\n"
    "    =========\n",
    /* 5 — head + torso + arms + one leg */
    "     +-----+\n"
    "     |     |\n"
    "     O     |\n"
    "    /|\\    |\n"
    "    /      |\n"
    "           |\n"
    "    =========\n",
    /* 6 — full body (dead) */
    "     +-----+\n"
    "     |     |\n"
    "     O     |\n"
    "    /|\\    |\n"
    "    / \\    |\n"
    "           |\n"
    "    =========\n"
};

/* ── Word bank ─────────────────────────────────────────────── */
const char *animals[] = {
    "elephant", "giraffe",   "penguin",  "dolphin",  "octopus",
    "kangaroo", "cheetah",   "gorilla",  "peacock",  "chameleon",
    "flamingo", "hedgehog",  "jaguar",   "koala",    "lemur"
};

const char *foods[] = {
    "pizza",    "spaghetti", "sandwich", "pineapple", "chocolate",
    "broccoli", "avocado",   "pancake",  "omelette",  "lasagna",
    "muffin",   "burrito",   "sushi",    "popcorn",   "cupcake"
};

const char *tech[] = {
    "keyboard",  "monitor",   "circuit",   "transistor", "algorithm",
    "database",  "compiler",  "ethernet",  "firmware",   "protocol",
    "python",    "terminal",  "graphics",  "cipher",     "syntax"
};

const char *nature[] = {
    "waterfall", "mountain",  "rainbow",   "thunder",    "galaxy",
    "volcano",   "blossom",   "glacier",   "horizon",    "aurora",
    "coral",     "meadow",    "cascade",   "nebula",     "tornado"
};

/* ── Category lookup ──────────────────────────────────────── */
typedef struct {
    const char *name;
    const char **words;
    int count;
} Category;

static const Category categories[] = {
    {"Animals",   animals,  sizeof(animals)  / sizeof(animals[0])},
    {"Foods",     foods,    sizeof(foods)    / sizeof(foods[0])},
    {"Technology", tech,    sizeof(tech)     / sizeof(tech[0])},
    {"Nature",    nature,   sizeof(nature)   / sizeof(nature[0])},
};
#define CAT_COUNT  (sizeof(categories) / sizeof(categories[0]))

/* ── Screen helpers ───────────────────────────────────────── */
static void clear_screen(void) {
    printf("\033[2J\033[H");
}

static void print_header(void) {
    printf(BOLD CYAN
           "  _   _                                           \n"
           " | | | | __ _ _ __   __ _ _ __ ___   __ _ _ __   \n"
           " | |_| |/ _` | '_ \\ / _` | '_ ` _ \\ / _` | '_ \\ \n"
           " |  _  | (_| | | | | (_| | | | | | | (_| | | | |\n"
           " |_| |_|\\__,_|_| |_|\\__, |_| |_| |_|\\__,_|_| |_|\n"
           "                    |___/                        \n"
           RESET "\n");
}

/* ── Game state ───────────────────────────────────────────── */
typedef struct {
    char word[MAX_WORD_LEN];         /* secret word */
    char display[MAX_WORD_LEN];      /* revealed letters + underscores */
    int  guessed[ALPHABET_SIZE];     /* which letters have been tried */
    int  mistakes;                   /* wrong guesses so far */
    int  word_len;                   /* length of secret word */
    const char *category;            /* category name */
} Game;

/* ── Pick a random word from a random category ────────────── */
static void pick_word(Game *g) {
    int cat_idx = rand() % CAT_COUNT;
    const Category *cat = &categories[cat_idx];
    int word_idx = rand() % cat->count;

    g->category = cat->name;
    strncpy(g->word, cat->words[word_idx], MAX_WORD_LEN - 1);
    g->word[MAX_WORD_LEN - 1] = '\0';
    g->word_len = (int)strlen(g->word);

    /* Initialise display buffer */
    for (int i = 0; i < g->word_len; i++)
        g->display[i] = '_';
    g->display[g->word_len] = '\0';

    /* Reset state */
    g->mistakes = 0;
    memset(g->guessed, 0, sizeof(g->guessed));
}

/* ── Try guessing a letter; return 1 if correct ──────────── */
static int guess_letter(Game *g, char ch) {
    int correct = 0;
    for (int i = 0; i < g->word_len; i++) {
        if (g->word[i] == ch) {
            g->display[i] = ch;
            correct = 1;
        }
    }
    if (!correct) g->mistakes++;
    return correct;
}

/* ── Draw the current game state ──────────────────────────── */
static void draw_game(const Game *g) {
    clear_screen();
    print_header();

    /* Category and remaining attempts */
    printf(" " BOLD YELLOW "Category:" RESET " %s\n", g->category);
    printf(" " BOLD YELLOW "Mistakes:" RESET " %d / %d\n\n",
           g->mistakes, MAX_MISTAKES);

    /* Gallows */
    printf(BOLD "%s" RESET, gallows[g->mistakes]);

    /* Word display */
    printf("\n    ");
    for (int i = 0; i < g->word_len; i++) {
        if (g->display[i] == '_')
            printf(BOLD "_ " RESET);
        else
            printf(BOLD GREEN "%c " RESET, g->display[i]);
    }
    printf("\n\n");

    /* Guessed letters */
    printf(" " BOLD "Guessed:" RESET " ");
    int any = 0;
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (g->guessed[i]) {
            char c = 'a' + i;
            /* Check if letter is in the word */
            int in_word = 0;
            for (int j = 0; j < g->word_len; j++) {
                if (g->word[j] == c) { in_word = 1; break; }
            }
            printf("%s%c " RESET, in_word ? GREEN : RED, c);
            any = 1;
        }
    }
    if (!any) printf("(none)");
    printf("\n\n");
}

/* ── Check if the word is fully revealed ──────────────────── */
static int is_won(const Game *g) {
    return strchr(g->display, '_') == NULL;
}

/* ── Single round of play ─────────────────────────────────── */
static int play_round(Game *g) {
    pick_word(g);
    char input[16];

    while (g->mistakes < MAX_MISTAKES) {
        draw_game(g);
        printf(" " BOLD "Enter a letter:" RESET " ");

        if (!fgets(input, sizeof(input), stdin)) break;
        /* Remove trailing newline */
        size_t len = strlen(input);
        if (len > 0 && input[len - 1] == '\n') input[len - 1] = '\0';

        if (strlen(input) == 0) continue;

        char ch = tolower((unsigned char)input[0]);
        if (!isalpha((unsigned char)ch)) {
            printf(RED "  Please enter a letter (a–z).\n" RESET);
            printf("  " BOLD "[Press Enter]" RESET);
            getchar();
            continue;
        }

        int idx = ch - 'a';
        if (g->guessed[idx]) {
            printf(YELLOW "  You already guessed '%c'.\n" RESET, ch);
            printf("  " BOLD "[Press Enter]" RESET);
            getchar();
            continue;
        }

        g->guessed[idx] = 1;

        if (guess_letter(g, ch)) {
            if (is_won(g)) {
                draw_game(g);
                printf(GREEN BOLD "  >>> You got it! The word was: %s%s%s\n" RESET,
                       CYAN, g->word, GREEN);
                return 1;  /* WIN */
            }
        }
    }

    /* Lost */
    draw_game(g);
    printf(RED BOLD "  >>> Oh no! The word was: %s%s%s\n" RESET,
           CYAN, g->word, RED);
    return 0;  /* LOSS */
}

/* ── Main ──────────────────────────────────────────────────── */
int main(void) {
    srand((unsigned int)time(NULL));

    int wins = 0, losses = 0;

    /* Seed with first random for variety on fast systems */
    rand(); rand();

    while (1) {
        Game g;
        clear_screen();
        print_header();
        printf(" " BOLD "    Win streak: %s%d" RESET "   Total: %s%d" RESET "\n\n",
               GREEN, wins, CYAN, wins + losses);
        printf(" " BOLD "  1." RESET "  Play\n");
        printf(" " BOLD "  2." RESET "  Quit\n\n");
        printf(" " BOLD "  Choice:" RESET " ");

        char choice[16];
        if (!fgets(choice, sizeof(choice), stdin)) break;
        if (choice[0] == '2' || tolower((unsigned char)choice[0]) == 'q') break;
        if (choice[0] != '1' && choice[0] != '\n' &&
            tolower((unsigned char)choice[0]) != 'p') continue;

        if (play_round(&g))
            wins++;
        else
            losses++;

        printf("\n  " BOLD "[Press Enter to continue]" RESET);
        getchar();
    }

    clear_screen();
    printf("\n" BOLD "  Thanks for playing Hangman!\n" RESET);
    printf("  Final score — %s%d win(s)%s  %s%d loss(es)%s\n\n",
           GREEN, wins, RESET, RED, losses, RESET);
    return 0;
}
