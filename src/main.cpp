#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;

const string FILE_NAME = "data/students.txt";

class Student {
public:
    int id;
    string name;
    int age;
    string course;
    Student(int studentId, string studentName, int studentAge, string studentCourse)
        : id(studentId), name(move(studentName)), age(studentAge), course(move(studentCourse)) {}
    void display() const {
        cout << "\nStudent ID : " << id << "\nName       : " << name << "\nAge        : " << age << "\nCourse     : " << course << '\n';
    }
};

vector<Student> students;

string trimCopy(const string& value) {
    auto first = find_if_not(value.begin(), value.end(), [](unsigned char ch) { return isspace(ch); });
    auto last = find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) { return isspace(ch); }).base();
    return first < last ? string(first, last) : string();
}

bool validText(const string& value) {
    const string trimmed = trimCopy(value);
    return !trimmed.empty() && trimmed.size() <= 100;
}

bool saveStudents() {
    filesystem::create_directories("data");
    const string temporary = FILE_NAME + ".tmp";
    ofstream file(temporary, ios::trunc);
    if (!file) { cerr << "Error: Could not save student records.\n"; return false; }
    for (const Student& student : students) {
        file << student.id << ' ' << quoted(student.name) << ' ' << student.age << ' ' << quoted(student.course) << '\n';
    }
    file.close();
    if (!file) { cerr << "Error while writing student records.\n"; return false; }
    error_code error;
    filesystem::remove(FILE_NAME, error);
    filesystem::rename(temporary, FILE_NAME, error);
    if (error) { cerr << "Error: Could not replace the student data file.\n"; return false; }
    return true;
}

void loadStudents() {
    ifstream file(FILE_NAME);
    if (!file) { cout << "No saved records found. Starting fresh.\n"; return; }

    int id, age;
    string name, course;
    while (file >> id >> quoted(name) >> age >> quoted(course)) {
        name = trimCopy(name);
        course = trimCopy(course);
        if (id <= 0 || age < 1 || age > 120 || !validText(name) || !validText(course)) { cerr << "Skipping an invalid student record.\n"; continue; }
        bool duplicate = any_of(students.begin(), students.end(), [id](const Student& student) { return student.id == id; });
        if (!duplicate) students.emplace_back(id, name, age, course);
    }
    cout << students.size() << " student record(s) loaded.\n";
}

void addStudent() {
    int id, age;
    string name, course;

    cout << "\nEnter Student ID: ";
    if (!(cin >> id) || id <= 0) { cout << "Invalid ID. Enter a positive number.\n"; cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); return; }
    if (any_of(students.begin(), students.end(), [id](const Student& student) { return student.id == id; })) { cout << "This student ID already exists.\n"; return; }

    cout << "Enter Name: "; cin >> ws; getline(cin, name); name = trimCopy(name);
    if (!validText(name)) { cout << "Name must contain 1-100 characters.\n"; return; }

    cout << "Enter Age: ";
    if (!(cin >> age) || age < 1 || age > 120) { cout << "Invalid age. Enter a number between 1 and 120.\n"; cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); return; }

    cout << "Enter Course: "; cin >> ws; getline(cin, course); course = trimCopy(course);
    if (!validText(course)) { cout << "Course must contain 1-100 characters.\n"; return; }

    students.emplace_back(id, name, age, course);
    if (saveStudents()) cout << "\nStudent added and saved successfully!\n";
    else students.pop_back();
}

void displayStudents() {
    if (students.empty()) { cout << "\nNo student records found.\n"; return; }
    cout << "\n===== ALL STUDENT RECORDS =====\n";
    for (const Student& student : students) { student.display(); cout << "------------------------------\n"; }
}

string toLowerCase(string text) {
    transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) { return static_cast<char>(tolower(ch)); });
    return text;
}

void searchStudent() {
    if (students.empty()) { cout << "\nNo student records found.\n"; return; }
    string query;
    cout << "\nEnter Student ID or Name: "; cin >> ws; getline(cin, query);
    query = trimCopy(query);
    if (query.empty()) { cout << "Please enter an ID or name.\n"; return; }

    string searchText = toLowerCase(query);
    bool found = false;
    cout << "\n===== SEARCH RESULTS =====\n";
    for (const Student& student : students) {
        if (to_string(student.id) == query || toLowerCase(student.name).find(searchText) != string::npos) { student.display(); cout << "------------------------------\n"; found = true; }
    }
    if (!found) cout << "No matching student found.\n";
}

int main() {
    loadStudents();
    int choice = 0;
    do {
        cout << "\n===== STUDENT RECORD SYSTEM =====\n1. Add Student\n2. Display All Students\n3. Search by ID or Name\n4. Exit\nEnter your choice: ";
        if (!(cin >> choice)) { cout << "Please enter a valid number.\n"; cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); choice = 0; continue; }
        switch (choice) {
            case 1: addStudent(); break;
            case 2: displayStudents(); break;
            case 3: searchStudent(); break;
            case 4: cout << "Exiting Student Record System.\n"; break;
            default: cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 4);
    return 0;
}
