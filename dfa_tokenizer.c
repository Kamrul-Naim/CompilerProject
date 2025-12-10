/* Combined DFA tokenizer + encoder + LL(1) parser
   - Builds DFA (same behavior as you had)
   - Tokenizes an input file and encodes tokens to single-letter codes
   - Produces spaced string "a d f p ..." in variable `input`
   - Runs LL(1) parser on that spaced string and prints steps/results
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ------------------- DFA / Tokenizer -------------------- */

typedef enum {
    TK_INCLUDE, TK_TYPE_INT, TK_TYPE_DEC, TK_RETURN, TK_WHILE, TK_BREAK,
    TK_PRINTF, TK_MAIN, TK_ID_VAR, TK_ID_FUNC, TK_LOOPLABEL, TK_NUMBER,
    TK_DOTS, TK_LPAREN, TK_RPAREN, TK_LBRACE, TK_RBRACE, TK_PLUS, TK_MINUS,
    TK_PROD, TK_DIV, TK_ASSIGN, TK_LT, TK_COMMA, TK_COLON, TK_INVALID
} TokenType;

const char *token_name[] = {
    "TK_INCLUDE","TK_TYPE_INT","TK_TYPE_DEC","TK_RETURN","TK_WHILE","TK_BREAK",
    "TK_PRINTF","TK_MAIN","TK_ID_VAR","TK_ID_FUNC","TK_LOOPLABEL","TK_NUMBER",
    "TK_DOTS","TK_LPAREN","TK_RPAREN","TK_LBRACE","TK_RBRACE","TK_PLUS","TK_MINUS",
    "TK_PROD","TK_DIV","TK_ASSIGN","TK_LT","TK_COMMA","TK_COLON","TK_INVALID"
};

/* single-char mapping for each accepted token (index by TokenType) */
char token_code[] = {
    'a','d','d','r','w','h','g','m','v','f','l','q','j','p','c','b','n','o','o','o','o','e','x','t','k','?'
};

#define ASCII_SZ 128
#define MAX_STATES 300
int next_state[MAX_STATES][ASCII_SZ];
int accept_token[MAX_STATES];
int num_states = 0;
#define DEAD_STATE 0
#define START_STATE 1

int new_state() {
    if (num_states + 1 >= MAX_STATES) {
        fprintf(stderr, "Exceeded MAX_STATES\n"); exit(1);
    }
    int s = ++num_states;
    for (int c = 0; c < ASCII_SZ; ++c) next_state[s][c] = DEAD_STATE;
    accept_token[s] = TK_INVALID;
    return s;
}

void set_tr(int s, char ch, int t) {
    unsigned char uc = (unsigned char)ch;
    next_state[s][uc] = t;
}

int add_literal_path(int start, const char *lit) {
    int cur = start;
    for (int i = 0; lit[i]; ++i) {
        unsigned char ch = (unsigned char)lit[i];
        int ns = next_state[cur][ch];
        if (ns == DEAD_STATE) {
            ns = new_state();
            next_state[cur][ch] = ns;
        }
        cur = ns;
    }
    return cur;
}

void init_table() {
    num_states = 0;
    for (int c = 0; c < ASCII_SZ; ++c) next_state[0][c] = DEAD_STATE;
    accept_token[0] = TK_INVALID;
    num_states = 1;
    for (int c = 0; c < ASCII_SZ; ++c) next_state[1][c] = DEAD_STATE;
    accept_token[1] = TK_INVALID;
}

