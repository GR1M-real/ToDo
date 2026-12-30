# CSE121 Team To-Do List Manager (`ToDo`)

A C11 console application for managing team tasks, deadlines, dependencies, and progress tracking—built with a doubly linked list, prerequisite cycle detection, strict input/date validation, an ANSI terminal dashboard, and persistent file storage.

---

## Features

- **Task Management:** Create, update, find, and remove tasks with ID, title, team leader, up to 5 additional team members, estimated hours, and `YYYY-MM-DD HH:MM` deadlines.
- **Doubly Linked List (`TaskList`):** $O(1)$ tail insertion, $O(1)$ node unlinking, and forward (`head -> tail`) or reverse (`tail -> head`) table views.
- **Dependency & Cycle Protection:** Link each task to an optional prerequisite task. Automatically blocks self-dependencies, circular dependency chains, starting a task before its prerequisite is completed, and deleting tasks that others depend on.
- **Chronological & Timeliness Tracking:** Enforces `actual_finish >= actual_start` and `actual_start >= prereq->actual_finish`, automatically marking completed tasks as `ON_TIME` or `LATE`.
- **Two-Pass Persistent Storage:** Saves tasks in a pipe-delimited (`|`) format and uses a two-pass loader so prerequisite links resolve regardless of line order in `tasks.txt`.
- **Zero External Dependencies:** Pure C11 standard library with cross-platform per-user storage and Windows ANSI console support.

---

## Project Structure

```text
ToDo/
├── CMakeLists.txt
├── README.md
├── headers/
│   ├── datetime.h       # DateTime struct & parsing/comparison declarations
│   └── task.h           # Task, TaskList, enums, and core API declarations
└── sourcefiles/
    ├── main.c           # Dashboard UI, safe input helpers, menu handlers, & data path
    ├── list.c           # Doubly linked list CRUD, cycle detection, & status lifecycle
    ├── datetime.c       # Strict YYYY-MM-DD HH:MM parser & chronological comparator
    ├── display.c        # ANSI-colored task cards and forward/reverse tables
    └── fileio.c         # Pipe-delimited save_tasks() and two-pass load_tasks()
```

---

## Building & Installing

### Prerequisites
- A C11 compiler (`gcc`, `clang`, or MSVC / Visual Studio)
- [CMake](https://cmake.org/) 3.16 or newer (optional—you can also compile directly)

### Option 1: Build with CMake (Windows, macOS, Linux)

```bash
git clone https://github.com/GR1M-real/ToDo.git
cd ToDo/ToDo
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Run the compiled binary:
- **Windows:** `.\build\ToDo.exe` (or `.\build\Release\ToDo.exe` with MSVC multi-config)
- **macOS / Linux:** `./build/ToDo`

Optional system-wide install:
```bash
cmake --install build
```

### Option 2: Direct Compile (GCC / Clang)

```bash
git clone https://github.com/GR1M-real/ToDo.git
cd ToDo/ToDo
gcc -std=c11 -Iheaders sourcefiles/*.c -o ToDo
./ToDo
```

---

## Menu Options

| Option | Action | Description |
| :---: | :--- | :--- |
| `[1]` | **Add Task** | Create a new task with ID, title, leader, estimate, deadline, members, and optional prerequisite |
| `[2]` | **Update Task** | Edit an existing task's details, members, deadline, or prerequisite |
| `[3]` | **Remove Task** | Delete a task by ID (blocked if other tasks depend on it) |
| `[4]` | **Start Task** | Record `actual_start` and move from `NOT_STARTED` to `IN_PROGRESS` |
| `[5]` | **Complete Task** | Record `actual_finish`, move to `COMPLETED`, and evaluate `ON_TIME` / `LATE` |
| `[6]` | **Find Task** | Look up a task by ID and print its full detail card |
| `[7]` | **Display Forward** | Show all tasks from `head` to `tail` |
| `[8]` | **Display Reverse** | Show all tasks from `tail` to `head` |
| `[0]` | **Save & Exit** | Save all tasks to disk, free memory, and exit |

---

## Data Storage (`tasks.txt`)

To work cleanly for every user regardless of where the executable is installed or launched from, `ToDo` stores `tasks.txt` in the user's application data directory:

- **Windows:** `%LOCALAPPDATA%\ToDo\tasks.txt`
- **Linux / macOS:** `$XDG_DATA_HOME/todo/tasks.txt` (or `~/.local/share/todo/tasks.txt`)

Each line uses 11 pipe-delimited (`|`) fields:
```text
id|title|leader|member1;member2|estimate_hours|deadline|actual_start|actual_finish|progress|timeliness|prereq_id
```
- Unset timestamps and empty member lists are stored as `-`.
- `prereq_id` is `0` when a task has no prerequisite.
