/*
 * Game 8: Ticket Counter (Answer to Sell)
 * Data structures: Queue (FIFO circular array) + Array (question bank)
 *
 * Compile (Windows): gcc -O2 -Wall -o ticket_counter.exe ticket_counter.c
 * Compile (Linux)  : gcc -O2 -Wall -o ticket_counter ticket_counter.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
  #include <conio.h>
#else
  #include <unistd.h>
  #include <termios.h>
  #include <fcntl.h>
  #include <sys/select.h>
#endif

/* ---------------- ANSI Colors & Terminal Helpers ---------------- */
#define ESC "\x1b"
#define RESET       ESC "[0m"
#define BOLD        ESC "[1m"
#define DIM         ESC "[2m"
#define STRIKE      ESC "[9m"

#define FG_BLACK    ESC "[30m"
#define FG_RED      ESC "[91m"
#define FG_GREEN    ESC "[92m"
#define FG_YELLOW   ESC "[93m"
#define FG_BLUE     ESC "[94m"
#define FG_MAGENTA  ESC "[95m"
#define FG_CYAN     ESC "[96m"
#define FG_WHITE    ESC "[97m"
#define FG_GRAY     ESC "[90m"

#define BG_DARK     ESC "[48;5;235m"
#define BG_BLUE     ESC "[44m"
#define BG_GREEN    ESC "[42m"
#define BG_RED      ESC "[41m"
#define BG_YELLOW   ESC "[43m"

#define TOTAL_CUSTOMERS 15
#define MAX_QUEUE       6
#define MAX_LIVES       3
#define ANGER_MAX       100
#define ANGER_WRONG_PENALTY 25
#define ANGER_PER_SEC   5.5   /* ~18 seconds per customer if no wrong answers */

/* ---------------- Platform Abstraction ---------------- */
#ifndef _WIN32
static struct termios orig_termios;
static int term_raw = 0;

static void term_restore(void) {
    if (term_raw) {
        tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
        term_raw = 0;
    }
    printf(ESC "[?25h" RESET);
    fflush(stdout);
}

static void term_init(void) {
    struct termios raw;
    tcgetattr(STDIN_FILENO, &orig_termios);
    raw = orig_termios;
    raw.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    term_raw = 1;
    atexit(term_restore);
    printf(ESC "[?25l" ESC "[2J");
    fflush(stdout);
}

static int key_pressed(void) {
    struct timeval tv = {0, 0};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

static int read_key(void) {
    unsigned char c = 0;
    if (read(STDIN_FILENO, &c, 1) <= 0) return -1;
    return (int)c;
}

static void sleep_ms(int ms) {
    usleep((useconds_t)ms * 1000);
}

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}
#else
static DWORD orig_out_mode = 0;

static void term_restore(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE && orig_out_mode) {
        SetConsoleMode(hOut, orig_out_mode);
    }
    printf(ESC "[?25h" RESET);
    fflush(stdout);
}

static void term_init(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            orig_out_mode = mode;
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
    SetConsoleOutputCP(CP_UTF8);
    atexit(term_restore);
    printf(ESC "[?25l" ESC "[2J");
    fflush(stdout);
}

static int key_pressed(void) {
    return _kbhit();
}

static int read_key(void) {
    int c = _getch();
    if (c == 0 || c == 224) {
        _getch(); /* discard extended scan code */
        return -1;
    }
    return c;
}

static void sleep_ms(int ms) {
    Sleep((DWORD)ms);
}

static double now_sec(void) {
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER counter;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)freq.QuadPart;
}
#endif

/* ---------------- Data Structure 1: Question Bank (Array) ---------------- */
typedef struct {
    const char *topic;
    const char *text;
    const char *options[4];
    int correct; /* 0..3 */
} Question;

