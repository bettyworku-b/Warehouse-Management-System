#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <random>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <conio.h>
#include <algorithm>
#include <filesystem>
#include <cmath>
#include <type_traits>

using namespace std;

enum class NameCheckResult
{
    found,
    notFound,
    error
};

NameCheckResult warehouseNameExists(const string &name);

string dataFile(const string &fileName)
{
    return "output/" + fileName;
}

struct Warehouse
{
    string id;
    string name;
    string location;
    float capacity;
    float occupancy;
};

enum Type
{
    electronics = 1,
    furniture,
    appliances,
    sports,
    toys,
    health,
    other
};

struct Item
{
    string id;
    string name;
    Type type;
    string description;
    int quantity;
    string location;
    string lastUpdated;
};

string generateRandomHex()
{
    const char hexChars[] = "0123456789ABCDEF";

    static random_device rd;
    static mt19937 gen(rd());
    uniform_int_distribution<> dis(0, 15);

    string id;
    for (int i = 0; i < 8; ++i)
    {
        id += hexChars[dis(gen)];
    }
    return id;
}

string trim(const string &value)
{
    size_t start = value.find_first_not_of(" \t\r\n");

    if (start == string::npos)
    {
        return "";
    }

    size_t end = value.find_last_not_of(" \t\r\n");

    return value.substr(start, end - start + 1);
}

// Read a complete line and convert it to a number safely.
template <typename T>
bool readNumber(const string &prompt, T &value)
{
    while (true)
    {
        cout << prompt;

        string input;
        if (!getline(cin, input))
            return false;

        stringstream ss(input);
        T candidate;
        char extra;

        if ((ss >> candidate) && !(ss >> extra))
        {

            if constexpr (is_floating_point<T>::value)
            {
                if (!isfinite(candidate))
                {
                    cout << "Please enter a valid finite number.\n";
                    continue;
                }
            }

            value = candidate;
            return true;
        }

        cout << "Invalid number. Please try again.\n";
    }
}
vector<string> parseCSVLine(const string &line)
{
    vector<string> fields;
    string field;
    bool insideQuotes = false;
    bool quoteClosed = false;

    for (size_t i = 0; i < line.size(); ++i)
    {
        char ch = line[i];

        if (insideQuotes)
        {
            if (ch == '"')
            {
                if (i + 1 < line.size() && line[i + 1] == '"')
                {
                    field += '"';
                    ++i;
                }
                else
                {
                    insideQuotes = false;
                    quoteClosed = true;
                }
            }
            else
            {
                field += ch;
            }
        }
        else
        {
            if (ch == ',')
            {
                fields.push_back(field);
                field.clear();
                quoteClosed = false;
            }
            else if (ch == '"' && field.empty() && !quoteClosed)
            {
                insideQuotes = true;
            }
            else if (quoteClosed)
            {
                cerr << "Invalid CSV format.\n";
                return {};
            }
            else if (ch == '"')
            {
                cerr << "Invalid CSV format.\n";
                return {};
            }
            else
            {
                field += ch;
            }
        }
    }

    if (insideQuotes)
    {
        cerr << "Invalid CSV format: unclosed quotation mark.\n";
        return {};
    }

    fields.push_back(field);
    return fields;
}

