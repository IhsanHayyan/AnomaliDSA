/*
 * ============================================================
 *  MIXUE ICE CREAM & TEA MANAGEMENT SYSTEM
 *  CSEB3213 / CSEB324 / CSNB344  -  Data Structures & Algorithms
 *  Sem 2, 2025/2026
 * ============================================================
 *
 *  DATA STRUCTURES USED
 *  --------------------
 *  1. Singly Linked List  - Menu item catalogue
 *  2. Stack (array-based) - Order history / undo last order
 *  3. Queue (circular)    - Active order queue (FIFO preparation)
 *
 *  ALGORITHMS
 *  ----------
 *  Sorting  : Bubble Sort (by price) & Selection Sort (by name)
 *  Searching: Linear Search (by name) & Binary Search (by ID)
 *
 *  FILE I/O  (mixue.txt)
 *  ---------------------
 *  All state is persisted to a single file "mixue.txt".
 *  The file has three sections separated by sentinel lines:
 *
 *    [MENU]
 *    id|name|category|price|stock
 *    ...
 *    [QUEUE]
 *    orderId|customerName|itemName|quantity|totalPrice|status
 *    ...
 *    [HISTORY]
 *    orderId|customerName|itemName|quantity|totalPrice|status
 *    ...
 *
 *  Every mutating operation (add, update, remove, enqueue,
 *  dequeue, push, pop, sort) rewrites the file immediately so
 *  the on-disk copy is always in sync with memory.
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <algorithm>
using namespace std;

// ---------------------------------------------------------
//  CONSTANTS
// ---------------------------------------------------------
const int    MAX_ORDERS   = 50;
const int    MAX_MENU_ARR = 100;
const string DATA_FILE    = "mixue.txt";

// ---------------------------------------------------------
//  STRUCTS
// ---------------------------------------------------------

struct MenuItem {
    int       id;
    string    name;
    string    category;
    double    price;
    int       stock;
    MenuItem* next;
};

struct Order {
    int    orderId;
    string customerName;
    string itemName;
    int    quantity;
    double totalPrice;
    string status;
};

// ---------------------------------------------------------
//  FORWARD DECLARATIONS
// ---------------------------------------------------------
class MenuLinkedList;
class OrderStack;
class OrderQueue;

void saveAll(const MenuLinkedList&, const OrderStack&, const OrderQueue&);

// ---------------------------------------------------------
//  LINKED LIST  -  Menu Catalogue
// ---------------------------------------------------------

class MenuLinkedList {
private:
    MenuItem* head;
    int       size;
    int       nextId;

public:
    MenuLinkedList() : head(nullptr), size(0), nextId(1) {}

    // ADD
    void addItem(const string& name, const string& category,
                 double price, int stock,
                 bool fromFile = false, int forceId = -1) {
        int useId = (fromFile && forceId > 0) ? forceId : nextId;
        if (useId >= nextId) nextId = useId + 1;

        MenuItem* newNode = new MenuItem{useId, name, category, price, stock, nullptr};
        if (!head) { head = newNode; }
        else {
            MenuItem* cur = head;
            while (cur->next) cur = cur->next;
            cur->next = newNode;
        }
        size++;
        if (!fromFile)
            cout << "\n[Menu] '" << name << "' added (ID " << useId << ").\n";
    }

    // UPDATE
    bool updateItem(int id, double newPrice, int newStock) {
        MenuItem* cur = head;
        while (cur) {
            if (cur->id == id) {
                cur->price = newPrice;
                cur->stock = newStock;
                cout << "\n[Menu] Item ID " << id << " updated.\n";
                return true;
            }
            cur = cur->next;
        }
        cout << "\n[Menu] Item ID " << id << " not found.\n";
        return false;
    }

    // REMOVE
    bool removeItem(int id) {
        if (!head) return false;
        if (head->id == id) {
            MenuItem* tmp = head;
            head = head->next;
            cout << "\n[Menu] '" << tmp->name << "' removed.\n";
            delete tmp; size--; return true;
        }
        MenuItem* cur = head;
        while (cur->next && cur->next->id != id) cur = cur->next;
        if (cur->next) {
            MenuItem* tmp = cur->next;
            cur->next = tmp->next;
            cout << "\n[Menu] '" << tmp->name << "' removed.\n";
            delete tmp; size--; return true;
        }
        cout << "\n[Menu] Item ID " << id << " not found.\n";
        return false;
    }

    // LINEAR SEARCH by name
    MenuItem* linearSearch(const string& name) const {
        MenuItem* cur = head;
        while (cur) {
            string a = cur->name, b = name;
            transform(a.begin(), a.end(), a.begin(), ::tolower);
            transform(b.begin(), b.end(), b.begin(), ::tolower);
            if (a == b) return cur;
            cur = cur->next;
        }
        return nullptr;
    }

    // Copy list to pointer array
    int toArray(MenuItem* arr[], int maxSize) const {
        int i = 0;
        MenuItem* cur = head;
        while (cur && i < maxSize) { arr[i++] = cur; cur = cur->next; }
        return i;
    }

    // BUBBLE SORT by price
    void bubbleSortByPrice() {
        if (!head || !head->next) return;
        bool swapped;
        do {
            swapped = false;
            MenuItem* cur = head;
            while (cur->next) {
                if (cur->price > cur->next->price) {
                    swap(cur->id,       cur->next->id);
                    swap(cur->name,     cur->next->name);
                    swap(cur->category, cur->next->category);
                    swap(cur->price,    cur->next->price);
                    swap(cur->stock,    cur->next->stock);
                    swapped = true;
                }
                cur = cur->next;
            }
        } while (swapped);
        cout << "\n[Sort] Menu sorted by price (ascending).\n";
    }

    // SELECTION SORT by name
    void selectionSortByName() {
        for (MenuItem* i = head; i; i = i->next) {
            MenuItem* minNode = i;
            for (MenuItem* j = i->next; j; j = j->next) {
                string a = j->name, b = minNode->name;
                transform(a.begin(),a.end(),a.begin(),::tolower);
                transform(b.begin(),b.end(),b.begin(),::tolower);
                if (a < b) minNode = j;
            }
            if (minNode != i) {
                swap(i->id,       minNode->id);
                swap(i->name,     minNode->name);
                swap(i->category, minNode->category);
                swap(i->price,    minNode->price);
                swap(i->stock,    minNode->stock);
            }
        }
        cout << "\n[Sort] Menu sorted by name (A-Z).\n";
    }

    // BINARY SEARCH by ID
    MenuItem* binarySearchById(int targetId) {
        MenuItem* arr[MAX_MENU_ARR];
        int n = toArray(arr, MAX_MENU_ARR);
        for (int i = 0; i < n-1; i++)
            for (int j = 0; j < n-i-1; j++)
                if (arr[j]->id > arr[j+1]->id) swap(arr[j], arr[j+1]);
        int lo = 0, hi = n - 1;
        while (lo <= hi) {
            int mid = (lo + hi) / 2;
            if (arr[mid]->id == targetId) return arr[mid];
            else if (arr[mid]->id < targetId) lo = mid + 1;
            else hi = mid - 1;
        }
        return nullptr;
    }

    // DISPLAY to console
    void display() const {
        if (!head) { cout << "\n  (Menu is empty)\n"; return; }
        cout << "\n" << string(65, '=') << "\n";
        cout << left << setw(5)  << "ID"
             << setw(22) << "Name"
             << setw(14) << "Category"
             << setw(10) << "Price(RM)"
             << "Stock\n";
        cout << string(65, '-') << "\n";
        MenuItem* cur = head;
        while (cur) {
            cout << left << setw(5)  << cur->id
                 << setw(22) << cur->name
                 << setw(14) << cur->category
                 << setw(10) << fixed << setprecision(2) << cur->price
                 << cur->stock << "\n";
            cur = cur->next;
        }
        cout << string(65, '=') << "\n";
    }

    // WRITE [MENU] section to an open ofstream
    void writeToFile(ofstream& out) const {
        out << "[MENU]\n";
        MenuItem* cur = head;
        while (cur) {
            out << cur->id       << "|"
                << cur->name     << "|"
                << cur->category << "|"
                << fixed << setprecision(2) << cur->price << "|"
                << cur->stock    << "\n";
            cur = cur->next;
        }
    }

    MenuItem* getHead() const { return head; }
    int getSize()       const { return size;  }

    ~MenuLinkedList() {
        MenuItem* cur = head;
        while (cur) { MenuItem* tmp = cur->next; delete cur; cur = tmp; }
    }
};

// ---------------------------------------------------------
//  STACK  -  Order History (LIFO / Undo)
// ---------------------------------------------------------

class OrderStack {
private:
    Order arr[MAX_ORDERS];
    int   top;
    int   nextOrderId;

public:
    OrderStack() : top(-1), nextOrderId(1001) {}

    bool isEmpty() const { return top == -1; }
    bool isFull()  const { return top == MAX_ORDERS - 1; }

    // PUSH
    void push(const string& customer, const string& item,
              int qty, double total) {
        if (isFull()) { cout << "\n[Stack] History full.\n"; return; }
        arr[++top] = {nextOrderId++, customer, item, qty, total, "Completed"};
        cout << "\n[Stack] Order #" << arr[top].orderId << " saved to history.\n";
    }

    // PUSH from file (silent, preserves original ID)
    void pushFromFile(int oid, const string& customer, const string& item,
                      int qty, double total, const string& status) {
        if (isFull()) return;
        arr[++top] = {oid, customer, item, qty, total, status};
        if (oid >= nextOrderId) nextOrderId = oid + 1;
    }

    // POP / UNDO
    Order pop() {
        if (isEmpty()) { cout << "\n[Stack] No order to undo.\n"; return {}; }
        Order o = arr[top--];
        cout << "\n[Stack] Order #" << o.orderId << " removed from history (undo).\n";
        return o;
    }

    Order peek() const { return isEmpty() ? Order{} : arr[top]; }

    void display() const {
        if (isEmpty()) { cout << "\n  (No order history)\n"; return; }
        cout << "\n-- Order History (most recent first) --\n";
        for (int i = top; i >= 0; i--) {
            cout << "  #" << arr[i].orderId
                 << "  " << left << setw(16) << arr[i].customerName
                 << setw(20) << arr[i].itemName
                 << "x"  << arr[i].quantity
                 << "  RM" << fixed << setprecision(2) << arr[i].totalPrice << "\n";
        }
    }

    // WRITE [HISTORY] section to an open ofstream
    void writeToFile(ofstream& out) const {
        out << "[HISTORY]\n";
        for (int i = 0; i <= top; i++) {
            out << arr[i].orderId      << "|"
                << arr[i].customerName << "|"
                << arr[i].itemName     << "|"
                << arr[i].quantity     << "|"
                << fixed << setprecision(2) << arr[i].totalPrice << "|"
                << arr[i].status       << "\n";
        }
    }
};

// ---------------------------------------------------------
//  QUEUE  -  Active Preparation Queue (FIFO)
// ---------------------------------------------------------

class OrderQueue {
private:
    Order arr[MAX_ORDERS];
    int   front, rear, count;
    int   nextOrderId;

public:
    OrderQueue() : front(0), rear(-1), count(0), nextOrderId(2001) {}

    bool isEmpty() const { return count == 0; }
    bool isFull()  const { return count == MAX_ORDERS; }

    // ENQUEUE
    void enqueue(const string& customer, const string& item,
                 int qty, double total) {
        if (isFull()) { cout << "\n[Queue] Queue full!\n"; return; }
        rear = (rear + 1) % MAX_ORDERS;
        arr[rear] = {nextOrderId++, customer, item, qty, total, "Pending"};
        count++;
        cout << "\n[Queue] Order #" << arr[rear].orderId << " added to prep queue.\n";
    }

    // ENQUEUE from file (silent, preserves original ID)
    void enqueueFromFile(int oid, const string& customer, const string& item,
                         int qty, double total, const string& status) {
        if (isFull()) return;
        rear = (rear + 1) % MAX_ORDERS;
        arr[rear] = {oid, customer, item, qty, total, status};
        count++;
        if (oid >= nextOrderId) nextOrderId = oid + 1;
    }

    // DEQUEUE
    Order dequeue() {
        if (isEmpty()) { cout << "\n[Queue] Queue is empty.\n"; return {}; }
        Order o = arr[front];
        front = (front + 1) % MAX_ORDERS;
        count--;
        cout << "\n[Queue] Order #" << o.orderId
             << " ('" << o.itemName << "') completed!\n";
        return o;
    }

    void display() const {
        if (isEmpty()) { cout << "\n  (Preparation queue is empty)\n"; return; }
        cout << "\n-- Active Preparation Queue --\n";
        for (int i = 0; i < count; i++) {
            int idx = (front + i) % MAX_ORDERS;
            cout << "  [" << (i+1) << "] #" << arr[idx].orderId
                 << "  " << left << setw(16) << arr[idx].customerName
                 << setw(20) << arr[idx].itemName
                 << "x"  << arr[idx].quantity
                 << "  RM" << fixed << setprecision(2) << arr[idx].totalPrice << "\n";
        }
    }

    // WRITE [QUEUE] section to an open ofstream
    void writeToFile(ofstream& out) const {
        out << "[QUEUE]\n";
        for (int i = 0; i < count; i++) {
            int idx = (front + i) % MAX_ORDERS;
            out << arr[idx].orderId      << "|"
                << arr[idx].customerName << "|"
                << arr[idx].itemName     << "|"
                << arr[idx].quantity     << "|"
                << fixed << setprecision(2) << arr[idx].totalPrice << "|"
                << arr[idx].status       << "\n";
        }
    }

    int getCount() const { return count; }
};

// ---------------------------------------------------------
//  FILE I/O  -  saveAll & loadAll
// ---------------------------------------------------------

/*
 * saveAll()
 * Rewrites mixue.txt from scratch with three labelled sections.
 * Called after every mutating operation so disk stays in sync.
 */
