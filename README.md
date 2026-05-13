# File Explorer (xfind)

> A Unix command-line tool that recursively walks directory trees and prints files with size and permissions — built from scratch in C using POSIX syscalls.

---

## Features

- Recursively walks any directory tree
- Displays file size (human-readable) and permission string for every file
- Filter by type: files only or directories only (`--type`)
- Filter by filename pattern (`--name`)
- Filter by file size (`--size`)

---

## Build

```bash
gcc -o xfind main.c
```

Or with CMake:

```bash
mkdir build && cd build
cmake ..
make
```

---

## Usage

```bash
xfind <path> [--type f|d] [--name pattern] [--size +/-N[K|M|G]]
```

### Options

| Flag | Description |
|------|-------------|
| `--type f` | Show regular files only |
| `--type d` | Show directories only |
| `--name "*.c"` | Filter by filename pattern (glob) |
| `--size +1M` | Show files larger than 1MB |
| `--size -500K` | Show files smaller than 500KB |
| `--help` | Show usage information |

### Size units

| Unit | Multiplier |
|------|------------|
| `K` | × 1,024 |
| `M` | × 1,048,576 |
| `G` | × 1,073,741,824 |
| none | bytes |

---

## Examples

```bash
# List all files recursively
xfind /home/david

# Files only
xfind /home/david --type f

# All .c files
xfind /home/david --name "*.c"

# Files larger than 1MB
xfind /home/david --size +1M

# .c files smaller than 10KB
xfind /home/david --type f --name "*.c" --size -10K
```

### Sample output

```
/home/david/main.c             2.0KB  -rw-r--r--
/home/david/parser.c           3.4KB  -rw-r--r--
/home/david/shell/tokenize.c   890B   -rw-r--r--
/home/david/build/app          33.7KB -rwxr-xr-x
```

---

## How it works

| Syscall | Purpose |
|---------|---------|
| `opendir` / `readdir` | Open and iterate directory entries |
| `closedir` | Release directory handle |
| `stat` | Fetch file size, type, and permission bits |
| `fnmatch` | Glob pattern matching for `--name` |

The tool skips `.` and `..` entries automatically to prevent infinite recursion. Directories are always traversed regardless of the active filter — filters only affect what gets printed.

Permission strings are built by checking each of the 9 permission bits (`S_IRUSR`, `S_IWUSR`, `S_IXUSR`, etc.) against `st_mode` using bitwise AND.
