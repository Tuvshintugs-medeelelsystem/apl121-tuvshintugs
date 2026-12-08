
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
    return 1;
}

/* ================= Тооцоо ================= */

/* №1-ийн шаталсан тарифаар нэг сарын төлбөр */
double calcBill(double kwh) {
    if (kwh <= TIER1_LIMIT)
        return kwh * TIER1_PRICE;
    if (kwh <= TIER2_LIMIT)
        return TIER1_LIMIT * TIER1_PRICE + (kwh - TIER1_LIMIT) * TIER2_PRICE;
    return TIER1_LIMIT * TIER1_PRICE
         + (TIER2_LIMIT - TIER1_LIMIT) * TIER2_PRICE
         + (kwh - TIER2_LIMIT) * TIER3_PRICE;
}

/* m-р сарын хэрэглээ (0-ээс эхэлсэн индекс) = энэ сарын заалт - өмнөх заалт */
double monthUsage(const Household *h, int m) {
    double prev = (m == 0) ? h->startReading : h->readings[m - 1];
    return h->readings[m] - prev;
}

/* РЕКУРС: эхний m сарын нийт төлбөр.
   Суурь тохиолдол: 0 сар -> 0.
   Алхам: (m-р сарын төлбөр) + (эхний m-1 сарын нийт) */
double totalBillRecursive(const Household *h, int m) {
    if (m <= 0)
        return 0.0;
    return calcBill(monthUsage(h, m - 1)) + totalBillRecursive(h, m - 1);
}

/* Өр = нийт төлбөр - төлсөн. Сөрөг бол урьдчилж төлсөн гэсэн үг. */
double debtOf(const Household *h) {
    return totalBillRecursive(h, h->months) - h->paid;
}

/* ================= Заагчаар өөрчлөх ================= */

/* Шинэ заалтыг айлын struct-д нэмнэ. Амжилттай бол 1. */
int recordReading(Household *h, double value) {
    if (h->months >= MAX_MONTHS) return 0;
    double prev = (h->months == 0) ? h->startReading : h->readings[h->months - 1];
    if (value < prev) return 0;             /* тоолуур буурахгүй */
    h->readings[h->months] = value;
    h->months++;
    return 1;
}

void applyPayment(Household *h, double amount) {
    h->paid += amount;
}

void swapHouseholds(Household *a, Household *b) {
    Household tmp = *a;
    *a = *b;
    *b = tmp;
}

/* ================= Хайлт ================= */

/* Тоотоор шугаман хайлт. Олдвол индекс, үгүй бол -1 */
int findByApt(const Household list[], int count, int apt) {
    for (int i = 0; i < count; i++)
        if (list[i].apt == apt) return i;
    return -1;
}

/* Тоот асууж, байгаа бол индексийг буцаана, үгүй бол -1 */
int askExistingApt(const Household list[], int count) {
    if (count == 0) {
        printf("  Бүртгэл хоосон байна.\n");
        return -1;
    }
    int apt = readInt("Тоот: ", 1, 9999);
    int idx = findByApt(list, count, apt);
    if (idx < 0) printf("  %d тоот бүртгэлгүй байна.\n", apt);
    return idx;
}

/* Эзэмшигчийн нэрэнд key агуулагдсан айлуудыг хэвлэнэ */
void searchByOwner(const Household list[], int count, const char *key) {
    int found = 0;
    for (int i = 0; i < count; i++) {
        if (strstr(list[i].owner, key) != NULL) {
            if (found == 0) printTableHeader();
            printHousehold(&list[i]);
            found++;
        }
    }
    if (found == 0)
        printf("  \"%s\" нэртэй эзэмшигч олдсонгүй.\n", key);
    else
        printf("  %d айл олдлоо.\n", found);
}

/* ================= Эрэмбэлэлт (bubble sort) ================= */

/* Өрөөр буурахаар */
void sortByDebt(Household list[], int count) {
    for (int i = 0; i < count - 1; i++)
        for (int j = 0; j < count - 1 - i; j++)
            if (debtOf(&list[j]) < debtOf(&list[j + 1]))
                swapHouseholds(&list[j], &list[j + 1]);
}

