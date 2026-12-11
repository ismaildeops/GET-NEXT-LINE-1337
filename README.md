*This project has been created as part of the 42 curriculum by ilaakoub.*


# get_next_line

## Description

`get_next_line` is a function that reads from a file descriptor and returns one line at a time, each time it is called.

The goal is to understand:

- How `static` variables retain their values between function calls.
- How `read()` works with file descriptors.
- How to manage heap memory and avoid memory leaks.

**Function prototype:**

```
char	*get_next_line(int fd);
```

## Behavior

- Each call returns the next line, including the terminating `\n`.
- The last line is returned without `\n` if the file does not end with one.
- Returns `NULL` when there is nothing left to read or when an error occurs.
- Works with regular files and standard input.
- The returned line is allocated using `malloc()`, so the caller must free it.
- Allowed external functions: `read()`, `malloc()`, and `free()`.
- Using Libft, `lseek()`, and global variables is forbidden.

**Bonus:** Supports reading from multiple file descriptors simultaneously without mixing their contents, using only one static variable.

## Instructions

### Compilation

There is no Makefile. Compile the source files together with a test program using `cc` and the flags `-Wall -Wextra -Werror`.

The buffer size is defined at compilation time using `-D BUFFER_SIZE=n`.

**Mandatory part:**

```
cc -Wall -Wextra -Werror -D BUFFER_SIZE=5 \
    get_next_line.c get_next_line_utils.c main.c -o gnl
```

**Bonus part:**

Use only the bonus files. Never mix them with the mandatory files.

```
cc -Wall -Wextra -Werror -D BUFFER_SIZE=5 \
    get_next_line_bonus.c get_next_line_utils_bonus.c main.c -o gnl_bonus
```

The project also compiles without the `-D BUFFER_SIZE` flag because a default value is defined in the header.

## Usage

Include the header, open a file, and call `get_next_line()` in a loop until it returns `NULL`.

Remember to free every returned line after using it.

```
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "get_next_line.h"

int	main(void)
{
	int		fd;
	char	*line;

	fd = open("test.txt", O_RDONLY);
	if (fd < 0)
		return (1);
	while ((line = get_next_line(fd)))
	{
		printf("%s", line);
		free(line);
	}
	close(fd);
	return (0);
}
```

### Reading from multiple file descriptors (Bonus)

With the bonus implementation (`#include "get_next_line_bonus.h"`), multiple file descriptors can be read in turn. Each descriptor maintains its own remaining content.

```
line = get_next_line(fd1);   /* First line of file 1 */
free(line);

line = get_next_line(fd2);   /* First line of file 2 */
free(line);

line = get_next_line(fd1);   /* Second line of file 1 */
free(line);
```

## Project Structure

The project contains the following files:

- `get_next_line.c`: Main function and mandatory implementation.
- `get_next_line_utils.c`: Helper functions.
- `get_next_line.h`: Mandatory header.
- `get_next_line_bonus.c`: Bonus implementation.
- `get_next_line_utils_bonus.c`: Bonus helper functions.
- `get_next_line_bonus.h`: Bonus header.

`main.c` is a personal test file and is not part of the submission.

## Algorithm and Data Structure

### Data Structure

The only state kept between calls is one static variable:

```
static char	*save;
```

`save` is a heap-allocated string containing characters already read from the file but not yet returned to the caller.

A temporary buffer of `BUFFER_SIZE + 1` bytes is allocated inside `get_next_line()`, passed to `read_to_save()` for reading, and freed before returning.

### Algorithm

Each call to `get_next_line(fd)` follows three steps:

**1. Read into `save` (`read_to_save()`).**

- Tracks the current string length (`len`), allocated buffer size (`capacity`), and a newline flag initialized using `has_newline(save)`.
- While no newline is found, calls `read(fd, buffer, BUFFER_SIZE)`.
- When bytes are read, appends the new data to `save` using `join_free()`.
- Checks `has_newline(buffer)` on the newly read chunk only.
- Stops when a newline is found, EOF (`0`) is reached, or an error (`-1`) occurs.

