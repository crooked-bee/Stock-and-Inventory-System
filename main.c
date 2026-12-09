/*
 * Stock and Inventory Management System
 * -----------------------------------------------------------
 * Language : C (C11)
 * Storage  : Text files (products, suppliers, sales, admin)
 * Compile  : gcc main.c -o inventory
 *
 * Modules  : Login, Product, Stock, Supplier, Sales,
 *            Inventory (alerts) and Reports.
 *
 * Main ideas used: structures, dynamic memory (malloc/realloc/free),
 * file handling, safe input reading, modular functions.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#endif

/* ========================================================= */
/* 1. CONSTANTS AND STRUCTURES                               */
/* ========================================================= */

#define PRODUCT_FILE  "products.txt"
#define SUPPLIER_FILE "suppliers.txt"
#define SALES_FILE    "sales.txt"
#define ADMIN_FILE    "admin.txt"

#define NAME_LEN   50
#define CAT_LEN    30
#define PHONE_LEN  20
#define ADDR_LEN   100
#define DATE_LEN   20
#define INPUT_LEN  128
#define LINE_LEN   512

#define DEFAULT_REORDER 5
#define MAX_ID          999999
#define MAX_QTY         1000000
#define MAX_PRICE       10000000.0

typedef struct {
    int id;
    char name[NAME_LEN];
    char category[CAT_LEN];
    int quantity;
    double purchasePrice;
    double sellingPrice;
    int reorderLevel;
    int supplierID;          /* 0 = no supplier */
} Product;

typedef struct {
    int id;
    char name[NAME_LEN];
    char phone[PHONE_LEN];
    char address[ADDR_LEN];
} Supplier;

typedef struct {
    int salesID;
    int productID;
    char productName[NAME_LEN];
    int quantity;
    double totalAmount;
    char date[DATE_LEN];
} Sale;

/* Data lives in dynamic arrays that grow when needed */
static Product  *products  = NULL;
static Supplier *suppliers = NULL;
static Sale     *sales     = NULL;

static int productCount = 0,  productCap = 0;
static int supplierCount = 0, supplierCap = 0;
static int salesCount = 0,    salesCap = 0;

/* ========================================================= */
/* 2. MEMORY CLEANUP                                         */
/* ========================================================= */

static void freeAll(void)
{
    free(products);
    free(suppliers);
    free(sales);
    products = NULL;
    suppliers = NULL;
    sales = NULL;
}

/* Grows an array (doubling its size) when it is full.
 * Returns the (possibly new) pointer, or NULL if memory ran out. */
static void *growArray(void *array, int *capacity, int count, size_t size)
{
    if (count < *capacity)
        return array;

    int newCapacity = (*capacity == 0) ? 16 : *capacity * 2;
    void *temp = realloc(array, (size_t)newCapacity * size);
    if (temp == NULL) {
        printf("Error: out of memory.\n");
        return NULL;
    }
    *capacity = newCapacity;
    return temp;
}

/* ========================================================= */
/* 3. SAFE INPUT FUNCTIONS                                   */
/* ========================================================= */

static void trimNewline(char *text)
{
    text[strcspn(text, "\r\n")] = '\0';
}

static void trimSpaces(char *text)
{
    size_t len = strlen(text);
    size_t start = 0;

    while (len > 0 && isspace((unsigned char)text[len - 1]))
        text[--len] = '\0';
    while (text[start] && isspace((unsigned char)text[start]))
        start++;
    if (start > 0)
        memmove(text, text + start, strlen(text + start) + 1);
}

/* Reads one full line. Extra characters of a too-long line are discarded,
 * so they can never leak into the next question. */
static void readLine(const char *prompt, char *buffer, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, (int)size, stdin) == NULL) {
        printf("\nInput closed. Exiting safely.\n");
        exit(0);                      /* freeAll() runs through atexit() */
    }

    if (strchr(buffer, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* discard the rest of the long line */
        }
    }
    trimNewline(buffer);
    trimSpaces(buffer);
}

static void pressEnter(void)
{
    char buffer[INPUT_LEN];
    readLine("\nPress Enter to continue...", buffer, sizeof(buffer));
}

/* Reads text. Rejects empty text (unless allowBlank), too-long text,
 * and the '|' character, which is used as the file separator.
 * Returns 1 if a value was stored, 0 if the user left it blank. */
static int readText(const char *prompt, char *out, size_t size, int allowBlank)
{
    char buffer[INPUT_LEN];

    while (1) {
        readLine(prompt, buffer, sizeof(buffer));

        if (buffer[0] == '\0') {
            if (allowBlank)
                return 0;
            printf("  Error: this field cannot be empty.\n");
            continue;
        }
        if (strchr(buffer, '|') != NULL) {
            printf("  Error: the '|' character is not allowed.\n");
            continue;
        }
        if (strlen(buffer) >= size) {
            printf("  Error: maximum %d characters allowed.\n", (int)size - 1);
            continue;
        }
        strcpy(out, buffer);
        return 1;
    }
}

