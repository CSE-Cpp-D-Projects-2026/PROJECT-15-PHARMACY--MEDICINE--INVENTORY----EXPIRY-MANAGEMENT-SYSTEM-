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

// FIX: checks digits, real month (1-12) and real day (including leap years)
bool isValidDate(const string& d) {
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (d[i] < '0' || d[i] > '9') return false;
    }
    int year = stoi(d.substr(0, 4));
    int month = stoi(d.substr(5, 2));
    int day = stoi(d.substr(8, 2));
    if (year < 1900 || year > 2100 || month < 1 || month > 12 || day < 1) return false;

    int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (leap) daysInMonth[1] = 29;
    return day <= daysInMonth[month - 1];
}

// FIX: safe number input. Letters or blank input no longer break cin
// or leave variables uninitialised; a clear error is thrown instead.
int readInt(const string& prompt) {
    string line;
    cout << prompt;
    if (!getline(cin, line)) {
        throw runtime_error("Input ended unexpectedly.");
    }
    try {
        size_t pos = 0;
        int value = stoi(line, &pos);
        while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t')) pos++;
        if (pos != line.size()) throw invalid_argument("extra characters");
        return value;
    } catch (const exception&) {
        throw invalid_argument("Please enter a valid whole number.");
    }
}

double readDouble(const string& prompt) {
    string line;
    cout << prompt;
    if (!getline(cin, line)) {
        throw runtime_error("Input ended unexpectedly.");
    }
    try {
        size_t pos = 0;
        double value = stod(line, &pos);
        while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t')) pos++;
        if (pos != line.size()) throw invalid_argument("extra characters");
        if (!(value > -1e12 && value < 1e12)) throw invalid_argument("out of range");
        return value;
    } catch (const exception&) {
        throw invalid_argument("Please enter a valid number.");
    }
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

        id = readInt("Medicine ID: ");

        cout << "Name: ";
        getline(cin, name);
        cout << "Category: ";
        getline(cin, cat);
        cout << "Unit (e.g., Strip, Bottle): ";
        getline(cin, unit);
        price = readDouble("Price (Rs.): ");
        reorder = readInt("Reorder Level: ");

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
        int id = readInt("Enter Medicine ID to update: ");

        int idx = findMedIndex(id);
        if (idx == -1) {
            throw runtime_error("Medicine not found.");
        }

        double newPrice;
        int newReorder;
        string newName, newCat, newUnit;

        cout << "New Name: ";
        getline(cin, newName);
        cout << "New Category: ";
        getline(cin, newCat);
        cout << "New Unit: ";
        getline(cin, newUnit);
        newPrice = readDouble("New Price (Rs.): ");
        newReorder = readInt("New Reorder Level: ");

        if (isBlank(newName) || isBlank(newCat) || isBlank(newUnit) ||
            newPrice <= 0 || newReorder < 0) {
            throw invalid_argument("Invalid updated values.");
        }

        meds[idx].updateDetails(newName, newCat, newUnit, newPrice, newReorder);
        cout << "Medicine updated.\n";
    }

    void searchMedicine() const {
        int id = readInt("Enter Medicine ID: ");

        int idx = findMedIndex(id);
        if (idx == -1) {
            throw runtime_error("Medicine not found.");
        }

        meds[idx].printInfo(getMedStock(id));
    }

    void addSupplier() {
        Supplier s;
        s.id = readInt("Supplier ID: ");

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
        b.batchId = readInt("Batch ID: ");
        b.medicineId = readInt("Medicine ID: ");
        b.supplierId = readInt("Supplier ID: ");
        b.quantity = readInt("Quantity: ");

        cout << "Received Date (YYYY-MM-DD): ";
        getline(cin, b.receivedDate);
        cout << "Expiry Date (YYYY-MM-DD): ";
        getline(cin, b.expiryDate);

        if (b.batchId <= 0 || b.quantity <= 0) {
            throw invalid_argument("Batch ID and quantity must be positive.");
        }
        if (!isValidDate(b.receivedDate) || !isValidDate(b.expiryDate)) {
            throw invalid_argument("Dates must be valid and in YYYY-MM-DD format.");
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

        batchId = readInt("Batch ID: ");
        newQty = readInt("New Quantity: ");
        cout << "Adjustment Date (YYYY-MM-DD): ";
        getline(cin, date);

        if (newQty < 0) {
            throw invalid_argument("Quantity cannot be negative.");
        }
        if (!isValidDate(date)) {
            throw invalid_argument("Date must be valid and in YYYY-MM-DD format.");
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

        batchId = readInt("Batch ID: ");
        qty = readInt("Quantity to sell: ");
        cout << "Sale Date (YYYY-MM-DD): ";
        getline(cin, date);

        if (qty <= 0) {
            throw invalid_argument("Sale quantity must be positive.");
        }
        if (!isValidDate(date)) {
            throw invalid_argument("Date must be valid and in YYYY-MM-DD format.");
        }

        int bIdx = findBatchIndex(batchId);
        if (bIdx == -1) {
            throw runtime_error("Batch not found.");
        }
        // FIX: expired medicine can no longer be sold
        if (batches[bIdx].expiryDate < date) {
            throw runtime_error("This batch has expired and cannot be sold.");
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
            throw invalid_argument("Dates must be valid and in YYYY-MM-DD format.");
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

    // NEW: reads back the binary file written by saveBatchesBinary()
    void loadBatchesBinary() {
        string filename;
        cout << "Enter binary filename to load (e.g., batches.bin): ";
        getline(cin, filename);

        if (isBlank(filename)) {
            throw invalid_argument("Filename cannot be empty.");
        }
        ifstream in(filename.c_str(), ios::binary);
        if (!in) {
            throw runtime_error("Binary file not found or could not be opened.");
        }

        int count = 0;
        in.read((char*)&count, sizeof(count));
        if (!in || count < 0 || count > 100000) {
            throw runtime_error("Binary file is corrupt (bad record count).");
        }

        vector<Batch> loaded;
        for (int i = 0; i < count; i++) {
            Batch b;
            in.read((char*)&b.batchId, sizeof(b.batchId));
            in.read((char*)&b.medicineId, sizeof(b.medicineId));
            in.read((char*)&b.supplierId, sizeof(b.supplierId));
            in.read((char*)&b.quantity, sizeof(b.quantity));

            int rLen = 0;
            in.read((char*)&rLen, sizeof(rLen));
            if (!in || rLen != 10) throw runtime_error("Binary file is corrupt (bad date).");
            b.receivedDate.resize(rLen);
            in.read(&b.receivedDate[0], rLen);

            int eLen = 0;
            in.read((char*)&eLen, sizeof(eLen));
            if (!in || eLen != 10) throw runtime_error("Binary file is corrupt (bad date).");
            b.expiryDate.resize(eLen);
            in.read(&b.expiryDate[0], eLen);

            if (!in) throw runtime_error("Binary file ended unexpectedly.");
            loaded.push_back(b);
        }

        batches.swap(loaded);
        cout << "Loaded " << count << " batches from " << filename << '\n';
    }

    void displayBatches() const {
        if (batches.empty()) { cout << "No batches available.\n"; return; }
        cout << "\n--- Batch Records ---\n";
        for (const Batch& b : batches) {
            cout << "Batch #" << b.batchId << " | Medicine ID: " << b.medicineId
                 << " | Supplier ID: " << b.supplierId << " | Qty: " << b.quantity
                 << " | Received: " << b.receivedDate << " | Expiry: " << b.expiryDate << '\n';
        }
    }

    void searchBatch() const {
        int id = readInt("Enter Batch ID: ");
        int idx = findBatchIndex(id);
        if (idx == -1) throw runtime_error("Batch not found.");
        const Batch& b = batches[idx];
        cout << "Batch #" << b.batchId << " | Medicine ID: " << b.medicineId
             << " | Supplier ID: " << b.supplierId << " | Qty: " << b.quantity
             << " | Received: " << b.receivedDate << " | Expiry: " << b.expiryDate << '\n';
    }

    void modifyBatch() {
        int id, qty; string received, expiry;
        id = readInt("Batch ID to modify: ");
        int idx = findBatchIndex(id);
        if (idx == -1) throw runtime_error("Batch not found.");
        qty = readInt("New quantity: ");
        cout << "New received date (YYYY-MM-DD): "; getline(cin, received);
        cout << "New expiry date (YYYY-MM-DD): "; getline(cin, expiry);
        if (qty < 0 || !isValidDate(received) || !isValidDate(expiry) || expiry < received)
            throw invalid_argument("Invalid quantity or dates.");
        int diff = qty - batches[idx].quantity;
        batches[idx].quantity = qty;
        batches[idx].receivedDate = received;
        batches[idx].expiryDate = expiry;
        addAudit("BATCH_MODIFY", received, id, diff);
        cout << "Batch updated.\n";
    }

    void displaySales() const {
        if (sales.empty()) { cout << "No sales recorded.\n"; return; }
        cout << "\n--- Sales Records ---\n";
        for (const Sale& s : sales)
            cout << "Sale #" << s.saleId << " | Batch #" << s.batchId
                 << " | Medicine ID: " << s.medicineId << " | Qty: " << s.quantity
                 << " | Total: Rs." << fixed << setprecision(2) << s.total
                 << " | Date: " << s.date << '\n';
    }

    void saveAllData() const {
        // Field-wise text persistence for medicines, suppliers, batches, sales, and audit log.
        ofstream out("pharmacy_data.txt");
        if (!out) throw runtime_error("Could not open pharmacy_data.txt for writing.");
        out << meds.size() << '\n';
        for (const Medicine& m : meds)
            out << m.getId() << '\n' << m.getName() << '\n' << m.getCategory() << '\n'
                << m.getUnit() << '\n' << m.getPrice() << '\n' << m.getReorderLevel() << '\n';
        out << sups.size() << '\n';
        for (const Supplier& s : sups) out << s.id << '\n' << s.name << '\n' << s.phone << '\n';
        out << batches.size() << '\n';
        for (const Batch& b : batches)
            out << b.batchId << '\n' << b.medicineId << '\n' << b.supplierId << '\n' << b.quantity
                << '\n' << b.receivedDate << '\n' << b.expiryDate << '\n';
        out << sales.size() << '\n';
        for (const Sale& s : sales)
            out << s.saleId << '\n' << s.batchId << '\n' << s.medicineId << '\n' << s.quantity
                << '\n' << s.total << '\n' << s.date << '\n';
        out << logs.size() << '\n';
        for (const AuditLog& l : logs)
            out << l.action << '\n' << l.date << '\n' << l.batchId << '\n' << l.changeQty << '\n';
        if (!out) throw runtime_error("Failure while writing pharmacy_data.txt.");
        cout << "All records saved.\n";
    }

    void loadAllData() {
        ifstream in("pharmacy_data.txt");
        if (!in) { cout << "No saved data found; starting empty.\n"; return; }
        vector<Medicine> loadedMeds; vector<Supplier> loadedSups;
        vector<Batch> loadedBatches; vector<Sale> loadedSales; vector<AuditLog> loadedLogs;
        int n;
        if (!(in >> n) || n < 0 || n > 100000) throw runtime_error("Invalid medicine count.");
        in.ignore(1000, '\n');
        for (int i = 0; i < n; i++) {
            int id, reorder; double price; string name, cat, unit;
            if (!(in >> id)) throw runtime_error("Corrupt medicine data.");
            in.ignore(1000, '\n');
            getline(in, name); getline(in, cat); getline(in, unit);
            if (!(in >> price >> reorder)) throw runtime_error("Corrupt medicine data.");
            in.ignore(1000, '\n');
            loadedMeds.push_back(Medicine(id, name, cat, unit, price, reorder));
        }
        if (!(in >> n) || n < 0 || n > 100000) throw runtime_error("Invalid supplier count.");
        in.ignore(1000, '\n');
        for (int i = 0; i < n; i++) {
            Supplier s;
            if (!(in >> s.id)) throw runtime_error("Corrupt supplier data.");
            in.ignore(1000, '\n');
            getline(in, s.name); getline(in, s.phone);
            loadedSups.push_back(s);
        }
        if (!(in >> n) || n < 0 || n > 100000) throw runtime_error("Invalid batch count.");
        in.ignore(1000, '\n');
        for (int i = 0; i < n; i++) {
            Batch b;
            if (!(in >> b.batchId >> b.medicineId >> b.supplierId >> b.quantity))
                throw runtime_error("Corrupt batch data.");
            in.ignore(1000, '\n');
            getline(in, b.receivedDate); getline(in, b.expiryDate);
            loadedBatches.push_back(b);
        }
        if (!(in >> n) || n < 0 || n > 100000) throw runtime_error("Invalid sales count.");
        in.ignore(1000, '\n');
        int maxSale = 0;
        for (int i = 0; i < n; i++) {
            Sale s;
            if (!(in >> s.saleId >> s.batchId >> s.medicineId >> s.quantity >> s.total))
                throw runtime_error("Corrupt sales data.");
            in.ignore(1000, '\n');
            getline(in, s.date);
            maxSale = max(maxSale, s.saleId);
            loadedSales.push_back(s);
        }
        if (!(in >> n) || n < 0 || n > 100000) throw runtime_error("Invalid audit count.");
        in.ignore(1000, '\n');
        for (int i = 0; i < n; i++) {
            AuditLog l;
            getline(in, l.action); getline(in, l.date);
            if (!(in >> l.batchId >> l.changeQty)) throw runtime_error("Corrupt audit data.");
            in.ignore(1000, '\n');
            loadedLogs.push_back(l);
        }
        meds.swap(loadedMeds); sups.swap(loadedSups); batches.swap(loadedBatches);
        sales.swap(loadedSales); logs.swap(loadedLogs); nextSaleId = maxSale + 1;
        cout << "Saved records loaded successfully.\n";
    }
};

int main() {
    PharmacyInventory pharmacy;
    try { pharmacy.loadAllData(); }
    catch (const exception& e) { cerr << "Load error: " << e.what() << '\n'; }

    int choice = 0;
    do {
        cout << "\n===== PHARMACY MEDICINE INVENTORY SYSTEM =====\n"
             << "1. Add medicine\n2. Update medicine\n3. Search medicine\n4. Add supplier\n"
             << "5. Receive batch\n6. Adjust stock\n7. Record sale\n8. Medicines sorted by name\n"
             << "9. Expiry/low-stock/audit reports\n10. Save text report\n11. Save batches binary\n"
             << "12. Display batches\n13. Search batch\n14. Modify batch\n15. Display sales\n"
             << "16. Save all data\n17. Load batches binary\n18. Exit\nChoice: ";
        if (!(cin >> choice)) {
            if (cin.eof()) { cout << "\nInput ended. Exiting...\n"; break; }
            cin.clear(); cin.ignore(10000, '\n');
            cout << "Invalid menu input.\n";
            choice = 0;
            continue;
        }
        cin.ignore(10000, '\n');
        try {
            switch (choice) {
                case 1: pharmacy.addMedicine(); break;
                case 2: pharmacy.updateMedicine(); break;
                case 3: pharmacy.searchMedicine(); break;
                case 4: pharmacy.addSupplier(); break;
                case 5: pharmacy.receiveBatch(); break;
                case 6: pharmacy.adjustStock(); break;
                case 7: pharmacy.recordSale(); break;
                case 8: pharmacy.showMedicinesSorted(); break;
                case 9: pharmacy.showAlertsAndReports(); break;
                case 10: pharmacy.saveTextReport(); break;
                case 11: pharmacy.saveBatchesBinary(); break;
                case 12: pharmacy.displayBatches(); break;
                case 13: pharmacy.searchBatch(); break;
                case 14: pharmacy.modifyBatch(); break;
                case 15: pharmacy.displaySales(); break;
                case 16: pharmacy.saveAllData(); break;
                case 17: pharmacy.loadBatchesBinary(); break;
                case 18: pharmacy.saveAllData(); cout << "Exiting...\n"; break;
                default: cout << "Invalid menu option. Choose 1-18.\n";
            }
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
    } while (choice != 18);
    return 0;
}