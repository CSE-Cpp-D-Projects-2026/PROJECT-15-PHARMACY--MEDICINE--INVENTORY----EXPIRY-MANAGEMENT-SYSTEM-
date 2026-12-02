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
    void recordSale() {
        int batchId, qty;
        string date;

        cout << "Batch ID: ";
        cin >> batchId;
        cout << "Quantity to sell: ";
        cin >> qty;
        cin.ignore(1000, '\n');
        cout << "Sale Date (YYYY-MM-DD): ";
        getline(cin, date);

        if (qty <= 0) {
            throw invalid_argument("Sale quantity must be positive.");
        }
        if (!isValidDate(date)) {
            throw invalid_argument("Date must be in YYYY-MM-DD format.");
        }

        int bIdx = findBatchIndex(batchId);
        if (bIdx == -1) {
            throw runtime_error("Batch not found.");
        }
        if (batches[bIdx].quantity < qty) {
            throw runtime_error("Not enough stock in this batch.");
        }

        int mIdx = findMedIndex(batches[bIdx].medicineId);
        if (mIdx == -1) {
            throw runtime_error("Linked medicine not found.");
        }

        batches[bIdx].quantity -= qty;

        Sale s;
        s.saleId = nextSaleId++;
        s.batchId = batchId;
        s.medicineId = meds[mIdx].getId();
        s.quantity = qty;
        s.total = qty * meds[mIdx].getPrice();
        s.date = date;
        sales.push_back(s);

        addAudit("SALE", date, batchId, -qty);
        cout << "Sale #" << s.saleId << " recorded | Total: Rs."
             << fixed << setprecision(2) << s.total << '\n';
    }

    void showMedicinesSorted() const {
        if (meds.empty()) {
            cout << "No medicines available.\n";
            return;
        }

        vector<Medicine> sorted = meds;
        sort(sorted.begin(), sorted.end(), [](const Medicine& a, const Medicine& b) {
            return a.getName() < b.getName();
        });

        cout << "\n--- Medicines (Sorted by Name) ---\n";
        for (int i = 0; i < (int)sorted.size(); i++) {
            sorted[i].printInfo(getMedStock(sorted[i].getId()));
        }
    }

    void showAlertsAndReports() const {
        string today, nearDate;
        cout << "Today's Date (YYYY-MM-DD): ";
        getline(cin, today);
        cout << "Near-Expiry Cutoff Date (YYYY-MM-DD): ";
        getline(cin, nearDate);

        if (!isValidDate(today) || !isValidDate(nearDate)) {
            throw invalid_argument("Dates must be in YYYY-MM-DD format.");
        }

        cout << "\n--- Expiry & Near-Expiry Report ---\n";
        bool anyExp = false;
        for (int i = 0; i < (int)batches.size(); i++) {
            if (batches[i].quantity <= 0) continue;
            if (batches[i].expiryDate < today) {
                cout << "[EXPIRED] Batch #" << batches[i].batchId
                     << " | Med ID: " << batches[i].medicineId
                     << " | Qty: " << batches[i].quantity
                     << " | Exp: " << batches[i].expiryDate << '\n';
                anyExp = true;
            } else if (batches[i].expiryDate <= nearDate) {
                cout << "[NEAR EXPIRY] Batch #" << batches[i].batchId
                     << " | Med ID: " << batches[i].medicineId
                     << " | Qty: " << batches[i].quantity
                     << " | Exp: " << batches[i].expiryDate << '\n';
                anyExp = true;
            }
        }
        if (!anyExp) cout << "No expired or near-expiry batches.\n";

        cout << "\n--- Low Stock Report ---\n";
        bool anyLow = false;
        for (int i = 0; i < (int)meds.size(); i++) {
            int stock = getMedStock(meds[i].getId());
            if (stock <= meds[i].getReorderLevel()) {
                cout << meds[i].getName() << " (ID: " << meds[i].getId() << ") | Stock: "
                     << stock << " | Reorder: " << meds[i].getReorderLevel() << '\n';
                anyLow = true;
            }
        }
        if (!anyLow) cout << "No low-stock medicines.\n";

        cout << "\n--- Summary & Audit ---\n";
        cout << "Total Batch Units (Recursive): " << totalBatchUnitsRecursive(0) << '\n';
        cout << "Total Sales: " << sales.size() << " | Audit Entries: " << logs.size() << '\n';
        for (int i = 0; i < (int)logs.size(); i++) {
            cout << logs[i].date << " | " << logs[i].action
                 << " | Batch #" << logs[i].batchId
                 << " | Change: " << logs[i].changeQty << '\n';
        }
    }

    void saveTextReport() const {
        string filename;
        cout << "Enter text filename (e.g., report.txt): ";
        getline(cin, filename);

        if (isBlank(filename)) {
            throw invalid_argument("Filename cannot be empty.");
        }
        ofstream out(filename.c_str());
        if (!out) {
            throw runtime_error("Could not open text file for writing.");
        }

        out << "PHARMACY INVENTORY REPORT\n";
        out << "-------------------------\n";
        for (int i = 0; i < (int)meds.size(); i++) {
            out << meds[i].getId() << " | " << meds[i].getName() << " | " << meds[i].getCategory()
                << " | Stock: " << getMedStock(meds[i].getId())
                << " | Price: Rs." << fixed << setprecision(2) << meds[i].getPrice() << "\n";
        }
        out << "\nSales Count: " << sales.size() << "\n";
        out.close();
        cout << "Saved report to " << filename << '\n';
    }

    void saveBatchesBinary() const {
        string filename;
        cout << "Enter binary filename (e.g., batches.bin): ";
        getline(cin, filename);

        if (isBlank(filename)) {
            throw invalid_argument("Filename cannot be empty.");
        }
        ofstream out(filename.c_str(), ios::binary);
        if (!out) {
            throw runtime_error("Could not open binary file for writing.");
        }

        int count = (int)batches.size();
        out.write((char*)&count, sizeof(count));
        for (int i = 0; i < count; i++) {
            out.write((char*)&batches[i].batchId, sizeof(batches[i].batchId));
            out.write((char*)&batches[i].medicineId, sizeof(batches[i].medicineId));
            out.write((char*)&batches[i].supplierId, sizeof(batches[i].supplierId));
            out.write((char*)&batches[i].quantity, sizeof(batches[i].quantity));

            int rLen = (int)batches[i].receivedDate.size();
            out.write((char*)&rLen, sizeof(rLen));
            out.write(batches[i].receivedDate.c_str(), rLen);

            int eLen = (int)batches[i].expiryDate.size();
            out.write((char*)&eLen, sizeof(eLen));
            out.write(batches[i].expiryDate.c_str(), eLen);
        }

        out.close();
        cout << "Saved batches to " << filename << '\n';
    }