# Timetable Engine

Timetable Engine is a high-performance C++ optimization engine designed to solve
individual assignment problems. Originally developed for allocating university
students to specific lab and exercise sections across enrolled courses according
to their preferences, the engine is domain-agnostic and can assign individuals
to recurring time blocks for work shifts, duty rosters, or scheduled activities.

---

## Core Domain Model

The engine models scheduling allocations using three primary abstractions:
**Users**, **Groups**, and **Slots**.

- **User**: An individual who requires schedule assignments across one or more
  Groups.
- **Group**: An entity representing a subject, course, or duty category.
- **Slot**: A collection of time blocks allocated to a specific group.

---

## Model Constraints

The engine formulates and solves an Integer Linear Programming (ILP) problem
subject to three strict constraints:

1. **Exact Single-Slot Assignment**: Every User enrolled in a Group must be
   assigned to **exactly one** Slot belonging to that Group. A User cannot
   attend multiple Slots of the same Group or remain unassigned.
2. **Conflict Prevention (No Time Overlaps)**: A User cannot be assigned to
   multiple Slots that overlap in time. Any temporal overlap across a User's
   assigned Slots—accounting for start and end times, weekly recurrence, and
   week offsets—is strictly prohibited.
3. **Capacity Limit Enforcement**: The total number of Users assigned to any
   single Slot cannot exceed that Slot's specified maximum capacity.

---

## Technology Stack

- **C++**: Core logic and optimization model construction.
- **HiGHS**: High-performance solver for Linear Programming (LP) and
  Mixed-Integer Linear Programming (MILP).
- **Google FlatBuffers**: Zero-copy binary serialization format for fast
  input/output handling.
  - `payload.fbs`: Input schema defining Users, Groups, Slots, capacities, and
    enrollment relations.
  - `output.fbs`: Output schema defining resulting User-to-Slot assignments.
- **GoogleTest (gtest)**: Framework for unit and integration testing.

---

## Data Serialization

Input and output data are passed as FlatBuffers binary files to minimize
serialization overhead.

- **Input Files (`.ttinput`)**: Binary files conforming to `payload.fbs`.
  Located in the input directory passed to the executable.
- **Output Files (`.ttoutput`)**: Binary files conforming to `output.fbs`.
  Generated upon successful optimization.

---

## Usage

### Command-Line Interface

The executable takes a mandatory positional argument pointing to a directory
containing `.ttinput` files, along with optional configuration flags.

```bash
timetable_engine <input_directory> [options]
```

### Arguments and Options

| Parameter / Flag    | Argument | Description                                                         | Required |
| :------------------ | :------- | :------------------------------------------------------------------ | :------- |
| `<input_directory>` | `<path>` | Directory containing `.ttinput` files conforming to `payload.fbs`.  | Yes      |
| `-o`, `--output`    | `<path>` | Output directory where resulting `.ttoutput` files will be written. | No       |

### Examples

Run optimization on an input directory and write results to a specified output
folder:

```bash
./timetable_engine /path/to/input_dir -o /path/to/output_dir
```

Run optimization using short flags:

```bash
./timetable_engine ./data/inputs -o ./data/outputs
```

---

## Building and Testing

### Compilation

Build the project using CMake:

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

### Running Tests

Execute the unit test suite powered by GoogleTest:

```bash
ctest --output-on-failure
```
