/* APL121 Бие даалт №2 — Байрны тоолуурын бүртгэл */
#include <stdio.h>
#include <stdlib.h>   /* atoi */
#include <string.h>   /* strlen, strcpy */

#define MAX_HOUSEHOLDS 100
#define MAX_MONTHS     12
#define NAME_LEN       30
#define LINE_LEN       50
#define DATA_FILE      "data/households.txt"


typedef struct {
    int  apt;                   /* тоот */
    char owner[NAME_LEN];       /* эзэмшигчийн нэр */
    int  start;                 /* оны эхний тоолуурын заалт (kWh) */
    int  readings[MAX_MONTHS];  /* сар бүрийн заалт */
    int  months;                /* хэдэн сарын заалт орсон */
    int  paid;                  /* нийт төлсөн дүн (₮) */
} Household;


int  readLine(char buf[]);
int  readInt(char prompt[], int min, int max);
void readName(char name[]);
void showMenu(void);
int  loadData(Household list[], int *count);
void saveData(Household list[], int count);
int  calcBill(int kwh);
int  monthUsage(Household h, int m);
int  totalBill(Household h, int m);
int  debtOf(Household h);
int  findByApt(Household list[], int count, int apt);
int  askApt(Household list[], int count);
void swapHouseholds(Household *a, Household *b);
void sortByDebt(Household list[], int count);
void printHousehold(Household h);
void listHouseholds(Household list[], int count);
void addHousehold(Household list[], int *count);
void addReading(Household list[], int count);
void searchHousehold(Household list[], int count);
void makePayment(Household list[], int count);
void showDebtors(Household list[], int count);


int main(void) {
    Household list[MAX_HOUSEHOLDS];
    int count = 0;
    int choice;

    if (loadData(list, &count) == 1)
        printf("%d айлын мэдээлэл файлаас ачааллаа.\n", count);
    else
        printf("Өгөгдлийн файл олдсонгүй, хоосноор эхэллээ.\n");

    do {                                  
        showMenu();
        choice = readInt("Сонголт: ", 0, 6);
        switch (choice) {                 
            case 1: listHouseholds(list, count);  break;
            case 2: addHousehold(list, &count);   break;
            case 3: addReading(list, count);      break;
            case 4: searchHousehold(list, count); break;
            case 5: makePayment(list, count);     break;
            case 6: showDebtors(list, count);     break;
            case 0: saveData(list, count);        break;
        }
    } while (choice != 0);

    return 0;
}


int readLine(char buf[]) {
    if (fgets(buf, LINE_LEN, stdin) == NULL)
        return 0;
    int len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n')
        buf[len - 1] = '\0';
    return 1;
}


int readInt(char prompt[], int min, int max) {
    char buf[LINE_LEN];
    while (1) {
        printf("%s", prompt);
        if (readLine(buf) == 0)        
            return min;

        int ok = 1;
        int len = strlen(buf);
        if (len == 0 || len > 9)     
            ok = 0;
        for (int i = 0; i < len; i++)
            if (buf[i] < '0' || buf[i] > '9')   
                ok = 0;

        if (ok == 0) {
            printf("  ! Зөвхөн эерэг бүхэл тоо оруулна уу.\n");
            continue;
        }
        int value = atoi(buf);
        if (value < min || value > max)
            printf("  ! %d-%d хооронд оруулна уу.\n", min, max);
        else
            return value;
    }
}

/* Нэр уншина. Хоосон эсвэл хэт урт бол дахин асууна.
   Зайг '_' болгоно, учир нь fscanf("%s") зай хүртэл уншдаг. */
void readName(char name[]) {
    char buf[LINE_LEN];
    while (1) {
        printf("Эзэмшигчийн нэр: ");
        if (readLine(buf) == 0)
            strcpy(buf, "Нэргүй");
        int len = strlen(buf);
        if (len > 0 && len < NAME_LEN) {
            for (int i = 0; i < len; i++)
                if (buf[i] == ' ')
                    buf[i] = '_';
            strcpy(name, buf);
            return;
        }
        printf("  ! Нэр 1-%d тэмдэгт байна.\n", NAME_LEN - 1);
    }
}

