/*
 * hangman-c — Classic Hangman word guessing game
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_WORD_LEN 32
#define MAX_MISTAKES 6

static const char *words[] = {
    "elephant", "giraffe", "penguin", "dolphin", "octopus",
    "kangaroo", "cheetah", "gorilla", "peacock", "chameleon"
};
#define WORD_COUNT (sizeof(words) / sizeof(words[0]))

typedef struct {
    char word[MAX_WORD_LEN];
    char display[MAX_WORD_LEN];
    int  guessed[26];
    int  mistakes;
    int  word_len;
} Game;

static void pick_word(Game *g) {
    int idx = rand() % WORD_COUNT;
    strncpy(g->word, words[idx], MAX_WORD_LEN - 1);
    g->word_len = (int)strlen(g->word);
    for (int i = 0; i < g->word_len; i++) g->display[i] = '_';
    g->display[g->word_len] = '\0';
    g->mistakes = 0;
    memset(g->guessed, 0, sizeof(g->guessed));
}

static int guess_letter(Game *g, char ch) {
    int correct = 0;
    for (int i = 0; i < g->word_len; i++) {
        if (g->word[i] == ch) { g->display[i] = ch; correct = 1; }
    }
    if (!correct) g->mistakes++;
    return correct;
}

static int is_won(const Game *g) {
    return strchr(g->display, '_') == NULL;
}

int main(void) {
    srand((unsigned int)time(NULL));
    Game g;
    char input[16];

    pick_word(&g);
    while (g.mistakes < MAX_MISTAKES) {
        printf("\nWord: %s\n", g.display);
        printf("Mistakes: %d/%d\n", g.mistakes, MAX_MISTAKES);
        printf("Enter a letter: ");
        if (!fgets(input, sizeof(input), stdin)) break;
        char ch = tolower((unsigned char)input[0]);
        if (!isalpha((unsigned char)ch)) continue;
        if (g.guessed[ch - 'a']) { printf("Already guessed!\n"); continue; }
        g.guessed[ch - 'a'] = 1;
        if (guess_letter(&g, ch) && is_won(&g)) {
            printf("\nYou got it! The word was: %s\n", g.word);
            return 0;
        }
    }
    printf("\nGame over! The word was: %s\n", g.word);
    return 0;
}