static const Question bank[] = {
    { "Queue", "Which principle does a standard Queue follow?",
      { "LIFO (Last In First Out)", "FIFO (First In First Out)", "Random Access", "Priority Only" }, 1 },
    { "Queue", "Where are new elements added in a Queue?",
      { "At the Front", "In the Middle", "At the Rear", "At Index 0 Always" }, 2 },
    { "Queue", "Removing an element from the front of a Queue is called:",
      { "Push", "Pop", "Enqueue", "Dequeue" }, 3 },
    { "Queue", "Time complexity of enqueue/dequeue in a circular array queue?",
      { "O(1)", "O(log n)", "O(n)", "O(n^2)" }, 0 },
    { "Stack", "Which principle does a Stack follow?",
      { "FIFO", "LIFO", "LILO", "Sorted Order" }, 1 },
    { "Stack", "Which data structure is used for function call recursion?",
      { "Queue", "Stack", "Hash Table", "Graph" }, 1 },
    { "Stack", "What happens when you Pop from an empty Stack?",
      { "Overflow", "Underflow", "Segmentation", "Rotation" }, 1 },
    { "Array", "Time complexity to access arr[i] by index in an Array?",
      { "O(n)", "O(log n)", "O(1)", "O(n log n)" }, 2 },
    { "Array", "Elements in a C array are stored in:",
      { "Random heap blocks", "Contiguous memory", "Linked nodes", "Tree levels" }, 1 },
    { "Array", "Worst-case time to insert at index 0 of a size-n array?",
      { "O(1)", "O(log n)", "O(n)", "O(n^2)" }, 2 },
    { "Sorting", "Which sorting algorithm has O(n log n) worst-case time?",
      { "Bubble Sort", "Insertion Sort", "Merge Sort", "Selection Sort" }, 2 },
    { "Sorting", "Which sort repeatedly swaps adjacent out-of-order elements?",
      { "Bubble Sort", "Quick Sort", "Heap Sort", "Radix Sort" }, 0 },
    { "Sorting", "Average time complexity of Quick Sort?",
      { "O(n)", "O(n log n)", "O(n^2)", "O(log n)" }, 1 },
    { "Searching", "Binary Search requires the array to be:",
      { "Circular", "Sorted", "Reversed", "Prime-sized" }, 1 },
    { "Searching", "Time complexity of Binary Search on n elements?",
      { "O(1)", "O(log n)", "O(n)", "O(n log n)" }, 1 },
    { "Linked List", "Each node in a singly linked list stores data and:",
      { "Two indices", "Next pointer", "Parent pointer", "Hash key" }, 1 },
    { "Linked List", "Inserting at the head of a linked list takes:",
      { "O(1)", "O(log n)", "O(n)", "O(n^2)" }, 0 },
    { "Tree", "In a Binary Search Tree, left child values are:",
      { "Greater than root", "Equal to root", "Less than root", "Random" }, 2 },
    { "Tree", "Which traversal visits Left -> Root -> Right?",
      { "Preorder", "Inorder", "Postorder", "Level-order" }, 1 },
    { "Tree", "Level-order traversal of a tree uses which structure?",
      { "Stack", "Queue", "Array only", "Matrix" }, 1 },
    { "Hashing", "Average lookup time in a well-sized Hash Table?",
      { "O(1)", "O(log n)", "O(n)", "O(n^2)" }, 0 },
    { "Graph", "Breadth-First Search (BFS) uses which data structure?",
      { "Stack", "Queue", "Heap", "Trie" }, 1 },
    { "Graph", "Depth-First Search (DFS) uses which data structure?",
      { "Queue", "Stack", "Circular Buffer", "B-Tree" }, 1 }
};

#define BANK_SIZE ((int)(sizeof(bank) / sizeof(bank[0])))

/* ---------------- Data Structure 2: Customer Queue (FIFO) ---------------- */
typedef struct {
    int id;
    const char *name;
    double anger;       /* 0.0 .. 100.0 */
    int q_idx;          /* index into bank[] */
    int eliminated[4];  /* 1 if player already guessed wrong */
} Customer;

