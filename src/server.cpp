#include "httplib.h"
#include "json.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <string>
#include <vector>

using json = nlohmann::json;
using namespace std;

struct Student { int id; string name; int age; string course; };

const string DATA_FILE = "data/students.txt";
const string PUBLIC_DIR = "public";
mutex dataMutex;

string trimCopy(const string& value) {
    auto first = find_if_not(value.begin(), value.end(), [](unsigned char ch) { return isspace(ch); });
    auto last = find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) { return isspace(ch); }).base();
    return first < last ? string(first, last) : string();
}

bool validText(const string& value) {
    const string trimmed = trimCopy(value);
    return !trimmed.empty() && trimmed.size() <= 100;
}

vector<Student> loadStudentsLocked() {
    vector<Student> students;
    ifstream file(DATA_FILE);
    if (!file) return students;

    Student student{};
    unordered_set<int> ids;
    while (file >> student.id >> quoted(student.name) >> student.age >> quoted(student.course)) {
        if (student.id > 0 && student.age >= 1 && student.age <= 120 && validText(student.name) && validText(student.course) && ids.insert(student.id).second) {
            students.push_back(student);
        }
        student = {};
    }
    return students;
}

bool saveStudentsLocked(const vector<Student>& students) {
    filesystem::create_directories("data");
    const string temporary = DATA_FILE + ".tmp";
    ofstream file(temporary, ios::trunc);
    if (!file) return false;
    for (const auto& student : students) {
        file << student.id << ' ' << quoted(student.name) << ' ' << student.age << ' ' << quoted(student.course) << '\n';
    }
    file.close();
    if (!file) return false;
    error_code error;
    filesystem::remove(DATA_FILE, error);
    filesystem::rename(temporary, DATA_FILE, error);
    return !error;
}

json studentToJson(const Student& student) { return {{"id", student.id}, {"name", student.name}, {"age", student.age}, {"course", student.course}}; }

void sendError(httplib::Response& res, int status, const string& message) {
    res.status = status;
    res.set_content(json{{"error", message}}.dump(), "application/json");
}

bool parseStudent(const json& body, Student& student, string& error) {
    if (!body.is_object() || !body.contains("id") || !body.contains("name") || !body.contains("age") || !body.contains("course")) { error = "Missing student fields."; return false; }
    if (!body["id"].is_number_integer() || !body["name"].is_string() || !body["age"].is_number_integer() || !body["course"].is_string()) { error = "Invalid student field types."; return false; }

    student.id = body["id"].get<int>();
    student.name = trimCopy(body["name"].get<string>());
    student.age = body["age"].get<int>();
    student.course = trimCopy(body["course"].get<string>());

    if (student.id <= 0) { error = "Student ID must be positive."; return false; }
    if (!validText(student.name) || !validText(student.course)) { error = "Name and course must contain 1-100 characters."; return false; }
    if (student.age < 1 || student.age > 120) { error = "Age must be between 1 and 120."; return false; }
    return true;
}

bool parseUpdate(const json& body, string& name, int& age, string& course, string& error) {
    if (!body.is_object() || !body.contains("name") || !body.contains("age") || !body.contains("course") || !body["name"].is_string() || !body["age"].is_number_integer() || !body["course"].is_string()) { error = "Invalid student data."; return false; }
    name = trimCopy(body["name"].get<string>());
    age = body["age"].get<int>();
    course = trimCopy(body["course"].get<string>());
    if (!validText(name) || !validText(course)) { error = "Name and course must contain 1-100 characters."; return false; }
    if (age < 1 || age > 120) { error = "Age must be between 1 and 120."; return false; }
    return true;
}

int main() {
    filesystem::create_directories(DATA_FILE.substr(0, DATA_FILE.find_last_of('/')));
    httplib::Server server;

    server.set_mount_point("/", PUBLIC_DIR);
    server.set_default_headers({{"Access-Control-Allow-Origin", "*"}, {"Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"}, {"Access-Control-Allow-Headers", "Content-Type"}});

    server.Options(R"(/api/students(?:/.*)?)", [](const httplib::Request&, httplib::Response& res) { res.status = 204; });

    server.Get("/api/students", [](const httplib::Request&, httplib::Response& res) {
        lock_guard<mutex> lock(dataMutex);
        json result = json::array();
        for (const auto& student : loadStudentsLocked()) result.push_back(studentToJson(student));
        res.set_content(result.dump(2), "application/json");
    });

    server.Post("/api/students", [](const httplib::Request& req, httplib::Response& res) {
        try {
            Student student{};
            string error;
            if (!parseStudent(json::parse(req.body), student, error)) { sendError(res, 400, error); return; }
            lock_guard<mutex> lock(dataMutex);
            auto students = loadStudentsLocked();
            if (any_of(students.begin(), students.end(), [&](const Student& item) { return item.id == student.id; })) { sendError(res, 409, "Student ID already exists."); return; }
            students.push_back(student);
            if (!saveStudentsLocked(students)) { sendError(res, 500, "Could not save student records."); return; }
            res.status = 201;
            res.set_content(studentToJson(student).dump(), "application/json");
        } catch (const exception& e) { sendError(res, 400, e.what()); }
    });

    server.Put(R"(/api/students/(\d+))", [](const httplib::Request& req, httplib::Response& res) {
        try {
            long parsed = stoll(req.matches[1].str());
            if (parsed <= 0 || parsed > INT_MAX) { sendError(res, 400, "Invalid student ID."); return; }
            int id = static_cast<int>(parsed);
            string name, course, error;
            int age;
            if (!parseUpdate(json::parse(req.body), name, age, course, error)) { sendError(res, 400, error); return; }

            lock_guard<mutex> lock(dataMutex);
            auto students = loadStudentsLocked();
            auto it = find_if(students.begin(), students.end(), [id](const Student& item) { return item.id == id; });
            if (it == students.end()) { sendError(res, 404, "Student not found."); return; }
            it->name = name; it->age = age; it->course = course;
            if (!saveStudentsLocked(students)) { sendError(res, 500, "Could not save student records."); return; }
            res.set_content(studentToJson(*it).dump(), "application/json");
        } catch (const exception& e) { sendError(res, 400, e.what()); }
    });

    server.Delete(R"(/api/students/(\d+))", [](const httplib::Request& req, httplib::Response& res) {
        try {
            long parsed = stoll(req.matches[1].str());
            if (parsed <= 0 || parsed > INT_MAX) { sendError(res, 400, "Invalid student ID."); return; }
            int id = static_cast<int>(parsed);
            lock_guard<mutex> lock(dataMutex);
            auto students = loadStudentsLocked();
            size_t oldSize = students.size();
            students.erase(remove_if(students.begin(), students.end(), [id](const Student& student) { return student.id == id; }), students.end());
            if (students.size() == oldSize) { sendError(res, 404, "Student not found."); return; }
            if (!saveStudentsLocked(students)) { sendError(res, 500, "Could not save student records."); return; }
            res.set_content(json{{"message", "Student deleted successfully."}}.dump(), "application/json");
        } catch (const exception& e) { sendError(res, 400, e.what()); }
    });

    cout << "====================================\n       StudentSphere Server\n====================================\n";
    cout << "Web: http://127.0.0.1:8080\nAPI: http://127.0.0.1:8080/api/students\n";
    if (!server.listen("127.0.0.1", 8080)) { cerr << "Failed to start server. Port 8080 may be in use.\n"; return 1; }
    return 0;
}