static int readPhone(const char *prompt, char *out, size_t size, int allowBlank)
{
    char buffer[INPUT_LEN];

    while (1) {
        readLine(prompt, buffer, sizeof(buffer));

        if (buffer[0] == '\0') {
            if (allowBlank)
                return 0;
            printf("  Error: this field cannot be empty.\n");
            continue;
        }

        int valid = (strlen(buffer) >= 6 && strlen(buffer) < size);
        for (size_t i = 0; valid && buffer[i]; i++)
            if (!isdigit((unsigned char)buffer[i]) && buffer[i] != '+' && buffer[i] != '-')
                valid = 0;

        if (!valid) {
            printf("  Error: enter a valid phone number (6-%d digits, only 0-9 + -).\n", (int)size - 1);
            continue;
        }
        strcpy(out, buffer);
        return 1;
    }
}

/* Reads a whole number in [min, max].
 * Returns 1 if a value was stored, 0 if blank was allowed and entered. */
static int readInt(const char *prompt, int min, int max, int allowBlank, int *out)
{
    char buffer[INPUT_LEN];
    char *end;
    long value;

    while (1) {
        readLine(prompt, buffer, sizeof(buffer));
        if (buffer[0] == '\0' && allowBlank)
            return 0;

        value = strtol(buffer, &end, 10);
        if (buffer[0] == '\0' || *end != '\0') {
            printf("  Error: please enter a whole number.\n");
            continue;
        }
        if (value < min || value > max) {
            printf("  Error: value must be between %d and %d.\n", min, max);
            continue;
        }
        *out = (int)value;
        return 1;
    }
}

static int readDouble(const char *prompt, double min, double max, int allowBlank, double *out)
{
    char buffer[INPUT_LEN];
    char *end;
    double value;

    while (1) {
        readLine(prompt, buffer, sizeof(buffer));
        if (buffer[0] == '\0' && allowBlank)
            return 0;

        value = strtod(buffer, &end);
        if (buffer[0] == '\0' || *end != '\0' || !isfinite(value)) {
            printf("  Error: please enter a valid number.\n");
            continue;
        }
        if (value < min || value > max) {
            printf("  Error: value must be between %.2f and %.2f.\n", min, max);
            continue;
        }
        *out = value;
        return 1;
    }
}

static int readYesNo(const char *prompt)
{
    char buffer[INPUT_LEN];
    readLine(prompt, buffer, sizeof(buffer));
    return (buffer[0] == 'y' || buffer[0] == 'Y');
}

static int readChoice(int min, int max)
{
    int choice;
    readInt("Enter your choice: ", min, max, 0, &choice);
    return choice;
}

/* ========================================================= */
/* 4. SEARCH AND DISPLAY HELPERS                             */
/* ========================================================= */

static int findProductIndex(int id)
{
    for (int i = 0; i < productCount; i++)
        if (products[i].id == id)
            return i;
    return -1;
}

static int findSupplierIndex(int id)
{
    for (int i = 0; i < supplierCount; i++)
        if (suppliers[i].id == id)
            return i;
    return -1;
}

static const char *supplierNameById(int id)
{
    int index = (id == 0) ? -1 : findSupplierIndex(id);
    return (index == -1) ? "(none)" : suppliers[index].name;
}

static void toLowerCopy(const char *src, char *dest)
{
    while (*src)
        *dest++ = (char)tolower((unsigned char)*src++);
    *dest = '\0';
}

/* Case-insensitive "contains" check, used for partial-name search */
static int containsIgnoreCase(const char *text, const char *keyword)
{
    char lowerText[INPUT_LEN], lowerKey[INPUT_LEN];
    toLowerCopy(text, lowerText);
    toLowerCopy(keyword, lowerKey);
    return strstr(lowerText, lowerKey) != NULL;
}

static void printProductHeader(void)
{
    printf("\n%-6s %-22s %-12s %6s %10s %10s %7s %-16s\n",
           "ID", "Name", "Category", "Qty", "Buy", "Sell", "Reorder", "Supplier");
    printf("---------------------------------------------------------------------------------------------\n");
}

static void printProductRow(const Product *p)
{
    printf("%-6d %-22.22s %-12.12s %6d %10.2f %10.2f %7d %-16.16s\n",
           p->id, p->name, p->category, p->quantity,
           p->purchasePrice, p->sellingPrice, p->reorderLevel,
           supplierNameById(p->supplierID));
}

static void printSupplierHeader(void)
{
    printf("\n%-6s %-22s %-16s %-30s\n", "ID", "Name", "Phone", "Address");
    printf("-----------------------------------------------------------------------------\n");
}

static void printSupplierRow(const Supplier *s)
{
    printf("%-6d %-22.22s %-16s %-30.30s\n", s->id, s->name, s->phone, s->address);
}

static void showSupplierListShort(void)
{
    if (supplierCount == 0) {
        printf("  (No suppliers yet. Use Supplier Management to add one.)\n");
        return;
    }
    printf("  Available suppliers:\n");
    for (int i = 0; i < supplierCount; i++)
        printf("   %d - %s\n", suppliers[i].id, suppliers[i].name);
}

/* Asks for a supplier ID. 0 means "no supplier".
 * Repeats until the ID exists. Returns 1 if set, 0 if left blank. */
static int readSupplierID(const char *prompt, int allowBlank, int *out)
{
    int id;

    showSupplierListShort();
    while (1) {
        if (!readInt(prompt, 0, MAX_ID, allowBlank, &id))
            return 0;
        if (id == 0 || findSupplierIndex(id) != -1) {
            *out = id;
            return 1;
        }
        printf("  Error: supplier ID %d does not exist.\n", id);
    }
}

