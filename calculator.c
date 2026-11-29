#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LEN 512

typedef enum {
    ERR_NONE = 0,
    ERR_EMPTY_INPUT,
    ERR_INVALID_NUMBER,
    ERR_RANGE_EXCEEDED,
    ERR_INVALID_OPERATOR,
    ERR_OVERFLOW,
    ERR_DIV_BY_ZERO,
    ERR_TRAILING_JUNK
} CalcError;

/* Safe checked addition on long long */
static CalcError safe_add(long long a, long long b, long long *res) {
    if ((b > 0 && a > LLONG_MAX - b) || (b < 0 && a < LLONG_MIN - b)) {
        return ERR_OVERFLOW;
    }
    *res = a + b;
    return ERR_NONE;
}

/* Safe checked subtraction on long long */
static CalcError safe_sub(long long a, long long b, long long *res) {
    if ((b < 0 && a > LLONG_MAX + b) || (b > 0 && a < LLONG_MIN + b)) {
        return ERR_OVERFLOW;
    }
    *res = a - b;
    return ERR_NONE;
}

/* Safe checked multiplication on long long */
static CalcError safe_mul(long long a, long long b, long long *res) {
    if (a == 0 || b == 0) {
        *res = 0;
        return ERR_NONE;
    }
    if (a > 0) {
        if (b > 0) {
            if (a > LLONG_MAX / b) return ERR_OVERFLOW;
        } else {
            if (b < LLONG_MIN / a) return ERR_OVERFLOW;
        }
    } else {
        if (b > 0) {
            if (a < LLONG_MIN / b) return ERR_OVERFLOW;
        } else {
            if (b < LLONG_MAX / a) return ERR_OVERFLOW;
        }
    }
    *res = a * b;
    return ERR_NONE;
}

/* Safe checked division on long long */
static CalcError safe_div(long long a, long long b, long long *res) {
    if (b == 0) {
        return ERR_DIV_BY_ZERO;
    }
    if (a == LLONG_MIN && b == -1) {
        return ERR_OVERFLOW;
    }
    *res = a / b;
    return ERR_NONE;
}

/* Safe checked modulo on long long */
static CalcError safe_mod(long long a, long long b, long long *res) {
    if (b == 0) {
        return ERR_DIV_BY_ZERO;
    }
    if (a == LLONG_MIN && b == -1) {
        return ERR_OVERFLOW;
    }
    *res = a % b;
    return ERR_NONE;
}

/* Step 1 & 2: Parse a numeric token and validate 64-bit signed integer range */
static CalcError parse_number(const char **cursor, long long *out_val) {
    const char *p = *cursor;
    while (isspace((unsigned char)*p)) {
        p++;
    }

    if (*p == '\0') {
        return ERR_INVALID_NUMBER;
    }

    if ((*p == '+' || *p == '-') && !isdigit((unsigned char)*(p + 1))) {
        return ERR_INVALID_NUMBER;
    }

    errno = 0;
    char *endptr = NULL;
    long long val = strtoll(p, &endptr, 10);

    if (endptr == p) {
        return ERR_INVALID_NUMBER;
    }
    if (errno == ERANGE) {
        return ERR_RANGE_EXCEEDED;
    }

    *out_val = val;
    *cursor = endptr;
    return ERR_NONE;
}

/* Step 1: Parse an operator token (+, -, *, /, %) */
static CalcError parse_operator(const char **cursor, char *out_op) {
    const char *p = *cursor;
    while (isspace((unsigned char)*p)) {
        p++;
    }

    if (*p != '+' && *p != '-' && *p != '*' && *p != '/' && *p != '%') {
        return ERR_INVALID_OPERATOR;
    }

    *out_op = *p;
    *cursor = p + 1;
    return ERR_NONE;
}

