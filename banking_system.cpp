/*
 * Banking System
 * --------------
 * Classes:
 *   Transaction - one deposit, withdrawal or transfer leg, with date and balance after it
 *   Account     - owns a balance and its transaction history
 *   Customer    - personal details and the account numbers they own
 *   Bank        - owns all customers and accounts and performs every operation
 *
 * Money is stored as whole cents (long long), so no floating-point rounding
 * errors can creep into balances. Every transaction is also appended to
 * transactions.log, so the history survives after the program closes.
 *
 * Build:
 *   g++ -std=c++11 -Wall -Wextra -o bank banking_system.cpp
 */

#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

typedef long long Cents;

const string LOG_FILE = "transactions.log";
const size_t RECENT_COUNT = 10;

// ============================================================================
// Small formatting helpers
// ============================================================================
string formatMoney(Cents c) {
    ostringstream os;
    if (c < 0) {
        os << "-";
        c = -c;
    }
    os << c / 100 << "." << setw(2) << setfill('0') << c % 100;
    return os.str();
}

string timestampNow() {
    time_t t = time(nullptr);
    char buf[32];
    strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", localtime(&t));
    return string(buf);
}

string padRight(const string &s, size_t width) {
    return s.size() >= width ? s : s + string(width - s.size(), ' ');
}

string padLeft(const string &s, size_t width) {
    return s.size() >= width ? s : string(width - s.size(), ' ') + s;
}

string trim(const string &s) {
    size_t start = s.find_first_not_of(" \t");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t");
    return s.substr(start, end - start + 1);
}

// ============================================================================
// Transaction
// ============================================================================
enum TxnType { DEPOSIT, WITHDRAWAL, TRANSFER_IN, TRANSFER_OUT };

string typeName(TxnType t) {
    switch (t) {
        case DEPOSIT:      return "Deposit";
        case WITHDRAWAL:   return "Withdrawal";
        case TRANSFER_IN:  return "Transfer in";
        case TRANSFER_OUT: return "Transfer out";
    }
    return "Unknown";
}

class Transaction {
public:
    Transaction(int accountNumber, TxnType type, Cents amount, Cents balanceAfter,
                const string &description)
        : id_(nextId_++),
          accountNumber_(accountNumber),
          type_(type),
          amount_(amount),
          balanceAfter_(balanceAfter),
          description_(description),
          timestamp_(timestampNow()) {}

    int id() const { return id_; }
    int accountNumber() const { return accountNumber_; }
    TxnType type() const { return type_; }
    Cents amount() const { return amount_; }
    Cents balanceAfter() const { return balanceAfter_; }
    const string &description() const { return description_; }
    const string &timestamp() const { return timestamp_; }

private:
    static int nextId_;

    int id_;
    int accountNumber_;
    TxnType type_;
    Cents amount_;
    Cents balanceAfter_;
    string description_;
    string timestamp_;
};

int Transaction::nextId_ = 1;

// ============================================================================
// Account
// ============================================================================
class Account {
public:
    Account(int number, int customerId, const string &type)
        : number_(number), customerId_(customerId), type_(type), balance_(0) {}

    int number() const { return number_; }
    int customerId() const { return customerId_; }
    const string &type() const { return type_; }
    Cents balance() const { return balance_; }
    const vector<Transaction> &history() const { return history_; }

    // The caller (Bank) checks the balance before calling withdraw().
    void deposit(Cents amount, TxnType type, const string &description) {
        balance_ += amount;
        history_.push_back(Transaction(number_, type, amount, balance_, description));
    }

    void withdraw(Cents amount, TxnType type, const string &description) {
        balance_ -= amount;
        history_.push_back(Transaction(number_, type, amount, balance_, description));
    }

private:
    int number_;
    int customerId_;
    string type_;
    Cents balance_;
    vector<Transaction> history_;
};

// ============================================================================
// Customer
// ============================================================================
class Customer {
public:
    Customer(int id, const string &name, const string &phone)
        : id_(id), name_(name), phone_(phone) {}

    int id() const { return id_; }
    const string &name() const { return name_; }
    const string &phone() const { return phone_; }
    const vector<int> &accountNumbers() const { return accountNumbers_; }

    void addAccount(int accountNumber) { accountNumbers_.push_back(accountNumber); }

private:
    int id_;
    string name_;
    string phone_;
    vector<int> accountNumbers_;
};

// ============================================================================
// Bank: owns customers and accounts and performs every operation
// ============================================================================
class Bank {
public:
    Bank() : nextCustomerId_(1), nextAccountNumber_(1001) {}

    int createCustomer(const string &name, const string &phone) {
        int id = nextCustomerId_++;
        customers_.insert(make_pair(id, Customer(id, name, phone)));
        return id;
    }

    bool customerExists(int id) const { return customers_.count(id) > 0; }

    // Returns the new account number, or 0 if it failed (error is filled in).
    int openAccount(int customerId, const string &type, Cents openingDeposit, string &error) {
        if (!customerExists(customerId)) {
            error = "customer ID " + to_string(customerId) + " does not exist.";
            return 0;
        }
        int number = nextAccountNumber_++;
        accounts_.insert(make_pair(number, Account(number, customerId, type)));
        customers_.find(customerId)->second.addAccount(number);

        if (openingDeposit > 0) {
            Account *a = findAccount(number);
            a->deposit(openingDeposit, DEPOSIT, "Opening deposit");
            writeLog(a->history().back());
        }
        return number;
    }