void saveAll(const MenuLinkedList& menu,
             const OrderStack&     history,
             const OrderQueue&     queue) {
    ofstream out(DATA_FILE);
    if (!out) {
        cerr << "\n[File] ERROR: Cannot open " << DATA_FILE << " for writing.\n";
        return;
    }
    menu.writeToFile(out);
    queue.writeToFile(out);
    history.writeToFile(out);
    out.close();
    cout << "[File] Data saved to " << DATA_FILE << ".\n";
}

/*
 * loadAll()
 * Reads mixue.txt and rebuilds menu, queue, and history in memory.
 * Returns true if the file existed and was parsed; false on first run.
 *
 * File format per line inside each section:
 *   [MENU]    -> id|name|category|price|stock
 *   [QUEUE]   -> orderId|customerName|itemName|quantity|totalPrice|status
 *   [HISTORY] -> orderId|customerName|itemName|quantity|totalPrice|status
 */
bool loadAll(MenuLinkedList& menu, OrderStack& history, OrderQueue& queue) {
    ifstream in(DATA_FILE);
    if (!in) return false;

    string line, section;
    while (getline(in, line)) {
        if (line.empty()) continue;

        if (line == "[MENU]")    { section = "MENU";    continue; }
        if (line == "[QUEUE]")   { section = "QUEUE";   continue; }
        if (line == "[HISTORY]") { section = "HISTORY"; continue; }

        stringstream ss(line);
        string token;
        vector<string> f;
        while (getline(ss, token, '|')) f.push_back(token);

        if (section == "MENU" && f.size() == 5) {
            menu.addItem(f[1], f[2], stod(f[3]), stoi(f[4]), true, stoi(f[0]));
        }
        else if (section == "QUEUE" && f.size() == 6) {
            queue.enqueueFromFile(stoi(f[0]), f[1], f[2], stoi(f[3]), stod(f[4]), f[5]);
        }
        else if (section == "HISTORY" && f.size() == 6) {
            history.pushFromFile(stoi(f[0]), f[1], f[2], stoi(f[3]), stod(f[4]), f[5]);
        }
    }
    in.close();
    return true;
}

