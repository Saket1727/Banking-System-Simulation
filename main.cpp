#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <iomanip>
#include <ctime>
#include <algorithm>

using namespace std;

// ================= ACCOUNT CLASS =================
class Account {
private:
    int accountNumber;
    string name;
    string pin;
    double balance;

public:
    Account() : accountNumber(0), name(""), pin(""), balance(0.0) {}

    Account(int accNo, const string& userName, const string& userPin, double initialBalance)
        : accountNumber(accNo), name(userName), pin(userPin), balance(initialBalance) {}

    int getAccountNumber() const { return accountNumber; }
    string getName() const { return name; }
    string getPin() const { return pin; }
    double getBalance() const { return balance; }

    void setBalance(double newBalance) { balance = newBalance; }

    string serialize() const {
        stringstream ss;
        ss << accountNumber << "|" << name << "|" << pin << "|"
           << fixed << setprecision(2) << balance;
        return ss.str();
    }

    static Account deserialize(const string& line) {
        stringstream ss(line);
        string part;
        vector<string> fields;

        while (getline(ss, part, '|')) {
            fields.push_back(part);
        }

        if (fields.size() != 4) {
            throw runtime_error("Invalid account record format.");
        }

        return Account(stoi(fields[0]), fields[1], fields[2], stod(fields[3]));
    }
};

// ================= TRANSACTION CLASS =================
class Transaction {
public:
    int accountNumber;
    string type;
    double amount;
    string timestamp;
    string note;

    Transaction(int accNo, const string& t, double amt, const string& time, const string& extra = "")
        : accountNumber(accNo), type(t), amount(amt), timestamp(time), note(extra) {}

    string serialize() const {
        stringstream ss;
        ss << accountNumber << "|" << type << "|" << fixed << setprecision(2)
           << amount << "|" << timestamp << "|" << note;
        return ss.str();
    }

    static Transaction deserialize(const string& line) {
        stringstream ss(line);
        string part;
        vector<string> fields;

        while (getline(ss, part, '|')) {
            fields.push_back(part);
        }

        if (fields.size() < 4) {
            throw runtime_error("Invalid transaction record format.");
        }

        string extraNote = (fields.size() >= 5) ? fields[4] : "";
        return Transaction(stoi(fields[0]), fields[1], stod(fields[2]), fields[3], extraNote);
    }
};

// ================= BANK SYSTEM =================
class BankSystem {
private:
    vector<Account> accounts;
    const string accountsFile = "accounts.txt";
    const string transactionsFile = "transactions.txt";

    string getCurrentTime() {
        time_t now = time(nullptr);
        tm* localTime = localtime(&now);
        char buffer[100];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTime);
        return string(buffer);
    }

    void loadAccounts() {
        accounts.clear();
        ifstream file(accountsFile);
        string line;

        while (getline(file, line)) {
            if (!line.empty()) {
                accounts.push_back(Account::deserialize(line));
            }
        }
    }

    void saveAccounts() {
        ofstream file(accountsFile);
        for (const auto& acc : accounts) {
            file << acc.serialize() << "\n";
        }
    }

    void logTransaction(int accNo, const string& type, double amount, const string& note = "") {
        ofstream file(transactionsFile, ios::app);
        Transaction txn(accNo, type, amount, getCurrentTime(), note);
        file << txn.serialize() << "\n";
    }

    Account* findAccount(int accNo) {
        for (auto& acc : accounts) {
            if (acc.getAccountNumber() == accNo) {
                return &acc;
            }
        }
        return nullptr;
    }

