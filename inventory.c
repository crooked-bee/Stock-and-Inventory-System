/*
 * Stock and Inventory Management System
 * Language : C (C11)
 * Storage  : Plain text file (inventory.txt)
 * Compile  : gcc inventory.c -o inventory
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

#define FILE_NAME "inventory.txt"
#define NAME_LEN 50
#define CAT_LEN 30
#define INPUT_LEN 128

typedef struct {
    int id;
    char name[NAME_LEN];
    char category[CAT_LEN];
    int quantity;
    float price;
    int reorderLevel;
} Item;

/* The item list lives in dynamic memory and grows as needed */
static Item *items = NULL;
static int itemCount = 0;
static int itemCapacity = 0;

/* ------------------------------------------------------------------ */
/* Input helpers                                                       */
/* ------------------------------------------------------------------ */

static void trimNewline(char *text)
{
    text[strcspn(text, "\r\n")] = '\0';
}

/* Reads one line safely. Extra characters beyond the buffer are discarded. */
static void readLine(const char *prompt, char *buffer, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, (int)size, stdin) == NULL) {
        printf("\nInput closed. Exiting.\n");
        free(items);
        exit(0);
    }

    if (strchr(buffer, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* discard the rest of an overly long line */
        }
    }
    trimNewline(buffer);
}

/* Reads a non-empty text value */
static void readText(const char *prompt, char *out, size_t size)
{
    char buffer[INPUT_LEN];
    while (1) {
        readLine(prompt, buffer, sizeof(buffer));
        if (buffer[0] == '\0') {
            printf("  Error: this field cannot be empty.\n");
            continue;
        }
        if (strlen(buffer) >= size) {
            printf("  Error: maximum %d characters allowed.\n", (int)size - 1);
            continue;
        }
        strcpy(out, buffer);
        return;
    }
}

/*
 * Reads an integer between min and max.
 * If allowBlank is 1, pressing Enter keeps the old value and returns 0.
 * Returns 1 when a new value was stored in *out.
 */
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

static int readFloat(const char *prompt, float min, float max, int allowBlank, float *out)
{
    char buffer[INPUT_LEN];
    char *end;
    double value;

    while (1) {
        readLine(prompt, buffer, sizeof(buffer));
        if (buffer[0] == '\0' && allowBlank)
            return 0;

        value = strtod(buffer, &end);
        if (buffer[0] == '\0' || *end != '\0') {
            printf("  Error: please enter a valid number.\n");
            continue;
        }
        if (value < min || value > max) {
            printf("  Error: value must be between %.2f and %.2f.\n", min, max);
            continue;
        }
        *out = (float)value;
        return 1;
    }
}

/* ------------------------------------------------------------------ */
/* Memory and file handling                                            */
/* ------------------------------------------------------------------ */

static int ensureCapacity(void)
{
    if (itemCount < itemCapacity)
        return 1;

    int newCapacity = (itemCapacity == 0) ? 10 : itemCapacity * 2;
    Item *temp = realloc(items, (size_t)newCapacity * sizeof(Item));
    if (temp == NULL) {
        printf("Error: out of memory.\n");
        return 0;
    }
    items = temp;
    itemCapacity = newCapacity;
    return 1;
}

static void replaceChar(char *text, char from, char to)
{
    for (; *text; text++)
        if (*text == from)
            *text = to;
}

static void saveItems(void)
{
    FILE *fp = fopen(FILE_NAME, "w");
    if (fp == NULL) {
        printf("Error: could not open %s for writing.\n", FILE_NAME);
        return;
    }

    for (int i = 0; i < itemCount; i++) {
        char name[NAME_LEN], category[CAT_LEN];
        strcpy(name, items[i].name);
        strcpy(category, items[i].category);
        replaceChar(name, ' ', '_');
        replaceChar(category, ' ', '_');

        fprintf(fp, "%d %s %s %d %.2f %d\n", items[i].id, name, category,
                items[i].quantity, items[i].price, items[i].reorderLevel);
    }
    fclose(fp);
}

static void loadItems(void)
{
    FILE *fp = fopen(FILE_NAME, "r");
    if (fp == NULL)
        return; /* first run: no file yet */

    Item temp;
    while (fscanf(fp, "%d %49s %29s %d %f %d", &temp.id, temp.name, temp.category,
                  &temp.quantity, &temp.price, &temp.reorderLevel) == 6) {
        replaceChar(temp.name, '_', ' ');
        replaceChar(temp.category, '_', ' ');
        if (!ensureCapacity())
            break;
        items[itemCount++] = temp;
    }
    fclose(fp);
}