typedef struct {
    Customer items[MAX_QUEUE];
    int front;
    int rear;
    int count;
} Queue;

static void q_init(Queue *q) {
    q->front = 0;
    q->rear = 0;
    q->count = 0;
}

static int q_is_empty(const Queue *q) {
    return q->count == 0;
}

static int q_is_full(const Queue *q) {
    return q->count == MAX_QUEUE;
}

static int enqueue(Queue *q, Customer c) {
    if (q_is_full(q)) return 0;
    q->items[q->rear] = c;
    q->rear = (q->rear + 1) % MAX_QUEUE;
    q->count++;
    return 1;
}

static int dequeue(Queue *q, Customer *out) {
    if (q_is_empty(q)) return 0;
    if (out) *out = q->items[q->front];
    q->front = (q->front + 1) % MAX_QUEUE;
    q->count--;
    return 1;
}

static Customer *peek(Queue *q) {
    if (q_is_empty(q)) return NULL;
    return &q->items[q->front];
}

static const Customer *q_at(const Queue *q, int offset) {
    if (offset < 0 || offset >= q->count) return NULL;
    return &q->items[(q->front + offset) % MAX_QUEUE];
}

/* ---------------- Game State ---------------- */
typedef enum {
    STATE_START,
    STATE_PLAYING,
    STATE_WIN,
    STATE_GAMEOVER
} GameState;

typedef struct {
    GameState state;
    Queue line;
    int lives;
    int score;
    int sold;
    int spawned;
    int resolved;       /* sold + left_angry == TOTAL_CUSTOMERS at win */
    double elapsed;
    double last_tick;
    double spawn_timer;
    int frame;

    /* Feedback / leaving animation */
    char banner[96];
    int banner_type;    /* 0=none, 1=good, 2=bad */
    double banner_timer;
    int leaving_type;   /* 0=none, 1=happy, 2=angry */
    double leaving_timer;

    /* Shuffled question order so questions don't repeat back-to-back */
    int q_order[BANK_SIZE];
    int q_cursor;
} Game;

static const char *customer_names[] = {
    "Aarav", "Maya", "Leo", "Zara", "Noah",
    "Diya", "Sam", "Nina", "Omar", "Eva",
    "Kian", "Lia", "Rey", "Tara", "Max"
};

static void shuffle_questions(Game *g) {
    for (int i = 0; i < BANK_SIZE; i++) g->q_order[i] = i;
    for (int i = BANK_SIZE - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = g->q_order[i];
        g->q_order[i] = g->q_order[j];
        g->q_order[j] = tmp;
    }
    g->q_cursor = 0;
}

static int next_question(Game *g) {
    if (g->q_cursor >= BANK_SIZE) {
        shuffle_questions(g);
    }
    return g->q_order[g->q_cursor++];
}

static void spawn_customer(Game *g) {
    if (g->spawned >= TOTAL_CUSTOMERS || q_is_full(&g->line)) return;
    Customer c;
    memset(&c, 0, sizeof(c));
    c.id = g->spawned + 1;
    c.name = customer_names[g->spawned % (int)(sizeof(customer_names) / sizeof(customer_names[0]))];
    c.anger = 0.0;
    c.q_idx = next_question(g);
    if (enqueue(&g->line, c)) {
        g->spawned++;
    }
}

static void game_reset(Game *g) {
    memset(g, 0, sizeof(*g));
    g->state = STATE_PLAYING;
    q_init(&g->line);
    g->lives = MAX_LIVES;
    g->last_tick = now_sec();
    shuffle_questions(g);

    /* Start with 4 customers in the queue */
    for (int i = 0; i < 4; i++) {
        spawn_customer(g);
    }
    g->spawn_timer = 1.6;
}