static void currentDate(char *out, size_t size)
{
    time_t now = time(NULL);
    struct tm *info = localtime(&now);

    if (info == NULL || strftime(out, size, "%Y-%m-%d %H:%M", info) == 0)
        strcpy(out, "unknown");
}

/* ========================================================= */
/* 5. FILE HANDLING                                          */
/* ========================================================= */

static void saveProducts(void)
{
    FILE *file = fopen(PRODUCT_FILE, "w");
    if (file == NULL) {
        printf("Error: could not save %s.\n", PRODUCT_FILE);
        return;
    }
    for (int i = 0; i < productCount; i++)
        fprintf(file, "%d|%s|%s|%d|%.2f|%.2f|%d|%d\n",
                products[i].id, products[i].name, products[i].category,
                products[i].quantity, products[i].purchasePrice,
                products[i].sellingPrice, products[i].reorderLevel,
                products[i].supplierID);
    fclose(file);
}

static void saveSuppliers(void)
{
    FILE *file = fopen(SUPPLIER_FILE, "w");
    if (file == NULL) {
        printf("Error: could not save %s.\n", SUPPLIER_FILE);
        return;
    }
    for (int i = 0; i < supplierCount; i++)
        fprintf(file, "%d|%s|%s|%s\n", suppliers[i].id, suppliers[i].name,
                suppliers[i].phone, suppliers[i].address);
    fclose(file);
}

static void saveSales(void)
{
    FILE *file = fopen(SALES_FILE, "w");
    if (file == NULL) {
        printf("Error: could not save %s.\n", SALES_FILE);
        return;
    }
    for (int i = 0; i < salesCount; i++)
        fprintf(file, "%d|%d|%s|%d|%.2f|%s\n", sales[i].salesID, sales[i].productID,
                sales[i].productName, sales[i].quantity, sales[i].totalAmount,
                sales[i].date);
    fclose(file);
}

static void loadSuppliers(void)
{
    FILE *file = fopen(SUPPLIER_FILE, "r");
    char line[LINE_LEN];
    int lineNo = 0;

    if (file == NULL) {
        printf("%s not found. Starting with no suppliers.\n", SUPPLIER_FILE);
        return;
    }

    while (fgets(line, sizeof(line), file)) {
        Supplier s;
        lineNo++;
        trimNewline(line);
        if (line[0] == '\0')
            continue;

        if (sscanf(line, "%d|%49[^|]|%19[^|]|%99[^\n]", &s.id, s.name, s.phone, s.address) != 4
            || s.id <= 0 || findSupplierIndex(s.id) != -1) {
            printf("Warning: skipped invalid line %d in %s\n", lineNo, SUPPLIER_FILE);
            continue;
        }
        Supplier *temp = growArray(suppliers, &supplierCap, supplierCount, sizeof(Supplier));
        if (temp == NULL)
            break;
        suppliers = temp;
        suppliers[supplierCount++] = s;
    }
    fclose(file);
}

static void loadProducts(void)
{
    FILE *file = fopen(PRODUCT_FILE, "r");
    char line[LINE_LEN];
    int lineNo = 0;

    if (file == NULL) {
        printf("%s not found. Starting with no products.\n", PRODUCT_FILE);
        return;
    }

    while (fgets(line, sizeof(line), file)) {
        Product p;
        char oldSupplier[NAME_LEN];
        lineNo++;
        trimNewline(line);
        if (line[0] == '\0')
            continue;

        int ok = 0;
        if (sscanf(line, "%d|%49[^|]|%29[^|]|%d|%lf|%lf|%d|%d", &p.id, p.name, p.category,
                   &p.quantity, &p.purchasePrice, &p.sellingPrice,
                   &p.reorderLevel, &p.supplierID) == 8) {
            ok = 1;
        } else if (sscanf(line, "%d|%49[^|]|%29[^|]|%d|%lf|%lf|%49[^\n]", &p.id, p.name,
                          p.category, &p.quantity, &p.purchasePrice, &p.sellingPrice,
                          oldSupplier) == 7) {
            /* Older file format: supplier stored by name. Convert it. */
            p.reorderLevel = DEFAULT_REORDER;
            p.supplierID = 0;
            for (int i = 0; i < supplierCount; i++)
                if (strcmp(suppliers[i].name, oldSupplier) == 0)
                    p.supplierID = suppliers[i].id;
            ok = 1;
        }

        if (!ok || p.id <= 0 || p.quantity < 0 || p.purchasePrice < 0 || p.sellingPrice < 0
            || p.reorderLevel < 0 || findProductIndex(p.id) != -1) {
            printf("Warning: skipped invalid line %d in %s\n", lineNo, PRODUCT_FILE);
            continue;
        }
        if (p.supplierID != 0 && findSupplierIndex(p.supplierID) == -1)
            p.supplierID = 0;

        Product *temp = growArray(products, &productCap, productCount, sizeof(Product));
        if (temp == NULL)
            break;
        products = temp;
        products[productCount++] = p;
    }
    fclose(file);
}

