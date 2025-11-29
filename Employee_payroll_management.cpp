#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <iomanip>
using namespace std;

class Employee {
private:
    int id;
    string name;
    string department;
    double basicSalary;
    double bonus;
    double deductions;

public:
    Employee() : id(0), name(""), department(""), basicSalary(0.0), bonus(0.0), deductions(0.0) {}
    Employee(int i, const string &n, const string &d, double s, double b, double ded)
        : id(i), name(n), department(d), basicSalary(s), bonus(b), deductions(ded) {}

    // Getters
    int getId() const { return id; }
    string getName() const { return name; }
    string getDepartment() const { return department; }
    double getBasic() const { return basicSalary; }
    double getBonus() const { return bonus; }
    double getDeductions() const { return deductions; }

    // Setters
    void setId(int i) { id = i; }
    void setName(const string &n) { name = n; }
    void setDepartment(const string &d) { department = d; }
    void setBasic(double s) { basicSalary = s; }
    void setBonus(double b) { bonus = b; }
    void setDeductions(double ded) { deductions = ded; }

    // Serialization (write to binary file)
    void writeToFile(ofstream &file) const {
        // id
        file.write(reinterpret_cast<const char*>(&id), sizeof(id));
        // name
        int nameLen = static_cast<int>(name.size());
        file.write(reinterpret_cast<const char*>(&nameLen), sizeof(nameLen));
        if (nameLen) file.write(name.c_str(), nameLen);
        // department
        int deptLen = static_cast<int>(department.size());
        file.write(reinterpret_cast<const char*>(&deptLen), sizeof(deptLen));
        if (deptLen) file.write(department.c_str(), deptLen);
        // basic, bonus, deductions
        file.write(reinterpret_cast<const char*>(&basicSalary), sizeof(basicSalary));
        file.write(reinterpret_cast<const char*>(&bonus), sizeof(bonus));
        file.write(reinterpret_cast<const char*>(&deductions), sizeof(deductions));
    }

    // Deserialization (read from binary file)
    void readFromFile(ifstream &file) {
        // id
        file.read(reinterpret_cast<char*>(&id), sizeof(id));
        // name
        int nameLen = 0;
        file.read(reinterpret_cast<char*>(&nameLen), sizeof(nameLen));
        if (nameLen > 0) {
            name.assign(nameLen, '\0');
            file.read(&name[0], nameLen);
        } else {
            name.clear();
        }
        // department
        int deptLen = 0;
        file.read(reinterpret_cast<char*>(&deptLen), sizeof(deptLen));
        if (deptLen > 0) {
            department.assign(deptLen, '\0');
            file.read(&department[0], deptLen);
        } else {
            department.clear();
        }
        // basic, bonus, deductions
        file.read(reinterpret_cast<char*>(&basicSalary), sizeof(basicSalary));
        file.read(reinterpret_cast<char*>(&bonus), sizeof(bonus));
        file.read(reinterpret_cast<char*>(&deductions), sizeof(deductions));
    }
};

class PayrollSystem {
private:
    vector<Employee> employees;

    // Helper: find index by ID
    int findIndexById(int id) const {
        for (int i = 0; i < static_cast<int>(employees.size()); ++i)
            if (employees[i].getId() == id) return i;
        return -1;
    }

public:
    PayrollSystem() { loadFromFile(); }

    // Save all employees to binary file
    void saveToFile() {
        ofstream file("employees.dat", ios::binary | ios::trunc);
        if (!file) {
            cerr << "Error: Unable to open employees.dat for writing.\n";
            return;
        }
        for (const auto &e : employees) e.writeToFile(file);
        file.close();
    }

    // Load all employees from binary file
    void loadFromFile() {
        employees.clear();
        ifstream file("employees.dat", ios::binary);
        if (!file) return; // no file yet

        while (file.peek() != EOF) {
            // We must ensure file has enough bytes for an id before reading
            // Attempt to read id; break if fails
            streampos posBefore = file.tellg();
            int id;
            if (!file.read(reinterpret_cast<char*>(&id), sizeof(id))) break;
            // Rewind to position before, because Employee::readFromFile expects to read id too
            file.seekg(posBefore);

            Employee e;
            e.readFromFile(file);
            if (file) employees.push_back(e);
            else break;
        }
        file.close();
    }

    // Add employee
    void addEmployee() {
        int id;
        string name, dept;
        double basic, bonus, deductions;

        cout << "\nEnter Employee ID: ";
        cin >> id;
        if (findIndexById(id) != -1) {
            cout << "Error: Employee ID already exists.\n";
            return;
        }
        cin.ignore();

        cout << "Enter Name: ";
        getline(cin, name);

        cout << "Enter Department: ";
        getline(cin, dept);

        cout << "Enter Basic Salary: ";
        cin >> basic;
        cout << "Enter Bonus: ";
        cin >> bonus;
        cout << "Enter Deductions: ";
        cin >> deductions;

        employees.emplace_back(id, name, dept, basic, bonus, deductions);
        saveToFile();
        cout << "Employee added successfully!\n";
    }

