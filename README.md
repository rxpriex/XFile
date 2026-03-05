# XFile

A small cross-platform C library providing a clean abstraction over file
operations on Linux and Windows.

XFile wraps platform-specific APIs (`open`/`read`/`write` on POSIX and
`CreateFile`/`ReadFile`/`WriteFile` on Windows) behind a unified interface
using an opaque `rx_file` type.

---

## Features

- Cross-platform (Linux / Windows)
- Opaque struct for encapsulation
- Automatic retry on partial reads/writes
- CMake installable library
- Exported CMake package config
- Bitflag-based file open modes
- Error handling per file instance

---

## Installation

### Build

```bash
git clone <repo>
cd XFile
cmake -S . -B build
cmake --build build
````

### Install

```bash
cmake --install build
```

This installs:

* `libXFile.a` / `XFile.lib`
* Headers under `include/XFile`
* CMake package config files

---

## Using in Another CMake Project

After installation:

```cmake
find_package(XFile REQUIRED)

add_executable(my_app main.c)
target_link_libraries(my_app PRIVATE XFile::XFile)
```

## Basic Usage Example

```c
#include <rx_file.h>
#include <stdio.h>

int main() {
    rx_file *file = _open("example.txt", READ_ONLY);

    if (!_exists(file)) {
        printf("Failed to open file\n");
        return 1;
    }

    long bytes_read;
    void *data = _read(file, _get_size(file), &bytes_read);

    fwrite(data, 1, bytes_read, stdout);

    free(data);
    _close(file);

    return 0;
}
```

---

## API Overview

### File Open Flags

```c
typedef enum {
    READ_ONLY     = 1 << 0,
    WRITE_ONLY    = 1 << 1,
    CREATE_NEW    = 1 << 2,
    CREATE_ONLY   = 1 << 3,
    SHARED_ACCESS = 1 << 4
} fstream_type;
```

These flags are bitwise combinable.

---

### Core Functions

| Function                             | Description                   |
| ------------------------------------ | ----------------------------- |
| `_open(path, type)`                  | Open a file                   |
| `_close(file)`                       | Close file and free resources |
| `_read(file, size, bytes_read)`      | Read bytes with retry logic   |
| `_write(file, source, offset, size)` | Write with retry logic        |
| `_exists(file)`                      | Check if file handle is valid |
| `_get_size(file)`                    | Get file size                 |
| `_get_error(file)`                   | Get last error                |
| `_set_pointer(file, offset, pos)`    | Move file pointer             |
| `_copy(source, destination)`         | Copy file                     |

---

## Error Handling

Errors are stored per `rx_file` instance.

Platform-specific error values are normalized:

* `ERROR_FILE_EXISTS`
* `INVALID_FILE`

Retrieve error with:

```c
int err = _get_error(file);
```

## Testing

The repository contains a `file-test` executable:

```bash
cmake --build build
./build/bin/file-test
```

---

## Generating Documentation

This project is Doxygen-ready.

Add to your `Doxyfile`:

```
USE_MDFILE_AS_MAINPAGE = README.md
OPTIMIZE_OUTPUT_FOR_C  = YES
```

Then run:

```bash
doxygen
```

---

## Project Structure

```
XFile/
├── include/
│   └── rx_file.h
├── src/
├── file-test/
├── cmake/
├── CMakeLists.txt
└── README.md
```