static void finish_customer(Game *g, int sold_ticket) {
    Customer served;
    if (!dequeue(&g->line, &served)) return;
    g->resolved++;

    if (sold_ticket) {
        int speed_bonus = (int)((ANGER_MAX - served.anger) * 0.5);
        if (speed_bonus < 5) speed_bonus = 5;
        int pts = 10 + speed_bonus;
        g->score += pts;
        g->sold++;
        snprintf(g->banner, sizeof(g->banner),
                 "Ticket SOLD to %s! +%d pts (Dequeue FRONT)", served.name, pts);
        g->banner_type = 1;
        g->leaving_type = 1;
    } else {
        g->lives--;
        snprintf(g->banner, sizeof(g->banner),
                 "%s left ANGRY! -1 Life (Dequeue FRONT)", served.name);
        g->banner_type = 2;
        g->leaving_type = 2;
    }
    g->banner_timer = 2.0;
    g->leaving_timer = 0.9;

    /* Immediately bring in a waiting customer if needed so the line stays lively */
    if (q_is_empty(&g->line) && g->spawned < TOTAL_CUSTOMERS) {
        spawn_customer(g);
    }

    if (g->lives <= 0) {
        g->state = STATE_GAMEOVER;
    } else if (g->resolved >= TOTAL_CUSTOMERS) {
        g->state = STATE_WIN;
    }
}

static void handle_answer(Game *g, int choice) {
    Customer *front = peek(&g->line);
    if (!front) return;
    if (choice < 0 || choice > 3) return;
    if (front->eliminated[choice]) return;

    const Question *q = &bank[front->q_idx];
    if (choice == q->correct) {
        finish_customer(g, 1);
    } else {
        front->eliminated[choice] = 1;
        front->anger += ANGER_WRONG_PENALTY;
        if (front->anger > ANGER_MAX) front->anger = ANGER_MAX;
        snprintf(g->banner, sizeof(g->banner),
                 "Wrong answer! %s's anger jumped +%d%%!", front->name, ANGER_WRONG_PENALTY);
        g->banner_type = 2;
        g->banner_timer = 1.6;
        if (front->anger >= ANGER_MAX) {
            finish_customer(g, 0);
        }
    }
}

static void game_update(Game *g, double dt) {
    if (g->state != STATE_PLAYING) return;

    g->elapsed += dt;
    g->frame++;

    if (g->banner_timer > 0) {
        g->banner_timer -= dt;
        if (g->banner_timer <= 0) g->banner_type = 0;
    }
    if (g->leaving_timer > 0) {
        g->leaving_timer -= dt;
        if (g->leaving_timer <= 0) g->leaving_type = 0;
    }

    /* Enqueue new customers over time up to TOTAL_CUSTOMERS */
    if (g->spawned < TOTAL_CUSTOMERS && !q_is_full(&g->line)) {
        g->spawn_timer -= dt;
        if (g->spawn_timer <= 0) {
            spawn_customer(g);
            g->spawn_timer = 2.2;
        }
    }

    /* Front customer's anger rises with time */
    Customer *front = peek(&g->line);
    if (front) {
        front->anger += ANGER_PER_SEC * dt;
        if (front->anger >= ANGER_MAX) {
            front->anger = ANGER_MAX;
            finish_customer(g, 0);
        }
    }
}

/* ---------------- UI Rendering ---------------- */
static void print_line_clear(void) {
    printf(ESC "[K\n");
}

static void draw_anger_bar(double anger, int width) {
    int filled = (int)((anger / ANGER_MAX) * width + 0.5);
    if (filled < 0) filled = 0;
    if (filled > width) filled = width;

    const char *col = FG_GREEN;
    if (anger >= 70.0) col = FG_RED;
    else if (anger >= 40.0) col = FG_YELLOW;

    printf("%s[", col);
    for (int i = 0; i < width; i++) {
        if (i < filled) printf("█");
        else printf(FG_GRAY "░" "%s", col);
    }
    printf("]" RESET);
}

