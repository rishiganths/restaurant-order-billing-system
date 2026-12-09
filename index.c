#ifndef RESTAURANT_H
#define RESTAURANT_H
#include <stdio.h>
#include <string.h>

#define MAXMENU 100
#define MAXI 20
#define MENU_FILE  "menu.dat"
#define ORDER_FILE "orders.dat"
#define BILL_FILE  "bills.txt"

/* ---------- Structures ---------- */
typedef struct { int id; char name[30]; float price; int stock; char type; } FoodItem; /* type: 'V' veg, 'N' non-veg */
typedef struct { int custId; char name[30]; char phone[15]; } Customer;
typedef struct { int orderNo; int custId; char custName[30]; int itemId[MAXI]; int qty[MAXI]; int count; } Order;

/* ---------- Union: alternative payment information ---------- */
typedef union { char cash[10]; char cardLast4[5]; char upiRef[25]; } PaymentInfo;

/* ---------- extern: shared restaurant settings (defined in main.c) ---------- */
extern float gstRate;
extern char restaurantName[];

/* Module 1 - menu.c */
int  initMenu(FoodItem *m);
int  loadMenu(FoodItem *m);
void saveMenu(FoodItem *m, int n);
void displayMenu(FoodItem *m, int n, char filter);
void addFoodItem(FoodItem *m, int *n);
void updateStock(FoodItem *m, int n);

/* Module 2 - order.c */
int  nextOrderNo(void);
int  placeOrder(FoodItem *m, int n, Order *o, int id, int q);
int  cancelItem(FoodItem *m, int n, Order *o, int id);
void takeOrder(FoodItem *m, int n, Order *o, Customer *c);
void saveOrder(Order *o);

/* Module 3 - billing.c */
float calculateBill(FoodItem *m, Order *o, float *subOut, float *discOut, float *gstOut);
void  splitBill(float total);
void  recordPayment(Order *o, float sub, float disc, float gst, float total);

/* Module 4 - report.c */
void generateSalesReport(void);
void showTopSellers(FoodItem *m, int n);
void showLowStock(FoodItem *m, int n);
void changeSettings(void);
#endif
/* billing.c - Module 3: Billing and payment */
#include "restaurant.h"

float calculateBill(FoodItem *m, Order *o, float *subOut, float *discOut, float *gstOut) {
    auto float sub = 0, disc = 0, gst, total, pct = 0, line;   /* auto: temporary bill values */
    auto int i, id;

    printf("\n============ %s ============\n", restaurantName);
    printf("Bill No: %d    Customer: %s\n", o->orderNo, o->custName);
    printf("------------------------------------------------\n");
    for (i = 0; i < o->count; i++) {
        id = o->itemId[i];
        line = m[id-1].price * o->qty[i];
        sub += line;
        printf("%-22s %2d x %7.2f = %8.2f\n", m[id-1].name, o->qty[i], m[id-1].price, line);
    }
    /* Unique feature: automatic discount tiers */
    if (sub >= 1000) pct = 15;
    else if (sub > 500) pct = 10;
    disc = sub * pct / 100;
    gst = (sub - disc) * gstRate / 100;
    total = sub - disc + gst;

    printf("------------------------------------------------\n");
    printf("Subtotal            : %9.2f\n", sub);
    printf("Discount (%2.0f%%)      : %9.2f\n", pct, disc);
    printf("GST (%.1f%%)          : %9.2f\n", gstRate, gst);
    printf("TOTAL               : %9.2f\n", total);
    printf("================================================\n");

    *subOut = sub; *discOut = disc; *gstOut = gst;
    return total;
}

/* Unique feature: split the bill among table members */
void splitBill(float total) {
    int p = 1;
    printf("Split bill among how many people (1 = no split): ");
    if (scanf("%d", &p) != 1 || p < 1) p = 1;
    if (p > 1) printf("Each person pays: Rs %.2f\n", total / p);
}

void recordPayment(Order *o, float sub, float disc, float gst, float total) {
    PaymentInfo p;
    int ch = 1;
    const char *mode, *ref;
    FILE *fp;

    printf("Payment mode  1.Cash  2.Card  3.UPI : ");
    if (scanf("%d", &ch) != 1) ch = 1;
    if (ch == 2) { printf("Card last 4 digits: "); scanf("%4s", p.cardLast4); mode = "CARD"; ref = p.cardLast4; }
    else if (ch == 3) { printf("UPI transaction ref: "); scanf("%24s", p.upiRef); mode = "UPI"; ref = p.upiRef; }
    else { strcpy(p.cash, "CASH"); mode = "CASH"; ref = p.cash; }
    printf("Payment received by %s (%s). Thank you!\n", mode, ref);

    fp = fopen(BILL_FILE, "a");
    if (!fp) { printf("Cannot write bill record\n"); return; }
    fprintf(fp, "%d|%s|%s|%.2f|%.2f|%.2f|%.2f|%s\n", o->orderNo, o->custName, mode, sub, disc, gst, total, ref);
    fclose(fp);
}
/* main.c - main menu + shared settings (extern variables are defined here) */
#include "restaurant.h"