void build_dfa() {
    init_table();
    int S = START_STATE;

    /* Single-char tokens */
    int st_lp = new_state(); accept_token[st_lp] = TK_LPAREN; set_tr(S,'(',st_lp);
    int st_rp = new_state(); accept_token[st_rp] = TK_RPAREN; set_tr(S,')',st_rp);
    int st_lc = new_state(); accept_token[st_lc] = TK_LBRACE; set_tr(S,'{',st_lc);
    int st_rc = new_state(); accept_token[st_rc] = TK_RBRACE; set_tr(S,'}',st_rc);
    int st_plus = new_state(); accept_token[st_plus] = TK_PLUS; set_tr(S,'+',st_plus);
    int st_minus = new_state(); accept_token[st_minus] = TK_MINUS; set_tr(S,'-',st_minus);
    int st_prod = new_state(); accept_token[st_prod] = TK_PROD; set_tr(S,'*',st_prod);
    int st_div = new_state(); accept_token[st_div] = TK_DIV; set_tr(S,'/',st_div);
    int st_assign = new_state(); accept_token[st_assign] = TK_ASSIGN; set_tr(S,'=',st_assign);
    int st_lt = new_state(); accept_token[st_lt] = TK_LT; set_tr(S,'<',st_lt);
    int st_comma = new_state(); accept_token[st_comma] = TK_COMMA; set_tr(S,',',st_comma);
    int st_colon = new_state(); accept_token[st_colon] = TK_COLON; set_tr(S,':',st_colon);

    /* DOTS .. */
    int st_dot1 = new_state(); set_tr(S,'.',st_dot1);
    int st_dot2 = new_state(); set_tr(st_dot1,'.',st_dot2); accept_token[st_dot2] = TK_DOTS;

    /* NUMBER [0-9]+ */
    int st_num1 = new_state();
    for (char d='0'; d<='9'; ++d) set_tr(S,d,st_num1);
    for (char d='0'; d<='9'; ++d) set_tr(st_num1,d,st_num1);
    accept_token[st_num1] = TK_NUMBER;

    /* KEYWORDS FIRST */
    #define ADD_KEYWORD(kw,token) do { int s = add_literal_path(S, kw); accept_token[s] = token; } while(0)
    ADD_KEYWORD("int", TK_TYPE_INT);
    ADD_KEYWORD("dec", TK_TYPE_DEC);
    ADD_KEYWORD("return", TK_RETURN);
    ADD_KEYWORD("while", TK_WHILE);
    ADD_KEYWORD("break", TK_BREAK);
    ADD_KEYWORD("printf", TK_PRINTF);
    ADD_KEYWORD("main", TK_MAIN);

    /* ID_VAR: _[A-Za-z]+[0-9][A-Za-z] */
    int s_var_u = new_state();
    set_tr(S,'_', s_var_u);
    int s_var_letters = new_state();
    for (char c='A'; c<='Z'; ++c) set_tr(s_var_u,c,s_var_letters);
    for (char c='a'; c<='z'; ++c) set_tr(s_var_u,c,s_var_letters);
    for (char c='A'; c<='Z'; ++c) set_tr(s_var_letters,c,s_var_letters);
    for (char c='a'; c<='z'; ++c) set_tr(s_var_letters,c,s_var_letters);
    int s_var_digit = new_state();
    for (char d='0'; d<='9'; ++d) set_tr(s_var_letters,d,s_var_digit);
    int s_var_acc = new_state(); accept_token[s_var_acc] = TK_ID_VAR;
    for (char c='A'; c<='Z'; ++c) set_tr(s_var_digit,c,s_var_acc);
    for (char c='a'; c<='z'; ++c) set_tr(s_var_digit,c,s_var_acc);

    /* ID_FUNC: [A-Za-z]+Fn */
    int st_alpha = new_state();
    for (char c='A'; c<='Z'; ++c) if (next_state[S][(unsigned char)c] == DEAD_STATE) set_tr(S,c,st_alpha);
    for (char c='a'; c<='z'; ++c) if (next_state[S][(unsigned char)c] == DEAD_STATE) set_tr(S,c,st_alpha);
    for (char c='A'; c<='Z'; ++c) set_tr(st_alpha,c,st_alpha);
    for (char c='a'; c<='z'; ++c) set_tr(st_alpha,c,st_alpha);
    int st_afterF = new_state();
    int st_idfunc_acc = new_state(); accept_token[st_idfunc_acc] = TK_ID_FUNC;
    set_tr(st_alpha,'F',st_afterF);
    set_tr(st_afterF,'n',st_idfunc_acc);

    /* LOOPLABEL: loop_[A-Za-z]+[0-9][0-9]: */
    int st_loop_prefix = add_literal_path(S, "loop_");
    int st_loop_letters = new_state();
    for (char c='A'; c<='Z'; ++c) set_tr(st_loop_prefix,c,st_loop_letters);
    for (char c='a'; c<='z'; ++c) set_tr(st_loop_prefix,c,st_loop_letters);
    for (char c='A'; c<='Z'; ++c) set_tr(st_loop_letters,c,st_loop_letters);
    for (char c='a'; c<='z'; ++c) set_tr(st_loop_letters,c,st_loop_letters);
    int st_loop_digit1 = new_state();
    int st_loop_digit2 = new_state();
    for (char d='0'; d<='9'; ++d) set_tr(st_loop_letters, d, st_loop_digit1);
    for (char d='0'; d<='9'; ++d) set_tr(st_loop_digit1, d, st_loop_digit2);
    set_tr(st_loop_digit2, ':', new_state());
    int st_loop_accept = next_state[st_loop_digit2][ (unsigned char) ':' ];
    accept_token[st_loop_accept] = TK_LOOPLABEL;

    /* TK_INCLUDE literal */
    int st_inc_accept = add_literal_path(S, "#include<stdio.h>");
    accept_token[st_inc_accept] = TK_INCLUDE;
}

