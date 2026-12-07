# 🎓 StudentSphere — Student Record Management System

A student record management application built with **C++, HTML, CSS, and JavaScript**.

## Features

- Add, view, search, edit, and delete students
- Dashboard statistics and CSV export
- Dark mode
- File-based local storage
- REST API backed by cpp-httplib

## Project Structure

```text
StudentSphere/
├── data/
│   └── students.txt
├── include/
│   ├── httplib.h
│   └── json.hpp
├── public/
│   ├── index.html
│   ├── style.css
│   └── script.js
├── src/
│   ├── main.cpp
│   └── server.cpp
├── .gitignore
└── README.md
```

## Requirements

- Windows
- MinGW-w64 / MSYS2 UCRT64
- Modern web browser

## Build and Run

```powershell
g++ -std=c++17 -Wall -Wextra -I include src/server.cpp -o server.exe -lws2_32
.\server.exe
```

Then open:

`http://127.0.0.1:8080`

The API is available at:

`http://127.0.0.1:8080/api/students`

## API Endpoints

| Method | Endpoint | Description |
|---|---|---|
| GET | `/api/students` | Retrieve all records |
| POST | `/api/students` | Add a record |
| PUT | `/api/students/{id}` | Update a record |
| DELETE | `/api/students/{id}` | Delete a record |

## Data Storage

Records use the format:

```text
ID "Name" Age "Course"
```

for example:

```text
101 "Rahul Kumar" 22 "Computer Science"
```

The server and CLI share this format. Back up `data/students.txt` to preserve records.