**2. Validate remaining data.**

If `save` is `NULL` or empty (`save[0] == '\0'`), it is freed using `ft_free(&save)` and the function returns `NULL`.

**3. Extract the line and update `save`.**

- `extract_line()` copies characters from the beginning of `save` up to and including the first newline, or up to the end of the string if no newline exists.
- `update_save()` allocates a new string containing the remaining characters after the extracted line, frees the old `save`, and replaces it with the new string.

### Example

Consider the file `"ab\ncd\n"` with `BUFFER_SIZE = 42`:

```
Call 1:
    read() -> save = "ab\ncd\n"
    returns "ab\n"
    save = "cd\n"

Call 2:
    No read needed (newline already exists in save).
    returns "cd\n"
    save = ""

Call 3:
    read() returns 0 (EOF).
    save is empty.
    returns NULL.
```

### Why This Design?

**1. Linear O(N) performance on large lines**

Instead of reallocating and copying the entire `save` string after every `read()` call, `join_free()` tracks `len` and doubles the allocated capacity whenever more space is needed.

Additionally, `has_newline(buffer)` scans only the newly read chunk rather than rescanning `save` from the beginning.

This avoids O(N²) behavior on long lines with small `BUFFER_SIZE` values, such as `BUFFER_SIZE = 1`.

**2. Minimal system calls**

- Reading stops as soon as a newline is found.
- If `save` already contains a complete line from a previous call, `read()` is skipped.

**3. Support for different BUFFER_SIZE values**

Since the line is assembled inside `save` rather than returned directly from the temporary buffer, the implementation works consistently with different buffer sizes, such as:

- `BUFFER_SIZE = 1`
- `BUFFER_SIZE = 42`
- `BUFFER_SIZE = 10000000`

**4. Memory management**

- The temporary buffer is freed at the end of `read_to_save()`.
- The remaining `save` content is freed when EOF is reached or a read error occurs.
- Every returned line is independently allocated and must be freed by the caller.

## Bonus: Multiple File Descriptors

### The Problem

With a single static `char *save`, all file descriptors would share the same remaining content.

For example, interleaving calls to `get_next_line(3)` and `get_next_line(4)` could mix the remaining content of the two files.

### The Solution

All helper functions (`join_free`, `read_to_save`, `extract_line`, and `update_save`) operate on a single `char *save` passed as a parameter.

This means they remain identical to the mandatory implementation.

Only `get_next_line()` changes its static variable into an array indexed by file descriptor:

```
static char	*save[1048576];
```

Each descriptor has its own independent buffer:

```
save[fd]
```

This isolates the remaining content of each file descriptor while still using only one static variable.

Since static variables are automatically initialized to zero, every array element initially contains `NULL`.

### Example

```
get_next_line(3)  -> save[3] = "de"
get_next_line(4)  -> save[4] = "w"
                   save[3] remains unchanged

get_next_line(3)  -> continues reading from "de"
```

### Bounds Check

Because `fd` is used as an array index, invalid descriptors must be rejected before accessing the array:

```
if (fd < 0 || fd >= 1048576)
    return (NULL);
```

### Memory Considerations

The array contains 1,048,576 pointers.

On a 64-bit system, this requires approximately 8 MB of static memory, usually stored in the `.bss` section.

Each slot is freed automatically when its corresponding file descriptor reaches EOF or encounters a read error.

**Note:** The array size is a fixed implementation limit, not a universal Linux file descriptor limit. Linux's `fs.nr_open` is a configurable kernel limit and may differ between systems.

## Resources

### References

- Static variables in C.
- Using the `read()` system call.
- How a Linux system call actually works.

## Use of AI

AI was used for:

- Explaining how static variables retain their values between function calls.
- Understanding how `read()` advances a file descriptor's offset.
- Reviewing edge cases and memory management.
- Analyzing time complexity, especially capacity growth in `join_free()` and chunk-based newline detection.
- Checking 42 Norminette compliance.
- Structuring and updating this README.

**All code was written and tested by me.**

Clarify the newline search complexityShow the actual project tree