static void draw_start(void) {
    printf(ESC "[H");
    printf("\n");
    printf(FG_CYAN BOLD "  ╔══════════════════════════════════════════════════════════════════════════╗\n");
    printf(           "  ║                  GAME 8 : TICKET COUNTER (Answer to Sell)                ║\n");
    printf(           "  ╚══════════════════════════════════════════════════════════════════════════╝\n" RESET);
    print_line_clear();
    printf(FG_WHITE "   Data Structures: " FG_YELLOW "Queue (FIFO Circular Array)" FG_WHITE " + " FG_YELLOW "Array (Question Bank)\n" RESET);
    print_line_clear();
    printf(FG_CYAN  "  ┌─ STORY & RULES ──────────────────────────────────────────────────────────┐\n");
    printf(FG_WHITE "  │  You run a theatre ticket counter. Customers line up in a FIFO Queue.    │\n");
    printf(         "  │  Serve the FRONT customer by answering their DSA question (keys 1 - 4).  │\n");
    printf(         "  │                                                                          │\n");
    printf(         "  │  • " FG_GREEN "Correct answer" FG_WHITE " -> Ticket sold (+points) & customer is DEQUEUED.       │\n");
    printf(         "  │  • " FG_YELLOW "Wrong answer  " FG_WHITE " -> Anger jumps +%d%%! Try again before meter fills.     │\n", ANGER_WRONG_PENALTY);
    printf(         "  │  • " FG_RED   "Meter 100%%    " FG_WHITE " -> Customer leaves angry, DEQUEUED, and you lose 1 life. │\n");
    printf(         "  │  • " FG_CYAN  "Goal          " FG_WHITE " -> Serve all %d customers before your 3 lives run out!   │\n", TOTAL_CUSTOMERS);
    printf(FG_CYAN  "  └──────────────────────────────────────────────────────────────────────────┘\n" RESET);
    print_line_clear();
    printf(FG_GREEN BOLD "           >>> Press [ENTER] to open the Ticket Counter, or [Q] to quit <<<\n" RESET);
    for (int i = 0; i < 10; i++) print_line_clear();
    fflush(stdout);
}