static void loadSales(void)
{
    FILE *file = fopen(SALES_FILE, "r");
    char line[LINE_LEN];
    int lineNo = 0;

    if (file == NULL)
        return;

    while (fgets(line, sizeof(line), file)) {
        Sale s;
        lineNo++;
        trimNewline(line);
        if (line[0] == '\0')
            continue;

        strcpy(s.date, "N/A");
        int fields = sscanf(line, "%d|%d|%49[^|]|%d|%lf|%19[^\n]", &s.salesID, &s.productID,
                            s.productName, &s.quantity, &s.totalAmount, s.date);
        if (fields < 5 || s.quantity <= 0 || s.totalAmount < 0) {
            printf("Warning: skipped invalid line %d in %s\n", lineNo, SALES_FILE);
            continue;
        }
        Sale *temp = growArray(sales, &salesCap, salesCount, sizeof(Sale));
        if (temp == NULL)
            break;
        sales = temp;
        sales[salesCount++] = s;
    }
    fclose(file);
}

/* ========================================================= */
/* 6. ADMIN LOGIN                                            */
/* ========================================================= */

/* Simple hash so the password is not stored as readable text.
 * (Basic protection for a learning project, not real security.) */
static unsigned long long hashPassword(const char *text)
{
    unsigned long long hash = 5381;
    while (*text)
        hash = hash * 33 + (unsigned char)*text++;
    return hash;
}

static void readPassword(const char *prompt, char *buffer, size_t size)
{
#ifdef _WIN32
    size_t i = 0;
    int ch;

    printf("%s", prompt);
    fflush(stdout);
    while ((ch = _getch()) != '\r' && ch != '\n') {
        if (ch == 8) {                         /* backspace */
            if (i > 0) {
                i--;
                printf("\b \b");
            }
        } else if (ch >= 32 && i < size - 1) {
            buffer[i++] = (char)ch;
            putchar('*');
        }
    }
    buffer[i] = '\0';
    printf("\n");
#else
    readLine(prompt, buffer, size);
#endif
}

static void writeAdmin(const char *username, const char *password)
{
    FILE *file = fopen(ADMIN_FILE, "w");
    if (file == NULL) {
        printf("Error: could not save %s.\n", ADMIN_FILE);
        return;
    }
    fprintf(file, "%s #%llu\n", username, hashPassword(password));
    fclose(file);
}

/* Loads the saved account. Returns 1 on success. */
static int loadAdmin(char *username, char *stored, size_t size)
{
    FILE *file = fopen(ADMIN_FILE, "r");

    if (file == NULL) {
        printf("%s not found. Creating default account: admin / 1234\n", ADMIN_FILE);
        printf("Please change the password from the main menu.\n");
        writeAdmin("admin", "1234");
        file = fopen(ADMIN_FILE, "r");
        if (file == NULL)
            return 0;
    }
    char format[32];
    snprintf(format, sizeof(format), "%%%ds %%%ds", NAME_LEN - 1, (int)size - 1);
    int ok = (fscanf(file, format, username, stored) == 2);
    fclose(file);

    if (!ok)
        printf("Admin file is empty or incorrect.\n");
    return ok;
}

static int passwordMatches(const char *stored, const char *entered)
{
    if (stored[0] == '#')
        return strtoull(stored + 1, NULL, 10) == hashPassword(entered);
    return strcmp(stored, entered) == 0;       /* older plain-text file */
}

static int adminLogin(void)
{
    char savedUser[NAME_LEN], stored[64];
    char enteredUser[INPUT_LEN], enteredPass[INPUT_LEN];

    if (!loadAdmin(savedUser, stored, sizeof(stored)))
        return 0;

    for (int attempt = 1; attempt <= 3; attempt++) {
        printf("\nAdmin Login (Attempt %d of 3)\n", attempt);
        readLine("Username: ", enteredUser, sizeof(enteredUser));
        readPassword("Password: ", enteredPass, sizeof(enteredPass));

        if (strcmp(enteredUser, savedUser) == 0 && passwordMatches(stored, enteredPass)) {
            printf("\nLogin successful!\n");
            if (stored[0] != '#')              /* upgrade old plain-text file */
                writeAdmin(savedUser, enteredPass);
            return 1;
        }
        printf("\nIncorrect username or password.\n");
    }
    return 0;
}

static void changePassword(void)
{
    char savedUser[NAME_LEN], stored[64];
    char oldPass[INPUT_LEN], newPass[INPUT_LEN], confirm[INPUT_LEN];

    printf("\n--- Change Password ---\n");
    if (!loadAdmin(savedUser, stored, sizeof(stored)))
        return;

    readPassword("Current password: ", oldPass, sizeof(oldPass));
    if (!passwordMatches(stored, oldPass)) {
        printf("Incorrect current password.\n");
        return;
    }

    readPassword("New password (min 4 characters, no spaces): ", newPass, sizeof(newPass));
    if (strlen(newPass) < 4 || strlen(newPass) > 40 || strchr(newPass, ' ') != NULL) {
        printf("Invalid password. Use 4-40 characters without spaces.\n");
        return;
    }
    readPassword("Confirm new password: ", confirm, sizeof(confirm));
    if (strcmp(newPass, confirm) != 0) {
        printf("Passwords do not match.\n");
        return;
    }

    writeAdmin(savedUser, newPass);
    printf("Password changed successfully.\n");
}

/* ========================================================= */
/* 7. PRODUCT MANAGEMENT                                     */
/* ========================================================= */