/* Тоотоор өсөхөөр */
void sortByApt(Household list[], int count) {
    for (int i = 0; i < count - 1; i++)
        for (int j = 0; j < count - 1 - i; j++)
            if (list[j].apt > list[j + 1].apt)
                swapHouseholds(&list[j], &list[j + 1]);
}

/* ================= Цэсний үйлдлүүд ================= */

void printTableHeader(void) {
    printf("\n Тоот  Сар   Нийт kWh   Нийт төлбөр      Төлсөн          Өр   Эзэмшигч (утас)\n");
    printf(" ---------------------------------------------------------------------------\n");
}

void printHousehold(const Household *h) {
    double kwh = (h->months > 0) ? h->readings[h->months - 1] - h->startReading : 0.0;
    double total = totalBillRecursive(h, h->months);
    printf(" %4d  %3d  %9.1f  %12.0f  %10.0f  %10.0f   %s (%s)\n",
           h->apt, h->months, kwh, total, h->paid, total - h->paid,
           h->owner, h->phone);
}

void listHouseholds(const Household list[], int count) {
    if (count == 0) {
        printf("  Бүртгэл хоосон байна.\n");
        return;
    }
    printTableHeader();
    for (int i = 0; i < count; i++)
        printHousehold(&list[i]);
    printf("  Нийт %d айл.\n", count);
}

void addHousehold(Household list[], int *count) {
    char buf[LINE_LEN];
    if (*count >= MAX_HOUSEHOLDS) {
        printf("  Бүртгэл дүүрсэн (%d айл).\n", MAX_HOUSEHOLDS);
        return;
    }
    int apt = readInt("Тоот (1-9999): ", 1, 9999);
    if (findByApt(list, *count, apt) >= 0) {
        printf("  %d тоот аль хэдийн бүртгэлтэй байна.\n", apt);
        return;
    }

    Household *h = &list[*count];
    h->apt = apt;

    do {   /* нэр хоосон, хэт урт, '|' тэмдэгттэй байж болохгүй (файлын тусгаарлагч) */
        readLine("Эзэмшигчийн нэр: ", buf, LINE_LEN);
        if (strlen(buf) == 0 || strlen(buf) >= NAME_LEN || strchr(buf, '|') != NULL)
            printf("  ! Нэр 1-%d тэмдэгт, '|' агуулахгүй байна.\n", NAME_LEN - 1);
        else
            break;
    } while (1);
    strcpy(h->owner, buf);

    do {
        readLine("Утас (хоосон бол Enter): ", buf, LINE_LEN);
        if (strlen(buf) >= PHONE_LEN || strchr(buf, '|') != NULL)
            printf("  ! Утас %d хүртэл тэмдэгт байна.\n", PHONE_LEN - 1);
        else
            break;
    } while (1);
    strcpy(h->phone, strlen(buf) == 0 ? "-" : buf);

    h->startReading = readDouble("Оны эхний тоолуурын заалт (kWh): ", 0, MAX_READING);
    h->months = 0;
    h->paid = 0;
    (*count)++;
    printf("  %d тоот (%s) бүртгэгдлээ.\n", h->apt, h->owner);
}

void addReading(Household list[], int count) {
    int idx = askExistingApt(list, count);
    if (idx < 0) return;

    Household *h = &list[idx];
    if (h->months >= MAX_MONTHS) {
        printf("  %d тоотод 12 сарын заалт бүгд орсон байна.\n", h->apt);
        return;
    }
    double prev = (h->months == 0) ? h->startReading : h->readings[h->months - 1];
    char prompt[LINE_LEN];
    snprintf(prompt, LINE_LEN, "%d-р сарын заалт (өмнөх %.1f-аас бага биш): ",
             h->months + 1, prev);
    double value = readDouble(prompt, prev, MAX_READING);

    if (recordReading(h, value)) {
        double kwh = monthUsage(h, h->months - 1);
        printf("  %d-р сар: %.1f kWh, төлбөр %.0f₮. Нийт өр: %.0f₮\n",
               h->months, kwh, calcBill(kwh), debtOf(h));
    }
}