// ---------------------------------------------------------
//  SEED DATA  (first run only)
// ---------------------------------------------------------

void seedMenu(MenuLinkedList& menu) {
    menu.addItem("Strawberry Sundae", "Ice Cream", 5.50, 30);
    menu.addItem("Chocolate Cone",    "Ice Cream", 4.00, 25);
    menu.addItem("Mango Soft Serve",  "Ice Cream", 5.00, 20);
    menu.addItem("Lemon Tea",         "Tea",       4.50, 40);
    menu.addItem("Honey Milk Tea",    "Tea",       5.50, 35);
    menu.addItem("Taro Milk Tea",     "Tea",       6.00, 30);
    menu.addItem("Green Tea Latte",   "Tea",       6.50, 25);
    menu.addItem("Pearl (Boba)",      "Topping",   1.00, 100);
    menu.addItem("Red Bean",          "Topping",   0.80, 80);
    menu.addItem("Coconut Jelly",     "Topping",   0.90, 90);
}

// ---------------------------------------------------------
//  HELPERS
// ---------------------------------------------------------

void printBanner() {
    cout << "\n";
    cout << "  +==========================================+\n";
    cout << "  |   MIXUE ICE CREAM & TEA  -  POS System  |\n";
    cout << "  |      DSA Group Project  Sem 2 2025/26   |\n";
    cout << "  +==========================================+\n\n";
}