string generateUniqueWarehouseId()
{
    const string fileName = dataFile("warehouseList.csv");

    error_code ec;
    bool fileExists = filesystem::exists(fileName, ec);

    if (ec)
    {
        cerr << "Error checking warehouse list file.\n";
        return "";
    }

    bool needsHeader = !fileExists;

    if (fileExists)
    {
        uintmax_t fileSize = filesystem::file_size(fileName, ec);

        if (ec)
        {
            cerr << "Error checking warehouse list file size.\n";
            return "";
        }

        if (fileSize == 0)
        {
            needsHeader = true;
        }
    }

    if (needsHeader)
    {
        ofstream createFile(fileName, ios::app);

        if (!createFile.is_open())
        {
            cerr << "Error creating warehouse list file.\n";
            return "";
        }

        createFile << "Warehouse_ID,Warehouse_Name,Location,Capacity,Occupancy\n";
        createFile.close();

        if (createFile.fail())
        {
            cerr << "Error writing warehouse list header.\n";
            return "";
        }
    }

    string id;
    bool exists;

    do
    {
        id = generateRandomHex();
        exists = false;

        ifstream in(fileName);

        if (!in.is_open())
        {
            cerr << "Error opening warehouse list file.\n";
            return "";
        }

        string line;

        while (getline(in, line))
        {
            vector<string> fields = parseCSVLine(line);

            if (fields.size() != 5)
            {
                cerr << "Malformed warehouse list row. Cannot generate warehouse ID.\n";
                return "";
            }

            if (fields[0] == id)
            {
                exists = true;
                break;
            }
        }

        if (in.bad())
        {
            cerr << "Error reading warehouse list file.\n";
            return "";
        }

    } while (exists);

    return id;
}
string generateUniqueItemId(const string &fileName)
{
    string id;
    bool exists;

    do
    {
        id = generateRandomHex();
        exists = false;

        ifstream in(dataFile(fileName + ".csv"));

        if (!in.is_open())
        {
            cerr << "Error opening warehouse inventory file.\n";
            return "";
        }

        string line;

        while (getline(in, line))
        {
            vector<string> fields = parseCSVLine(line);

            if (fields.size() != 7)
            {
                cerr << "Malformed inventory row. Cannot generate item ID.\n";
                return "";
            }

            if (fields[0] == id)
            {
                exists = true;
                break;
            }
        }

        if (in.bad())
        {
            cerr << "Error reading warehouse inventory file.\n";
            return "";
        }

    } while (exists);

    return id;
}

string escapeCSVField(const string &value)
{
    if (value.find_first_of(",\"") == string::npos)
    {
        return value;
    }

    string escaped = "\"";

    for (char ch : value)
    {
        if (ch == '"')
        {
            escaped += "\"\"";
        }
        else
        {
            escaped += ch;
        }
    }

    escaped += '"';
    return escaped;
}
bool makeCSVLine(const vector<string> &fields, string &line)
{
    line.clear();

    for (size_t i = 0; i < fields.size(); ++i)
    {
        if (fields[i].find_first_of("\n\r") != string::npos)
        {
            cerr << "Error: CSV fields cannot contain newlines.\n";
            return false;
        }

        if (i > 0)
            line += ',';
        line += escapeCSVField(fields[i]);
    }

    return true;
}

