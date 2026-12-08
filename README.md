# Stock and Inventory Management System

A console-based stock and inventory management system written in **C (C11)**. Item data is saved in a plain text file, so the program runs offline on any computer with a C compiler.

## Features

- Add, update, delete and search items (by ID or name)
- Stock In (purchase) and Stock Out (sale) with validation
- Low-stock alerts based on a reorder level
- Inventory report with total stock value
- Data saved automatically to `inventory.txt`
- Input validation (no duplicate IDs, no negative values, no overselling)

## Requirements

- Windows or Linux
- GCC compiler (MinGW on Windows)

## How to Compile

```bash
gcc inventory.c -o inventory
```

## How to Run

```bash
./inventory        # Linux
inventory.exe      # Windows (compile with -o inventory.exe)
```

## File Format

Each line of `inventory.txt` is one item:

```text
<ID> <Name> <Category> <Quantity> <UnitPrice> <ReorderLevel>
```

Example: `101 Rice_5kg Grocery 50 12.50 10` (spaces in names are stored as underscores).

## Project Structure

```text
Stock-and-Inventory-System/
├── inventory.c     # source code
├── inventory.txt   # sample data
├── screenshots/    # console screenshots
├── .gitignore
└── README.md
```

## Limitations

- Single user, console only
- Plain text storage (slow for very large inventories)
- No encryption or login

## Future Improvements

- GUI (GTK or Qt)
- SQLite database
- Export reports to CSV or PDF
- User login and roles
- Barcode scanning and billing

## Author

[Your Name], [Department], [University]