    bool deposit(int accountNumber, Cents amount, string &error) {
        Account *a = findAccount(accountNumber);
        if (!a) {
            error = "account " + to_string(accountNumber) + " does not exist.";
            return false;
        }
        a->deposit(amount, DEPOSIT, "Cash deposit");
        writeLog(a->history().back());
        return true;
    }

    bool withdraw(int accountNumber, Cents amount, string &error) {
        Account *a = findAccount(accountNumber);
        if (!a) {
            error = "account " + to_string(accountNumber) + " does not exist.";
            return false;
        }
        if (amount > a->balance()) {
            error = "insufficient funds. Current balance is " + formatMoney(a->balance()) + ".";
            return false;
        }
        a->withdraw(amount, WITHDRAWAL, "Cash withdrawal");
        writeLog(a->history().back());
        return true;
    }

    // Both legs are recorded, or neither is: checks happen before any change.
    bool transfer(int from, int to, Cents amount, string &error) {
        if (from == to) {
            error = "cannot transfer to the same account.";
            return false;
        }
        Account *src = findAccount(from);
        if (!src) {
            error = "source account " + to_string(from) + " does not exist.";
            return false;
        }
        Account *dst = findAccount(to);
        if (!dst) {
            error = "destination account " + to_string(to) + " does not exist.";
            return false;
        }
        if (amount > src->balance()) {
            error = "insufficient funds. Current balance is " + formatMoney(src->balance()) + ".";
            return false;
        }

        src->withdraw(amount, TRANSFER_OUT, "Transfer to account " + to_string(to));
        dst->deposit(amount, TRANSFER_IN, "Transfer from account " + to_string(from));
        writeLog(src->history().back());
        writeLog(dst->history().back());
        return true;
    }

    Cents balanceOf(int accountNumber) const {
        const Account *a = findAccount(accountNumber);
        return a ? a->balance() : 0;
    }

    void showCustomer(int id) const {
        auto it = customers_.find(id);
        if (it == customers_.end()) {
            cout << "Error: customer ID " << id << " does not exist.\n";
            return;
        }
        const Customer &c = it->second;
        cout << "\n--- Customer " << c.id() << " ---\n";
        cout << "Name : " << c.name() << "\n";
        cout << "Phone: " << c.phone() << "\n";
        if (c.accountNumbers().empty()) {
            cout << "No accounts yet.\n";
            return;
        }
        cout << "Accounts:\n";
        for (int n : c.accountNumbers()) {
            const Account *a = findAccount(n);
            cout << "  " << n << "  " << padRight(a->type(), 9)
                 << " balance " << formatMoney(a->balance()) << "\n";
        }
    }

    void showAccount(int accountNumber) const {
        const Account *a = findAccount(accountNumber);
        if (!a) {
            cout << "Error: account " << accountNumber << " does not exist.\n";
            return;
        }
        const Customer &owner = customers_.find(a->customerId())->second;

        cout << "\n--- Account " << a->number() << " ---\n";
        cout << "Owner  : " << owner.name() << "\n";
        cout << "Type   : " << a->type() << "\n";
        cout << "Balance: " << formatMoney(a->balance()) << "\n";

        const vector<Transaction> &h = a->history();
        if (h.empty()) {
            cout << "No transactions yet.\n";
            return;
        }

        cout << "\nRecent transactions (newest first):\n";
        cout << padRight("ID", 5) << padRight("Date & time", 21) << padRight("Type", 14)
             << padLeft("Amount", 12) << padLeft("Balance", 12) << "  Description\n";
        cout << string(90, '-') << "\n";

        size_t shown = 0;
        for (size_t i = h.size(); i > 0 && shown < RECENT_COUNT; --i, ++shown) {
            const Transaction &t = h[i - 1];
            cout << padRight(to_string(t.id()), 5)
                 << padRight(t.timestamp(), 21)
                 << padRight(typeName(t.type()), 14)
                 << padLeft(formatMoney(t.amount()), 12)
                 << padLeft(formatMoney(t.balanceAfter()), 12)
                 << "  " << t.description() << "\n";
        }
        if (h.size() > RECENT_COUNT)
            cout << "(Showing " << RECENT_COUNT << " of " << h.size() << " transactions.)\n";
    }

private:
    Account *findAccount(int n) {
        auto it = accounts_.find(n);
        return it == accounts_.end() ? nullptr : &it->second;
    }

    const Account *findAccount(int n) const {
        auto it = accounts_.find(n);
        return it == accounts_.end() ? nullptr : &it->second;
    }

    // One line per transaction, easy to read and to check:
    // id | timestamp | account | type | amount (cents) | balance after (cents) | description
    void writeLog(const Transaction &t) {
        ofstream out(LOG_FILE, ios::app);
        out << t.id() << " | " << t.timestamp() << " | " << t.accountNumber() << " | "
            << typeName(t.type()) << " | " << t.amount() << " | " << t.balanceAfter()
            << " | " << t.description() << "\n";
    }