bool replaceFileSafely(const string &temporaryFile, const string &originalFile)
{
    const string backupFile = originalFile + ".backup";

    // Do not overwrite an existing backup.
    ifstream backupCheck(backupFile.c_str());
    if (backupCheck.good())
    {
        cerr << "Cannot safely replace the file because " << backupFile
             << " already exists. Keep it safe and resolve it first.\n";
        remove(temporaryFile.c_str());
        return false;
    }
    backupCheck.close();

    if (rename(originalFile.c_str(), backupFile.c_str()) != 0)
    {
        cerr << "Could not create a backup of the original file. No changes were made.\n";
        remove(temporaryFile.c_str());
        return false;
    }

    if (rename(temporaryFile.c_str(), originalFile.c_str()) != 0)
    {
        cerr << "Could not install the updated file. Restoring the original file.\n";
        if (rename(backupFile.c_str(), originalFile.c_str()) != 0)
        {
            cerr << "CRITICAL: Could not restore the original file. "
                 << "Your backup is still available at: " << backupFile << '\n';
        }
        remove(temporaryFile.c_str());
        return false;
    }

    if (remove(backupFile.c_str()) != 0)
    {
        cerr << "Warning: File updated successfully, but backup could not be removed: "
             << backupFile << '\n';
    }

    return true;
}
NameCheckResult warehouseNameExists(const string &name)
{
    ifstream in(dataFile("warehouseList.csv"));

    if (!in.is_open())
    {
        cerr << "Error opening warehouse list file.\n";
        return NameCheckResult::error;
    }

    string line;

    while (getline(in, line))
    {
        vector<string> fields = parseCSVLine(line);

        if (fields.size() != 5)
        {
            cerr << "Malformed warehouse list row.\n";
            return NameCheckResult::error;
        }

        if (fields[1] == name)
        {
            return NameCheckResult::found;
        }
    }

    if (in.bad())
    {
        cerr << "Error reading warehouse list file.\n";
        return NameCheckResult::error;
    }

    return NameCheckResult::notFound;
}
bool createWarehouse(const string &id, Warehouse &warehouse)
{
    warehouse.id = id;

    cout << "Warehouse Name: ";
    if (!getline(cin, warehouse.name))
    {
        return false;
    }

    warehouse.name = trim(warehouse.name);

    if (warehouse.name.empty())
    {
        cout << "Warehouse name cannot be empty.\n";
        return false;
    }

    if (warehouse.name.length() > 100)
    {
        cout << "Warehouse name cannot exceed 100 characters.\n";
        return false;
    }

    cout << "Warehouse Location: ";
    if (!getline(cin, warehouse.location))
    {
        return false;
    }

    warehouse.location = trim(warehouse.location);

    if (warehouse.location.empty())
    {
        cout << "Warehouse location cannot be empty.\n";
        return false;
    }

    if (warehouse.location.length() > 150)
    {
        cout << "Warehouse location cannot exceed 150 characters.\n";
        return false;
    }

    if (!readNumber("Capacity: ", warehouse.capacity))
        return false;
    if (!readNumber("Occupancy: ", warehouse.occupancy))
        return false;

    if (warehouse.capacity <= 0 || warehouse.capacity > 1000000 ||
        warehouse.occupancy < 0 || warehouse.occupancy > warehouse.capacity)
    {
        cout << "Invalid capacity or occupancy. Capacity must be greater than 0 and not exceed 1,000,000. Occupancy must be between 0 and capacity.\n";
        return false;
    }

    if (warehouse.name.find_first_of("<>:\"/\\|?*") != string::npos)
    {
        cout << "Warehouse name contains invalid filename characters.\n";
        return false;
    }

    NameCheckResult result = warehouseNameExists(warehouse.name);

    if (result == NameCheckResult::error)
    {
        cout << "Cannot verify warehouse name. Creation cancelled.\n";
        return false;
    }

    if (result == NameCheckResult::found)
    {
        cout << "This warehouse already exists.\n";
        return false;
    }
    const string warehouseFile = dataFile(warehouse.name + ".csv");
    ifstream existingFile(warehouseFile.c_str());

    if (existingFile.is_open())
    {
        cout << "A file for this warehouse already exists. It was not overwritten.\n";
        existingFile.close();
        return false;
    }

    existingFile.close();

    ofstream out(warehouseFile.c_str());
    if (!out.is_open())
    {
        cerr << "Error creating warehouse inventory file.\n";
        return false;
    }

    out << "Item_ID,Item_Name,Item_type,Description,Quantity,Location,Last_Updated\n";

    out.close();

    if (out.fail())
    {
        cerr << "Error writing the warehouse inventory header.\n";
        remove(warehouseFile.c_str());
        return false;
    }

    return true;
}

