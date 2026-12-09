# Stock and Inventory Management System

A console-based stock and inventory management system written in **C (C11)**. It manages products, stock, suppliers and sales, and saves everything in plain text files, so it runs offline on any computer with a C compiler.

## Features

- **Admin login** (3 attempts, password hidden and stored as a hash, change-password option)
- **Product management:** add, display, search by ID, search by name (partial, any letter case), update, delete
- **Stock management:** add stock, reduce stock, check stock status
- **Supplier management:** add, display, search, update, delete (a supplier that is still used by products cannot be deleted)
- **Sales management:** sell a product, receipt with date and time, sales records
- **Inventory alerts:** low-stock, out-of-stock and available-product reports (each product has its own reorder level)
- **Reports:** total products and stock, inventory value, expected profit, sales revenue, full summary
- **Safe input:** letters, negative numbers, over-long text and the `|` character are rejected without breaking the program
- **Dynamic memory:** no fixed limit on the number of products, suppliers or sales

## Requirements

- Windows or Linux
- GCC compiler (MinGW on Windows)

## How to Compile

```bash
gcc main.c -o inventory
```

(On Windows you can use `-o inventory.exe`.)

## How to Run

Keep the `.txt` files in the same folder as the program, then run:

```bash
inventory
```

Default login: **admin** / **1234** (change it from the main menu).

## Data Files

| File | Format |
|---|---|
| `products.txt` | `ID\|Name\|Category\|Quantity\|PurchasePrice\|SellingPrice\|ReorderLevel\|SupplierID` |
| `suppliers.txt` | `ID\|Name\|Phone\|Address` |
| `sales.txt` | `SaleID\|ProductID\|ProductName\|Quantity\|Total\|Date` |
| `admin.txt` | `username #passwordHash` |

Older files (supplier stored by name, plain-text password, sales without a date) are read and converted automatically.

## Project Structure

```text
Stock-and-Inventory-System/
├── main.c
├── products.txt
├── suppliers.txt
├── sales.txt
├── admin.txt
├── screenshots/
└── README.md
```

## Limitations

- Console only, one user at a time
- The password hash is basic protection, not real security
- Plain text storage is slow for very large inventories

## Future Improvements

- Graphical interface
- SQLite database
- Export reports to CSV or PDF
- Multiple users and roles
- Barcode scanning and invoices

## Authors

- MD Redwanur Reza Sayeem (253-35-521)
- Twinkle Sneha (253-35-210)
- Apurbo Chandra Sarker (253-35-241)