float gstRate = 5.0f;
char restaurantName[40] = "Annapoorna Veg & Non-Veg Hotel";

int main(void) {
    FoodItem menu[MAXMENU];
    int n = loadMenu(menu);
    int ch = 0, f;

    do {
        printf("\n===== %s =====\n", restaurantName);
        printf("1. Show Menu\n2. New Order and Bill\n3. Add Food Item\n4. Update Stock\n");
        printf("5. Daily Sales Report\n6. Top Sellers\n7. Settings (GST)\n8. Exit\nChoice: ");
        if (scanf("%d", &ch) != 1) break;

        switch (ch) {
        case 1:
            printf("1.All  2.Veg  3.Non-Veg : ");
            if (scanf("%d", &f) != 1) f = 1;
            displayMenu(menu, n, f == 2 ? 'V' : f == 3 ? 'N' : 'A');
            break;
        case 2: {
            Order o; Customer c; float sub, disc, gst, total;
            displayMenu(menu, n, 'A');
            takeOrder(menu, n, &o, &c);
            if (o.count == 0) { printf("No items ordered. Order cancelled.\n"); break; }
            o.orderNo = nextOrderNo();
            o.custId = c.custId = 100 + o.orderNo;
            strcpy(o.custName, c.name);
            total = calculateBill(menu, &o, &sub, &disc, &gst);
            splitBill(total);
            recordPayment(&o, sub, disc, gst, total);
            saveOrder(&o);
            saveMenu(menu, n);
            break;
        }
        case 3: addFoodItem(menu, &n); break;
        case 4: updateStock(menu, n); break;
        case 5: generateSalesReport(); showLowStock(menu, n); break;
        case 6: showTopSellers(menu, n); break;
        case 7: changeSettings(); break;
        case 8: printf("Thank you! Visit again.\n"); break;
        default: printf("Invalid choice\n");
        }
    } while (ch != 8);
    return 0;
}
/* menu.c - Module 1: Menu management */
#include "restaurant.h"

static const struct { const char *name; float price; int stock; char type; } defaults[] = {
    /* Veg breakfast */
    {"Idli (2 pcs)",30,30,'V'},{"Medu Vada",35,30,'V'},{"Plain Dosa",50,30,'V'},{"Masala Dosa",70,30,'V'},
    {"Ghee Roast",85,25,'V'},{"Pongal",55,25,'V'},{"Poori Masala",60,25,'V'},{"Uttapam",65,25,'V'},
    /* Veg main course */
    {"Veg Meals",120,40,'V'},{"Paneer Butter Masala",160,20,'V'},{"Kadai Paneer",170,20,'V'},{"Dal Tadka",110,20,'V'},
    {"Veg Biryani",130,25,'V'},{"Veg Fried Rice",110,25,'V'},{"Veg Noodles",100,25,'V'},{"Chapati (2 pcs)",40,40,'V'},
    {"Butter Naan",35,40,'V'},{"Mushroom Masala",150,15,'V'},
    /* Veg starters */
    {"Gobi 65",90,20,'V'},{"Paneer Tikka",150,15,'V'},{"Veg Manchurian",110,20,'V'},
    /* Non-veg */
    {"Chicken Biryani",180,30,'N'},{"Mutton Biryani",260,20,'N'},{"Egg Biryani",140,20,'N'},{"Chicken 65",150,25,'N'},
    {"Chilli Chicken",170,20,'N'},{"Butter Chicken",220,15,'N'},{"Chicken Fried Rice",140,20,'N'},{"Chicken Noodles",130,20,'N'},
    {"Egg Dosa",80,20,'N'},{"Omelette",40,30,'N'},{"Fish Fry",200,15,'N'},{"Prawn Fry",240,4,'N'},
    {"Mutton Chukka",250,3,'N'},{"Tandoori Chicken",260,12,'N'},{"Parotta (2 pcs)",40,50,'N'},{"Chicken Kothu Parotta",130,20,'N'},
    /* Drinks */
    {"Tea",15,60,'V'},{"Filter Coffee",20,60,'V'},{"Lime Soda",30,40,'V'},{"Fresh Juice",50,30,'V'},
    {"Buttermilk",20,40,'V'},{"Cold Coffee",60,30,'V'},
    /* Desserts */
    {"Gulab Jamun",40,30,'V'},{"Ice Cream",50,30,'V'},{"Payasam",45,20,'V'},{"Rasamalai",60,20,'V'}
};