bool updateWarehouseList(const Warehouse &warehouse)
{
    const string fileName = dataFile("warehouseList.csv");
    ifstream in(fileName);

    if (!in.is_open())
    {
        ofstream createFile(fileName);

        if (!createFile.is_open())
        {
            cerr << "Error creating warehouse list file.\n";
            return false;
        }

        createFile << "Warehouse_ID,Warehouse_Name,Location,Capacity,Occupancy\n";
        createFile.close();

        if (!createFile.good())
        {
            cerr << "Error writing warehouse list header.\n";
            return false;
        }

        in.clear();
        in.open(fileName);
    }

    if (!in.is_open())
    {
        cerr << "Error opening warehouse list file.\n";
        return false;
    }

    string line;

    while (getline(in, line))
    {
        vector<string> fields = parseCSVLine(line);

        if (fields.size() != 5)
        {
            cerr << "Malformed warehouse list row.\n";
            return false;
        }

        if (fields[0] == warehouse.id)
        {
            cout << "Warehouse ID already exists.\n";
            return false;
        }

        if (fields[1] == warehouse.name)
        {
            cout << "Warehouse name already exists.\n";
            return false;
        }
    }

    if (in.bad())
    {
        cerr << "Error reading warehouse list file.\n";
        in.close();
        return false;
    }

    in.close();

    ofstream out(fileName, ios::app);
    if (!out.is_open())
    {
        cerr << "Error opening warehouse list file.\n";
        return false;
    }

    vector<string> fields = {
        warehouse.id,
        warehouse.name,
        warehouse.location,
        to_string(warehouse.capacity),
        to_string(warehouse.occupancy)};

    string csvLine;

    if (!makeCSVLine(fields, csvLine))
    {
        return false;
    }

    out << csvLine << '\n';
    out.close();

    if (out.fail())
    {
        cerr << "Error saving warehouse information.\n";
        return false;
    }
    return true;
}

void addWarehouseItems(const string &filename, const string &id)
{
    Item item;
    item.id = id;

    // Check if the warehouse file exists.
    const string warehouseFile = dataFile(filename + ".csv");
    ifstream check(warehouseFile);

    if (!check.is_open())
    {
        cerr << "Could not open the warehouse file: " << warehouseFile << '\n';
        return;
    }

    check.close();
    cout << "Enter Item Name: ";
    if (!getline(cin, item.name))
        return;

    item.name = trim(item.name);

    if (item.name.empty())
    {
        cout << "Item name cannot be empty.\n";
        return;
    }

    int typeInput;
    if (!readNumber("Enter Type (electronics(1), furniture(2), appliances(3), sports(4), toys(5), health(6), other(7)): ", typeInput))
        return;

    if (typeInput < 1 || typeInput > 7)
    {
        cout << "Invalid type. Please enter a number from 1 to 7.\n";
        return;
    }

    switch (typeInput)
    {
    case 1:
        item.type = electronics;
        break;
    case 2:
        item.type = furniture;
        break;
    case 3:
        item.type = appliances;
        break;
    case 4:
        item.type = sports;
        break;
    case 5:
        item.type = toys;
        break;
    case 6:
        item.type = health;
        break;
    case 7:
        item.type = other;
        break;
    }

    cout << "Enter Item Description: ";
    if (!getline(cin, item.description))
        return;

    item.description = trim(item.description);

    if (item.description.empty())
    {
        cout << "Item description cannot be empty.\n";
        return;
    }

    if (!readNumber("Enter Quantity: ", item.quantity))
        return;
    if (item.quantity < 0)
    {
        cout << "Quantity cannot be negative.\n";
        return;
    }

    cout << "Enter Location: ";
    if (!getline(cin, item.location))
        return;

    item.location = trim(item.location);

    if (item.location.empty())
    {
        cout << "Location cannot be empty.\n";
        return;
    }
    cout << "Last updated? (DD/MM/YYYY): ";
    if (!getline(cin, item.lastUpdated) || item.lastUpdated.empty())
    {
        cout << "Date cannot be empty.\n";
        return;
    }

    if (item.lastUpdated.size() != 10 ||
        item.lastUpdated[2] != '/' ||
        item.lastUpdated[5] != '/')
    {
        cout << "Invalid date format. Use DD/MM/YYYY.\n";
        return;
    }

    if (!isdigit(item.lastUpdated[0]) ||
        !isdigit(item.lastUpdated[1]) ||
        !isdigit(item.lastUpdated[3]) ||
        !isdigit(item.lastUpdated[4]) ||
        !isdigit(item.lastUpdated[6]) ||
        !isdigit(item.lastUpdated[7]) ||
        !isdigit(item.lastUpdated[8]) ||
        !isdigit(item.lastUpdated[9]))
    {
        cout << "Invalid date. Use numbers in DD/MM/YYYY format.\n";
        return;
    }

    int day = stoi(item.lastUpdated.substr(0, 2));
    int month = stoi(item.lastUpdated.substr(3, 2));
    int year = stoi(item.lastUpdated.substr(6, 4));

    if (year < 1 || month < 1 || month > 12)
    {
        cout << "Invalid date. Please enter a valid date.\n";
        return;
    }

    int daysInMonth[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31};

    bool leapYear = (year % 400 == 0) ||
                    (year % 4 == 0 && year % 100 != 0);

    if (leapYear)
    {
        daysInMonth[1] = 29;
    }

    if (day < 1 || day > daysInMonth[month - 1])
    {
        cout << "Invalid date. Please enter a valid date.\n";
        return;
    }

    vector<string> fields;
    fields.push_back(item.id);
    fields.push_back(item.name);
    fields.push_back(to_string(static_cast<int>(item.type)));
    fields.push_back(item.description);
    fields.push_back(to_string(item.quantity));
    fields.push_back(item.location);
    fields.push_back(item.lastUpdated);

    ofstream out(warehouseFile.c_str(), ios::app);
    if (!out.is_open())
    {
        cerr << "Error opening warehouse inventory file.\n";
        return;
    }

    string csvLine;

    if (!makeCSVLine(fields, csvLine))
    {
        out.close();
        return;
    }

    out << csvLine << '\n';
    out.close();

    if (out.fail())
    {
        cerr << "Error saving the item.\n";
        return;
    }
    cout << "Item added successfully.\n";
}

