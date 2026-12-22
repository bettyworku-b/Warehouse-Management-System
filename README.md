# Warehouse Management System

## About the Project

The Warehouse Management System is a C++ console-based application that helps manage warehouses and their inventory. It allows users to create warehouses, add items, view inventory, delete items, and update item information.

The system uses CSV files to store data, so the information remains saved even after the program is closed.

## Features

- **Create Warehouse:** Create a warehouse by entering its name, location, capacity, and occupancy.
- **Add Inventory:** Add items to a selected warehouse with details such as item name, type, description, quantity, location, and last updated date.
- **View Inventory:** Display the inventory items stored in a warehouse.
- **Delete Inventory:** Remove an item using its Item ID.
- **Edit Item:** Update item information by selecting the column to be changed. The system checks the new value before saving.

## Technologies Used

- C++
- CSV files for data storage
- C++17

## Project Structure

```text
Warehouse Management System/
│
├── src/
│   └── main.cpp
│
├── output/
│   ├── warehouseList.csv
│   └── [warehouse name].csv
│
├── .gitignore
└── README.md
```

The `output` folder is created automatically when the program runs. Each warehouse has its own inventory CSV file, while `warehouseList.csv` stores the general warehouse information.

## How to Run

1. Make sure you have a C++17 compiler installed.
2. Open the project folder in VS Code.
3. Open the terminal in the project folder.
4. Compile the program:

```bash
g++ -std=c++17 ./src/main.cpp -o WarehouseManagementSystem.exe
```

5. Run the program:

```powershell
.\WarehouseManagementSystem.exe
```

## Data Storage

The system uses two types of CSV files:

- `warehouseList.csv` stores warehouse information in 5 columns.
- Each warehouse's CSV file stores inventory information in 7 columns.

This keeps warehouse information separate from the items stored in each warehouse.

## Project Purpose

This project was developed to practice C++ programming, file handling, data validation, and basic inventory management operations.