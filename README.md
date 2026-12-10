*This project has been created as part of the 42 curriculum by ilaakoub.*

# get_next_line

## Description

**get_next_line** is a function that reads a file descriptor and returns
one line at a time, each time it is called. The goal is to learn how
`static` variables keep their value between calls, how `read()` works on a
file descriptor, and how to manage heap memory without leaks.

The function prototype is:

```c
char *get_next_line(int fd);
```

### Behavior

- Each call returns the next line of the file, **including the terminating
  `\n`**. The only exception is the last line of a file that does not end
  with `\n`.
- It returns `NULL` when there is nothing else to read, or when an error
  occurred.
- It works on regular files and on the standard input.
- The returned line is allocated with `malloc()`: the caller must free it.
- Allowed external functions: `read`, `malloc`, `free`. The use of `libft`,
  `lseek()` and global variables is forbidden.
- **Bonus:** it can read from several file descriptors at the same time,
  without mixing their content, using only one `static` variable.

## Instructions

### Compilation

There is no Makefile. The files are compiled together with a test program,
using `cc` and the flags `-Wall -Wextra -Werror`. The size of the buffer
given to `read()` is set with `-D BUFFER_SIZE=n`.

Mandatory part:

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=5 \
    get_next_line.c get_next_line_utils.c main.c -o gnl
```

Bonus part (use only the `_bonus` files, never mix them with the mandatory
ones):

```bash
cc -Wall -Wextra -Werror -D BUFFER_SIZE=5 \
    get_next_line_bonus.c get_next_line_utils_bonus.c main.c -o gnl_bonus
```

The project also compiles without the `-D BUFFER_SIZE` flag: a default
value is defined in the header.

### Usage

Include the header, open a file, and call `get_next_line()` in a loop until
it returns `NULL`. Free every line after using it:

```c
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "get_next_line.h"

int main(void)
{
    int     fd;
    char    *line;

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

With the bonus (`#include "get_next_line_bonus.h"`), several file
descriptors can be read in turn. Each one keeps its own position:

```c
    line = get_next_line(fd1);   /* first line of file 1  */
    free(line);
    line = get_next_line(fd2);   /* first line of file 2  */
    free(line);
    line = get_next_line(fd1);   /* second line of file 1 */
    free(line);
```

### Project structure

```
.
├── README.md
├── get_next_line.h              # prototypes, BUFFER_SIZE default
├── get_next_line.c              # get_next_line() and its static helpers
├── get_next_line_utils.c        # ft_strlen, ft_strjoin, has_newline, ft_free, ft_strlcat
├── get_next_line_bonus.h        # same as the header, with its own include guard
├── get_next_line_bonus.c        # get_next_line() with one saved string per fd
└── get_next_line_utils_bonus.c  # same helpers as get_next_line_utils.c
```

`main.c`, used in the compile commands above, is a personal test file and
is not part of the submission.

## Algorithm and data structure

**Data structure.** The only state kept between two calls is one
`static char *save`: a heap-allocated string that contains the characters
already read from the file but not yet returned to the caller. A temporary
`buffer` of `BUFFER_SIZE + 1` bytes is used for each call to `read()` and is
freed before the function returns.

**Algorithm.** Each call to `get_next_line(fd)` does three steps:

1. **Read into `save`.** While `save` does not contain a `\n`, call
   `read(fd, buffer, BUFFER_SIZE)`. If `read()` returns a positive number
   of bytes, end the buffer with `'\0'` and append it to `save` with
   `ft_strjoin()`. If `read()` returns `0` (end of file) or `-1` (error),
   stop reading.
2. **Check if there is something to return.** If `save` is `NULL` or empty,
   free it, set it to `NULL` and return `NULL`.
3. **Extract the line and update `save`.**
   - `extract_line()` copies the characters from the start of `save` up to
     and including the first `\n` (or up to the end of the string) into a
     new string: this is the returned line.
   - `update_save()` allocates a new string with the characters that come
     after the line, frees the old `save`, and replaces it.

Example with the file `"ab\ncd\n"` and `BUFFER_SIZE = 42`:

```
call 1: read -> save = "ab\ncd\n"   returns "ab\n"   save = "cd\n"
call 2: no read needed (\n in save)  returns "cd\n"   save = ""
call 3: read returns 0, save empty   returns NULL
```

**Why this design.**

- A `static` variable is the only way to keep the extra characters between
  calls without a global variable (forbidden). `read()` may read more than
  one line at once, and the kernel does not let us read those bytes again,
  so they must be saved.
- The loop stops as soon as a `\n` is in `save`, and it does not call
  `read()` at all when `save` already contains a full line. The function
  reads as little as possible and never waits for data it does not need.
- The line is built from `save` and not directly from `buffer`, so the
  result is correct for any `BUFFER_SIZE` (1, 9999, 10000000...) and for
  lines longer or shorter than the buffer.
- `buffer` is freed at every call, and `save` is freed when the end of the
  file is reached, so there are no memory leaks.

**Trade-off.** `ft_strjoin()` allocates a new string at each read, so a
very long line read with a very small `BUFFER_SIZE` costs many copies. This
choice keeps the code simple and the Norm-compliant helpers short.

### Bonus: multiple file descriptors

**Problem.** With a single `static char *save`, all file descriptors would
share the same leftover text. After `get_next_line(3)` then
`get_next_line(4)`, the remainder of fd 3 would be glued to the first line
of fd 4.

**Solution.** The helpers are the same as in the mandatory part, because
they work on one string given as a parameter. Only `get_next_line()`
changes: the static variable becomes an array with one slot per file
descriptor.

```c
static char	*save[1048576];
```

`save[fd]` is the leftover of that file descriptor and nothing else. It is
still **one** static variable (one array), and all slots start at `NULL`.

```
get_next_line(3)  ->  save[3] = "de"
get_next_line(4)  ->  save[4] = "w"      (save[3] is not touched)
get_next_line(3)  ->  continues from "de"
```

**Bounds check.** `fd` is used as an index, so a value outside the array
(`fd < 0` or `fd >= 1048576`) is rejected with `NULL` before any access.
Otherwise `ft_free(&save[fd])` would free and write in memory that does not
belong to the array.

**Memory.** The array has 1048576 slots of 8 bytes, so about 8 MB. It is
stored in static memory (`.bss`), not on the stack. The value 1048576 is the
default `fs.nr_open` limit on Linux, the highest value a file descriptor can
reach. A slot is freed when its file descriptor reaches the end of the file
or an error; if the caller stops reading earlier, that slot stays allocated
until the program exits.

## Resources

### References

- [static variables in C](https://www.geeksforgeeks.org/c/static-variables-in-c/)
- [Using read() system call](https://stackoverflow.com/questions/26723437/using-read-system-call)
- [How a Linux System Call Actually Works](https://medium.com/@sagarmadala/linux-system-calls-explained-a1356dbf9ced)

### Use of AI

- AI was used to explain how `static` variables keep their value between
  calls, and how `read()` moves the offset of a file descriptor.
- AI was used to review the finished code and to point out a behavior
  problem in `read_to_save()` (an unnecessary `read()` call), which I fixed
  myself.
- AI was used to help write this README.
- All the code was written by me.
