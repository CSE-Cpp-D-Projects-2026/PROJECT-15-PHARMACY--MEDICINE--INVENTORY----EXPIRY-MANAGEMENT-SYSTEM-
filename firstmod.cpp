#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <stdexcept>
using namespace std;

struct Supplier {
    int id;
    string name;
    string phone;
};

struct Batch {
    int batchId;
    int medicineId;
    int supplierId;
    int quantity;
    string receivedDate;
    string expiryDate;
};

struct Sale {
    int saleId;
    int batchId;
    int medicineId;
    int quantity;
    double total;
    string date;
};

struct AuditLog {
    string action;
    string date;
    int batchId;
    int changeQty;
};

bool isBlank(const string& text) {
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] != ' ' && text[i] != '\t') {
            return false;
        }
    }
    return true;
}

bool isValidDate(const string& d) {
    return d.size() == 10 && d[4] == '-' && d[7] == '-';
}

class Medicine {
private:
    int id;
    string name;
    string category;
    string unit;
    double price;
    int reorderLevel;

public:
    Medicine() {
        id = 0;
        name = "";
        category = "";
        unit = "";
        price = 0.0;
        reorderLevel = 0;
    }

    Medicine(int medId, string medName, string medCategory, string medUnit,
             double medPrice, int medReorder) {
        id = medId;
        name = medName;
        category = medCategory;
        unit = medUnit;
        price = medPrice;
        reorderLevel = medReorder;
    }

    int getId() const { return id; }
    string getName() const { return name; }
    string getCategory() const { return category; }
    string getUnit() const { return unit; }
    double getPrice() const { return price; }
    int getReorderLevel() const { return reorderLevel; }

    void updateDetails(string newName, string newCategory, string newUnit,
                       double newPrice, int newReorder) {
        name = newName;
        category = newCategory;
        unit = newUnit;
        price = newPrice;
        reorderLevel = newReorder;
    }

    void printInfo(int currentStock) const {
        cout << "ID: " << id
             << " | " << name
             << " | " << category
             << " | Unit: " << unit
             << " | Price: Rs." << fixed << setprecision(2) << price
             << " | Stock: " << currentStock
             << " | Reorder: " << reorderLevel << '\n';
    }
};

class PharmacyInventory {
private:
    vector<Medicine> meds;
    vector<Supplier> sups;
    vector<Batch> batches;
    vector<Sale> sales;
    vector<AuditLog> logs;
    int nextSaleId;

    int findMedIndex(int id) const {
        for (int i = 0; i < (int)meds.size(); i++) {
            if (meds[i].getId() == id) return i;
        }
        return -1;
    }

    int findSupplierIndex(int id) const {
        for (int i = 0; i < (int)sups.size(); i++) {
            if (sups[i].id == id) return i;
        }
        return -1;
    }

    int findBatchIndex(int id) const {
        for (int i = 0; i < (int)batches.size(); i++) {
            if (batches[i].batchId == id) return i;
        }
        return -1;
    }

    int totalBatchUnitsRecursive(int index) const {
        if (index >= (int)batches.size()) return 0;
        return batches[index].quantity + totalBatchUnitsRecursive(index + 1);
    }

    void addAudit(const string& action, const string& date, int batchId, int changeQty) {
        AuditLog entry;
        entry.action = action;
        entry.date = date;
        entry.batchId = batchId;
        entry.changeQty = changeQty;
        logs.push_back(entry);
    }

public:
    PharmacyInventory() {
        nextSaleId = 1;
    }

    int getMedStock(int medId) const {
        int total = 0;
        for (int i = 0; i < (int)batches.size(); i++) {
            if (batches[i].medicineId == medId) {
                total += batches[i].quantity;
            }
        }
        return total;
    }

    void addMedicine() {
        int id, reorder;
        double price;
        string name, cat, unit;

        cout << "Medicine ID: ";
        cin >> id;
        cin.ignore(1000, '\n');

        cout << "Name: ";
        getline(cin, name);
        cout << "Category: ";
        getline(cin, cat);
        cout << "Unit (e.g., Strip, Bottle): ";
        getline(cin, unit);
        cout << "Price (Rs.): ";
        cin >> price;
        cout << "Reorder Level: ";
        cin >> reorder;

        if (id <= 0 || isBlank(name) || isBlank(cat) || isBlank(unit)) {
            throw invalid_argument("ID must be positive and text fields cannot be empty.");
        }
        if (price <= 0 || reorder < 0) {
            throw invalid_argument("Price must be > 0 and reorder level cannot be negative.");
        }
        if (findMedIndex(id) != -1) {
            throw runtime_error("Medicine ID already exists.");
        }

        meds.push_back(Medicine(id, name, cat, unit, price, reorder));
        cout << "Medicine added.\n";
    }