/* ------------------------------------------------------------------ */
/* Helper functions                                                    */
/* ------------------------------------------------------------------ */

static int findIndexById(int id)
{
    for (int i = 0; i < itemCount; i++)
        if (items[i].id == id)
            return i;
    return -1;
}

static void toLowerCopy(const char *src, char *dest)
{
    while (*src)
        *dest++ = (char)tolower((unsigned char)*src++);
    *dest = '\0';
}

static void printHeader(void)
{
    printf("\n%-6s %-22s %-14s %8s %10s %9s\n", "ID", "Name", "Category", "Qty", "Price", "Reorder");
    printf("---------------------------------------------------------------------\n");
}

static void printItem(const Item *it)
{
    printf("%-6d %-22s %-14s %8d %10.2f %9d\n", it->id, it->name, it->category,
           it->quantity, it->price, it->reorderLevel);
}

/* ------------------------------------------------------------------ */
/* Item module                                                         */
/* ------------------------------------------------------------------ */

static void addItem(void)
{
    Item it;

    printf("\n--- Add New Item ---\n");
    readInt("Item ID (1 - 999999): ", 1, 999999, 0, &it.id);
    if (findIndexById(it.id) != -1) {
        printf("Error: an item with ID %d already exists.\n", it.id);
        return;
    }

    readText("Name: ", it.name, NAME_LEN);
    readText("Category: ", it.category, CAT_LEN);
    readInt("Quantity: ", 0, 1000000, 0, &it.quantity);
    readFloat("Unit price: ", 0.0f, 10000000.0f, 0, &it.price);
    readInt("Reorder level (alert when stock is at or below): ", 0, 1000000, 0, &it.reorderLevel);

    if (!ensureCapacity())
        return;

    items[itemCount++] = it;
    saveItems();
    printf("Item added successfully.\n");
}

static void searchItem(void)
{
    int choice;
    int found = 0;

    printf("\n--- Search Item ---\n");
    printf("1. Search by ID\n2. Search by name\n");
    readInt("Choice: ", 1, 2, 0, &choice);

    if (choice == 1) {
        int id;
        readInt("Enter ID: ", 1, 999999, 0, &id);
        int index = findIndexById(id);
        if (index == -1) {
            printf("Item not found.\n");
            return;
        }
        printHeader();
        printItem(&items[index]);
    } else {
        char keyword[NAME_LEN], lowerKeyword[NAME_LEN], lowerName[NAME_LEN];
        readText("Enter name (or part of it): ", keyword, NAME_LEN);
        toLowerCopy(keyword, lowerKeyword);

        for (int i = 0; i < itemCount; i++) {
            toLowerCopy(items[i].name, lowerName);
            if (strstr(lowerName, lowerKeyword) != NULL) {
                if (!found)
                    printHeader();
                printItem(&items[i]);
                found = 1;
            }
        }
        if (!found)
            printf("Item not found.\n");
    }
}

static void updateItem(void)
{
    int id;
    char buffer[INPUT_LEN];

    printf("\n--- Update Item ---\n");
    readInt("Enter item ID: ", 1, 999999, 0, &id);
    int index = findIndexById(id);
    if (index == -1) {
        printf("Item not found.\n");
        return;
    }

    printHeader();
    printItem(&items[index]);
    printf("(Press Enter to keep the current value. Use Stock In/Out to change quantity.)\n");

    readLine("New name: ", buffer, sizeof(buffer));
    if (buffer[0] != '\0') {
        if (strlen(buffer) >= NAME_LEN)
            printf("  Name too long, kept old name.\n");
        else
            strcpy(items[index].name, buffer);
    }

    readLine("New category: ", buffer, sizeof(buffer));
    if (buffer[0] != '\0') {
        if (strlen(buffer) >= CAT_LEN)
            printf("  Category too long, kept old category.\n");
        else
            strcpy(items[index].category, buffer);
    }

    readFloat("New unit price: ", 0.0f, 10000000.0f, 1, &items[index].price);
    readInt("New reorder level: ", 0, 1000000, 1, &items[index].reorderLevel);

    saveItems();
    printf("Item updated successfully.\n");
}