int initMenu(FoodItem *m) {
    int i, n = sizeof(defaults) / sizeof(defaults[0]);
    for (i = 0; i < n; i++) {
        m[i].id = i + 1;
        strcpy(m[i].name, defaults[i].name);
        m[i].price = defaults[i].price;
        m[i].stock = defaults[i].stock;
        m[i].type = defaults[i].type;
    }
    return n;
}

int loadMenu(FoodItem *m) {
    FILE *fp = fopen(MENU_FILE, "rb");
    int n;
    if (!fp) { n = initMenu(m); saveMenu(m, n); return n; }
    n = (int)fread(m, sizeof(FoodItem), MAXMENU, fp);
    fclose(fp);
    return n;
}

void saveMenu(FoodItem *m, int n) {
    FILE *fp = fopen(MENU_FILE, "wb");
    if (!fp) { printf("Cannot save menu file\n"); return; }
    fwrite(m, sizeof(FoodItem), n, fp);
    fclose(fp);
}

void displayMenu(FoodItem *m, int n, char filter) {
    register int i;
    int shown = 0;
    printf("\n------ %s : MENU ------\n", restaurantName);
    printf("ID  T  %-26s %7s  Stock\n", "Item", "Price");
    for (i = 0; i < n; i++) {
        if (filter != 'A' && m[i].type != filter) continue;
        printf("%-3d %c  %-26s %7.2f  ", m[i].id, m[i].type, m[i].name, m[i].price);
        if (m[i].stock == 0) printf("SOLD OUT\n");
        else if (m[i].stock < 5) printf("%d [LOW]\n", m[i].stock);
        else printf("%d\n", m[i].stock);
        shown++;
    }
    printf("(V = Veg, N = Non-Veg) | %d items\n", shown);
}

void addFoodItem(FoodItem *m, int *n) {
    FoodItem *p;
    if (*n >= MAXMENU) { printf("Menu is full\n"); return; }
    p = &m[*n];
    p->id = *n + 1;
    printf("Item name: ");  scanf(" %29[^\n]", p->name);
    printf("Price: ");      scanf("%f", &p->price);
    printf("Stock: ");      scanf("%d", &p->stock);
    printf("Type (V/N): "); scanf(" %c", &p->type);
    if (p->type != 'N') p->type = 'V';
    (*n)++;
    saveMenu(m, *n);
    printf("Added '%s' with ID %d\n", p->name, p->id);
}

void updateStock(FoodItem *m, int n) {
    int id, s;
    printf("Item ID: "); scanf("%d", &id);
    if (id < 1 || id > n) { printf("Invalid ID\n"); return; }
    printf("%s - current stock %d. New stock: ", m[id-1].name, m[id-1].stock);
    scanf("%d", &s);
    if (s < 0) { printf("Invalid stock\n"); return; }
    m[id-1].stock = s;
    saveMenu(m, n);
    printf("Stock updated\n");
}
/* order.c - Module 2: Order handling */
#include "restaurant.h"

static int orderCount = 0;      /* static: running order number */
static int counterLoaded = 0;

static void loadCounter(void) {
    FILE *fp = fopen(ORDER_FILE, "rb");
    if (fp) {
        fseek(fp, 0, SEEK_END);
        orderCount = (int)(ftell(fp) / sizeof(Order));
        fclose(fp);
    }
    counterLoaded = 1;
}

int nextOrderNo(void) {
    if (!counterLoaded) loadCounter();
    return ++orderCount;
}

int placeOrder(FoodItem *m, int n, Order *o, int id, int q) {
    int k;
    if (id < 1 || id > n || q < 1) { printf("Invalid item or quantity\n"); return 0; }
    if (m[id-1].stock < q) { printf("Only %d left for %s\n", m[id-1].stock, m[id-1].name); return 0; }
    for (k = 0; k < o->count; k++)
        if (o->itemId[k] == id) { o->qty[k] += q; break; }
    if (k == o->count) {
        if (o->count >= MAXI) { printf("Order is full\n"); return 0; }
        o->itemId[k] = id; o->qty[k] = q; o->count++;
    }
    m[id-1].stock -= q;
    printf("Added %d x %s\n", q, m[id-1].name);
    return 1;
}