void showMenu(void) {
    printf("\n===== БАЙРНЫ ТООЛУУРЫН БҮРТГЭЛ =====\n");
    printf(" 1. Бүх айлыг харах\n");
    printf(" 2. Шинэ айл бүртгэх\n");
    printf(" 3. Сарын заалт оруулах\n");
    printf(" 4. Тоотоор хайх\n");
    printf(" 5. Төлбөр төлөх\n");
    printf(" 6. Өртэй айлууд (өрөөр эрэмбэлсэн)\n");
    printf(" 0. Хадгалаад гарах\n");
}



/* Файлын бүтэц: 1-р мөрөнд айлын тоо, дараа нь айл бүр нэг мөрөнд:
   тоот нэр эхний_заалт төлсөн сарын_тоо заалт1 заалт2 ...
   Файл нээгдвэл 1, нээгдэхгүй бол 0 буцаана. count-ийг заагчаар өөрчилнө. */
int loadData(Household list[], int *count) {
    FILE *f = fopen(DATA_FILE, "r");
    if (f == NULL)
        return 0;

    int n = 0;
    if (fscanf(f, "%d", &n) != 1 || n < 0 || n > MAX_HOUSEHOLDS)
        n = 0;

    *count = 0;
    for (int i = 0; i < n; i++) {
        if (fscanf(f, "%d %29s %d %d %d", &list[i].apt, list[i].owner,
                   &list[i].start, &list[i].paid, &list[i].months) != 5)
            break;
        if (list[i].months < 0 || list[i].months > MAX_MONTHS)
            list[i].months = 0;
        for (int m = 0; m < list[i].months; m++)
            fscanf(f, "%d", &list[i].readings[m]);
        *count = *count + 1;
    }
    fclose(f);
    return 1;
}

void saveData(Household list[], int count) {
    FILE *f = fopen(DATA_FILE, "w");
    if (f == NULL) {
        printf("  ! Файлд хадгалж чадсангүй (data/ хавтас байгаа эсэхийг шалгана уу).\n");
        return;
    }
    fprintf(f, "%d\n", count);
    for (int i = 0; i < count; i++) {
        fprintf(f, "%d %s %d %d %d", list[i].apt, list[i].owner,
                list[i].start, list[i].paid, list[i].months);
        for (int m = 0; m < list[i].months; m++)
            fprintf(f, " %d", list[i].readings[m]);
        fprintf(f, "\n");
    }
    fclose(f);
    printf("%d айлын мэдээлэл хадгалагдлаа. Баяртай!\n", count);
}

/* ================= Тооцоо ================= */

/* №1-ийн шаталсан тариф: 0-150 kWh 120₮, 151-300 180₮, 300-аас дээш 250₮ */
int calcBill(int kwh) {
    if (kwh <= 150)
        return kwh * 120;
    else if (kwh <= 300)
        return 150 * 120 + (kwh - 150) * 180;
    else
        return 150 * 120 + 150 * 180 + (kwh - 300) * 250;
}

/* m-р сарын хэрэглээ = энэ сарын заалт - өмнөх заалт (m нь 0-ээс эхэлнэ) */
int monthUsage(Household h, int m) {
    if (m == 0)
        return h.readings[0] - h.start;
    return h.readings[m] - h.readings[m - 1];
}

/*Суурь тохиолдол: 0 сар -> 0.
   Рекурсив алхам: m-р сарын төлбөр + эхний (m-1) сарын нийт. */
int totalBill(Household h, int m) {
    if (m == 0)
        return 0;
    return calcBill(monthUsage(h, m - 1)) + totalBill(h, m - 1);
}

/* Өр = нийт төлбөр - төлсөн */
int debtOf(Household h) {
    return totalBill(h, h.months) - h.paid;
}



/* Шугаман хайлт: олдвол индекс, олдохгүй бол -1 */
int findByApt(Household list[], int count, int apt) {
    for (int i = 0; i < count; i++)
        if (list[i].apt == apt)
            return i;
    return -1;
}

