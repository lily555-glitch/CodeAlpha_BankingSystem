# CodeAlpha_BankingSystem

A console-based **Banking Management System** developed using C++ and Object-Oriented Programming (OOP).

The program allows users to create customers, open Savings or Current accounts, deposit and withdraw money, transfer funds, and view account details with transaction history. It uses file handling to maintain transaction records.

## Features

- Customer creation with name and phone number
- Customer ID generation
- Opening Savings and Current accounts
- Deposit money into an account
- Withdraw money with insufficient balance validation
- Transfer funds between accounts
- View account details and current balance
- View recent transaction history
- View customer details
- Transaction records stored in `transactions.log`
- Input validation for banking operations
- Transaction timestamps

## How it works

The system provides eight main menu options:

1. **Create Customer:** Accepts customer details such as name and phone number and generates a Customer ID.
2. **Open Account:** Creates a Savings or Current account using the Customer ID and accepts an opening deposit.
3. **Deposit:** Adds money to an existing account.
4. **Withdraw:** Allows customers to withdraw money after checking the available balance.
5. **Transfer Funds:** Transfers money between two accounts.
6. **View Account Details:** Displays account information, balance, and recent transactions.
7. **View Customer Details:** Displays the stored customer information.
8. **Exit:** Closes the application.

## Banking Operations

The application supports the following basic banking operations:

```text
Create Customer
      |
      v
Open Bank Account
      |
      v
Deposit Money
      |
      v
Perform Transactions
  /      |       \
 v       v        v
Deposit Withdraw Transfer
      |
      v
View Account Details
      |
      v
Transaction History
```

## Validation Rules

| Operation | Validation |
|-----------|------------|
| Customer Creation | Requires valid customer details |
| Account Opening | Requires an existing Customer ID |
| Deposit | Validates the account and deposit amount |
| Withdrawal | Checks account balance before withdrawal |
| Fund Transfer | Validates the source and destination accounts |
| Account Details | Requires a valid account |

## Technologies Used

- C++
- C++11
- Object-Oriented Programming (OOP)
- Classes and Objects
- Standard Template Library (STL)
- Vectors and Maps
- File Handling
- Input Validation

## Build and Run

Requires a C++11-compatible compiler such as `g++`.

### Compile

```bash
g++ -std=c++11 -Wall -Wextra -o bank banking_system.cpp
```

### Windows (PowerShell)

```powershell
.\bank.exe
```

### macOS / Linux

```bash
./bank
```

## Sample Run

```text
====================================
             BANKING SYSTEM
====================================

1. Create customer
2. Open account
3. Deposit
4. Withdraw
5. Transfer funds
6. View account details and recent transactions
7. View customer details
8. Exit

Choose an option:
```

## Application Workflow

1. Start the Banking System.
2. Create a customer by entering the required details.
3. Open a Savings or Current account using the generated Customer ID.
4. Enter the opening deposit.
5. Perform deposits, withdrawals, or fund transfers.
6. View account details, balances, and recent transactions.
7. Transaction records are automatically appended to `transactions.log`.
8. Exit the application.

## Project Structure

```text
CodeAlpha_BankingSystem/
│
├── banking_system.cpp
├── transactions.log
└── README.md
```

The `transactions.log` file stores transaction records. Customer details, account information, and balances are maintained in memory and are not permanently saved in the current implementation.

## Data Storage

The application uses in-memory storage for customer and account information.

Transaction records are appended to `transactions.log`, allowing transaction history to remain available after the program closes.

**Note:** Customer details, account information, and account balances are not permanently stored in the current version.

## Concepts Implemented

- Classes and Objects
- Encapsulation
- Constructors
- Functions and Methods
- Conditional Statements and Loops
- Vectors and Maps
- File Handling
- Input Validation
- Transaction Management

## Future Improvements

- Database integration using MySQL.
- Persistent customer and account storage.
- User authentication and login system.
- PIN-based transaction security.
- Improved graphical user interface.

## Author

Smriti Nath

## Internship

CodeAlpha Internship Program