/* run_word: return token enum for exact word or TK_INVALID */
TokenType run_word(const char *w) {
    int st = START_STATE;
    size_t L = strlen(w);
    for (size_t i=0;i<L;i++){
        unsigned char c = (unsigned char)w[i];
        if (c >= ASCII_SZ) return TK_INVALID;
        st = next_state[st][c];
        if (st == DEAD_STATE) return TK_INVALID;
    }
    if (accept_token[st] != TK_INVALID) return (TokenType)accept_token[st];
    return TK_INVALID;
}

/* ------------------- LL(1) Parser tables and utilities -------------------- */

#define MAXSTACK 200
#define MAXTOK 200
#define MAXSYM 50

char *NT[] = {"S","Z","Lp","X","Y","G","Bp"};
#define NNT 7

char *TERMINALS[] = {"a","d","f","p","v","c","b","n","e","q","j","r","o","g","l","w","x","m","h","$"};
#define NTER 20

char *RHS[] = {
    "a Z",                             // 1: S → a Z
    "d f p d v c b Lp n Z",            // 2: Z → d f p d v c b L' n Z
    "d m p c b Lp n",                  // 3: Z → d m p c b L' n
    "d v e X",                         // 4: L' → d v e X
    "r Y",                             // 5: L' → r Y
    "G Lp",                            // 6: L' → G L'
    "g p v c j Lp",                    // 7: L' → g p v c j L'
    "",                                // 8: L' → ε
    "q j Lp",                          // 9: X → q j L'
    "v o q j Lp",                      // 10: X → v o q j L'
    "f p v c j Lp",                    // 11: X → f p v c j L'
    "v j Lp",                          // 12: Y → v j L'
    "q j Lp",                          // 13: Y → q j L'
    "l w p d v x q j c b Lp Bp n",     // 14: G → l w p d v x q j c b L' B' n
    "h j Bp",                          // 15: B' → h j B'
    ""                                 // 16: B' → ε
};

int TABLE[NNT][NTER] = {
    // a  d  f  p  v  c  b  n  e  q  j  r  o  g  l  w  x  m  h  $
    { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},  // S
    { 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},  // Z
    { 0, 4, 0, 0, 0, 0, 0, 8, 0, 0, 8, 5, 0, 7, 6, 0, 0, 0, 8, 0},  // Lp
    { 0, 0,11, 0,10, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},  // X
    { 0, 0, 0, 0,12, 0, 0, 0, 0,13, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},  // Y
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,14, 0, 0, 0, 0, 0},  // G
    { 0, 0, 0, 0, 0, 0, 0,16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,15, 0}   // Bp
};

