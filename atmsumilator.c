#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <conio.h>
#include <time.h>
#include <string.h>

#define MAX_CARDS 10
#define DAILY_WITHDRAW_LIMIT 50000.0f
#define DAILY_DEPOSIT_LIMIT 100000.0f

typedef struct {
    char card_number[20];
    char holder_name[30];
    float balance;
    int pin;
    int is_active;

    // Daily Limit Tracking
    float today_withdrawn;
    float today_deposited;
    int last_txn_day;
    int last_txn_month;
    int last_txn_year;
} Card;

Card cards[MAX_CARDS];
int card_count = 0;
int current_card_index = -1;

// Function Declarations
void gotoxy(int x, int y);
void setColor(int color);
void drawBox(int x1, int y1, int x2, int y2);
void loadAllData();
void saveAllData();
void getMaskedInput(char *str, int max_len);
void resetDailyLimitsIfNeeded(int index);

void bankDashboard();
void manageCardsMenu();
void addNewCard();
void showAllCards();

void atmSystem();
int verifyPin();
void withdrawMoney();
void depositMoney();
void transferMoney();
void checkBalance();
void showMiniStatement();
void showMonthlySummary();
void changePin();
void printReceipt(const char* type, float amount);
void logTransaction(const char* card_no, const char* type, float amount);