void printMainMenu() {
    cout << "\n---- MAIN MENU ------------------------------------\n";
    cout << "  1.  Display Menu\n";
    cout << "  2.  Add Menu Item\n";
    cout << "  3.  Update Menu Item\n";
    cout << "  4.  Remove Menu Item\n";
    cout << "  5.  Search Item  (Linear - by name)\n";
    cout << "  6.  Search Item  (Binary - by ID)\n";
    cout << "  7.  Sort Menu by Price  (Bubble Sort)\n";
    cout << "  8.  Sort Menu by Name   (Selection Sort)\n";
    cout << "---- ORDER MANAGEMENT -----------------------------\n";
    cout << "  9.  Place New Order\n";
    cout << "  10. Complete Next Order (dequeue)\n";
    cout << "  11. View Prep Queue\n";
    cout << "  12. View Order History\n";
    cout << "  13. Undo Last Completed Order\n";
    cout << "  0.  Exit\n";
    cout << "---------------------------------------------------\n";
    cout << "  Choice: ";
}

// ---------------------------------------------------------
//  MAIN
// ---------------------------------------------------------

int main() {
    MenuLinkedList menu;
    OrderStack     history;
    OrderQueue     prepQueue;

    printBanner();

    // Load from file or seed on first run
    if (loadAll(menu, history, prepQueue)) {
        cout << "  [File] Data loaded from " << DATA_FILE << ".\n";
        menu.display();
    } else {
        cout << "  [File] No existing data found. Seeding default menu...\n";
        seedMenu(menu);
        saveAll(menu, history, prepQueue);
    }

    int choice;
    do {
        printMainMenu();
        cin >> choice;
        cin.ignore();

        // 1. Display Menu
        if (choice == 1) {
            menu.display();

        // 2. Add Item
        } else if (choice == 2) {
            string name, cat; double price; int stock;
            cout << "  Name     : "; getline(cin, name);
            cout << "  Category : "; getline(cin, cat);
            cout << "  Price    : RM "; cin >> price;
            cout << "  Stock    : "; cin >> stock; cin.ignore();
            menu.addItem(name, cat, price, stock);
            saveAll(menu, history, prepQueue);

        // 3. Update Item
        } else if (choice == 3) {
            int id; double price; int stock;
            cout << "  Item ID  : "; cin >> id;
            cout << "  New Price: RM "; cin >> price;
            cout << "  New Stock: "; cin >> stock; cin.ignore();
            if (menu.updateItem(id, price, stock))
                saveAll(menu, history, prepQueue);

        // 4. Remove Item
        } else if (choice == 4) {
            int id;
            cout << "  Item ID to remove: "; cin >> id; cin.ignore();
            if (menu.removeItem(id))
                saveAll(menu, history, prepQueue);

        // 5. Linear Search by name
        } else if (choice == 5) {
            string name;
            cout << "  Search name: "; getline(cin, name);
            MenuItem* found = menu.linearSearch(name);
            if (found)
                cout << "\n  Found: [" << found->id << "] "
                     << found->name << "  RM"
                     << fixed << setprecision(2) << found->price
                     << "  Stock:" << found->stock << "\n";
            else
                cout << "\n  '" << name << "' not found.\n";

        // 6. Binary Search by ID
        } else if (choice == 6) {
            int id;
            cout << "  Search ID: "; cin >> id; cin.ignore();
            MenuItem* found = menu.binarySearchById(id);
            if (found)
                cout << "\n  Found: [" << found->id << "] "
                     << found->name << "  RM"
                     << fixed << setprecision(2) << found->price
                     << "  Stock:" << found->stock << "\n";
            else
                cout << "\n  ID " << id << " not found.\n";

        // 7. Bubble Sort by price
        } else if (choice == 7) {
            menu.bubbleSortByPrice();
            menu.display();
            saveAll(menu, history, prepQueue);

        // 8. Selection Sort by name
        } else if (choice == 8) {
            menu.selectionSortByName();
            menu.display();
            saveAll(menu, history, prepQueue);

        // 9. Place New Order
        } else if (choice == 9) {
            string customer, itemName; int qty;
            cout << "  Customer name : "; getline(cin, customer);
            cout << "  Item name     : "; getline(cin, itemName);
            MenuItem* item = menu.linearSearch(itemName);
            if (!item) { cout << "\n  Item not found.\n"; continue; }
            if (item->stock == 0) { cout << "\n  Item out of stock.\n"; continue; }
            cout << "  Quantity      : "; cin >> qty; cin.ignore();
            if (qty > item->stock) {
                cout << "\n  Only " << item->stock << " units available.\n";
                continue;
            }
            double total = item->price * qty;
            item->stock -= qty;
            prepQueue.enqueue(customer, item->name, qty, total);
            saveAll(menu, history, prepQueue);
            cout << "  Total: RM" << fixed << setprecision(2) << total << "\n";

        // 10. Complete Next Order
        } else if (choice == 10) {
            Order completed = prepQueue.dequeue();
            if (completed.orderId != 0) {
                history.push(completed.customerName, completed.itemName,
                             completed.quantity, completed.totalPrice);
                saveAll(menu, history, prepQueue);
            }

        // 11. View Prep Queue
        } else if (choice == 11) {
            prepQueue.display();

        // 12. View Order History
        } else if (choice == 12) {
            history.display();

        // 13. Undo Last Completed Order
        } else if (choice == 13) {
            Order undone = history.pop();
            if (undone.orderId != 0) {
                MenuItem* item = menu.linearSearch(undone.itemName);
                if (item) {
                    item->stock += undone.quantity;
                    cout << "[Menu] Stock for '" << item->name
                         << "' restored to " << item->stock << ".\n";
                }
                saveAll(menu, history, prepQueue);
            }

        } else if (choice != 0) {
            cout << "\n  Invalid choice. Try again.\n";
        }

    } while (choice != 0);

    saveAll(menu, history, prepQueue);
    cout << "\n  Thank you for using Mixue POS System. Bye!\n\n";
    return 0;
}