void readWarehouseList(const string &fileName)
{
    const string fullFileName = dataFile(fileName + ".csv");
    ifstream in(fullFileName);

    if (!in.is_open())
    {
        cerr << "Error opening file: " << fullFileName << '\n';
        return;
    }

    string line;

    while (getline(in, line))
    {
        vector<string> fields = parseCSVLine(line);

        if (fields.size() != 7)
        {
            cerr << "Malformed warehouse inventory row. Cannot display file correctly.\n";
            return;
        }

        int colorIndex = 1;

        for (size_t i = 0; i < fields.size(); ++i)
        {
            cout << "\033[3" << colorIndex << "m"
                 << fields[i] << "\033[0m";

            colorIndex = (colorIndex % 7) + 1;

            int spaces = max(1, 17 - static_cast<int>(fields[i].length()));

            for (int j = 0; j < spaces; ++j)
            {
                cout << ' ';
            }

            cout << " | ";
        }

        cout << '\n';

        for (int i = 0; i < 150; ++i)
        {
            cout << '-';
        }

        cout << '\n';
    }

    if (in.bad())
    {
        cerr << "Error reading warehouse list file.\n";
        return;
    }
}

void viewInventory(const string &warehouseName)
{
    const string fileName = dataFile(warehouseName + ".csv");
    ifstream in(fileName);

    if (!in.is_open())
    {
        cout << "Could not find this warehouse.\n";
        return;
    }

    string line;
    bool isHeader = true;

    while (getline(in, line))
    {
        if (isHeader)
        {
            isHeader = false;
            continue;
        }

        vector<string> fields = parseCSVLine(line);

        if (fields.size() != 7)
        {
            cout << "Invalid inventory record.\n";
            return;
        }

        for (const string &field : fields)
        {
            cout << field << " | ";
        }

        cout << '\n';
    }
}

string generateTemporaryFile()
{
    string filePath;

    do
    {
        filePath = dataFile("temp_" + generateRandomHex() + ".csv");
    } while (filesystem::exists(filePath));

    return filePath;
}