static void draw_game(const Game *g) {
    printf(ESC "[H");

    /* 1. Top HUD Bar */
    int mins = (int)g->elapsed / 60;
    int secs = (int)g->elapsed % 60;
    printf(FG_CYAN BOLD "  ╔══════════════════════════════════════════════════════════════════════════╗\n" RESET);
    printf(FG_CYAN BOLD "  ║ " RESET FG_WHITE BOLD "LIVES: " RESET);
    for (int i = 0; i < MAX_LIVES; i++) {
        if (i < g->lives) printf(FG_RED "♥ " RESET);
        else printf(FG_GRAY "♡ " RESET);
    }
    printf("   " FG_WHITE BOLD "SCORE: " FG_YELLOW "%-5d" RESET, g->score);
    printf("   " FG_WHITE BOLD "SOLD: " FG_GREEN "%2d/%-2d" RESET, g->sold, TOTAL_CUSTOMERS);
    printf("   " FG_WHITE BOLD "TIME: " FG_CYAN "%d:%02d" RESET, mins, secs);
    printf("   " FG_GRAY "[Q] Quit" FG_CYAN BOLD " ║\n" RESET);
    printf(FG_CYAN BOLD "  ╚══════════════════════════════════════════════════════════════════════════╝\n" RESET);

    /* 2. Front Customer Speech Bubble */
    const Customer *front = q_at(&g->line, 0);
    if (front) {
        const Question *q = &bank[front->q_idx];
        printf(FG_YELLOW "   %s asks [%s]:\n" RESET, front->name, q->topic);
        printf(FG_WHITE "   ╭────────────────────────────────────────────────────────────────────────╮\n");
        printf(         "   │ %-70.70s │\n", q->text);
        printf(         "   ╰──┬─────────────────────────────────────────────────────────────────────╯\n");
        printf(         "      ▼\n" RESET);
    } else {
        for (int i = 0; i < 5; i++) print_line_clear();
    }

    /* 3. Counter + Animated Customer Queue */
    int bob = (g->frame / 4) % 2; /* subtle idle animation */
    printf(FG_GRAY "  [COUNTER]" RESET);
    if (g->leaving_type == 1) {
        printf(FG_GREEN BOLD "  \\o/ Ticket Bought!   " RESET);
    } else if (g->leaving_type == 2) {
        printf(FG_RED BOLD "  >:( Left Angry!    " RESET);
    } else {
        printf("                     ");
    }
    printf(FG_GRAY "Queue: %d/%d   Remaining: %d" RESET,
           g->line.count, MAX_QUEUE, TOTAL_CUSTOMERS - g->resolved);
    print_line_clear();

    /* Row A: Anger meters above each customer */
    printf("   ┌─────┐   ");
    for (int i = 0; i < MAX_QUEUE; i++) {
        const Customer *c = q_at(&g->line, i);
        if (c) {
            draw_anger_bar(c->anger, 6);
            printf("  ");
        } else {
            printf("          ");
        }
    }
    print_line_clear();

    /* Row B: Heads */
    printf("   │ " FG_CYAN "TKT" RESET " │   ");
    for (int i = 0; i < MAX_QUEUE; i++) {
        const Customer *c = q_at(&g->line, i);
        if (c) {
            const char *face = (c->anger >= 70) ? "(>_<)" : (c->anger >= 40) ? "(o_o)" : "(^_^)";
            const char *col = (i == 0) ? FG_YELLOW BOLD : FG_WHITE;
            printf(" %s%s" RESET "    ", col, face);
        } else {
            printf("          ");
        }
    }
    print_line_clear();

    /* Row C: Bodies (animated walk/bob) */
    printf("   │  █  │   ");
    for (int i = 0; i < MAX_QUEUE; i++) {
        const Customer *c = q_at(&g->line, i);
        if (c) {
            const char *body = bob ? " /|\\  " : "  |   ";
            printf(" %s%-6s" RESET "   ", (i == 0) ? FG_CYAN : FG_GRAY, body);
        } else {
            printf("          ");
        }
    }
    print_line_clear();

    /* Row D: Legs + Names */
    printf("   └─────┘   ");
    for (int i = 0; i < MAX_QUEUE; i++) {
        const Customer *c = q_at(&g->line, i);
        if (c) {
            printf(" %-8.8s ", c->name);
        } else {
            printf("          ");
        }
    }
    print_line_clear();

    /* Row E: FRONT / REAR Queue Pointers */
    printf("             ");
    for (int i = 0; i < MAX_QUEUE; i++) {
        if (g->line.count > 0 && i == 0 && i == g->line.count - 1) {
            printf(FG_GREEN "FRONT/REAR" RESET);
        } else if (g->line.count > 0 && i == 0) {
            printf(FG_GREEN "^ FRONT   " RESET);
        } else if (g->line.count > 0 && i == g->line.count - 1) {
            printf(FG_MAGENTA "^ REAR    " RESET);
        } else {
            printf("          ");
        }
    }
    print_line_clear();

    /* 4. Answer Buttons */
    print_line_clear();
    if (front) {
        const Question *q = &bank[front->q_idx];
        for (int i = 0; i < 4; i++) {
            if (front->eliminated[i]) {
                printf("   " FG_GRAY STRIKE "[%d] %-64.64s" RESET, i + 1, q->options[i]);
            } else {
                printf("   " FG_CYAN BOLD "[%d]" RESET FG_WHITE " %-64.64s" RESET, i + 1, q->options[i]);
            }
            print_line_clear();
        }
    } else {
        for (int i = 0; i < 4; i++) print_line_clear();
    }

    /* 5. Status / Feedback Banner */
    print_line_clear();
    if (g->banner_type == 1) {
        printf("   " BG_GREEN FG_BLACK BOLD " %s " RESET, g->banner);
    } else if (g->banner_type == 2) {
        printf("   " BG_RED FG_WHITE BOLD " %s " RESET, g->banner);
    } else {
        printf("   " FG_GRAY "Press 1, 2, 3, or 4 to answer the front customer's question." RESET);
    }
    print_line_clear();
    fflush(stdout);
}