static void deleteItem(void)
{
    int id;
    char confirm[INPUT_LEN];

    printf("\n--- Delete Item ---\n");
    readInt("Enter item ID: ", 1, 999999, 0, &id);
    int index = findIndexById(id);
    if (index == -1) {
        printf("Item not found.\n");
        return;
    }

    printHeader();
    printItem(&items[index]);
    readLine("Delete this item? (y/n): ", confirm, sizeof(confirm));
    if (confirm[0] != 'y' && confirm[0] != 'Y') {
        printf("Delete cancelled.\n");
        return;
    }

    for (int i = index; i < itemCount - 1; i++)
        items[i] = items[i + 1];
    itemCount--;

    saveItems();
    printf("Item deleted successfully.\n");
}

/* ------------------------------------------------------------------ */
/* Stock module                                                        */
/* ------------------------------------------------------------------ */

static void stockIn(void)
{
    int id, amount;

    printf("\n--- Stock In (Purchase) ---\n");
    readInt("Enter item ID: ", 1, 999999, 0, &id);
    int index = findIndexById(id);
    if (index == -1) {
        printf("Item not found.\n");
        return;
    }

    readInt("Quantity received: ", 1, 1000000, 0, &amount);
    if ((long)items[index].quantity + amount > 100000000L) {
        printf("Error: quantity would exceed the allowed limit.\n");
        return;
    }

    items[index].quantity += amount;
    saveItems();
    printf("Stock updated. New quantity of %s: %d\n", items[index].name, items[index].quantity);
}

static void stockOut(void)
{
    int id, amount;

    printf("\n--- Stock Out (Sale) ---\n");
    readInt("Enter item ID: ", 1, 999999, 0, &id);
    int index = findIndexById(id);
    if (index == -1) {
        printf("Item not found.\n");
        return;
    }

    readInt("Quantity to remove: ", 1, 1000000, 0, &amount);
    if (amount > items[index].quantity) {
        printf("Error: insufficient stock. Only %d available.\n", items[index].quantity);
        return;
    }

    items[index].quantity -= amount;
    saveItems();
    printf("Stock updated. New quantity of %s: %d\n", items[index].name, items[index].quantity);

    if (items[index].quantity <= items[index].reorderLevel)
        printf("WARNING: low stock! Reorder level is %d.\n", items[index].reorderLevel);
}

/* ------------------------------------------------------------------ */
/* Report module                                                       */
/* ------------------------------------------------------------------ */

static void lowStockReport(void)
{
    int found = 0;

    printf("\n--- Low Stock Items ---\n");
    for (int i = 0; i < itemCount; i++) {
        if (items[i].quantity <= items[i].reorderLevel) {
            if (!found)
                printHeader();
            printItem(&items[i]);
            found = 1;
        }
    }
    if (!found)
        printf("All items are above their reorder levels.\n");
}

static void inventoryReport(void)
{
    double total = 0.0;

    printf("\n--- Inventory Report ---\n");
    if (itemCount == 0) {
        printf("No items in inventory.\n");
        return;
    }

    printHeader();
    for (int i = 0; i < itemCount; i++) {
        printItem(&items[i]);
        total += (double)items[i].quantity * items[i].price;
    }
    printf("---------------------------------------------------------------------\n");
    printf("Total items: %d\n", itemCount);
    printf("Total stock value: %.2f\n", total);
}

/* ------------------------------------------------------------------ */
/* Main menu                                                           */
/* ------------------------------------------------------------------ */

static void showMenu(void)
{
    printf("\n=====================================\n");
    printf("  STOCK & INVENTORY MANAGEMENT SYSTEM\n");
    printf("=====================================\n");
    printf(" 1. Add Item\n");
    printf(" 2. Inventory Report (View All)\n");
    printf(" 3. Search Item\n");
    printf(" 4. Update Item\n");
    printf(" 5. Delete Item\n");
    printf(" 6. Stock In (Purchase)\n");
    printf(" 7. Stock Out (Sale)\n");
    printf(" 8. Low Stock Alert\n");
    printf(" 9. Exit\n");
}

int main(void)
{
    int choice;

    loadItems();
    printf("Loaded %d item(s) from %s\n", itemCount, FILE_NAME);

    do {
        showMenu();
        readInt("Enter your choice: ", 1, 9, 0, &choice);

        switch (choice) {
        case 1: addItem(); break;
        case 2: inventoryReport(); break;
        case 3: searchItem(); break;
        case 4: updateItem(); break;
        case 5: deleteItem(); break;
        case 6: stockIn(); break;
        case 7: stockOut(); break;
        case 8: lowStockReport(); break;
        case 9: printf("\nSaving and exiting. Goodbye!\n"); break;
        }
    } while (choice != 9);

    saveItems();
    free(items);
    return 0;
}
