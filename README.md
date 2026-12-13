# NanoShell

A lightweight Unix/Linux shell implementation written in C (`C11`) supporting local and exported shell variables, variable expansion (`$VAR`), built-in commands, external program execution via `fork()` and `execve()`, and I/O redirection (`<`, `>`, `2>`).

## Features

* **Interactive Command Loop:** Reads and trims input lines with `getline()`, handles empty input cleanly, and tracks `last_status`.
* **Shell & Environment Variables:**
  * Initializes exported variables from `environ`.
  * Supports variable assignment (`NAME=value`) and `export VAR...` for passing variables to child processes.
  * Expands `$VAR` tokens in command arguments and redirection targets.
* **Built-in Commands:** `cd`, `pwd`, `echo`, `export`, and `exit`.
* **External Command Execution:** Searches `PATH` (or executes direct paths containing `/`) using `fork()` and `execve()`, waiting on child processes with `waitpid()`.
* **I/O Redirection:** Supports `<` (`stdin`), `>` (`stdout`), and `2>` (`stderr`), including multiple redirections on the same command line and aborting command execution if a redirection fails.

## Compilation

Compile with `gcc` on Linux/Unix:

```bash
gcc -Wall -Wextra -Werror -std=c11 -o nanoshell nanoshell.c
```

*(Replace `nanoshell.c` with your source file name if different.)*

## Usage Example

```text
Nano Shell Prompt > pwd
/home/user/nanoshell
Nano Shell Prompt > GREETING=Hello
Nano Shell Prompt > export GREETING
Nano Shell Prompt > echo $GREETING World > greeting.txt
Nano Shell Prompt > cat < greeting.txt
Hello World
Nano Shell Prompt > ls /nonexistent_dir 2> error.log
Nano Shell Prompt > cat < error.log
ls: cannot access '/nonexistent_dir': No such file or directory
Nano Shell Prompt > exit
Good Bye
```
