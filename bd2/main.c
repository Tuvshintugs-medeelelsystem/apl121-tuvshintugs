
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_HOUSEHOLDS 100
#define MAX_MONTHS     12
#define NAME_LEN       50
#define PHONE_LEN      16
#define LINE_LEN       128
#define MAX_READING    10000000.0
#define DATA_FILE      "data/households.txt"

/* №1-ийн шаталсан тариф */
#define TIER1_LIMIT 150.0
#define TIER2_LIMIT 300.0
#define TIER1_PRICE 120.0
#define TIER2_PRICE 180.0
#define TIER3_PRICE 250.0


typedef struct {
    int    apt;                      /* тоот (давхардахгүй) */
    char   owner[NAME_LEN];          /* эзэмшигчийн нэр */
    char   phone[PHONE_LEN];         /* утас */
    double startReading;             /* оны эхний тоолуурын заалт */
    double readings[MAX_MONTHS];     /* сар бүрийн эцсийн заалт */
    int    months;                   /* хэдэн сарын заалт орсон */
    double paid;                     /* нийт төлсөн дүн */
} Household;


void   setupConsole(void);
void   readLine(const char *prompt, char *buf, int size);
int    readInt(const char *prompt, int min, int max);
double readDouble(const char *prompt, double min, double max);
void   showMenu(void);

int    loadData(Household list[], int *count);
int    saveData(const Household list[], int count);

double calcBill(double kwh);
double monthUsage(const Household *h, int m);
double totalBillRecursive(const Household *h, int m);
double debtOf(const Household *h);

int    recordReading(Household *h, double value);
void   applyPayment(Household *h, double amount);
void   swapHouseholds(Household *a, Household *b);

int    findByApt(const Household list[], int count, int apt);
int    askExistingApt(const Household list[], int count);
void   searchByOwner(const Household list[], int count, const char *key);
void   sortByDebt(Household list[], int count);
void   sortByApt(Household list[], int count);

void   printTableHeader(void);
void   printHousehold(const Household *h);
void   listHouseholds(const Household list[], int count);
void   addHousehold(Household list[], int *count);
void   addReading(Household list[], int count);
void   searchMenu(const Household list[], int count);
void   makePayment(Household list[], int count);
void   sortMenu(Household list[], int count);
void   printInvoice(const Household list[], int count);
void   deleteHousehold(Household list[], int *count);


int main(void) {
    Household list[MAX_HOUSEHOLDS];
    int count = 0;
    int choice;

    setupConsole();
    if (loadData(list, &count))
        printf("%s файлаас %d айлын мэдээлэл ачааллаа.\n", DATA_FILE, count);
    else
        printf("Өгөгдлийн файл олдсонгүй, хоосон бүртгэлээр эхэллээ.\n");

    do {
        showMenu();
        choice = readInt("Сонголт: ", 0, 9);
        switch (choice) {
            case 1: listHouseholds(list, count);  break;
            case 2: addHousehold(list, &count);   break;
            case 3: addReading(list, count);      break;
            case 4: searchMenu(list, count);      break;
            case 5: makePayment(list, count);     break;
            case 6: sortMenu(list, count);        break;
            case 7: printInvoice(list, count);    break;
            case 8: deleteHousehold(list, &count); break;
            case 9: if (saveData(list, count)) printf("Хадгаллаа.\n"); break;
            case 0: break;
        }
    } while (choice != 0);

    if (saveData(list, count))
        printf("%d айлын мэдээлэл хадгалагдлаа. Баяртай!\n", count);
    return 0;
}


void setupConsole(void) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}


void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, size, stdin) == NULL) {
        printf("\nОролт дууслаа. Программ хаагдлаа.\n");
        exit(1);
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        if (len > 1 && buf[len - 2] == '\r') buf[len - 2] = '\0';
    } else {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
}


int readInt(const char *prompt, int min, int max) {
    char buf[LINE_LEN];
    char *end;
    while (1) {
        readLine(prompt, buf, LINE_LEN);
        long value = strtol(buf, &end, 10);
        while (*end == ' ') end++;
        if (end == buf || *end != '\0')
            printf("  ! Бүхэл тоо оруулна уу.\n");
        else if (value < min || value > max)
            printf("  ! %d-%d хооронд тоо оруулна уу.\n", min, max);
        else
            return (int)value;
    }
}


double readDouble(const char *prompt, double min, double max) {
    char buf[LINE_LEN];
    char *end;
    while (1) {
        readLine(prompt, buf, LINE_LEN);
        double value = strtod(buf, &end);
        while (*end == ' ') end++;
        if (end == buf || *end != '\0')
            printf("  ! Тоо оруулна уу.\n");
        else if (!(value >= min && value <= max))   /* NaN-ийг ч барина */
            printf("  ! %.1f-%.1f хооронд утга оруулна уу.\n", min, max);
        else
            return value;
    }
}

void showMenu(void) {
    printf("\n====== БАЙРНЫ ТООЛУУРЫН БҮРТГЭЛ ======\n");
    printf(" 1. Бүх айлыг харах\n");
    printf(" 2. Шинэ айл бүртгэх\n");
    printf(" 3. Сарын заалт оруулах\n");
    printf(" 4. Хайх (тоот / нэр)\n");
    printf(" 5. Төлбөр төлөх\n");
    printf(" 6. Эрэмбэлэх (өртэй айлууд / тоот)\n");
    printf(" 7. Айлын нэхэмжлэх харах\n");
    printf(" 8. Айл устгах\n");
    printf(" 9. Хадгалах\n");
    printf(" 0. Хадгалаад гарах\n");
}


int loadData(Household list[], int *count) {
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL) return 0;

    *count = 0;
    while (*count < MAX_HOUSEHOLDS) {
        Household *h = &list[*count];
        int ok = fscanf(fp, " %d|%49[^|]|%15[^|]|%lf|%lf|%d",
                        &h->apt, h->owner, h->phone,
                        &h->startReading, &h->paid, &h->months);
        if (ok != 6) break;                       /* файлын төгсгөл эсвэл эвдэрсэн мөр */
        if (h->months < 0) h->months = 0;
        if (h->months > MAX_MONTHS) h->months = MAX_MONTHS;
        for (int i = 0; i < h->months; i++) {
            if (fscanf(fp, "%lf", &h->readings[i]) != 1) {
                h->months = i;
                break;
            }
        }
        (*count)++;
    }
    fclose(fp);
    return 1;
}

int saveData(const Household list[], int count) {
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("  ! %s файлыг нээж чадсангүй. bd2/ хавтаснаас ажиллуулж, data/ хавтас байгаа эсэхийг шалгана уу.\n",
               DATA_FILE);
        return 0;
    }
    for (int i = 0; i < count; i++) {
        const Household *h = &list[i];
        fprintf(fp, "%d|%s|%s|%.1f|%.2f|%d",
                h->apt, h->owner, h->phone, h->startReading, h->paid, h->months);
        for (int m = 0; m < h->months; m++)
            fprintf(fp, " %.1f", h->readings[m]);
        fprintf(fp, "\n");
    }
    fclose(fp);