    void updateMedicine() {
        int id;
        cout << "Enter Medicine ID to update: ";
        cin >> id;

        int idx = findMedIndex(id);
        if (idx == -1) {
            throw runtime_error("Medicine not found.");
        }

        double newPrice;
        int newReorder;
        string newName, newCat, newUnit;
        cin.ignore(1000, '\n');

        cout << "New Name: ";
        getline(cin, newName);
        cout << "New Category: ";
        getline(cin, newCat);
        cout << "New Unit: ";
        getline(cin, newUnit);
        cout << "New Price (Rs.): ";
        cin >> newPrice;
        cout << "New Reorder Level: ";
        cin >> newReorder;

        if (isBlank(newName) || isBlank(newCat) || isBlank(newUnit) ||
            newPrice <= 0 || newReorder < 0) {
            throw invalid_argument("Invalid updated values.");
        }

        meds[idx].updateDetails(newName, newCat, newUnit, newPrice, newReorder);
        cout << "Medicine updated.\n";
    }

    void searchMedicine() const {
        int id;
        cout << "Enter Medicine ID: ";
        cin >> id;

        int idx = findMedIndex(id);
        if (idx == -1) {
            throw runtime_error("Medicine not found.");
        }

        meds[idx].printInfo(getMedStock(id));
    }

    void addSupplier() {
        Supplier s;
        cout << "Supplier ID: ";
        cin >> s.id;
        cin.ignore(1000, '\n');

        cout << "Supplier Name: ";
        getline(cin, s.name);
        cout << "Phone: ";
        getline(cin, s.phone);

        if (s.id <= 0 || isBlank(s.name) || isBlank(s.phone)) {
            throw invalid_argument("Supplier ID must be positive and name/phone are required.");
        }
        if (findSupplierIndex(s.id) != -1) {
            throw runtime_error("Supplier ID already exists.");
        }

        sups.push_back(s);
        cout << "Supplier added.\n";
    }
    void receiveBatch() {
        Batch b;
        cout << "Batch ID: ";
        cin >> b.batchId;
        cout << "Medicine ID: ";
        cin >> b.medicineId;
        cout << "Supplier ID: ";
        cin >> b.supplierId;
        cout << "Quantity: ";
        cin >> b.quantity;
        cin.ignore(1000, '\n');

        cout << "Received Date (YYYY-MM-DD): ";
        getline(cin, b.receivedDate);
        cout << "Expiry Date (YYYY-MM-DD): ";
        getline(cin, b.expiryDate);

        if (b.batchId <= 0 || b.quantity <= 0) {
            throw invalid_argument("Batch ID and quantity must be positive.");
        }
        if (!isValidDate(b.receivedDate) || !isValidDate(b.expiryDate)) {
            throw invalid_argument("Dates must be in YYYY-MM-DD format.");
        }
        if (b.expiryDate < b.receivedDate) {
            throw invalid_argument("Expiry date cannot be before received date.");
        }
        if (findMedIndex(b.medicineId) == -1) {
            throw runtime_error("Medicine ID does not exist.");
        }
        if (findSupplierIndex(b.supplierId) == -1) {
            throw runtime_error("Supplier ID does not exist.");
        }
        if (findBatchIndex(b.batchId) != -1) {
            throw runtime_error("Batch ID already exists.");
        }

        batches.push_back(b);
        addAudit("RECEIPT", b.receivedDate, b.batchId, b.quantity);
        cout << "Batch received.\n";
    }

    void adjustStock() {
        int batchId, newQty;
        string date;

        cout << "Batch ID: ";
        cin >> batchId;
        cout << "New Quantity: ";
        cin >> newQty;
        cin.ignore(1000, '\n');
        cout << "Adjustment Date (YYYY-MM-DD): ";
        getline(cin, date);

        if (newQty < 0) {
            throw invalid_argument("Quantity cannot be negative.");
        }
        if (!isValidDate(date)) {
            throw invalid_argument("Date must be in YYYY-MM-DD format.");
        }

        int idx = findBatchIndex(batchId);
        if (idx == -1) {
            throw runtime_error("Batch not found.");
        }

        int diff = newQty - batches[idx].quantity;
        batches[idx].quantity = newQty;
        addAudit("ADJUST", date, batchId, diff);
        cout << "Stock adjusted.\n";
    }