static void draw_end(const Game *g) {
    printf(ESC "[H");
    printf("\n");
    if (g->state == STATE_WIN) {
        printf(FG_GREEN BOLD "  ╔══════════════════════════════════════════════════════════════════════════╗\n");
        printf(             "  ║                        ALL CUSTOMERS SERVED! YOU WIN!                    ║\n");
        printf(             "  ╚══════════════════════════════════════════════════════════════════════════╝\n" RESET);
    } else {
        printf(FG_RED BOLD   "  ╔══════════════════════════════════════════════════════════════════════════╗\n");
        printf(             "  ║                         OUT OF LIVES! GAME OVER!                         ║\n");
        printf(             "  ╚══════════════════════════════════════════════════════════════════════════╝\n" RESET);
    }
    print_line_clear();
    printf(FG_WHITE "   ┌─ FINAL REPORT ─────────────────────────────────────────────────────────┐\n");
    printf(         "   │  Tickets Sold : " FG_GREEN "%2d / %-2d" FG_WHITE "                                                │\n", g->sold, TOTAL_CUSTOMERS);
    printf(         "   │  Lives Left   : " FG_RED   "%2d / %-2d" FG_WHITE "                                                │\n", g->lives, MAX_LIVES);
    printf(         "   │  Total Score  : " FG_YELLOW "%-6d" FG_WHITE "                                                 │\n", g->score);
    printf(         "   │  Time Elapsed : " FG_CYAN   "%d:%02d" FG_WHITE "                                                   │\n", (int)g->elapsed / 60, (int)g->elapsed % 60);
    printf(         "   └────────────────────────────────────────────────────────────────────────┘\n" RESET);
    print_line_clear();
    printf(FG_CYAN BOLD "            Press [R] to Play Again   or   [Q] to Quit\n" RESET);
    for (int i = 0; i < 12; i++) print_line_clear();
    fflush(stdout);
}

/* ---------------- Main Loop ---------------- */
int main(void) {
    srand((unsigned int)time(NULL));
    term_init();

    Game g;
    memset(&g, 0, sizeof(g));
    g.state = STATE_START;

    int running = 1;
    while (running) {
        double t = now_sec();
        double dt = (g.last_tick > 0) ? (t - g.last_tick) : 0.05;
        if (dt > 0.2) dt = 0.2;
        g.last_tick = t;

        while (key_pressed()) {
            int k = read_key();
            if (k == 'q' || k == 'Q') {
                running = 0;
                break;
            }
            if (g.state == STATE_START) {
                if (k == '\r' || k == '\n' || k == ' ') {
                    printf(ESC "[2J");
                    game_reset(&g);
                }
            } else if (g.state == STATE_PLAYING) {
                if (k >= '1' && k <= '4') {
                    handle_answer(&g, k - '1');
                }
            } else {
                if (k == 'r' || k == 'R') {
                    printf(ESC "[2J");
                    game_reset(&g);
                }
            }
        }
        if (!running) break;

        if (g.state == STATE_START) {
            draw_start();
        } else if (g.state == STATE_PLAYING) {
            game_update(&g, dt);
            draw_game(&g);
        } else {
            draw_end(&g);
        }

        sleep_ms(60); /* ~16 FPS smooth terminal refresh */
    }

    printf(ESC "[2J" ESC "[H");
    return 0;
}