void searchMenu(const Household list[], int count) {
    char key[NAME_LEN];
    printf(" 1. Тоотоор\n 2. Эзэмшигчийн нэрээр\n");
    int type = readInt("Хайх төрөл: ", 1, 2);
    if (type == 1) {
        int idx = askExistingApt(list, count);
        if (idx >= 0) {
            printTableHeader();
            printHousehold(&list[idx]);
        }
    } else {
        readLine("Нэр (хэсэг нь ч болно): ", key, NAME_LEN);
        if (strlen(key) == 0)
            printf("  ! Хоосон нэрээр хайх боломжгүй.\n");
        else
            searchByOwner(list, count, key);
    }
}

void makePayment(Household list[], int count) {
    int idx = askExistingApt(list, count);
    if (idx < 0) return;

    Household *h = &list[idx];
    printf("  %d тоот (%s) — одоогийн өр: %.0f₮\n", h->apt, h->owner, debtOf(h));
    double amount = readDouble("Төлөх дүн (₮): ", 1, 100000000);
    applyPayment(h, amount);
    printf("  Төлбөр бүртгэгдлээ. Үлдэгдэл өр: %.0f₮\n", debtOf(h));
}

void sortMenu(Household list[], int count) {
    if (count == 0) {
        printf("  Бүртгэл хоосон байна.\n");
        return;
    }
    printf(" 1. Өртэй айлууд (өр ихээс бага руу)\n 2. Тоотоор (өсөхөөр)\n");
    int type = readInt("Сонголт: ", 1, 2);
    if (type == 2) {
        sortByApt(list, count);
        listHouseholds(list, count);
        return;
    }

    sortByDebt(list, count);
    double totalDebt = 0;
    int debtors = 0;
    for (int i = 0; i < count && debtOf(&list[i]) > 0; i++) {
        if (debtors == 0) printTableHeader();
        printHousehold(&list[i]);
        totalDebt += debtOf(&list[i]);
        debtors++;
    }
    if (debtors == 0)
        printf("  Өртэй айл алга.\n");
    else
        printf("  Өртэй %d айл, нийт өр %.0f₮\n", debtors, totalDebt);
}

void printInvoice(const Household list[], int count) {
    int idx = askExistingApt(list, count);
    if (idx < 0) return;

    const Household *h = &list[idx];
    printf("\n===== НЭХЭМЖЛЭХ: %d тоот, %s =====\n", h->apt, h->owner);
    if (h->months == 0) {
        printf("  Сарын заалт ороогүй байна.\n");
        return;
    }
    printf(" Сар   Өмнөх заалт   Одоогийн заалт   Хэрэглээ    Төлбөр\n");
    for (int m = 0; m < h->months; m++) {
        double prev = (m == 0) ? h->startReading : h->readings[m - 1];
        double kwh = monthUsage(h, m);
        printf(" %3d  %12.1f  %15.1f  %9.1f  %9.0f\n",
               m + 1, prev, h->readings[m], kwh, calcBill(kwh));
    }
    double total = totalBillRecursive(h, h->months);
    printf(" -----------------------------------------------------------\n");
    printf(" Нийт төлбөр: %.0f₮   Төлсөн: %.0f₮   ", total, h->paid);
    if (total - h->paid > 0)
        printf("Өр: %.0f₮\n", total - h->paid);
    else
        printf("Илүү төлөлт: %.0f₮\n", h->paid - total);
}

void deleteHousehold(Household list[], int *count) {
    char answer[LINE_LEN];
    int idx = askExistingApt(list, *count);
    if (idx < 0) return;

    printf("  %d тоот (%s)-ыг устгах уу? (y/n): ", list[idx].apt, list[idx].owner);
    readLine("", answer, LINE_LEN);
    if (strcmp(answer, "y") != 0 && strcmp(answer, "Y") != 0) {
        printf("  Цуцаллаа.\n");
        return;
    }
    for (int i = idx; i < *count - 1; i++)
        list[i] = list[i + 1];
    (*count)--;
    printf("  Устгагдлаа.\n");
}