static void addProduct(void)
{
    Product p;

    printf("\n--- Add Product ---\n");
    readInt("Product ID: ", 1, MAX_ID, 0, &p.id);
    if (findProductIndex(p.id) != -1) {
        printf("This product ID already exists.\n");
        return;
    }

    readText("Product name: ", p.name, NAME_LEN, 0);
    readText("Category: ", p.category, CAT_LEN, 0);
    readInt("Quantity: ", 0, MAX_QTY, 0, &p.quantity);
    readDouble("Purchase price: ", 0.0, MAX_PRICE, 0, &p.purchasePrice);
    readDouble("Selling price: ", 0.0, MAX_PRICE, 0, &p.sellingPrice);
    if (p.sellingPrice < p.purchasePrice)
        printf("  Note: selling price is lower than purchase price (loss per item).\n");

    p.reorderLevel = DEFAULT_REORDER;
    readInt("Reorder level (Enter = 5): ", 0, MAX_QTY, 1, &p.reorderLevel);
    readSupplierID("Supplier ID (0 = none): ", 0, &p.supplierID);

    Product *temp = growArray(products, &productCap, productCount, sizeof(Product));
    if (temp == NULL)
        return;
    products = temp;
    products[productCount++] = p;

    saveProducts();
    printf("\nProduct added successfully.\n");
}

static void displayProducts(void)
{
    if (productCount == 0) {
        printf("\nNo products are available.\n");
        return;
    }
    printf("\n---------------- PRODUCT LIST ----------------");
    printProductHeader();
    for (int i = 0; i < productCount; i++)
        printProductRow(&products[i]);
    printf("\nTotal products: %d\n", productCount);
}

static void searchProductByID(void)
{
    int id;

    readInt("\nEnter Product ID to search: ", 1, MAX_ID, 0, &id);
    int index = findProductIndex(id);
    if (index == -1) {
        printf("Product not found.\n");
        return;
    }
    printProductHeader();
    printProductRow(&products[index]);
}

static void searchProductByName(void)
{
    char keyword[NAME_LEN];
    int found = 0;

    readText("\nEnter product name (or part of it): ", keyword, NAME_LEN, 0);
    for (int i = 0; i < productCount; i++) {
        if (containsIgnoreCase(products[i].name, keyword)) {
            if (!found)
                printProductHeader();
            printProductRow(&products[i]);
            found = 1;
        }
    }
    if (!found)
        printf("Product not found.\n");
}

static void updateProduct(void)
{
    int id;

    readInt("\nEnter Product ID to update: ", 1, MAX_ID, 0, &id);
    int index = findProductIndex(id);
    if (index == -1) {
        printf("Product not found.\n");
        return;
    }

    Product *p = &products[index];
    printProductHeader();
    printProductRow(p);
    printf("(Press Enter to keep the current value. Use Stock Management to change quantity.)\n");

    readText("New name: ", p->name, NAME_LEN, 1);
    readText("New category: ", p->category, CAT_LEN, 1);
    readDouble("New purchase price: ", 0.0, MAX_PRICE, 1, &p->purchasePrice);
    readDouble("New selling price: ", 0.0, MAX_PRICE, 1, &p->sellingPrice);
    readInt("New reorder level: ", 0, MAX_QTY, 1, &p->reorderLevel);
    readSupplierID("New supplier ID (0 = none): ", 1, &p->supplierID);

    saveProducts();
    printf("Product updated successfully.\n");
}

static void deleteProduct(void)
{
    int id;

    readInt("\nEnter Product ID to delete: ", 1, MAX_ID, 0, &id);
    int index = findProductIndex(id);
    if (index == -1) {
        printf("Product not found.\n");
        return;
    }

    printProductHeader();
    printProductRow(&products[index]);
    if (!readYesNo("Are you sure you want to delete this product? (y/n): ")) {
        printf("Delete cancelled.\n");
        return;
    }

    memmove(&products[index], &products[index + 1],
            (size_t)(productCount - index - 1) * sizeof(Product));
    productCount--;

    saveProducts();
    printf("Product deleted successfully.\n");
}

static void productMenu(void)
{
    int choice;

    do {
        printf("\n========== PRODUCT MANAGEMENT ==========\n");
        printf("1. Add Product\n");
        printf("2. Display All Products\n");
        printf("3. Search Product by ID\n");
        printf("4. Search Product by Name\n");
        printf("5. Update Product\n");
        printf("6. Delete Product\n");
        printf("7. Back to Main Menu\n");
        choice = readChoice(1, 7);

        switch (choice) {
        case 1: addProduct(); break;
        case 2: displayProducts(); break;
        case 3: searchProductByID(); break;
        case 4: searchProductByName(); break;
        case 5: updateProduct(); break;
        case 6: deleteProduct(); break;
        default: break;
        }
    } while (choice != 7);
}

/* ========================================================= */
/* 8. STOCK MANAGEMENT                                       */
/* ========================================================= */

static void warnIfLow(const Product *p)
{
    if (p->quantity == 0)
        printf("WARNING: %s is now OUT OF STOCK!\n", p->name);
    else if (p->quantity <= p->reorderLevel)
        printf("WARNING: low stock! %s has %d left (reorder level %d).\n",
               p->name, p->quantity, p->reorderLevel);
}

static void addStock(void)
{
    int id, amount;

    printf("\n--- Add Stock (Purchase) ---\n");
    readInt("Enter Product ID: ", 1, MAX_ID, 0, &id);
    int index = findProductIndex(id);
    if (index == -1) {
        printf("Product not found.\n");
        return;
    }

    printf("Product: %s | Current quantity: %d\n", products[index].name, products[index].quantity);
    readInt("Enter quantity to add: ", 1, MAX_QTY, 0, &amount);

    if ((long)products[index].quantity + amount > 100000000L) {
        printf("Error: quantity would exceed the allowed limit.\n");
        return;
    }

    products[index].quantity += amount;
    saveProducts();
    printf("Stock added successfully. New quantity: %d\n", products[index].quantity);
}