    map<int, Customer> customers_;
    map<int, Account> accounts_;
    int nextCustomerId_;
    int nextAccountNumber_;
};

// ============================================================================
// Input helpers (they keep asking until the answer is valid)
// ============================================================================
string readLine(const string &prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        cout << "\nInput ended. Exiting.\n";
        exit(0);
    }
    if (!s.empty() && s.back() == '\r') s.pop_back();
    return s;
}

int readInt(const string &prompt, int lo, int hi) {
    while (true) {
        istringstream is(readLine(prompt));
        int v;
        char extra;
        if (is >> v && !(is >> extra) && v >= lo && v <= hi) return v;
        cout << "  Enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

string readNonEmpty(const string &prompt) {
    while (true) {
        string s = trim(readLine(prompt));
        if (!s.empty()) return s;
        cout << "  This field cannot be empty.\n";
    }
}

// Reads a money amount such as 250 or 99.50. At most 2 decimal places.
Cents readAmount(const string &prompt, bool allowZero) {
    while (true) {
        istringstream is(readLine(prompt));
        double d;
        char extra;
        if (is >> d && !(is >> extra) &&
            ((d > 0) || (allowZero && d == 0)) && d < 1e12) {
            double scaled = d * 100.0;
            Cents c = llround(scaled);
            if (fabs(scaled - (double)c) < 1e-6) return c;
        }
        cout << "  Enter an amount like 250 or 99.50 (up to 2 decimal places"
             << (allowZero ? ", 0 allowed" : ", must be more than 0") << ").\n";
    }
}

// ============================================================================
// Main menu
// ============================================================================
int main() {
    Bank bank;

    cout << "====================================\n";
    cout << "            BANKING SYSTEM          \n";
    cout << "====================================\n";

    while (true) {
        cout << "\n1. Create customer\n"
             << "2. Open account\n"
             << "3. Deposit\n"
             << "4. Withdraw\n"
             << "5. Transfer funds\n"
             << "6. View account details and recent transactions\n"
             << "7. View customer details\n"
             << "8. Exit\n";

        int choice = readInt("Choose an option: ", 1, 8);
        string error;

        if (choice == 1) {
            cout << "\n--- Create customer ---\n";
            string name = readNonEmpty("Full name: ");
            string phone = readNonEmpty("Phone: ");
            int id = bank.createCustomer(name, phone);
            cout << "Success: customer created. Customer ID: " << id << "\n";

        } else if (choice == 2) {
            cout << "\n--- Open account ---\n";
            int cid = readInt("Customer ID: ", 1, 1000000);
            int typeChoice = readInt("Account type (1 = Savings, 2 = Current): ", 1, 2);
            string type = (typeChoice == 1) ? "Savings" : "Current";
            Cents opening = readAmount("Opening deposit (0 for none): ", true);

            int number = bank.openAccount(cid, type, opening, error);
            if (number == 0) {
                cout << "Error: " << error << "\n";
            } else {
                cout << "Success: " << type << " account opened. Account number: " << number
                     << "\nBalance: " << formatMoney(bank.balanceOf(number)) << "\n";
            }

        } else if (choice == 3) {
            cout << "\n--- Deposit ---\n";
            int acc = readInt("Account number: ", 1, 1000000000);
            Cents amt = readAmount("Amount to deposit: ", false);
            if (bank.deposit(acc, amt, error)) {
                cout << "Success: " << formatMoney(amt) << " deposited. New balance: "
                     << formatMoney(bank.balanceOf(acc)) << "\n";
            } else {
                cout << "Error: " << error << "\n";
            }

        } else if (choice == 4) {
            cout << "\n--- Withdraw ---\n";
            int acc = readInt("Account number: ", 1, 1000000000);
            Cents amt = readAmount("Amount to withdraw: ", false);
            if (bank.withdraw(acc, amt, error)) {
                cout << "Success: " << formatMoney(amt) << " withdrawn. New balance: "
                     << formatMoney(bank.balanceOf(acc)) << "\n";
            } else {
                cout << "Error: " << error << "\n";
            }

        } else if (choice == 5) {
            cout << "\n--- Transfer funds ---\n";
            int from = readInt("From account number: ", 1, 1000000000);
            int to = readInt("To account number: ", 1, 1000000000);
            Cents amt = readAmount("Amount to transfer: ", false);
            if (bank.transfer(from, to, amt, error)) {
                cout << "Success: " << formatMoney(amt) << " transferred from " << from
                     << " to " << to << ".\nNew balance of account " << from << ": "
                     << formatMoney(bank.balanceOf(from)) << "\n";
            } else {
                cout << "Error: " << error << "\n";
            }

        } else if (choice == 6) {
            int acc = readInt("Account number: ", 1, 1000000000);
            bank.showAccount(acc);

        } else if (choice == 7) {
            int cid = readInt("Customer ID: ", 1, 1000000);
            bank.showCustomer(cid);

        } else {
            cout << "Goodbye!\n";
            break;
        }
    }
    return 0;
}