int cancelItem(FoodItem *m, int n, Order *o, int id) {
    int k, j;
    (void)n;
    for (k = 0; k < o->count; k++) {
        if (o->itemId[k] == id) {
            m[id-1].stock += o->qty[k];
            for (j = k; j < o->count - 1; j++) { o->itemId[j] = o->itemId[j+1]; o->qty[j] = o->qty[j+1]; }
            o->count--;
            printf("Removed %s from order\n", m[id-1].name);
            return 1;
        }
    }
    printf("That item is not in this order\n");
    return 0;
}

void takeOrder(FoodItem *m, int n, Order *o, Customer *c) {
    int id = 0, q = 0;
    o->count = 0;
    printf("Customer name: "); scanf("%29s", c->name);
    printf("Phone: ");         scanf("%14s", c->phone);
    while (1) {
        printf("Item ID (0 = done, -1 = remove item): ");
        if (scanf("%d", &id) != 1 || id == 0) break;
        if (id == -1) {
            printf("Remove which item ID: ");
            if (scanf("%d", &id) == 1) cancelItem(m, n, o, id);
            continue;
        }
        printf("Quantity: ");
        if (scanf("%d", &q) != 1) break;
        placeOrder(m, n, o, id, q);
    }
}

void saveOrder(Order *o) {
    FILE *fp = fopen(ORDER_FILE, "ab");
    if (!fp) { printf("Cannot save order\n"); return; }
    fwrite(o, sizeof(Order), 1, fp);
    fclose(fp);
}
/* report.c - Module 4: Reports and settings */
#include "restaurant.h"

void generateSalesReport(void) {
    FILE *fp = fopen(BILL_FILE, "r");
    char line[200], name[30], mode[8];
    int no, cnt = 0;
    float s, d, g, t, sumS = 0, sumD = 0, sumG = 0, sumT = 0, modeTot[3] = {0, 0, 0};

    printf("\n========== DAILY SALES REPORT ==========\n");
    if (!fp) { printf("No sales yet\n"); return; }
    while (fgets(line, sizeof line, fp)) {
        if (sscanf(line, "%d|%29[^|]|%7[^|]|%f|%f|%f|%f", &no, name, mode, &s, &d, &g, &t) != 7) continue;
        printf("Order #%-3d %-10s %-5s Rs %9.2f\n", no, name, mode, t);
        sumS += s; sumD += d; sumG += g; sumT += t; cnt++;
        if (strcmp(mode, "CASH") == 0) modeTot[0] += t;
        else if (strcmp(mode, "CARD") == 0) modeTot[1] += t;
        else modeTot[2] += t;
    }
    fclose(fp);
    printf("----------------------------------------\n");
    printf("Total orders   : %d\n", cnt);
    printf("Gross sales    : Rs %.2f\n", sumS);
    printf("Discounts given: Rs %.2f\n", sumD);
    printf("GST collected  : Rs %.2f\n", sumG);
    printf("NET SALES      : Rs %.2f\n", sumT);
    printf("By mode -> Cash: %.2f | Card: %.2f | UPI: %.2f\n", modeTot[0], modeTot[1], modeTot[2]);
}

void showTopSellers(FoodItem *m, int n) {
    FILE *fp = fopen(ORDER_FILE, "rb");
    Order o;
    int sold[MAXMENU + 1] = {0};
    int i, k, best, rank;

    printf("\n========== TOP SELLERS ==========\n");
    if (!fp) { printf("No orders yet\n"); return; }
    while (fread(&o, sizeof(Order), 1, fp) == 1)
        for (k = 0; k < o.count; k++) sold[o.itemId[k]] += o.qty[k];
    fclose(fp);

    for (rank = 1; rank <= 5; rank++) {
        best = 0;
        for (i = 1; i <= n; i++) if (sold[i] > sold[best]) best = i;
        if (best == 0 || sold[best] == 0) break;
        printf("%d. %-24s %d sold\n", rank, m[best-1].name, sold[best]);
        sold[best] = 0;
    }
}

void showLowStock(FoodItem *m, int n) {
    int i, found = 0;
    printf("\n--- LOW STOCK ALERT (below 5) ---\n");
    for (i = 0; i < n; i++)
        if (m[i].stock < 5) { printf("%-24s only %d left\n", m[i].name, m[i].stock); found = 1; }
    if (!found) printf("All items sufficiently stocked\n");
}

void changeSettings(void) {
    float g;
    printf("\nRestaurant: %s\nCurrent GST: %.1f%%\n", restaurantName, gstRate);
    printf("New GST %% (0 = keep current): ");
    if (scanf("%f", &g) == 1 && g > 0 && g < 100) { gstRate = g; printf("GST set to %.1f%%\n", gstRate); }
}