    // View all employees (formatted)
    void viewEmployees() const {
        if (employees.empty()) {
            cout << "\nNo employee records found.\n";
            return;
        }

        cout << "\n===== Employee List =====\n\n";
        cout << left << setw(8) << "ID"
             << setw(25) << "Name"
             << setw(20) << "Department"
             << setw(12) << "Basic"
             << setw(10) << "Bonus"
             << setw(12) << "Deductions"
             << setw(12) << "Net Pay" << "\n";

        cout << string(99, '-') << "\n";

        cout << fixed << setprecision(2);
        for (const auto &e : employees) {
            double net = calculateNet(e);
            cout << left << setw(8) << e.getId()
                 << setw(25) << e.getName()
                 << setw(20) << e.getDepartment()
                 << setw(12) << e.getBasic()
                 << setw(10) << e.getBonus()
                 << setw(12) << e.getDeductions()
                 << setw(12) << net << "\n";
        }
    }

    // Search employee by ID and display brief info
    void searchEmployee() const {
        int id;
        cout << "\nEnter ID to search: ";
        cin >> id;
        int idx = findIndexById(id);
        if (idx == -1) {
            cout << "Employee not found.\n";
            return;
        }
        const Employee &e = employees[idx];
        cout << "\nEmployee Found:\n";
        cout << "ID: " << e.getId() << "\n";
        cout << "Name: " << e.getName() << "\n";
        cout << "Department: " << e.getDepartment() << "\n";
        cout << fixed << setprecision(2);
        cout << "Basic: " << e.getBasic() << ", Bonus: " << e.getBonus()
             << ", Deductions: " << e.getDeductions()
             << ", Net: " << calculateNet(e) << "\n";
    }

    // Update employee
    void updateEmployee() {
        int id;
        cout << "\nEnter ID to update: ";
        cin >> id;
        int idx = findIndexById(id);
        if (idx == -1) {
            cout << "Employee not found.\n";
            return;
        }
        cin.ignore();
        string name, dept;
        double basic, bonus, deductions;

        cout << "Enter new Name (leave blank to keep current): ";
        getline(cin, name);
        cout << "Enter new Department (leave blank to keep current): ";
        getline(cin, dept);

        cout << "Enter new Basic Salary (or -1 to keep current): ";
        cin >> basic;
        cout << "Enter new Bonus (or -1 to keep current): ";
        cin >> bonus;
        cout << "Enter new Deductions (or -1 to keep current): ";
        cin >> deductions;

        Employee &e = employees[idx];
        if (!name.empty()) e.setName(name);
        if (!dept.empty()) e.setDepartment(dept);
        if (basic >= 0) e.setBasic(basic);
        if (bonus >= 0) e.setBonus(bonus);
        if (deductions >= 0) e.setDeductions(deductions);

        saveToFile();
        cout << "Employee updated successfully.\n";
    }

    // Delete employee
    void deleteEmployee() {
        int id;
        cout << "\nEnter ID to delete: ";
        cin >> id;
        int idx = findIndexById(id);
        if (idx == -1) {
            cout << "Employee not found.\n";
            return;
        }
        employees.erase(employees.begin() + idx);
        saveToFile();
        cout << "Employee deleted successfully.\n";
    }

    // Calculate net salary using Option A: Basic + Bonus - Deductions
    double calculateNet(const Employee &e) const {
        return e.getBasic() + e.getBonus() - e.getDeductions();
    }

    // Generate payslip for a single employee
    void generatePayslipSingle() const {
        int id;
        cout << "\nEnter Employee ID for Payslip: ";
        cin >> id;
        int idx = findIndexById(id);
        if (idx == -1) {
            cout << "Employee not found.\n";
            return;
        }
        const Employee &e = employees[idx];
        cout << "\n===== PAYSLIP =====\n";
        cout << "ID         : " << e.getId() << "\n";
        cout << "Name       : " << e.getName() << "\n";
        cout << "Department : " << e.getDepartment() << "\n";
        cout << fixed << setprecision(2);
        cout << "Basic      : " << e.getBasic() << "\n";
        cout << "Bonus      : " << e.getBonus() << "\n";
        cout << "Deductions : " << e.getDeductions() << "\n";
        cout << "---------------------------\n";
        cout << "Net Salary : " << calculateNet(e) << "\n";
        cout << "---------------------------\n";
    }

    // Generate payslips for all employees
    void generatePayslipAll() const {
        if (employees.empty()) {
            cout << "\nNo employees found.\n";
            return;
        }
        cout << "\n===== ALL PAYSLIPS =====\n";
        for (const auto &e : employees) {
            cout << "\n---------------------------\n";
            cout << "ID   : " << e.getId() << "\n";
            cout << "Name : " << e.getName() << "\n";
            cout << fixed << setprecision(2);
            cout << "Net  : " << calculateNet(e) << "\n";
        }
        cout << "---------------------------\n";
    }

    // Main menu
    void menu() {
        int choice;
        do {
            cout << "\n===== EMPLOYEE PAYROLL MENU =====\n";
            cout << "1. Add Employee\n";
            cout << "2. View All Employees\n";
            cout << "3. Search Employee\n";
            cout << "4. Update Employee\n";
            cout << "5. Delete Employee\n";
            cout << "6. Generate Payslip (Single)\n";
            cout << "7. Generate Payslip (All)\n";
            cout << "8. Exit\n";
            cout << "Enter your choice: ";
            cin >> choice;

            switch (choice) {
                case 1: addEmployee(); break;
                case 2: viewEmployees(); break;
                case 3: searchEmployee(); break;
                case 4: updateEmployee(); break;
                case 5: deleteEmployee(); break;
                case 6: generatePayslipSingle(); break;
                case 7: generatePayslipAll(); break;
                case 8: cout << "Exiting...\n"; break;
                default: cout << "Invalid choice. Try again.\n";
            }
        } while (choice != 8);
    }
};

int main() {
    PayrollSystem system;
    system.menu();
    return 0;
}