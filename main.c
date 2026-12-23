/*
 * snake - a simple terminal snake game in pure C (POSIX, no ncurses).
 *
 * Controls: arrow keys or WASD to move, q to quit.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define W 30
#define H 15
#define MAX_LEN (W * H)

typedef struct {
    int x, y;
} Point;

static Point snake[MAX_LEN];
static int len, dx, dy, score;
static Point food;

static struct termios orig_term;
static volatile sig_atomic_t quit_flag = 0;

/* ---------- terminal handling ---------- */

static void restore_terminal(void) {
    tcsetattr(STDIN_FILENO, TCSANOW, &orig_term);
    printf("\033[?25h"); /* show cursor */
    fflush(stdout);
}

static void on_sigint(int sig) {
    (void)sig;
    quit_flag = 1;
}

static void setup_terminal(void) {
    tcgetattr(STDIN_FILENO, &orig_term);
    atexit(restore_terminal);

    struct termios t = orig_term;
    t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    t.c_cc[VMIN] = 0;  /* non-blocking read */
    t.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &t);

    printf("\033[2J\033[?25l"); /* clear screen, hide cursor */
    signal(SIGINT, on_sigint);
}

static void sleep_ms(long ms) {
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

/* Reads all pending input; returns the last meaningful key (w/a/s/d/q) or 0. */
static int read_key(void) {
    char c;
    int result = 0;
    while (read(STDIN_FILENO, &c, 1) == 1) {
        if (c == '\033') { /* arrow keys: ESC [ A/B/C/D */
            char seq[2];
            if (read(STDIN_FILENO, &seq[0], 1) == 1 &&
                read(STDIN_FILENO, &seq[1], 1) == 1 && seq[0] == '[') {
                switch (seq[1]) {
                    case 'A': result = 'w'; break;
                    case 'B': result = 's'; break;
                    case 'C': result = 'd'; break;
                    case 'D': result = 'a'; break;
                }
            }
        } else if (c >= 'A' && c <= 'Z') {
            result = c - 'A' + 'a';
        } else {
            result = c;
        }
    }
    return result;
}

/* ---------- game logic ---------- */

static int on_snake(int x, int y) {
    for (int i = 0; i < len; i++)
        if (snake[i].x == x && snake[i].y == y) return 1;
    return 0;
}

static void place_food(void) {
    do {
        food.x = rand() % W;
        food.y = rand() % H;
    } while (on_snake(food.x, food.y));
}

static void reset_game(void) {
    len = 3;
    dx = 1;
    dy = 0;
    score = 0;
    for (int i = 0; i < len; i++) {
        snake[i].x = W / 2 - i;
        snake[i].y = H / 2;
    }
    place_food();
}

static void draw(void) {
    printf("\033[H"); /* cursor to top-left */
    printf(" SNAKE   score: %d\n", score);

    putchar('+');
    for (int x = 0; x < W; x++) putchar('-');
    printf("+\n");

    for (int y = 0; y < H; y++) {
        putchar('|');
        for (int x = 0; x < W; x++) {
            char ch = ' ';
            if (x == food.x && y == food.y) ch = '*';
            else if (x == snake[0].x && y == snake[0].y) ch = 'O';
            else if (on_snake(x, y)) ch = 'o';
            putchar(ch);
        }
        printf("|\n");
    }

    putchar('+');
    for (int x = 0; x < W; x++) putchar('-');
    printf("+\n arrows/WASD: move   q: quit\n");
    fflush(stdout);
}

/* Returns 1 if the snake is still alive after the step. */
static int step(void) {
    Point head = { snake[0].x + dx, snake[0].y + dy };

    if (head.x < 0 || head.x >= W || head.y < 0 || head.y >= H) return 0;

    int eating = (head.x == food.x && head.y == food.y);

    /* The tail moves away this turn, so it is safe to step on it (unless eating). */
    int check = eating ? len : len - 1;
    for (int i = 0; i < check; i++)
        if (snake[i].x == head.x && snake[i].y == head.y) return 0;

    if (eating && len < MAX_LEN) len++;
    memmove(&snake[1], &snake[0], (size_t)(len - 1) * sizeof(Point));
    snake[0] = head;

    if (eating) {
        score += 10;
        if (len == MAX_LEN) return 0; /* board full: you win! */
        place_food();
    }
    return 1;
}

static void handle_key(int key) {
    /* Disallow reversing straight into yourself. */
    if (key == 'w' && dy == 0) { dx = 0; dy = -1; }
    else if (key == 's' && dy == 0) { dx = 0; dy = 1; }
    else if (key == 'a' && dx == 0) { dx = -1; dy = 0; }
    else if (key == 'd' && dx == 0) { dx = 1; dy = 0; }
}

int main(void) {
    srand((unsigned)time(NULL));
    setup_terminal();

    for (;;) {
        reset_game();
        int alive = 1;

        while (alive && !quit_flag) {
            draw();
            long delay = 140 - score / 2; /* speeds up as you score */
            if (delay < 60) delay = 60;
            sleep_ms(delay);

            int key = read_key();
            if (key == 'q') { quit_flag = 1; break; }
            handle_key(key);
            alive = step();
        }

        if (quit_flag) break;

        draw();
        printf("\n GAME OVER! final score: %d\n press r to restart, q to quit\n", score);
        fflush(stdout);

        int key = 0;
        while (!quit_flag && key != 'r' && key != 'q') {
            sleep_ms(50);
            key = read_key();
        }
        if (quit_flag || key == 'q') break;
        printf("\033[2J");
    }

    printf("\033[2J\033[H");
    printf("Thanks for playing!\n");
    return 0;
}