public:
    BankSystem() {
        loadAccounts();
    }

    void createAccount() {
        try {
            int accNo;
            string name, pin;
            double initialDeposit;

            cout << "\nEnter Account Number: ";
            cin >> accNo;

            if (findAccount(accNo)) {
                throw runtime_error("Account already exists.");
            }

            cin.ignore();
            cout << "Enter Name: ";
            getline(cin, name);

            cout << "Enter 4-digit PIN: ";
            cin >> pin;

            if (pin.length() != 4 || !all_of(pin.begin(), pin.end(), ::isdigit)) {
                throw runtime_error("PIN must be exactly 4 digits.");
            }

            cout << "Enter Initial Deposit: ";
            cin >> initialDeposit;

            if (initialDeposit < 0) {
                throw runtime_error("Deposit cannot be negative.");
            }

            accounts.push_back(Account(accNo, name, pin, initialDeposit));
            saveAccounts();
            logTransaction(accNo, "ACCOUNT_CREATED", initialDeposit);

            cout << "\nAccount created successfully.\n";

        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }

    int login() {
        int accNo;
        string pin;

        cout << "\nEnter Account Number: ";
        cin >> accNo;

        cout << "Enter PIN: ";
        cin >> pin;

        Account* acc = findAccount(accNo);

        if (acc && acc->getPin() == pin) {
            cout << "\nLogin successful. Welcome, " << acc->getName() << ".\n";
            return accNo;
        }

        cout << "\nInvalid account number or PIN.\n";
        return -1;
    }

    void deposit(int accNo) {
        try {
            Account* acc = findAccount(accNo);
            if (!acc) throw runtime_error("Account not found.");

            double amount;
            cout << "Enter deposit amount: ";
            cin >> amount;

            if (amount <= 0) {
                throw runtime_error("Deposit amount must be greater than zero.");
            }

            acc->setBalance(acc->getBalance() + amount);
            saveAccounts();
            logTransaction(accNo, "DEPOSIT", amount);

            cout << "Deposit successful. Updated balance: "
                 << fixed << setprecision(2) << acc->getBalance() << "\n";

        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }

    void withdraw(int accNo) {
        try {
            Account* acc = findAccount(accNo);
            if (!acc) throw runtime_error("Account not found.");

            double amount;
            cout << "Enter withdrawal amount: ";
            cin >> amount;

            if (amount <= 0) {
                throw runtime_error("Withdrawal amount must be greater than zero.");
            }

            if (amount > acc->getBalance()) {
                throw runtime_error("Insufficient balance.");
            }

            acc->setBalance(acc->getBalance() - amount);
            saveAccounts();
            logTransaction(accNo, "WITHDRAW", amount);

            cout << "Withdrawal successful. Updated balance: "
                 << fixed << setprecision(2) << acc->getBalance() << "\n";

        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }

    void transferMoney(int senderAccNo) {
        try {
            Account* sender = findAccount(senderAccNo);
            if (!sender) throw runtime_error("Sender account not found.");

            int receiverAccNo;
            double amount;

            cout << "Enter receiver account number: ";
            cin >> receiverAccNo;

            if (receiverAccNo == senderAccNo) {
                throw runtime_error("Cannot transfer to the same account.");
            }

            Account* receiver = findAccount(receiverAccNo);
            if (!receiver) {
                throw runtime_error("Receiver account not found.");
            }

            cout << "Enter transfer amount: ";
            cin >> amount;

            if (amount <= 0) {
                throw runtime_error("Transfer amount must be greater than zero.");
            }

            if (amount > sender->getBalance()) {
                throw runtime_error("Insufficient balance.");
            }

            sender->setBalance(sender->getBalance() - amount);
            receiver->setBalance(receiver->getBalance() + amount);

            saveAccounts();

            logTransaction(senderAccNo, "TRANSFER_SENT", amount,
                           "To Account " + to_string(receiverAccNo));
            logTransaction(receiverAccNo, "TRANSFER_RECEIVED", amount,
                           "From Account " + to_string(senderAccNo));

            cout << "Transfer successful.\n";
            cout << "Your updated balance: "
                 << fixed << setprecision(2) << sender->getBalance() << "\n";

        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }

    void checkBalance(int accNo) {
        Account* acc = findAccount(accNo);

        if (!acc) {
            cout << "Account not found.\n";
            return;
        }

        cout << "Current balance: " << fixed << setprecision(2)
             << acc->getBalance() << "\n";
    }

    void showTransactions(int accNo) {
        ifstream file(transactionsFile);
        string line;
        bool found = false;

        cout << "\n========== Transaction History ==========\n";
        cout << left << setw(20) << "Type"
             << setw(15) << "Amount"
             << setw(22) << "Timestamp"
             << "Note\n";
        cout << string(75, '-') << "\n";

        while (getline(file, line)) {
            if (!line.empty()) {
                Transaction txn = Transaction::deserialize(line);
                if (txn.accountNumber == accNo) {
                    found = true;
                    cout << left << setw(20) << txn.type
                         << setw(15) << fixed << setprecision(2) << txn.amount
                         << setw(22) << txn.timestamp
                         << txn.note << "\n";
                }
            }
        }

        if (!found) {
            cout << "No transactions found.\n";
        }
    }

    void showAllAccounts() {
        if (accounts.empty()) {
            cout << "\nNo accounts available.\n";
            return;
        }

        cout << "\n============= All Accounts =============\n";
        cout << left << setw(15) << "Account No"
             << setw(25) << "Name"
             << "Balance\n";
        cout << string(55, '-') << "\n";

        for (const auto& acc : accounts) {
            cout << left << setw(15) << acc.getAccountNumber()
                 << setw(25) << acc.getName()
                 << fixed << setprecision(2) << acc.getBalance() << "\n";
        }
    }
};

// ================= MENUS =================
void showMainMenu() {
    cout << "\n========== Banking System ==========\n";
    cout << "1. Create Account\n";
    cout << "2. Login\n";
    cout << "3. Admin View All Accounts\n";
    cout << "4. Exit\n";
    cout << "Enter choice: ";
}

void showUserMenu() {
    cout << "\n============= User Menu =============\n";
    cout << "1. Deposit Money\n";
    cout << "2. Withdraw Money\n";
    cout << "3. Transfer Money\n";
    cout << "4. Check Balance\n";
    cout << "5. Transaction History\n";
    cout << "6. Logout\n";
    cout << "Enter choice: ";
}

// ================= MAIN =================
int main() {
    BankSystem bank;

    while (true) {
        showMainMenu();

        int choice;
        cin >> choice;

        switch (choice) {
            case 1:
                bank.createAccount();
                break;

            case 2: {
                int accNo = bank.login();

                if (accNo != -1) {
                    while (true) {
                        showUserMenu();

                        int userChoice;
                        cin >> userChoice;

                        if (userChoice == 1) bank.deposit(accNo);
                        else if (userChoice == 2) bank.withdraw(accNo);
                        else if (userChoice == 3) bank.transferMoney(accNo);
                        else if (userChoice == 4) bank.checkBalance(accNo);
                        else if (userChoice == 5) bank.showTransactions(accNo);
                        else if (userChoice == 6) {
                            cout << "Logged out successfully.\n";
                            break;
                        }
                        else {
                            cout << "Invalid choice.\n";
                        }
                    }
                }
                break;
            }

            case 3:
                bank.showAllAccounts();
                break;

            case 4:
                cout << "Thank you for using Banking System.\n";
                return 0;

            default:
                cout << "Invalid choice.\n";
        }
    }
}