/*
 * CURRENCY CONVERTER (INR <-> other currencies)
 *
 * Units 1-2 : menu, switch, if-else, for loop, conversion formula
 * Unit 3    : functions, recursion (the menu), pointers
 * Unit 4    : struct, typedef, enum, union
 * Unit 5    : malloc, calloc, realloc, free, file handling
 *
 * rates.txt keeps one currency per line, in this order:
 *     INR, USD, EUR, GBP, JPY, AUD, CAD, AED  (more can follow)
 * Line format:  Name,CODE,Symbol,rate_in_INR    e.g.  US Dollar,USD,$,83.00
 * Every successful conversion is appended to history.txt.
 */
#include <stdio.h>
#include <stdlib.h>

/* fixed names for the first 8 currencies (their positions in the list) */
enum { INR, USD, EUR, GBP, JPY, AUD, CAD, AED };

/* everything we know about one currency, kept together in one record */
typedef struct Currency {
    char  name[20], code[4], symbol[4];
    float rate;                    /* INR value of 1 unit of this currency */
} Currency;

/* an amount is held as a whole number or a decimal, never both at once */
typedef union { int whole; float decimal; } Amount;

#define FMT " %19[^,],%3[^,],%3[^,],%f"          /* one line of rates.txt */

/* throw away whatever is left on the input line (for example, letters) */
void flush(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* print an error message and count it as a rejected input */
void error(const char *msg, int *count)
{
    printf("Error: %s\n", msg);
    count[1]++;
}

/* Reads rates.txt into a dynamic array. Pass 1 counts the lines, fseek
   rewinds the file, pass 2 reads the records. Returns NULL on failure. */
Currency *loadRates(const char *file, int *n)
{
    FILE *fp = fopen(file, "r");
    Currency c, *list;
    int i;

    if (fp == NULL) return NULL;
    *n = 0;
    while (fscanf(fp, FMT, c.name, c.code, c.symbol, &c.rate) == 4)
        (*n)++;
    fseek(fp, 0, SEEK_SET);
    list = malloc(*n * sizeof(Currency));
    for (i = 0; list != NULL && i < *n; i++)
        fscanf(fp, FMT, list[i].name, list[i].code, list[i].symbol,
               &list[i].rate);
    fclose(fp);
    return list;
}

/* Reads an amount. Returns -1 (and reports it) if the amount is not valid. */
float getAmount(int *count)
{
    Amount a;
    float typed = -1;      /* invalid on purpose: letters leave it unchanged */

    printf("Enter amount: ");
    scanf("%f", &typed);
    flush();
    if (typed < 0)
    {
        error("please enter a valid amount (0 or more).", count);
        return -1;
    }
    if (typed < 1000000 && typed == (int)typed)      /* a whole number? */
    {
        a.whole = (int)typed;
        return a.whole;
    }
    a.decimal = typed;
    return a.decimal;
}

/* prints the currency choices from position 'first', numbered from 1 */
void showMenu(Currency *list, int n, int first)
{
    int i;
    for (i = first; i < n; i++)
        printf("    %d. %s - %s (%s)\n", i - first + 1,
               list[i].code, list[i].name, list[i].symbol);
}

/* asks for a currency number; returns its list index, or -1 if invalid */
int getCode(const char *label, int first, int n, int *count)
{
    int code = 0;

    printf("%s (1-%d): ", label, n - first);
    scanf("%d", &code);
    flush();
    if (code < 1 || code > n - first)
    {
        error("invalid currency code.", count);
        return -1;
    }
    return code - 1 + first;
}

/* step 1: amount -> INR (x from.rate), step 2: INR -> target (/ to.rate) */
float convert(float amount, Currency from, Currency to)
{
    return amount * from.rate / to.rate;
}

/* stores the converted value straight into the caller's variable */
void updateResult(float *result, float amount, Currency from, Currency to)
{
    *result = convert(amount, from, to);
}

/* converts, shows the answer and appends it to history.txt */
void doConvert(float *result, float amount, Currency from, Currency to,
               int *count)
{
    FILE *log = fopen("history.txt", "a");

    updateResult(result, amount, from, to);
    printf("  %.2f %s = %.2f %s\n", amount, from.code, *result, to.code);
    if (log != NULL)
    {
        fprintf(log, "%.2f %s = %.2f %s\n",
                amount, from.code, *result, to.code);
        fclose(log);
    }
    count[0]++;                                  /* conversions done */
}

/* adds a currency: realloc makes room, rates.txt gets the new line */
void addCurrency(Currency **list, int *n, int *count)
{
    Currency c, *bigger;
    FILE *fp;

    printf("Enter Name,CODE,Symbol,rate (e.g. Swiss Franc,CHF,Fr,96.50): ");
    if (scanf(FMT, c.name, c.code, c.symbol, &c.rate) != 4 || c.rate <= 0)
    {
        flush();
        error("invalid currency details.", count);
        return;
    }
    flush();
    /* stretch the list by one record */
    bigger = realloc(*list, (*n + 1) * sizeof(Currency));
    if (bigger == NULL)
    {
        error("out of memory.", count);
        return;
    }
    *list = bigger;
    (*list)[(*n)++] = c;

    /* save the new rate so it is still there next time */
    fp = fopen("rates.txt", "a");
    if (fp != NULL)
    {
        fprintf(fp, "%s,%s,%s,%.4f\n", c.name, c.code, c.symbol, c.rate);
        fclose(fp);
    }
    printf("Added %s.\n", c.code);
}

/* shows the menu, handles one choice, then calls itself to show it again */
void runMenu(Currency **list, int *n, float *result, int *count)
{
    int choice = 0, from, to, i;
    float amount;

    printf("\n========== CURRENCY CONVERTER ==========\n"
           "  1. Convert INR to one currency\n"
           "  2. Convert INR to ALL currencies\n"
           "  3. Convert any currency to any currency\n"
           "  4. Show exchange rates\n"
           "  5. Add a currency\n"
           "  6. Exit\n"
           "Enter your choice: ");
    if (scanf("%d", &choice) == EOF) return;
    flush();

    switch (choice)
    {
        case 1:                                  /* INR to one currency */
            amount = getAmount(count);
            if (amount >= 0)
            {
                showMenu(*list, *n, USD);
                to = getCode("Convert to", USD, *n, count);
                if (to >= 0)
                    doConvert(result, amount, (*list)[INR], (*list)[to],
                              count);
            }
            break;

        case 2:                                  /* INR to every currency */
            amount = getAmount(count);
            if (amount >= 0)
                for (i = USD; i < *n; i++)
                    doConvert(result, amount, (*list)[INR], (*list)[i],
                              count);
            break;

        case 3:                                  /* any to any currency */
            showMenu(*list, *n, INR);
            from = getCode("Convert FROM", INR, *n, count);
            if (from >= 0)
            {
                to = getCode("Convert TO", INR, *n, count);
                if (to == from)
                    error("choose two different currencies.", count);
                else if (to >= 0)
                {
                    amount = getAmount(count);
                    if (amount >= 0)
                        doConvert(result, amount, (*list)[from],
                                  (*list)[to], count);
                }
            }
            break;

        case 4:                                  /* rate table */
            printf("\n  Exchange rates (sample values)\n");
            for (i = USD; i < *n; i++)
                printf("    1 %s = %8.4f INR\n",
                       (*list)[i].code, (*list)[i].rate);
            break;

        case 5:
            addCurrency(list, n, count);
            break;

        case 6:
            printf("\nThank you for using Currency Converter.\n"
                   "Conversions: %d, rejected inputs: %d.\n",
                   count[0], count[1]);
            return;                              /* stops the recursion */

        default:
            printf("\nInvalid choice. Please enter 1 to 6.\n");
            count[1]++;
    }
    runMenu(list, n, result, count);             /* recursion: menu again */
}

int main(void)
{
    int n = 0;
    float result = 0;
    Currency *list = loadRates("rates.txt", &n);
    int *count = calloc(2, sizeof(int));  /* [0] conversions, [1] rejected: 0 */

    if (list == NULL || count == NULL || n <= AED)
        printf("Error: rates.txt is missing or incomplete.\n");
    else
        runMenu(&list, &n, &result, count);
    free(list);
    free(count);
    return 0;
}
