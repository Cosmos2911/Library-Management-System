#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>

using namespace std;

string calculateDueDate() {
    auto now = chrono::system_clock::now();
    auto due_time = now + chrono::hours(24 * 14);
    time_t tt = chrono::system_clock::to_time_t(due_time);
    tm local_tm = *localtime(&tt);
    
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local_tm);
    return string(buffer);
}

class Book {
private:
    string title;
    string author;
    string isbn;
    bool is_checked_out;
    string due_date;
    string borrower_id;

public:
    Book(string t, string a, string i, bool checked_out = false, string date = "N/A", string b_id = "N/A") 
        : title(t), author(a), isbn(i), is_checked_out(checked_out), due_date(date), borrower_id(b_id) {}

    string getTitle() const { return title; }
    string getAuthor() const { return author; }
    string getISBN() const { return isbn; }
    bool isCheckedOut() const { return is_checked_out; }
    string getDueDate() const { return due_date; }
    string getBorrowerID() const { return borrower_id; }

    bool checkout(string b_id) {
        if (!is_checked_out) {
            is_checked_out = true;
            borrower_id = b_id;
            due_date = calculateDueDate();
            return true;
        }
        return false;
    }

    void returnItem() {
        is_checked_out = false;
        due_date = "N/A";
        borrower_id = "N/A";
    }
};

class User {
protected:
    string name;
    string user_id;

public:
    User(string n, string id) : name(n), user_id(id) {}
    virtual ~User() {}
    string getName() const { return name; }
    string getID() const { return user_id; }
    virtual void displayRole() const = 0; 
};

class Member : public User {
private:
    const int MAX_BORROW_LIMIT = 2;
    int current_borrowed;

public:
    Member(string n, string id) : User(n, id), current_borrowed(0) {}

    void displayRole() const override {
        cout << "[Member] " << name << " | ID: " << user_id << " | Borrowed: " << current_borrowed << "/" << MAX_BORROW_LIMIT << endl;
    }

    void borrowBook(Book& book) {
        if (current_borrowed >= MAX_BORROW_LIMIT) {
            cout << "Borrowing control triggered: " << name << " has reached the max limit of " << MAX_BORROW_LIMIT << " books." << endl;
            return;
        }
        if (book.checkout(user_id)) {
            current_borrowed++;
            cout << "Success: '" << book.getTitle() << "' borrowed. Due Date: " << book.getDueDate() << endl;
        } else {
            cout << "Error: Book is already checked out." << endl;
        }
    }

    void returnBook(Book& book) {
        if (book.getBorrowerID() == user_id) {
            book.returnItem();
            current_borrowed--;
            cout << "Success: '" << book.getTitle() << "' returned." << endl;
        } else {
            cout << "Error: You cannot return a book you did not borrow." << endl;
        }
    }
};

class Librarian : public User {
public:
    Librarian(string n, string id) : User(n, id) {}

    void displayRole() const override {
        cout << "[Librarian Admin] " << name << " | ID: " << user_id << endl;
    }
};

class Library {
private:
    vector<Book> catalog;
    const string DB_FILE = "library_db.csv";
    const string LOCK_FILE = "library_db.lock";

    bool lockDatabase() {
        ifstream checkLock(LOCK_FILE);
        if (checkLock.good()) {
            cout << "Database is currently locked by another process." << endl;
            return false; 
        }
        ofstream lock(LOCK_FILE);
        return true;
    }

    void unlockDatabase() {
        remove(LOCK_FILE.c_str());
    }

public:
    Library() {
        loadFromCSV();
    }

    ~Library() {
        saveToCSV();
    }

    void addBook(const Book& book) {
        catalog.push_back(book);
    }

    Book* searchByTitle(const string& title) {
        for (auto& book : catalog) {
            if (book.getTitle() == title) return &book;
        }
        return nullptr;
    }

    void displayCatalog() const {
        cout << string(105, '-') << endl;
        cout << left << setw(30) << "Title" 
             << setw(20) << "Author" 
             << setw(15) << "ISBN" 
             << setw(15) << "Status" 
             << setw(15) << "Due Date" 
             << setw(10) << "Borrower" << endl;
        cout << string(105, '-') << endl;

        for (const auto& book : catalog) {
            string status = book.isCheckedOut() ? "Checked Out" : "Available";
            cout << left << setw(30) << book.getTitle().substr(0, 28) 
                 << setw(20) << book.getAuthor().substr(0, 18) 
                 << setw(15) << book.getISBN() 
                 << setw(15) << status 
                 << setw(15) << book.getDueDate() 
                 << setw(10) << book.getBorrowerID() << endl;
        }
        cout << string(105, '-') << "\n" << endl;
    }

    void loadFromCSV() {
        ifstream file(DB_FILE);
        if (!file.is_open()) return;

        string line, title, author, isbn, is_out_str, due_date, borrower_id;
        while (getline(file, line)) {
            stringstream ss(line);
            if (getline(ss, title, ',') && getline(ss, author, ',') && 
                getline(ss, isbn, ',') && getline(ss, is_out_str, ',') &&
                getline(ss, due_date, ',') && getline(ss, borrower_id, ',')) {
                
                bool is_out = (is_out_str == "1");
                catalog.push_back(Book(title, author, isbn, is_out, due_date, borrower_id));
            }
        }
        file.close();
    }

    void saveToCSV() {
        if (!lockDatabase()) return;

        ofstream file(DB_FILE);
        for (const auto& book : catalog) {
            file << book.getTitle() << "," 
                 << book.getAuthor() << "," 
                 << book.getISBN() << "," 
                 << (book.isCheckedOut() ? "1" : "0") << "," 
                 << book.getDueDate() << "," 
                 << book.getBorrowerID() << "\n";
        }
        file.close();
        unlockDatabase();
    }
};

int main() {
    Library lib;

    Librarian admin("Sarah", "LIB-001");
    Member member("Alex", "MEM-101");

    cout << "\n--- Initializing System ---" << endl;
    admin.displayRole();
    member.displayRole();
    cout << endl;

    if (lib.searchByTitle("Clean Code") == nullptr) {
        lib.addBook(Book("Clean Code", "Robert Martin", "978-0132350"));
        lib.addBook(Book("Design Patterns", "Erich Gamma", "978-0201633"));
        lib.addBook(Book("Refactoring", "Martin Fowler", "978-0201485"));
    }

    lib.displayCatalog();

    Book* b1 = lib.searchByTitle("Clean Code");
    Book* b2 = lib.searchByTitle("Design Patterns");
    Book* b3 = lib.searchByTitle("Refactoring");

    if (b1) member.borrowBook(*b1);
    if (b2) member.borrowBook(*b2);
    if (b3) member.borrowBook(*b3);

    cout << "\n--- Catalog After Borrowing ---" << endl;
    lib.displayCatalog();

    return 0;
}