/* Тоот асууж хайна. Олдохгүй бол мессеж хэвлээд -1 буцаана */
int askApt(Household list[], int count) {
    int apt = readInt("Тоот: ", 1, 9999);
    int idx = findByApt(list, count, apt);
    if (idx == -1)
        printf("  %d тоот бүртгэлгүй байна.\n", apt);
    return idx;
}



/* Заагчаар хоёр айлыг солино (Лекц 14: swap-ийг заагчаар засах) */
void swapHouseholds(Household *a, Household *b) {
    Household t = *a;
    *a = *b;
    *b = t;
}

/* Bubble sort: өр ихээс бага руу */
void sortByDebt(Household list[], int count) {
    for (int p = 0; p < count - 1; p++)
        for (int i = 0; i < count - 1 - p; i++)
            if (debtOf(list[i]) < debtOf(list[i + 1]))
                swapHouseholds(&list[i], &list[i + 1]);
}

/* ================= Цэсний үйлдлүүд ================= */

void printHousehold(Household h) {
    printf("  %4d тоот | %2d сар | төлбөр %7d₮ | төлсөн %7d₮ | өр %7d₮ | %s\n",
           h.apt, h.months, totalBill(h, h.months), h.paid, debtOf(h), h.owner);
}

void listHouseholds(Household list[], int count) {
    if (count == 0) {
        printf("  Бүртгэл хоосон байна.\n");
        return;
    }
    for (int i = 0; i < count; i++)
        printHousehold(list[i]);
    printf("  Нийт %d айл.\n", count);
}

/* count-ийг заагчаар нэмэгдүүлнэ */
void addHousehold(Household list[], int *count) {
    if (*count >= MAX_HOUSEHOLDS) {
        printf("  Бүртгэл дүүрсэн.\n");
        return;
    }
    int apt = readInt("Тоот (1-9999): ", 1, 9999);
    if (findByApt(list, *count, apt) != -1) {
        printf("  %d тоот аль хэдийн бүртгэлтэй.\n", apt);
        return;
    }

    int i = *count;
    list[i].apt = apt;
    readName(list[i].owner);
    list[i].start = readInt("Оны эхний тоолуурын заалт: ", 0, 99999999);
    list[i].months = 0;
    list[i].paid = 0;
    *count = *count + 1;
    printf("  %d тоот бүртгэгдлээ.\n", apt);
}

void addReading(Household list[], int count) {
    int i = askApt(list, count);
    if (i == -1)
        return;
    if (list[i].months == MAX_MONTHS) {
        printf("  12 сарын заалт бүгд орсон байна.\n");
        return;
    }

    int prev;
    if (list[i].months == 0)
        prev = list[i].start;
    else
        prev = list[i].readings[list[i].months - 1];
    printf("  Өмнөх заалт: %d (шинэ заалт үүнээс бага байж болохгүй)\n", prev);

    int value = readInt("Шинэ заалт: ", prev, 99999999);
    list[i].readings[list[i].months] = value;
    list[i].months++;

    int kwh = value - prev;
    printf("  %d-р сар: %d kWh, төлбөр %d₮\n", list[i].months, kwh, calcBill(kwh));
}

void searchHousehold(Household list[], int count) {
    int i = askApt(list, count);
    if (i != -1)
        printHousehold(list[i]);
}

void makePayment(Household list[], int count) {
    int i = askApt(list, count);
    if (i == -1)
        return;

    printf("  Одоогийн өр: %d₮\n", debtOf(list[i]));
    int amount = readInt("Төлөх дүн: ", 1, 99999999);
    list[i].paid = list[i].paid + amount;
    printf("  Үлдэгдэл өр: %d₮\n", debtOf(list[i]));
}

void showDebtors(Household list[], int count) {
    sortByDebt(list, count);
    int debtors = 0;
    for (int i = 0; i < count; i++) {
        if (debtOf(list[i]) > 0) {
            printHousehold(list[i]);
            debtors++;
        }
    }
    if (debtors == 0)
        printf("  Өртэй айл алга.\n");
    else
        printf("  Өртэй %d айл.\n", debtors);
}