void deleteLine(const string &id, const string &fileName)
{
    const string originalFile = dataFile(fileName + ".csv");
    const string temporaryFile = generateTemporaryFile();

    ifstream in(originalFile);

    if (!in.is_open())
    {
        cerr << "Error opening file: " << originalFile << '\n';
        return;
    }

    ofstream temp(temporaryFile);

    if (!temp.is_open())
    {
        cerr << "Could not create temporary file.\n";
        return;
    }

    string line;
    bool found = false;

    while (getline(in, line))
    {
        vector<string> fields = parseCSVLine(line);

        if (fields.empty())
        {
            cerr << "Malformed CSV row. Deletion cancelled.\n";
            in.close();
            temp.close();
            remove(temporaryFile.c_str());
            return;
        }

        if (!found && fields[0] == id)
        {
            if (fields[0] == "Item_ID")
            {
                cerr << "Cannot delete the CSV header.\n";
                in.close();
                temp.close();
                remove(temporaryFile.c_str());
                return;
            }

            found = true;
            continue;
        }

        temp << line << '\n';
    }

    if (in.bad())
    {
        cerr << "Error reading original file. Deletion cancelled.\n";
        in.close();
        temp.close();
        remove(temporaryFile.c_str());
        return;
    }

    in.close();
    temp.close();

    if (!temp.good())
    {
        cerr << "Error writing temporary file. Original file was not changed.\n";
        remove(temporaryFile.c_str());
        return;
    }

    if (!found)
    {
        cout << "Item ID not found.\n";
        remove(temporaryFile.c_str());
        return;
    }

    if (!replaceFileSafely(temporaryFile, originalFile))
    {
        cerr << "Failed to delete the item.\n";
        return;
    }

    cout << "Item deleted successfully.\n";
}

