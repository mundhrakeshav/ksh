Plan of attack
1) Minimal REPL (read–eval–print loop)
- Read a line with getline (or fgets).
- Trim newline, skip empty input.
- Built-in “exit” to quit.

2) Tokenize the command line
- Split on whitespace into argv[].
- For now, no quotes/escapes—add later if desired.

3) Fork/exec basic commands
- Parent waits (waitpid) for the child.
- In child: execvp(argv, argv).

4) Add built-ins: cd and exit
- cd must run in the parent (use chdir).
- exit ends the shell loop.

5) I/O redirection
- Detect “> file” and “< file”.
- In child: open the file and dup2 to STDOUT/STDIN, then exec.
- Remove redirection tokens from argv.

6) Single pipeline cmd1 | cmd2
- Create a pipe().
- Fork left child: dup2(pipe_write, STDOUT_FILENO), close fds, exec cmd1.
- Fork right child: dup2(pipe_read, STDIN_FILENO), close fds, exec cmd2.
- Parent closes both ends and waits for both children.

7) Multiple pipelines (optional stretch)
- Generalize to N commands by chaining pipes.

8) Quality-of-life
- Prompt string (e.g., “mini$ ”).
- Handle Ctrl+C (SIGINT) so it interrupts child, not the shell.
- Trim spaces, basic error messages (perror).


Only the commands whose effects have to happen **inside the shell process itself** (or that cannot be achieved by simply `fork` + `execvp`) must be handled “manually” as *built-ins*. Everything else can be executed exactly the way you are already doing it (fork, exec, wait).

Below are the usual cases, grouped by necessity for a *minimal* and a *full-featured* shell.

***

### Must-have built-ins for a minimal shell

1. **cd**
   -  Changes the shell’s current working directory.
   -  If you executed an external `/bin/cd` it would run in the child and the parent shell would stay where it was, so you *must* call `chdir()` in the parent.

2. **exit** (and optional numeric status, e.g. `exit 2`)
   -  Tells the shell loop to break and returns control to the OS.
   -  Needs no `fork`; you simply `return` or `exit()` from `main`.

***

### Nice-to-have built-ins you may add later

3. **pwd**
   -  Uses `getcwd()` and prints the directory.
   -  External `/bin/pwd` works, but a built-in avoids a fork and is always correct even after a just-executed `chdir()`.

4. **echo**
   -  Easy to implement; avoids a fork in scripts but not strictly required.

5. **export / unset / set**
   -  Manipulate the shell’s environment or variables (`setenv`, `unsetenv`).
   -  Must be internal so that subsequent commands inherit the changed environment.

6. **alias / unalias**
   -  Handled by the shell’s parser before execution.

7. **jobs / fg / bg / kill / wait**
   -  Needed only once you implement job control (background `&`, `SIGTSTP`, etc.).
   -  They inspect or control the process table the shell is already managing.

8. **history**, **!number**, `source file`, `.` (dot)
   -  Quality-of-life features; all require direct access to the shell’s internal state.

***

### Features—not commands—handled by the shell core

-  **I/O redirection (`>`, `>`, `2>`, etc.)**
-  **Pipelines (`cmd1 | cmd2`)**
-  **Background execution (`&`)**
-  **Variable, command and arithmetic expansion**
-  **Globbing (`*`, `?`, `[a-z]`)**

These are not *commands* but syntax the shell must interpret before it ever calls `execvp()`.

***

### Summary

For the project plan you outlined you are **required** to implement only:

-  **exit**
-  **cd**

All other usual shell commands can be left to `execvp()` until you decide you need the extra performance or capabilities that built-ins provide.