// Stack for parser
char stack_sym[MAXSTACK][MAXSYM];
int top = -1;

void push_sym(char *s) {
    if (top < MAXSTACK-1) strcpy(stack_sym[++top], s);
}
char* pop_sym() {
    return (top >= 0) ? stack_sym[top--] : NULL;
}
char* peek_sym() {
    return (top >= 0) ? stack_sym[top] : NULL;
}
void print_stack_sym() {
    printf("[");
    for (int i = top; i >= 0; --i) {
        printf("%s", stack_sym[i]);
        if (i > 0) printf(", ");
    }
    printf("]");
}

/* helper find functions */
int find_nt(char *x) {
    for (int i=0;i<NNT;i++) if (strcmp(NT[i], x)==0) return i;
    return -1;
}
int find_t(char *x) {
    for (int i=0;i<NTER;i++) if (strcmp(TERMINALS[i], x)==0) return i;
    return -1;
}

/* tokenize spaced string into tokens array (non-destructive copy) */
int tokenize_spaced(const char *line_in, char tokens[][MAXSYM]) {
    char tmp[5000];
    strncpy(tmp, line_in, sizeof(tmp)-1);
    tmp[sizeof(tmp)-1] = '\0';
    int n=0;
    char *p = strtok(tmp, " \t\n");
    while (p && n < MAXTOK-1) {
        strcpy(tokens[n++], p);
        p = strtok(NULL, " \t\n");
    }
    if (n==0 || strcmp(tokens[n-1], "$") != 0) strcpy(tokens[n++], "$");
    return n;
}

/* ------------------ The function you asked for ------------------
   runParserOnInputString:
   - input: spaced string like "a d f p d v ..."
   - It tokenizes and runs the LL(1) parser, printing steps and final result.
*/
void runParserOnInputString(const char *inputString) {
    char tokens[MAXTOK][MAXSYM];
    int n = tokenize_spaced(inputString, tokens);

    printf("\nTokens detected from DFA output:\n");
    for (int i=0;i<n;i++) printf("%s ", tokens[i]);
    printf("\n\n");

    // initialize parser stack
    top = -1;
    push_sym("$");
    push_sym("S");
    int ip = 0;

    printf("%-30s %-10s %-10s %-30s\n", "Stack", "Lookahead", "Top", "Production Applied");
    printf("-------------------------------------------------------------------------------\n");

    int step = 1;
    while (top >= 0 && ip < n) {
        char X[MAXSYM];
        char *popped = pop_sym();
        if (!popped) break;
        strcpy(X, popped);

        char *a = tokens[ip];

        printf("Step %-3d ", step++);
        printf("%-30s %-10s %-10s ", "", a, X);

        // if X is a terminal
        int tindex = find_t(X);
        if (tindex != -1) {
            if (strcmp(X, a) == 0) {
                printf("%-30s\n", "match");
                ip++;
            } else {
                printf("REJECTED: Terminal mismatch (%s != %s)\n", X, a);
                return;
            }
            print_stack_sym(); printf("\n");
            continue;
        }

        // X is non-terminal?
        int ntindex = find_nt(X);
        int aindex = find_t(a);
        if (ntindex == -1 || aindex == -1) {
            printf("REJECTED: Invalid symbol (%s, %s)\n", X, a);
            return;
        }

        int prod = TABLE[ntindex][aindex];

        // Special lookahead for Z when a == 'd'
        if (ntindex == 1 && strcmp(X,"Z")==0 && aindex == 1) {
            if (ip + 1 < n) {
                if (strcmp(tokens[ip+1], "f") == 0) prod = 2;
                else if (strcmp(tokens[ip+1], "m") == 0) prod = 3;
                else prod = 0;
            } else prod = 0;
        }

        if (prod == 0) {
            printf("REJECTED: No rule for (%s, %s)\n", X, a);
            return;
        }

        if (strlen(RHS[prod-1]) == 0) {
            printf("%-30s\n", "epsilon");
        } else {
            printf("%-30s\n", RHS[prod-1]);
        }

        // push RHS in reverse order
        if (strlen(RHS[prod-1]) > 0) {
            char tmpRHS[256];
            strcpy(tmpRHS, RHS[prod-1]);
            char *tok = strtok(tmpRHS, " ");
            char symbols[40][MAXSYM];
            int k = 0;
            while (tok && k < 40) {
                strcpy(symbols[k++], tok);
                tok = strtok(NULL, " ");
            }
            for (int i=k-1;i>=0;i--) push_sym(symbols[i]);
        }

        print_stack_sym(); printf("\n");
    }

    // acceptance check: parser expects to have consumed all tokens including $ and stack empty
    if (ip == n && top == -1) {
        printf("\nACCEPTED: Input successfully parsed\n");
    } else if (ip < n) {
        printf("\nREJECTED: Input not fully consumed. Remaining: ");
        for (int i = ip; i < n; i++) printf("%s ", tokens[i]);
        printf("\n");
    } else if (top >= 0) {
        printf("\nREJECTED: Stack not empty. Stack: ");
        print_stack_sym(); printf("\n");
    } else {
        printf("\nREJECTED: Unexpected error\n");
    }
}