void updateItem(const string &fileName, int columnNumber, const string &id, const string &changeToInput)
{
    const string changeTo = trim(changeToInput);
    if (columnNumber < 1 || columnNumber > 7)
    {
        cout << "Invalid column number. Choose a number from 1 to 7.\n";
        return;
    }

    const string originalFile = dataFile(fileName + ".csv");
    const string temporaryFile = generateTemporaryFile();
    ifstream in(originalFile.c_str());
    if (!in.is_open())
    {
        cerr << "Error opening file: " << originalFile << '\n';
        return;
    }

    ofstream out(temporaryFile.c_str());
    if (!out.is_open())
    {
        cerr << "Could not create temporary file.\n";
        in.close();
        return;
    }

    string line;
    bool found = false;
    while (getline(in, line))
    {
        vector<string> fields = parseCSVLine(line);
        if (fields.empty())
        {
            cerr << "Malformed CSV row. Update cancelled.\n";
            in.close();
            out.close();
            remove(temporaryFile.c_str());
            return;
        }
        if (!fields.empty() && fields[0] == id)
        {
            if (fields[0] == "Item_ID")
            {
                cerr << "Cannot edit the CSV header.\n";
                in.close();
                out.close();
                remove(temporaryFile.c_str());
                return;
            }

            if (fields.size() != 7)
            {
                cerr << "The matching row does not have 7 columns. It was not modified.\n";
                in.close();
                out.close();
                remove(temporaryFile.c_str());
                return;
            }
            if (columnNumber == 5)
            {
                int quantity;
                stringstream ss(changeTo);
                char extra;

                if (!(ss >> quantity) || (ss >> extra) || quantity < 0)
                {
                    cout << "Invalid quantity. Please enter a non-negative whole number.\n";
                    in.close();
                    out.close();
                    remove(temporaryFile.c_str());
                    return;
                }
            }
            if ((columnNumber == 2 || columnNumber == 4 || columnNumber == 6) && changeTo.empty())
            {
                cout << "Item name, description, and location cannot be empty.\n";
                in.close();
                out.close();
                remove(temporaryFile.c_str());
                return;
            }
            if (columnNumber == 3)
            {
                int type;
                stringstream ss(changeTo);
                char extra;

                if (!(ss >> type) || (ss >> extra) || type < 1 || type > 7)
                {
                    cout << "Invalid item type. Choose a number from 1 to 7.\n";
                    in.close();
                    out.close();
                    remove(temporaryFile.c_str());
                    return;
                }
            }
            if (columnNumber == 1)
            {
                if (changeTo.empty())
                {
                    cout << "Item ID cannot be empty.\n";
                    in.close();
                    out.close();
                    remove(temporaryFile.c_str());
                    return;
                }
                if (changeTo != id)
                {
                    ifstream check(originalFile);

                    if (!check.is_open())
                    {
                        cerr << "Error opening file to check duplicate Item ID.\n";
                        in.close();
                        out.close();
                        remove(temporaryFile.c_str());
                        return;
                    }

                    string checkLine;

                    while (getline(check, checkLine))
                    {
                        vector<string> checkFields = parseCSVLine(checkLine);

                        if (checkFields.empty())
                        {
                            cerr << "Malformed CSV row. Update cancelled.\n";
                            check.close();
                            in.close();
                            out.close();
                            remove(temporaryFile.c_str());
                            return;
                        }

                        if (checkFields[0] == changeTo)
                        {
                            cout << "This Item ID already exists.\n";
                            check.close();
                            in.close();
                            out.close();
                            remove(temporaryFile.c_str());
                            return;
                        }
                    }

                    if (check.bad())
                    {
                        cerr << "Error reading file during duplicate ID check.\n";
                        check.close();
                        in.close();
                        out.close();
                        remove(temporaryFile.c_str());
                        return;
                    }
                }
            }
            if (columnNumber == 7)
            {
                if (changeTo.size() != 10 ||
                    changeTo[2] != '/' ||
                    changeTo[5] != '/')
                {
                    cout << "Invalid date format. Use DD/MM/YYYY.\n";
                    in.close();
                    out.close();
                    remove(temporaryFile.c_str());
                    return;
                }

                bool validDigits = true;

                for (int i = 0; i < 10; i++)
                {
                    if (i != 2 && i != 5 &&
                        (changeTo[i] < '0' || changeTo[i] > '9'))
                    {
                        validDigits = false;
                        break;
                    }
                }

                if (!validDigits)
                {
                    cout << "Invalid date. Use DD/MM/YYYY.\n";
                    in.close();
                    out.close();
                    remove(temporaryFile.c_str());
                    return;
                }

                int day = stoi(changeTo.substr(0, 2));
                int month = stoi(changeTo.substr(3, 2));
                int year = stoi(changeTo.substr(6, 4));

                if (year < 1 || month < 1 || month > 12)
                {
                    cout << "Invalid date.\n";
                    in.close();
                    out.close();
                    remove(temporaryFile.c_str());
                    return;
                }

                int daysInMonth[] = {
                    31, 28, 31, 30, 31, 30,
                    31, 31, 30, 31, 30, 31};

                bool leapYear = (year % 400 == 0) ||
                                (year % 4 == 0 && year % 100 != 0);

                if (leapYear)
                    daysInMonth[1] = 29;

                if (day < 1 || day > daysInMonth[month - 1])
                {
                    cout << "Invalid date.\n";
                    in.close();
                    out.close();
                    remove(temporaryFile.c_str());
                    return;
                }
            }
            fields[static_cast<size_t>(columnNumber - 1)] = changeTo;
            found = true;
            string csvLine;

            if (!makeCSVLine(fields, csvLine))
            {
                in.close();
                out.close();
                remove(temporaryFile.c_str());
                return;
            }

            out << csvLine << '\n';
        }
        else
        {
            out << line << '\n';
        }
    }

    if (in.bad())
    {
        cerr << "Error reading original file. Update cancelled.\n";
        in.close();
        out.close();
        remove(temporaryFile.c_str());
        return;
    }

    in.close();
    out.close();

    if (!out.good())
    {
        cerr << "Error writing temporary file. Original file was not changed.\n";
        remove(temporaryFile.c_str());
        return;
    }

    if (!found)
    {
        cout << "Item ID not found.\n";
        remove(temporaryFile.c_str());
        return;
    }

    if (!replaceFileSafely(temporaryFile, originalFile))
    {
        cerr << "Failed to update the item.\n";
        return;
    }

    cout << "Item updated successfully.\n";
}