void gotoxy(int x, int y) {
    COORD coord = {x, y};
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void setColor(int color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

void drawBox(int x1, int y1, int x2, int y2) {
    for(int i = x1; i <= x2; i++) {
        gotoxy(i, y1); printf("-");
        gotoxy(i, y2); printf("-");
    }
    for(int i = y1; i <= y2; i++) {
        gotoxy(x1, i); printf("|");
        gotoxy(x2, i); printf("|");
    }
}

void getMaskedInput(char *str, int max_len) {
    char ch;
    int i = 0;
    while(1) {
        ch = getch();
        if(ch == 13) break; // Enter key
        else if(ch == 8) {  // Backspace
            if(i > 0) {
                i--;
                printf("\b \b");
            }
        } else if(i < max_len && ch >= '0' && ch <= '9') {
            str[i++] = ch;
            printf("*");
        }
    }
    str[i] = '\0';
}

void resetDailyLimitsIfNeeded(int index) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    // If day changed, reset daily counters
    if (cards[index].last_txn_day != t->tm_mday ||
        cards[index].last_txn_month != (t->tm_mon + 1) ||
        cards[index].last_txn_year != (t->tm_year + 1900)) {

        cards[index].today_withdrawn = 0.0f;
        cards[index].today_deposited = 0.0f;
        cards[index].last_txn_day = t->tm_mday;
        cards[index].last_txn_month = t->tm_mon + 1;
        cards[index].last_txn_year = t->tm_year + 1900;
        saveAllData();
    }
}

void loadAllData() {
    FILE *fp = fopen("bank_cards.dat", "rb");
    if (fp == NULL) {
        // Default Sample Cards
        card_count = 2;

        time_t now = time(NULL);
        struct tm *t = localtime(&now);

        strcpy(cards[0].card_number, "1812811552");
        strcpy(cards[0].holder_name, "Nafi Ul Sheak");
        cards[0].balance = 50000.00;
        cards[0].pin = 2006;
        cards[0].is_active = 1;
        cards[0].today_withdrawn = 0;
        cards[0].today_deposited = 0;
        cards[0].last_txn_day = t->tm_mday;
        cards[0].last_txn_month = t->tm_mon + 1;
        cards[0].last_txn_year = t->tm_year + 1900;

        strcpy(cards[1].card_number, "100200300");
        strcpy(cards[1].holder_name, "Mehedi Hassan");
        cards[1].balance = 25000.00;
        cards[1].pin = 1122;
        cards[1].is_active = 1;
        cards[1].today_withdrawn = 0;
        cards[1].today_deposited = 0;
        cards[1].last_txn_day = t->tm_mday;
        cards[1].last_txn_month = t->tm_mon + 1;
        cards[1].last_txn_year = t->tm_year + 1900;

        saveAllData();
    } else {
        fread(&card_count, sizeof(int), 1, fp);
        fread(cards, sizeof(Card), card_count, fp);
        fclose(fp);
    }
}

void saveAllData() {
    FILE *fp = fopen("bank_cards.dat", "wb");
    if (fp != NULL) {
        fwrite(&card_count, sizeof(int), 1, fp);
        fwrite(cards, sizeof(Card), card_count, fp);
        fclose(fp);
    }
}

void logTransaction(const char* card_no, const char* type, float amount) {
    FILE *fp = fopen("atm_history.txt", "a");
    if (fp != NULL) {
        time_t now = time(NULL);
        struct tm *t = localtime(&now);
        // Format: CARD_NO | DD/MM/YYYY | HH:MM | TYPE | AMOUNT | BALANCE
        fprintf(fp, "%s | %02d/%02d/%04d | %02d:%02d | %-10s | BDT %-8.2f | Bal: BDT %.2f\n",
                card_no, t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
                t->tm_hour, t->tm_min, type, amount, cards[current_card_index].balance);
        fclose(fp);
    }
}

// ==================== BANK DASHBOARD ====================

void bankDashboard() {
    int choice;
    while(1) {
        system("cls");
        setColor(11);
        drawBox(10, 2, 90, 26);
        gotoxy(36, 4); printf("   === SONALI BANK PORTAL ===");

        setColor(15);
        gotoxy(20, 8);  printf("1. View Saved Cards & Statements");
        gotoxy(20, 11); printf("2. Add New Debit/Credit Card");
        gotoxy(20, 14); printf("3. Go to ATM Terminal");
        gotoxy(20, 17); printf("4. Exit System");

        setColor(14);
        gotoxy(20, 21); printf("Select Option (1-4): ");
        scanf("%d", &choice);

        switch(choice) {
            case 1: manageCardsMenu(); break;
            case 2: addNewCard(); break;
            case 3:
                if (card_count == 0) {
                    setColor(12);
                    gotoxy(20, 23); printf("No cards available! Add a card first.");
                    getch();
                } else {
                    showAllCards();
                }
                break;
            case 4:
                saveAllData();
                system("cls");
                setColor(10);
                printf("\n\n\t\tThank you for using City Digital Banking Portal!\n\n");
                Sleep(1200);
                exit(0);
            default:
                setColor(12);
                gotoxy(20, 23); printf("Invalid choice! Try again.");
                Sleep(1000);
        }
    }
}

void addNewCard() {
    system("cls");
    setColor(10);
    drawBox(15, 3, 85, 23);
    gotoxy(35, 5); printf("--- ADD NEW CARD ---");

    if (card_count >= MAX_CARDS) {
        setColor(12);
        gotoxy(25, 10); printf("Card limit reached! Cannot add more cards.");
        getch();
        return;
    }

    Card new_card;
    fflush(stdin);

    setColor(15);
    gotoxy(22, 9);  printf("Enter Card Holder Name: ");
    gets(new_card.holder_name);

    gotoxy(22, 11); printf("Enter Card Number (e.g. 1234-5678-9012): ");
    gets(new_card.card_number);

    gotoxy(22, 13); printf("Set 4-Digit PIN: ");
    char pin_str[10];
    getMaskedInput(pin_str, 4);
    new_card.pin = atoi(pin_str);

    gotoxy(22, 15); printf("Initial Deposit Balance (BDT): ");
    scanf("%f", &new_card.balance);

    new_card.is_active = 1;
    new_card.today_withdrawn = 0;
    new_card.today_deposited = 0;

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    new_card.last_txn_day = t->tm_mday;
    new_card.last_txn_month = t->tm_mon + 1;
    new_card.last_txn_year = t->tm_year + 1900;

    cards[card_count] = new_card;
    card_count++;
    saveAllData();

    setColor(10);
    gotoxy(22, 18); printf("Card Added Successfully!");
    getch();
}

void manageCardsMenu() {
    system("cls");
    setColor(14);
    drawBox(5, 3, 95, 25);
    gotoxy(35, 5); printf("--- SAVED CARDS OVERVIEW ---");

    setColor(15);
    int y = 8;
    for(int i = 0; i < card_count; i++) {
        resetDailyLimitsIfNeeded(i);
        gotoxy(8, y);
        printf("%d. %-15s | %s | Bal: BDT %.2f",
               i+1, cards[i].holder_name, cards[i].card_number, cards[i].balance);

        gotoxy(11, y+1);
        setColor(11);
        printf("Today's Withdraw: BDT %.2f / %.0f | Deposit: BDT %.2f / %.0f",
               cards[i].today_withdrawn, DAILY_WITHDRAW_LIMIT,
               cards[i].today_deposited, DAILY_DEPOSIT_LIMIT);

        setColor(15);
        y += 3;
        if (y > 22) break;
    }

    setColor(14);
    gotoxy(8, 23); printf("Press any key to return to Main Menu...");
    getch();
}

void showAllCards() {
    system("cls");
    setColor(11);
    drawBox(8, 3, 92, 25);
    gotoxy(32, 5); printf("--- SELECT CARD FOR ATM SESSION ---");

    setColor(15);
    int y = 8;
    for(int i = 0; i < card_count; i++) {
        gotoxy(12, y);
        printf("[%d] %s - %s", i+1, cards[i].card_number, cards[i].holder_name);
        y += 2;
    }

    setColor(14);
    gotoxy(12, y + 2); printf("Select Card Number to Insert into ATM (1-%d) or 0 to Cancel: ", card_count);
    int sel;
    scanf("%d", &sel);

    if (sel > 0 && sel <= card_count) {
        current_card_index = sel - 1;
        resetDailyLimitsIfNeeded(current_card_index);

        system("cls");
        setColor(10);
        drawBox(20, 8, 80, 16);
        gotoxy(30, 11); printf("Inserting Card: %s...", cards[current_card_index].card_number);
        Sleep(1200);

        atmSystem();
    }
}

// ==================== ATM SYSTEM ====================

void atmSystem() {
    int authenticated = 0;
    for(int attempts = 0; attempts < 3; attempts++) {
        if(verifyPin()) {
            authenticated = 1;
            break;
        }
    }

    if (!authenticated) {
        system("cls");
        setColor(12);
        printf("\n\n\t\tCard Blocked Due to 3 Incorrect PIN Attempts!\n\n");
        Sleep(1500);
        return;
    }

    int choice;
    while(1) {
        system("cls");
        setColor(11);
        drawBox(8, 2, 92, 26);
        gotoxy(36, 4); printf("=== SONALI BANK ATM ===");

        setColor(10);
        gotoxy(12, 6); printf("Card Holder: %s (%s)", cards[current_card_index].holder_name, cards[current_card_index].card_number);

        setColor(15);
        gotoxy(15, 9);  printf("1. Cash Withdrawal");
        gotoxy(15, 12); printf("2. Balance Enquiry");
        gotoxy(15, 15); printf("3. Mini Statement");

        gotoxy(55, 9);  printf("4. Deposit Cash");
        gotoxy(55, 12); printf("5. View Monthly Summary");
        gotoxy(55, 15); printf("6. Change PIN");

        setColor(13);
        gotoxy(15, 18); printf("7. Fund Transfer (Card to Card)");

        setColor(15);
        gotoxy(55, 18); printf("8. Eject Card & Return");

        setColor(14);
        gotoxy(15, 22); printf("Select Option (1-8): ");
        scanf("%d", &choice);

        switch(choice) {
            case 1: withdrawMoney(); break;
            case 2: checkBalance(); break;
            case 3: showMiniStatement(); break;
            case 4: depositMoney(); break;
            case 5: showMonthlySummary(); break;
            case 6: changePin(); break;
            case 7: transferMoney(); break;
            case 8:
                saveAllData();
                system("cls");
                setColor(10);
                drawBox(20, 8, 80, 16);
                gotoxy(30, 11); printf("Ejecting Card... Thank you!");
                Sleep(1200);
                return;
            default:
                setColor(12);
                gotoxy(15, 24); printf("Invalid Selection!");
                Sleep(1000);
        }
    }
}

int verifyPin() {
    system("cls");
    setColor(14);
    drawBox(25, 8, 75, 17);
    gotoxy(37, 10); printf("--- SECURITY CHECK ---");
    setColor(15);
    gotoxy(30, 12); printf("Enter 4-Digit PIN: ");

    char input_pin[10];
    getMaskedInput(input_pin, 4);

    if (atoi(input_pin) == cards[current_card_index].pin) {
        return 1;
    } else {
        setColor(12);
        gotoxy(32, 14); printf("Incorrect PIN! Try Again.");
        getch();
        return 0;
    }
}

void withdrawMoney() {
    system("cls");
    setColor(12);
    drawBox(12, 3, 88, 22);
    gotoxy(38, 5); printf("--- CASH WITHDRAWAL ---");

    resetDailyLimitsIfNeeded(current_card_index);

    float remaining_daily_limit = DAILY_WITHDRAW_LIMIT - cards[current_card_index].today_withdrawn;

    setColor(14);
    gotoxy(18, 8); printf("Daily Cash Out Limit : BDT %.2f", DAILY_WITHDRAW_LIMIT);
    gotoxy(18, 9); printf("Today Withdrawn      : BDT %.2f", cards[current_card_index].today_withdrawn);
    gotoxy(18, 10);printf("Remaining Limit Today: BDT %.2f", remaining_daily_limit);

    if (remaining_daily_limit <= 0) {
        setColor(12);
        gotoxy(18, 13); printf("Daily Withdrawal Limit Exceeded! Try again tomorrow.");
        getch();
        return;
    }

    float amount;
    setColor(15);
    gotoxy(18, 13); printf("Enter Amount (Multiple of 500): ");
    scanf("%f", &amount);

    if ((int)amount % 500 != 0 || amount <= 0) {
        setColor(12);
        gotoxy(18, 15); printf("Invalid Amount! Must be multiples of 500 BDT.");
        getch();
        return;
    }

    if (amount > remaining_daily_limit) {
        setColor(12);
        gotoxy(18, 15); printf("Exceeds Remaining Daily Limit of BDT %.2f!", remaining_daily_limit);
        getch();
        return;
    }

    if (amount > cards[current_card_index].balance) {
        setColor(12);
        gotoxy(18, 15); printf("Insufficient Account Balance!");
        getch();
        return;
    }

    cards[current_card_index].balance -= amount;
    cards[current_card_index].today_withdrawn += amount;
    saveAllData();
    logTransaction(cards[current_card_index].card_number, "WITHDRAW", amount);

    setColor(10);
    gotoxy(18, 16); printf("Please collect your cash!");
    gotoxy(18, 17); printf("Remaining Balance: BDT %.2f", cards[current_card_index].balance);

    printReceipt("WITHDRAW", amount);
}

void depositMoney() {
    system("cls");
    setColor(10);
    drawBox(12, 3, 88, 22);
    gotoxy(38, 5); printf("--- CASH DEPOSIT ---");

    resetDailyLimitsIfNeeded(current_card_index);

    float remaining_daily_limit = DAILY_DEPOSIT_LIMIT - cards[current_card_index].today_deposited;

    setColor(14);
    gotoxy(18, 8); printf("Daily Cash In Limit  : BDT %.2f", DAILY_DEPOSIT_LIMIT);
    gotoxy(18, 9); printf("Today Deposited      : BDT %.2f", cards[current_card_index].today_deposited);
    gotoxy(18, 10);printf("Remaining Limit Today: BDT %.2f", remaining_daily_limit);

    if (remaining_daily_limit <= 0) {
        setColor(12);
        gotoxy(18, 13); printf("Daily Deposit Limit Exceeded! Try again tomorrow.");
        getch();
        return;
    }

    float amount;
    setColor(15);
    gotoxy(18, 13); printf("Enter Amount to Deposit (BDT): ");
    scanf("%f", &amount);

    if (amount <= 0) {
        setColor(12);
        gotoxy(18, 15); printf("Invalid Amount!");
        getch();
        return;
    }

    if (amount > remaining_daily_limit) {
        setColor(12);
        gotoxy(18, 15); printf("Exceeds Remaining Daily Deposit Limit of BDT %.2f!", remaining_daily_limit);
        getch();
        return;
    }

    cards[current_card_index].balance += amount;
    cards[current_card_index].today_deposited += amount;
    saveAllData();
    logTransaction(cards[current_card_index].card_number, "DEPOSIT", amount);

    setColor(10);
    gotoxy(18, 16); printf("Cash Deposited Successfully!");
    gotoxy(18, 17); printf("Updated Balance: BDT %.2f", cards[current_card_index].balance);

    printReceipt("DEPOSIT", amount);
}

// ==================== FUND TRANSFER WITH OTP SIMULATION ====================
void transferMoney() {
    system("cls");
    setColor(13);
    drawBox(12, 3, 88, 22);
    gotoxy(35, 5); printf("--- CARD TO CARD TRANSFER ---");

    resetDailyLimitsIfNeeded(current_card_index);

    char target_card_no[20];
    fflush(stdin);

    setColor(15);
    gotoxy(18, 8); printf("Enter Recipient Card Number: ");
    gets(target_card_no);

    if (strcmp(target_card_no, cards[current_card_index].card_number) == 0) {
        setColor(12);
        gotoxy(18, 11); printf("Cannot transfer money to your own card!");
        getch();
        return;
    }

    int target_index = -1;
    for (int i = 0; i < card_count; i++) {
        if (strcmp(cards[i].card_number, target_card_no) == 0) {
            target_index = i;
            break;
        }
    }

    if (target_index == -1) {
        setColor(12);
        gotoxy(18, 11); printf("Recipient Card Number Not Found!");
        getch();
        return;
    }

    setColor(10);
    gotoxy(18, 10); printf("Recipient Found: %s", cards[target_index].holder_name);

    float remaining_daily_limit = DAILY_WITHDRAW_LIMIT - cards[current_card_index].today_withdrawn;
    setColor(14);
    gotoxy(18, 12); printf("Remaining Daily Limit: BDT %.2f", remaining_daily_limit);

    float amount;
    setColor(15);
    gotoxy(18, 14); printf("Enter Amount to Transfer (BDT): ");
    scanf("%f", &amount);

    if (amount <= 0) {
        setColor(12);
        gotoxy(18, 16); printf("Invalid Amount!");
        getch();
        return;
    }

    if (amount > remaining_daily_limit) {
        setColor(12);
        gotoxy(18, 16); printf("Transfer exceeds daily withdraw limit!");
        getch();
        return;
    }

    if (amount > cards[current_card_index].balance) {
        setColor(12);
        gotoxy(18, 16); printf("Insufficient Balance!");
        getch();
        return;
    }

    // --- OTP GENERATION & SMS SIMULATION ---
    srand(time(NULL));
    int generated_otp = (rand() % 9000) + 1000; // 4-digit OTP

    system("cls");
    setColor(11);
    drawBox(15, 6, 85, 18);
    gotoxy(32, 8); printf("=== SMS GATEWAY SIMULATION ===");

    setColor(14);
    gotoxy(20, 11); printf("Sending OTP to registered phone for BDT %.2f transfer...", amount);

    // Notification Beep Sound
    Beep(750, 300);
    Beep(1000, 400);

    setColor(10);
    drawBox(22, 13, 78, 16);
    gotoxy(24, 14); printf("[SMS ALERT]: Your 4-Digit Security OTP is: ");
    setColor(14);
    printf("%d", generated_otp);

    setColor(15);
    gotoxy(20, 20); printf("Press any key to enter OTP verification screen...");
    getch();

    // --- OTP INPUT & VERIFICATION SCREEN ---
    system("cls");
    setColor(13);
    drawBox(20, 7, 80, 19);
    gotoxy(34, 9); printf("--- OTP VERIFICATION ---");

    setColor(15);
    gotoxy(25, 12); printf("Enter the 4-Digit OTP: ");
    char input_otp_str[10];
    getMaskedInput(input_otp_str, 4);

    int entered_otp = atoi(input_otp_str);

    if (entered_otp != generated_otp) {
        setColor(12);
        gotoxy(25, 15); printf("INVALID OTP! Transaction Cancelled.");
        getch();
        return;
    }

    // --- PERFORM TRANSFER IF OTP IS CORRECT ---
    cards[current_card_index].balance -= amount;
    cards[current_card_index].today_withdrawn += amount;

    cards[target_index].balance += amount;

    saveAllData();

    // Log for Sender
    char log_type_send[30];
    snprintf(log_type_send, sizeof(log_type_send), "TRNS_TO_%s", cards[target_index].card_number);
    logTransaction(cards[current_card_index].card_number, log_type_send, amount);

    // Log for Receiver
    FILE *fp = fopen("atm_history.txt", "a");
    if (fp != NULL) {
        time_t now = time(NULL);
        struct tm *t = localtime(&now);
        char log_type_recv[30];
        snprintf(log_type_recv, sizeof(log_type_recv), "TRNS_FROM_%s", cards[current_card_index].card_number);
        fprintf(fp, "%s | %02d/%02d/%04d | %02d:%02d | %-10s | BDT %-8.2f | Bal: BDT %.2f\n",
                cards[target_index].card_number, t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
                t->tm_hour, t->tm_min, log_type_recv, amount, cards[target_index].balance);
        fclose(fp);
    }

    setColor(10);
    gotoxy(25, 15); printf("OTP Verified Successfully!");
    gotoxy(25, 16); printf("Transfer Successful to %s!", cards[target_index].holder_name);
    gotoxy(25, 17); printf("Remaining Balance: BDT %.2f", cards[current_card_index].balance);

    printReceipt("TRANSFER", amount);
}

void checkBalance() {
    system("cls");
    setColor(11);
    drawBox(18, 5, 82, 20);
    gotoxy(36, 7); printf("--- BALANCE ENQUIRY ---");

    resetDailyLimitsIfNeeded(current_card_index);

    setColor(15);
    gotoxy(23, 10); printf("Holder Name       : %s", cards[current_card_index].holder_name);
    gotoxy(23, 11); printf("Card Number       : %s", cards[current_card_index].card_number);
    gotoxy(23, 12); printf("Current Balance   : BDT %.2f", cards[current_card_index].balance);

    setColor(14);
    gotoxy(23, 14); printf("Today's Withdraw  : BDT %.2f / %.0f", cards[current_card_index].today_withdrawn, DAILY_WITHDRAW_LIMIT);
    gotoxy(23, 15); printf("Today's Deposit   : BDT %.2f / %.0f", cards[current_card_index].today_deposited, DAILY_DEPOSIT_LIMIT);

    setColor(10);
    gotoxy(23, 18); printf("Press any key to continue...");
    getch();
}

void showMonthlySummary() {
    system("cls");
    setColor(14);
    drawBox(10, 4, 90, 22);
    gotoxy(33, 6); printf("--- MONTHLY DEPOSIT & WITHDRAW SUMMARY ---");

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    int current_m = t->tm_mon + 1;
    int current_y = t->tm_year + 1900;

    float total_withdrawn_month = 0;
    float total_deposited_month = 0;
    int txn_count = 0;

    FILE *fp = fopen("atm_history.txt", "r");
    if (fp != NULL) {
        char line[180];
        while (fgets(line, sizeof(line), fp)) {
            if (strstr(line, cards[current_card_index].card_number) != NULL) {
                char card_no[20], date_str[15], time_str[10], type[20], bdt_str[10];
                float amount, bal;

                if (sscanf(line, "%s | %s | %s | %s | %s %f | Bal: BDT %f",
                           card_no, date_str, time_str, type, bdt_str, &amount, &bal) >= 6) {

                    int day, month, year;
                    sscanf(date_str, "%d/%d/%d", &day, &month, &year);

                    if (month == current_m && year == current_y) {
                        if (strstr(type, "WITHDRAW") != NULL || strstr(type, "TRNS_TO") != NULL) {
                            total_withdrawn_month += amount;
                            txn_count++;
                        } else if (strstr(type, "DEPOSIT") != NULL || strstr(type, "TRNS_FROM") != NULL) {
                            total_deposited_month += amount;
                            txn_count++;
                        }
                    }
                }
            }
        }
        fclose(fp);
    }

    setColor(15);
    gotoxy(20, 10); printf("Target Month/Year : %02d/%04d", current_m, current_y);
    gotoxy(20, 12); printf("Total Transactions: %d", txn_count);

    setColor(12);
    gotoxy(20, 14); printf("Total Out (Withdrawn/Sent) : BDT %.2f", total_withdrawn_month);

    setColor(10);
    gotoxy(20, 16); printf("Total In (Deposited/Recv)  : BDT %.2f", total_deposited_month);

    setColor(11);
    float net_flow = total_deposited_month - total_withdrawn_month;
    gotoxy(20, 18); printf("Net Monthly Flow           : BDT %.2f", net_flow);

    getch();
}

void showMiniStatement() {
    system("cls");
    setColor(14);
    drawBox(5, 3, 95, 25);
    gotoxy(38, 5); printf("--- MINI STATEMENT ---");

    setColor(15);
    FILE *fp = fopen("atm_history.txt", "r");
    if (fp == NULL) {
        gotoxy(35, 12); printf("No transaction history available!");
    } else {
        char line[180];
        int y = 8;
        while (fgets(line, sizeof(line), fp) && y <= 20) {
            if (strstr(line, cards[current_card_index].card_number) != NULL) {
                gotoxy(8, y++);
                printf("%s", line);
            }
        }
        fclose(fp);
    }

    setColor(10);
    gotoxy(8, 22); printf("Current Available Balance: BDT %.2f", cards[current_card_index].balance);
    getch();
}

void changePin() {
    system("cls");
    setColor(13);
    drawBox(20, 6, 80, 18);
    gotoxy(38, 8); printf("--- PIN CHANGE ---");

    setColor(15);
    gotoxy(25, 11); printf("Enter New 4-Digit PIN: ");

    char new_pin[10];
    getMaskedInput(new_pin, 4);

    if (strlen(new_pin) == 4) {
        cards[current_card_index].pin = atoi(new_pin);
        saveAllData();
        setColor(10);
        gotoxy(25, 14); printf("PIN Changed Successfully!");
    } else {
        setColor(12);
        gotoxy(25, 14); printf("Invalid PIN! Must be 4 digits.");
    }
    getch();
}

void printReceipt(const char* type, float amount) {
    setColor(14);
    gotoxy(22, 19); printf("Would you like a printed receipt? (Y/N): ");
    char ch = getch();
    if (ch == 'Y' || ch == 'y') {
        system("cls");
        setColor(15);
        drawBox(25, 4, 75, 22);
        gotoxy(41, 6); printf("--- ATM RECEIPT ---");
        gotoxy(30, 9);  printf("Terminal ID : ATM-0098");
        gotoxy(30, 11); printf("Holder      : %s", cards[current_card_index].holder_name);
        gotoxy(30, 13); printf("Card No     : %s", cards[current_card_index].card_number);
        gotoxy(30, 15); printf("Txn Type    : %s", type);
        gotoxy(30, 17); printf("Amount      : BDT %.2f", amount);
        gotoxy(30, 19); printf("Avail Bal   : BDT %.2f", cards[current_card_index].balance);
        setColor(10);
        gotoxy(30, 21); printf("Thank you for banking with us!");
        getch();
    }
}

int main() {
    loadAllData();

    system("title SONALI BANK & ATM PORTAL");
    system("mode con: cols=100 lines=30");

    bankDashboard();

    return 0;
}