/* ------------------------ main: tie everything ----------------------- */

int main(int argc, char **argv) {
    if (argc < 2) { printf("Usage: %s <inputfile>\n", argv[0]); return 1; }

    /* Build DFA */
    build_dfa();

    /* Read input file fully (simple approach) */
    FILE *fp = fopen(argv[1], "r");
    if (!fp) { perror("fopen"); return 1; }
    char *buf = malloc(1);
    size_t cap = 0, total = 0;
    char tmpbuf[4096];
    while (fgets(tmpbuf, sizeof(tmpbuf), fp)) {
        size_t L = strlen(tmpbuf);
        if (total + L + 1 > cap) {
            cap = (cap == 0) ? (L + 1024) : (cap * 2 + L);
            buf = realloc(buf, cap);
            if (!buf) { perror("realloc"); fclose(fp); return 1; }
        }
        memcpy(buf + total, tmpbuf, L);
        total += L;
    }
    fclose(fp);
    buf[total] = '\0';

    /* Tokenize using DFA and build encoded (spaced) string in `input` */
    char input[20000];
    int input_len = 0;
    char *p = buf;
    while (*p) {
        if (isspace((unsigned char)*p)) { p++; continue; }

        int st = START_STATE;
        int last_accept = -1;
        int last_pos = -1;
        for (int i=0; p[i]; i++) {
            unsigned char c = (unsigned char)p[i];
            if (c >= ASCII_SZ) break;
            st = next_state[st][c];
            if (st == DEAD_STATE) break;
            if (accept_token[st] != TK_INVALID) {
                last_accept = accept_token[st];
                last_pos = i;
            }
        }

        if (last_pos == -1) {
            /* rejected character */
            char tmp[2] = { *p, '\0' };
            printf("Rejected: %s\n", tmp);
            p++;
            continue;
        }

        int tok_len = last_pos + 1;
        char word[512];
        memcpy(word, p, tok_len);
        word[tok_len] = '\0';

        if (last_accept == TK_INVALID) {
            printf("Rejected: %s\n", word);
        } else {
            printf("Accepted: %s -> %s\n", word, token_name[last_accept]);
            /* append to input spaced string */
            input[input_len++] = token_code[last_accept];
            if (1) { /* we want spaces between tokens */
                input[input_len++] = ' ';
            }
        }

        p += tok_len;
    }

    /* remove trailing space if present */
    if (input_len > 0 && input[input_len-1] == ' ') input_len--;
    input[input_len] = '\0';

    printf("\nFinal spaced input: %s\n", input);

    /* Run parser on this spaced string */
    printf("\n--- Running LL(1) Parser on Generated Input ---\n");
    runParserOnInputString(input);

    free(buf);
    return 0;
}