static void reduceStock(void)
{
    int id, amount;

    printf("\n--- Reduce Stock (Damage / Return / Manual) ---\n");
    readInt("Enter Product ID: ", 1, MAX_ID, 0, &id);
    int index = findProductIndex(id);
    if (index == -1) {
        printf("Product not found.\n");
        return;
    }

    printf("Product: %s | Available quantity: %d\n", products[index].name, products[index].quantity);
    readInt("Enter quantity to reduce: ", 1, MAX_QTY, 0, &amount);

    if (amount > products[index].quantity) {
        printf("Not enough stock available. Only %d in stock.\n", products[index].quantity);
        return;
    }

    products[index].quantity -= amount;
    saveProducts();
    printf("Stock reduced successfully. Remaining quantity: %d\n", products[index].quantity);
    warnIfLow(&products[index]);
}

static void checkStock(void)
{
    int id;

    readInt("\nEnter Product ID: ", 1, MAX_ID, 0, &id);
    int index = findProductIndex(id);
    if (index == -1) {
        printf("Product not found.\n");
        return;
    }

    const Product *p = &products[index];
    printf("\nProduct  : %s\n", p->name);
    printf("Quantity : %d\n", p->quantity);
    if (p->quantity == 0)
        printf("Status   : OUT OF STOCK\n");
    else if (p->quantity <= p->reorderLevel)
        printf("Status   : LOW STOCK (reorder level %d)\n", p->reorderLevel);
    else
        printf("Status   : In stock\n");
}

static void stockMenu(void)
{
    int choice;

    do {
        printf("\n========== STOCK MANAGEMENT ==========\n");
        printf("1. Add Stock (Purchase)\n");
        printf("2. Reduce Stock\n");
        printf("3. Check Stock\n");
        printf("4. Back to Main Menu\n");
        choice = readChoice(1, 4);

        switch (choice) {
        case 1: addStock(); break;
        case 2: reduceStock(); break;
        case 3: checkStock(); break;
        default: break;
        }
    } while (choice != 4);
}

/* ========================================================= */
/* 9. SUPPLIER MANAGEMENT                                    */
/* ========================================================= */

static void addSupplier(void)
{
    Supplier s;

    printf("\n--- Add Supplier ---\n");
    readInt("Supplier ID: ", 1, MAX_ID, 0, &s.id);
    if (findSupplierIndex(s.id) != -1) {
        printf("This supplier ID already exists.\n");
        return;
    }

    readText("Supplier name: ", s.name, NAME_LEN, 0);
    readPhone("Phone number: ", s.phone, PHONE_LEN, 0);
    readText("Address: ", s.address, ADDR_LEN, 0);

    Supplier *temp = growArray(suppliers, &supplierCap, supplierCount, sizeof(Supplier));
    if (temp == NULL)
        return;
    suppliers = temp;
    suppliers[supplierCount++] = s;

    saveSuppliers();
    printf("Supplier added successfully.\n");
}

static void displaySuppliers(void)
{
    if (supplierCount == 0) {
        printf("\nNo suppliers are available.\n");
        return;
    }
    printf("\n---------------- SUPPLIER LIST ----------------");
    printSupplierHeader();
    for (int i = 0; i < supplierCount; i++)
        printSupplierRow(&suppliers[i]);
}

static void searchSupplier(void)
{
    int choice, found = 0;

    printf("\n1. Search by ID\n2. Search by name\n");
    choice = readChoice(1, 2);

    if (choice == 1) {
        int id;
        readInt("Enter Supplier ID: ", 1, MAX_ID, 0, &id);
        int index = findSupplierIndex(id);
        if (index == -1) {
            printf("Supplier not found.\n");
            return;
        }
        printSupplierHeader();
        printSupplierRow(&suppliers[index]);
    } else {
        char keyword[NAME_LEN];
        readText("Enter supplier name (or part of it): ", keyword, NAME_LEN, 0);
        for (int i = 0; i < supplierCount; i++) {
            if (containsIgnoreCase(suppliers[i].name, keyword)) {
                if (!found)
                    printSupplierHeader();
                printSupplierRow(&suppliers[i]);
                found = 1;
            }
        }
        if (!found)
            printf("Supplier not found.\n");
    }
}

static void updateSupplier(void)
{
    int id;

    readInt("\nEnter Supplier ID to update: ", 1, MAX_ID, 0, &id);
    int index = findSupplierIndex(id);
    if (index == -1) {
        printf("Supplier not found.\n");
        return;
    }

    printSupplierHeader();
    printSupplierRow(&suppliers[index]);
    printf("(Press Enter to keep the current value.)\n");

    readText("New name: ", suppliers[index].name, NAME_LEN, 1);
    readPhone("New phone: ", suppliers[index].phone, PHONE_LEN, 1);
    readText("New address: ", suppliers[index].address, ADDR_LEN, 1);

    saveSuppliers();
    printf("Supplier updated successfully.\n");
}