int menu()
{
    string options[5] = {
        "Create Warehouse",
        "Add an inventory in a Warehouse",
        "View Inventory",
        "Delete Inventory",
        "Edit Item"};

    int selected = 1;
    system("cls");
    cout << "Press Arrow keys to choose and Enter to select. x to quit\n";

    for (int i = 0; i < 5; ++i)
    {
        if (selected - 1 == i)
            cout << ">> \033[36m" << options[i] << "\033[0m <<\n";
        else
            cout << "    \033[35m" << options[i] << "\033[0m    \n";
    }

    while (true)
    {
        int firstChar = _getch();
        if (firstChar == 224 || firstChar == 0)
        {
            int secondChar = _getch();
            if (secondChar == 72)
            {
                --selected;
                if (selected < 1)
                    selected = 5;
            }
            else if (secondChar == 80)
            {
                ++selected;
                if (selected > 5)
                    selected = 1;
            }

            system("cls");
            cout << "Press Arrow keys to choose and Enter to select. x to quit\n";
            for (int i = 0; i < 5; ++i)
            {
                if (selected - 1 == i)
                    cout << ">> \033[36m" << options[i] << "\033[0m <<\n";
                else
                    cout << "    \033[35m" << options[i] << "\033[0m    \n";
            }
        }
        else if (firstChar == 13)
        {
            return selected;
        }
        else if (firstChar == 120 || firstChar == 88)
        {
            exit(0);
        }
    }
}

int main()
{
    if (!filesystem::exists("output"))
    {
        if (!filesystem::create_directory("output"))
        {
            cerr << "Error: Could not create output folder.\n";
            return 1;
        }
    }
    int choice = menu();
    system("cls");

    if (choice == 1)
    {
        Warehouse warehouse;
        string randomHex = generateUniqueWarehouseId();
        if (randomHex.empty())
        {
            cout << "Could not generate warehouse ID. Please try again.\n";
            return 0;
        }
        if (createWarehouse(randomHex, warehouse))
        {
            if (updateWarehouseList(warehouse))
            {
                cout << "Warehouse created successfully. Warehouse ID: " << randomHex << '\n';
            }
            else
            {
                cout << "Warehouse registration failed.\n";
                string warehouseFile = dataFile(warehouse.name + ".csv");
                remove(warehouseFile.c_str());
            }
        }
    }
    else if (choice == 2)
    {
        string warehouseName;
        cout << "Warehouse name: ";

        if (!getline(cin, warehouseName))
            return 0;

        warehouseName = trim(warehouseName);

        if (warehouseName.empty())
        {
            cout << "Warehouse name cannot be empty.\n";
            return 0;
        }

        NameCheckResult result = warehouseNameExists(warehouseName);

        if (result == NameCheckResult::error)
        {
            cout << "Could not verify the warehouse.\n";
            return 0;
        }

        if (result == NameCheckResult::notFound)
        {
            cout << "Warehouse does not exist in the warehouse list.\n";
            return 0;
        }

        string randomHex = generateUniqueItemId(warehouseName);

        if (randomHex.empty())
        {
            cout << "Could not generate item ID. Please try again.\n";
            return 0;
        }

        cout << "Item ID: " << randomHex << '\n';
        addWarehouseItems(warehouseName, randomHex);
    }
    else if (choice == 3)
    {
        string warehouseName;
        cout << "Warehouse name: ";

        if (getline(cin, warehouseName))
        {
            viewInventory(trim(warehouseName));
        }
    }
    else if (choice == 4)
    {
        string fileName, id;
        cout << "fileName (without .csv): ";
        getline(cin, fileName);
        cout << "id: ";
        getline(cin, id);
        deleteLine(id, fileName);
    }
    else if (choice == 5)
    {
        string fileName, id, changeTo;
        int columnNumber;
        cout << "fileName (without .csv): ";
        getline(cin, fileName);
        if (readNumber("A number that indicates what to update (1-7): ", columnNumber))
        {
            cout << "Item ID: ";
            getline(cin, id);
            cout << "What to change it to: ";
            getline(cin, changeTo);
            updateItem(fileName, columnNumber, id, changeTo);
        }
    }

    return 0;
}