/* Step 1-3: Token-by-token expression evaluator with overflow checks after each step */
CalcError evaluate_expression(const char *input, long long *result) {
    if (input == NULL || result == NULL) {
        return ERR_EMPTY_INPUT;
    }

    const char *p = input;
    while (isspace((unsigned char)*p)) {
        p++;
    }
    if (*p == '\0') {
        return ERR_EMPTY_INPUT;
    }

    long long acc = 0;
    CalcError err = parse_number(&p, &acc);
    if (err != ERR_NONE) {
        return err;
    }

    while (1) {
        while (isspace((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0') {
            break;
        }

        char op = '\0';
        err = parse_operator(&p, &op);
        if (err != ERR_NONE) {
            return ERR_TRAILING_JUNK;
        }

        long long rhs = 0;
        err = parse_number(&p, &rhs);
        if (err != ERR_NONE) {
            return err;
        }

        switch (op) {
            case '+': err = safe_add(acc, rhs, &acc); break;
            case '-': err = safe_sub(acc, rhs, &acc); break;
            case '*': err = safe_mul(acc, rhs, &acc); break;
            case '/': err = safe_div(acc, rhs, &acc); break;
            case '%': err = safe_mod(acc, rhs, &acc); break;
            default:  return ERR_INVALID_OPERATOR;
        }

        if (err != ERR_NONE) {
            return err;
        }
    }

    *result = acc;
    return ERR_NONE;
}

/* Step 4: Clear, descriptive error messages for invalid input */
const char *get_error_message(CalcError err) {
    switch (err) {
        case ERR_NONE:
            return "Success";
        case ERR_EMPTY_INPUT:
            return "Error: Empty input. Enter an arithmetic expression (e.g., 10 + 25).";
        case ERR_INVALID_NUMBER:
            return "Error: Invalid number format. Expected a valid integer operand.";
        case ERR_RANGE_EXCEEDED:
            return "Error: Input number exceeds 64-bit signed integer limits (LLONG_MIN to LLONG_MAX).";
        case ERR_INVALID_OPERATOR:
            return "Error: Unsupported operator. Only +, -, *, /, and % are allowed.";
        case ERR_OVERFLOW:
            return "Error: Integer overflow or underflow detected during calculation.";
        case ERR_DIV_BY_ZERO:
            return "Error: Division or modulo by zero is not allowed.";
        case ERR_TRAILING_JUNK:
            return "Error: Unexpected characters or missing operator in expression.";
        default:
            return "Error: Unknown error.";
    }
}

/* Step 5: Built-in unit tests for edge cases (run with: ./calculator --test) */
static int run_unit_tests(void) {
    struct {
        const char *expr;
        CalcError expected_err;
        long long expected_val;
    } cases[] = {
        {"10 + 25", ERR_NONE, 35},
        {"100 - 45", ERR_NONE, 55},
        {"-15 * 4", ERR_NONE, -60},
        {"84 / 2", ERR_NONE, 42},
        {"29 % 5", ERR_NONE, 4},
        {"10 + 20 - 5 * 2", ERR_NONE, 50},
        {"   -99   ", ERR_NONE, -99},
        {"10 + +5", ERR_NONE, 15},
        {"9223372036854775807 + 0", ERR_NONE, LLONG_MAX},
        {"-9223372036854775808 + 0", ERR_NONE, LLONG_MIN},
        {"9223372036854775807 + 1", ERR_OVERFLOW, 0},
        {"-9223372036854775808 - 1", ERR_OVERFLOW, 0},
        {"9223372036854775807 * 2", ERR_OVERFLOW, 0},
        {"-9223372036854775808 * -1", ERR_OVERFLOW, 0},
        {"-9223372036854775808 / -1", ERR_OVERFLOW, 0},
        {"-9223372036854775808 % -1", ERR_OVERFLOW, 0},
        {"99999999999999999999999 + 1", ERR_RANGE_EXCEEDED, 0},
        {"-99999999999999999999999 + 1", ERR_RANGE_EXCEEDED, 0},
        {"42 / 0", ERR_DIV_BY_ZERO, 0},
        {"42 % 0", ERR_DIV_BY_ZERO, 0},
        {"", ERR_EMPTY_INPUT, 0},
        {"    ", ERR_EMPTY_INPUT, 0},
        {"abc + 5", ERR_INVALID_NUMBER, 0},
        {"10 + ", ERR_INVALID_NUMBER, 0},
        {"10 + + 5", ERR_INVALID_NUMBER, 0},
        {"10 ^ 2", ERR_TRAILING_JUNK, 0},
        {"10 20", ERR_TRAILING_JUNK, 0},
        {"12abc + 3", ERR_TRAILING_JUNK, 0}
    };

    size_t count = sizeof(cases) / sizeof(cases[0]);
    for (size_t i = 0; i < count; i++) {
        long long actual = 0;
        CalcError err = evaluate_expression(cases[i].expr, &actual);
        if (err != cases[i].expected_err || (err == ERR_NONE && actual != cases[i].expected_val)) {
            fprintf(stderr, "[FAIL] Case %zu ('%s'): got err=%d val=%lld, expected err=%d val=%lld\n",
                    i + 1, cases[i].expr, err, actual, cases[i].expected_err, cases[i].expected_val);
            return 1;
        }
    }

    printf("ALL %zu UNIT TESTS PASSED!\n", count);
    return 0;
}

int main(int argc, char *argv[]) {
    /* Allow running unit tests directly via --test flag */
    if (argc == 2 && strcmp(argv[1], "--test") == 0) {
        return run_unit_tests();
    }

    char line[MAX_LINE_LEN];

    printf("Secure Command-Line Calculator (64-bit Integer)\n");
    printf("Supported operators: +  -  *  /  %%\n");
    printf("Type 'exit' or 'quit' to close.\n");

    while (1) {
        printf("\ncalc> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        /* Flush overly long input lines safely */
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] != '\n' && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            fprintf(stderr, "Error: Input exceeds maximum buffer length (%d chars).\n", MAX_LINE_LEN - 2);
            continue;
        }

        line[strcspn(line, "\r\n")] = '\0';

        char *trimmed = line;
        while (isspace((unsigned char)*trimmed)) {
            trimmed++;
        }

        if (strcmp(trimmed, "exit") == 0 || strcmp(trimmed, "quit") == 0) {
            break;
        }

        long long answer = 0;
        CalcError err = evaluate_expression(trimmed, &answer);
        if (err == ERR_NONE) {
            printf("Result: %lld\n", answer);
        } else {
            fprintf(stderr, "%s\n", get_error_message(err));
        }
    }

    return 0;
}