static void deleteSupplier(void)
{
    int id;

    readInt("\nEnter Supplier ID to delete: ", 1, MAX_ID, 0, &id);
    int index = findSupplierIndex(id);
    if (index == -1) {
        printf("Supplier not found.\n");
        return;
    }

    int used = 0;
    for (int i = 0; i < productCount; i++)
        if (products[i].supplierID == id)
            used++;
    if (used > 0) {
        printf("Cannot delete: %d product(s) still use this supplier.\n", used);
        printf("Change or delete those products first.\n");
        return;
    }

    printSupplierHeader();
    printSupplierRow(&suppliers[index]);
    if (!readYesNo("Are you sure you want to delete this supplier? (y/n): ")) {
        printf("Delete cancelled.\n");
        return;
    }

    memmove(&suppliers[index], &suppliers[index + 1],
            (size_t)(supplierCount - index - 1) * sizeof(Supplier));
    supplierCount--;

    saveSuppliers();
    printf("Supplier deleted successfully.\n");
}

static void supplierMenu(void)
{
    int choice;

    do {
        printf("\n========== SUPPLIER MANAGEMENT ==========\n");
        printf("1. Add Supplier\n");
        printf("2. Display All Suppliers\n");
        printf("3. Search Supplier\n");
        printf("4. Update Supplier\n");
        printf("5. Delete Supplier\n");
        printf("6. Back to Main Menu\n");
        choice = readChoice(1, 6);

        switch (choice) {
        case 1: addSupplier(); break;
        case 2: displaySuppliers(); break;
        case 3: searchSupplier(); break;
        case 4: updateSupplier(); break;
        case 5: deleteSupplier(); break;
        default: break;
        }
    } while (choice != 6);
}

/* ========================================================= */
/* 10. SALES MANAGEMENT                                      */
/* ========================================================= */

static void sellProduct(void)
{
    int id, quantity;

    printf("\n--- Sell Product ---\n");
    readInt("Enter Product ID: ", 1, MAX_ID, 0, &id);
    int index = findProductIndex(id);
    if (index == -1) {
        printf("Product not found.\n");
        return;
    }

    Product *p = &products[index];
    printf("Product: %s | Available: %d | Selling price: %.2f\n",
           p->name, p->quantity, p->sellingPrice);

    if (p->quantity == 0) {
        printf("This product is out of stock. Sale cancelled.\n");
        return;
    }

    readInt("Enter quantity to sell: ", 1, MAX_QTY, 0, &quantity);
    if (quantity > p->quantity) {
        printf("Insufficient stock. Only %d available. Sale cancelled.\n", p->quantity);
        return;
    }

    Sale *temp = growArray(sales, &salesCap, salesCount, sizeof(Sale));
    if (temp == NULL)
        return;
    sales = temp;

    Sale *s = &sales[salesCount];
    s->salesID = 1;
    for (int i = 0; i < salesCount; i++)
        if (sales[i].salesID >= s->salesID)
            s->salesID = sales[i].salesID + 1;
    s->productID = p->id;
    strcpy(s->productName, p->name);
    s->quantity = quantity;
    s->totalAmount = quantity * p->sellingPrice;
    currentDate(s->date, sizeof(s->date));
    salesCount++;

    p->quantity -= quantity;
    saveProducts();
    saveSales();

    printf("\n========== SALES RECEIPT ==========\n");
    printf("Sales ID       : %d\n", s->salesID);
    printf("Date           : %s\n", s->date);
    printf("Product        : %s\n", s->productName);
    printf("Quantity       : %d\n", s->quantity);
    printf("Total Amount   : %.2f\n", s->totalAmount);
    printf("Remaining Stock: %d\n", p->quantity);
    printf("Sale completed successfully.\n");
    warnIfLow(p);
}

static void displaySales(void)
{
    if (salesCount == 0) {
        printf("\nNo sales records found.\n");
        return;
    }

    double total = 0.0;
    printf("\n---------------- SALES RECORDS ----------------\n");
    printf("%-6s %-8s %-22s %6s %12s %-16s\n", "SaleID", "ProdID", "Product", "Qty", "Amount", "Date");
    printf("---------------------------------------------------------------------------\n");
    for (int i = 0; i < salesCount; i++) {
        printf("%-6d %-8d %-22.22s %6d %12.2f %-16s\n", sales[i].salesID, sales[i].productID,
               sales[i].productName, sales[i].quantity, sales[i].totalAmount, sales[i].date);
        total += sales[i].totalAmount;
    }
    printf("---------------------------------------------------------------------------\n");
    printf("Total sales: %d | Total revenue: %.2f\n", salesCount, total);
}

static void salesMenu(void)
{
    int choice;

    do {
        printf("\n========== SALES MANAGEMENT ==========\n");
        printf("1. Sell Product\n");
        printf("2. Display Sales Records\n");
        printf("3. Back to Main Menu\n");
        choice = readChoice(1, 3);

        switch (choice) {
        case 1: sellProduct(); break;
        case 2: displaySales(); break;
        default: break;
        }
    } while (choice != 3);
}

/* ========================================================= */
/* 11. INVENTORY MANAGEMENT (ALERTS)                         */
/* ========================================================= */

static void lowStockReport(void)
{
    int found = 0;

    printf("\n========== LOW STOCK REPORT ==========");
    for (int i = 0; i < productCount; i++) {
        if (products[i].quantity > 0 && products[i].quantity <= products[i].reorderLevel) {
            if (!found)
                printProductHeader();
            printProductRow(&products[i]);
            found = 1;
        }
    }
    if (!found)
        printf("\nNo low-stock products found.\n");
    else
        printf("\nLow stock = quantity between 1 and the product's reorder level.\n");
}

static void outOfStockReport(void)
{
    int found = 0;

    printf("\n========== OUT OF STOCK REPORT ==========");
    for (int i = 0; i < productCount; i++) {
        if (products[i].quantity == 0) {
            if (!found)
                printProductHeader();
            printProductRow(&products[i]);
            found = 1;
        }
    }
    if (!found)
        printf("\nNo out-of-stock products found.\n");
}

static void availableProductsReport(void)
{
    int found = 0;

    printf("\n========== AVAILABLE PRODUCTS ==========");
    for (int i = 0; i < productCount; i++) {
        if (products[i].quantity > 0) {
            if (!found)
                printProductHeader();
            printProductRow(&products[i]);
            found = 1;
        }
    }
    if (!found)
        printf("\nNo products are currently available.\n");
}

static void inventoryMenu(void)
{
    int choice;

    do {
        printf("\n========== INVENTORY MANAGEMENT ==========\n");
        printf("1. Low Stock Report\n");
        printf("2. Out of Stock Report\n");
        printf("3. Available Products\n");
        printf("4. Back to Main Menu\n");
        choice = readChoice(1, 4);

        switch (choice) {
        case 1: lowStockReport(); break;
        case 2: outOfStockReport(); break;
        case 3: availableProductsReport(); break;
        default: break;
        }
    } while (choice != 4);
}

/* ========================================================= */
/* 12. REPORTS                                               */
/* ========================================================= */

static void totalStockReport(void)
{
    long total = 0;
    for (int i = 0; i < productCount; i++)
        total += products[i].quantity;
    printf("\nTotal products (items)   : %d\n", productCount);
    printf("Total stock quantity     : %ld\n", total);
}

static void inventoryValueReport(void)
{
    double cost = 0.0, retail = 0.0;

    for (int i = 0; i < productCount; i++) {
        cost += products[i].quantity * products[i].purchasePrice;
        retail += products[i].quantity * products[i].sellingPrice;
    }
    printf("\nInventory value (purchase price): %.2f\n", cost);
    printf("Inventory value (selling price) : %.2f\n", retail);
    printf("Expected profit if all is sold  : %.2f\n", retail - cost);
}

static void salesRevenueReport(void)
{
    double revenue = 0.0;
    long items = 0;

    for (int i = 0; i < salesCount; i++) {
        revenue += sales[i].totalAmount;
        items += sales[i].quantity;
    }
    printf("\nNumber of sales : %d\n", salesCount);
    printf("Items sold      : %ld\n", items);
    printf("Total revenue   : %.2f\n", revenue);
}

static void fullSummary(void)
{
    int low = 0, out = 0;

    for (int i = 0; i < productCount; i++) {
        if (products[i].quantity == 0)
            out++;
        else if (products[i].quantity <= products[i].reorderLevel)
            low++;
    }

    printf("\n========== FULL SUMMARY ==========");
    totalStockReport();
    printf("Suppliers                : %d\n", supplierCount);
    printf("Low-stock products       : %d\n", low);
    printf("Out-of-stock products    : %d\n", out);
    inventoryValueReport();
    salesRevenueReport();
}

static void reportMenu(void)
{
    int choice;

    do {
        printf("\n========== REPORTS ==========\n");
        printf("1. Total Products and Stock\n");
        printf("2. Inventory Value\n");
        printf("3. Sales Revenue\n");
        printf("4. Full Summary\n");
        printf("5. Back to Main Menu\n");
        choice = readChoice(1, 5);

        switch (choice) {
        case 1: totalStockReport(); break;
        case 2: inventoryValueReport(); break;
        case 3: salesRevenueReport(); break;
        case 4: fullSummary(); break;
        default: break;
        }
    } while (choice != 5);
}

/* ========================================================= */
/* 13. MAIN MENU AND MAIN FUNCTION                           */
/* ========================================================= */

static void mainMenu(void)
{
    int choice;

    do {
        printf("\n\n========== MAIN MENU ==========\n");
        printf("1. Product Management\n");
        printf("2. Stock Management\n");
        printf("3. Supplier Management\n");
        printf("4. Sales Management\n");
        printf("5. Inventory Management\n");
        printf("6. Reports\n");
        printf("7. Change Password\n");
        printf("8. Logout\n");
        choice = readChoice(1, 8);

        switch (choice) {
        case 1: productMenu(); break;
        case 2: stockMenu(); break;
        case 3: supplierMenu(); break;
        case 4: salesMenu(); break;
        case 5: inventoryMenu(); break;
        case 6: reportMenu(); break;
        case 7: changePassword(); break;
        case 8: printf("\nYou have successfully logged out.\n"); break;
        default: break;
        }
    } while (choice != 8);
}

int main(void)
{
    atexit(freeAll);

    loadSuppliers();      /* suppliers first, so products can link to them */
    loadProducts();
    loadSales();

    printf("\n========================================\n");
    printf("   STOCK AND INVENTORY MANAGEMENT SYSTEM\n");
    printf("========================================\n");
    printf("Loaded: %d product(s), %d supplier(s), %d sale(s)\n",
           productCount, supplierCount, salesCount);

    if (adminLogin())
        mainMenu();
    else
        printf("\nLogin failed. Program closed.\n");

    pressEnter();         /* keeps the window open when started by double-click */
    return 0;
}
