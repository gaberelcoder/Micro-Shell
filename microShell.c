#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

extern char **environ;
int microshell_main(int argc, char *argv[]) {
    // Write your code here
    // Do not write a main() function. Instead, deal with microshell_main() as the main function of your program.
 char *shell_name = "nanoshell";
    if (argc > 0 && argv[0] != NULL) {
        shell_name = argv[0];
    }
    (void)shell_name;

    char *line = NULL;
    size_t len = 0;
    int last_status = 0;

    char **var_names = NULL;
    char **var_values = NULL;
    int *var_exported = NULL;
    int var_count = 0;
    int var_cap = 0;

    if (environ != NULL) {
        for (int e = 0; environ[e] != NULL; e++) {
            char *eq = strchr(environ[e], '=');
            if (eq == NULL) {
                continue;
            }

            size_t name_len = (size_t)(eq - environ[e]);
            const char *val_src = eq + 1;
            size_t val_len = strlen(val_src);

            if (var_count >= var_cap) {
                int new_cap = 8;
                if (var_cap != 0) {
                    new_cap = var_cap * 2;
                }
                char **tmp_n = (char **)realloc(var_names, (size_t)new_cap * sizeof(char *));
                char **tmp_v = (char **)realloc(var_values, (size_t)new_cap * sizeof(char *));
                int *tmp_ex = (int *)realloc(var_exported, (size_t)new_cap * sizeof(int));
                if (tmp_n == NULL || tmp_v == NULL || tmp_ex == NULL) {
                    free(tmp_n);
                    free(tmp_v);
                    free(tmp_ex);
                    break;
                }
                var_names = tmp_n;
                var_values = tmp_v;
                var_exported = tmp_ex;
                var_cap = new_cap;
            }

            char *vname = (char *)malloc(name_len + 1);
            char *vval = (char *)malloc(val_len + 1);
            if (vname == NULL || vval == NULL) {
                free(vname);
                free(vval);
                break;
            }

            memcpy(vname, environ[e], name_len);
            vname[name_len] = '\0';
            memcpy(vval, val_src, val_len + 1);

            var_names[var_count] = vname;
            var_values[var_count] = vval;
            var_exported[var_count] = 1;
            var_count++;
        }
    }

    while (1) {
        printf("Nano Shell Prompt > ");
        fflush(stdout);

        int n = getline(&line, &len, stdin);
        if (n == -1) {
            break;
        }

        if (line[n - 1] == '\n') {
            line[n - 1] = '\0';
        }

        char *trim_start = line;
        while (*trim_start == ' ' || *trim_start == '\t') {
            trim_start++;
        }

        char *trim_end = trim_start + strlen(trim_start);
        while (trim_end > trim_start && (*(trim_end - 1) == ' ' || *(trim_end - 1) == '\t')) {
            trim_end--;
        }
        *trim_end = '\0';

        if (*trim_start == '\0') {
            continue;
        }

        if (strchr(trim_start, '=') != NULL) {
            char *eq = strchr(trim_start, '=');
            int valid_assign = 1;

            if (eq == trim_start) {
                valid_assign = 0;
            }

            for (char *c = trim_start; c < eq && valid_assign; c++) {
                if (!(isalnum((unsigned char)*c) || *c == '_')) {
                    valid_assign = 0;
                }
            }

            if (valid_assign && isdigit((unsigned char)trim_start[0])) {
                valid_assign = 0;
            }

            for (char *c = eq + 1; *c != '\0' && valid_assign; c++) {
                if (*c == ' ' || *c == '\t') {
                    valid_assign = 0;
                }
            }

            if (!valid_assign) {
                printf("Invalid command\n");
                last_status = 1;
                continue;
            }

            size_t name_len = (size_t)(eq - trim_start);
            const char *val_src = eq + 1;
            size_t val_len = strlen(val_src);

            int found_idx = -1;
            for (int i = 0; i < var_count; i++) {
                if (strlen(var_names[i]) == name_len && strncmp(var_names[i], trim_start, name_len) == 0) {
                    found_idx = i;
                    break;
                }
            }

            if (found_idx != -1) {
                char *new_val = (char *)malloc(val_len + 1);
                if (new_val == NULL) {
                    last_status = 1;
                    continue;
                }
                memcpy(new_val, val_src, val_len + 1);
                free(var_values[found_idx]);
                var_values[found_idx] = new_val;
            } else {
                if (var_count >= var_cap) {
                    int new_cap = 8;
                    if (var_cap != 0) {
                        new_cap = var_cap * 2;
                    }
                    char **tmp_n = (char **)realloc(var_names, (size_t)new_cap * sizeof(char *));
                    char **tmp_v = (char **)realloc(var_values, (size_t)new_cap * sizeof(char *));
                    int *tmp_ex = (int *)realloc(var_exported, (size_t)new_cap * sizeof(int));
                    if (tmp_n == NULL || tmp_v == NULL || tmp_ex == NULL) {
                        free(tmp_n);
                        free(tmp_v);
                        free(tmp_ex);
                        last_status = 1;
                        continue;
                    }
                    var_names = tmp_n;
                    var_values = tmp_v;
                    var_exported = tmp_ex;
                    var_cap = new_cap;
                }

                char *vname = (char *)malloc(name_len + 1);
                char *vval = (char *)malloc(val_len + 1);
                if (vname == NULL || vval == NULL) {
                    free(vname);
                    free(vval);
                    last_status = 1;
                    continue;
                }

                memcpy(vname, trim_start, name_len);
                vname[name_len] = '\0';
                memcpy(vval, val_src, val_len + 1);

                var_names[var_count] = vname;
                var_values[var_count] = vval;
                var_exported[var_count] = 0;
                var_count++;
            }

            last_status = 0;
            continue;
        }

        int cap = 4;
        int count = 0;
        char **args = (char **)malloc((size_t)cap * sizeof(char *));

        char *in_file = NULL;
        char *out_file = NULL;
        char *err_file = NULL;
        int redir_syntax_err = 0;
        int order[3];   /* redirection types in the order they must be applied */
        int norder = 0;

        char *p = trim_start;
        while (*p != '\0') {
            while (*p == ' ' || *p == '\t') {
                p++;
            }
            if (*p == '\0') {
                break;
            }

            int rtype = 0; /* 1: '<', 2: '>', 3: '2>' */
            if (p[0] == '2' && p[1] == '>') {
                rtype = 3;
                p += 2;
            } else if (*p == '>') {
                rtype = 2;
                p += 1;
            } else if (*p == '<') {
                rtype = 1;
                p += 1;
            }

            if (rtype != 0) {
                while (*p == ' ' || *p == '\t') {
                    p++;
                }
                if (*p == '\0' || *p == '<' || *p == '>' || (p[0] == '2' && p[1] == '>')) {
                    redir_syntax_err = 1;
                    break;
                }

                char *tstart = p;
                while (*p != '\0' && *p != ' ' && *p != '\t' &&
                       *p != '<' && *p != '>' && !(p[0] == '2' && p[1] == '>')) {
                    p++;
                }

                int tlen = (int)(p - tstart);
                char *tword = (char *)malloc((size_t)tlen + 1);
                for (int i = 0; i < tlen; i++) {
                    tword[i] = tstart[i];
                }
                tword[tlen] = '\0';

                if (strchr(tword, '$') != NULL) {
                    size_t exp_cap = 32;
                    size_t exp_len = 0;
                    char *expanded = (char *)malloc(exp_cap);
                    expanded[0] = '\0';

                    char *cur = tword;
                    while (*cur != '\0') {
                        if (*cur == '$' && (isalnum((unsigned char)*(cur + 1)) || *(cur + 1) == '_')) {
                            cur++;
                            char *vstart = cur;
                            while (*cur != '\0' && (isalnum((unsigned char)*cur) || *cur == '_')) {
                                cur++;
                            }
                            size_t vlen = (size_t)(cur - vstart);

                            const char *val_found = "";
                            for (int k = 0; k < var_count; k++) {
                                if (strlen(var_names[k]) == vlen && strncmp(var_names[k], vstart, vlen) == 0) {
                                    val_found = var_values[k];
                                    break;
                                }
                            }

                            size_t add_len = strlen(val_found);
                            while (exp_len + add_len + 1 > exp_cap) {
                                exp_cap *= 2;
                                expanded = (char *)realloc(expanded, exp_cap);
                            }
                            memcpy(expanded + exp_len, val_found, add_len);
                            exp_len += add_len;
                            expanded[exp_len] = '\0';
                        } else {
                            while (exp_len + 2 > exp_cap) {
                                exp_cap *= 2;
                                expanded = (char *)realloc(expanded, exp_cap);
                            }
                            expanded[exp_len++] = *cur;
                            expanded[exp_len] = '\0';
                            cur++;
                        }
                    }

                    free(tword);
                    tword = expanded;
                }

                if (tword[0] == '\0') {
                    free(tword);
                    redir_syntax_err = 1;
                    break;
                }

                if (rtype == 1) {
                    free(in_file);
                    in_file = tword;
                } else if (rtype == 2) {
                    free(out_file);
                    out_file = tword;
                } else if (rtype == 3) {
                    free(err_file);
                    err_file = tword;
                }

                /* move this type to the end of the order list */
                int j = 0;
                for (int i = 0; i < norder; i++) {
                    if (order[i] != rtype) {
                        order[j++] = order[i];
                    }
                }
                order[j++] = rtype;
                norder = j;
                continue;
            }

            char *start = p;
            while (*p != '\0' && *p != ' ' && *p != '\t' &&
                   *p != '<' && *p != '>' && !(p[0] == '2' && p[1] == '>')) {
                p++;
            }

            int word_len = (int)(p - start);
            char *word = (char *)malloc((size_t)word_len + 1);
            for (int i = 0; i < word_len; i++) {
                word[i] = start[i];
            }
            word[word_len] = '\0';

            if (strchr(word, '$') != NULL) {
                size_t exp_cap = 32;
                size_t exp_len = 0;
                char *expanded = (char *)malloc(exp_cap);
                expanded[0] = '\0';

                char *cur = word;
                while (*cur != '\0') {
                    if (*cur == '$' && (isalnum((unsigned char)*(cur + 1)) || *(cur + 1) == '_')) {
                        cur++;
                        char *vstart = cur;
                        while (*cur != '\0' && (isalnum((unsigned char)*cur) || *cur == '_')) {
                            cur++;
                        }
                        size_t vlen = (size_t)(cur - vstart);

                        const char *val_found = "";
                        for (int k = 0; k < var_count; k++) {
                            if (strlen(var_names[k]) == vlen && strncmp(var_names[k], vstart, vlen) == 0) {
                                val_found = var_values[k];
                                break;
                            }
                        }

                        size_t add_len = strlen(val_found);
                        while (exp_len + add_len + 1 > exp_cap) {
                            exp_cap *= 2;
                            expanded = (char *)realloc(expanded, exp_cap);
                        }
                        memcpy(expanded + exp_len, val_found, add_len);
                        exp_len += add_len;
                        expanded[exp_len] = '\0';
                    } else {
                        while (exp_len + 2 > exp_cap) {
                            exp_cap *= 2;
                            expanded = (char *)realloc(expanded, exp_cap);
                        }
                        expanded[exp_len++] = *cur;
                        expanded[exp_len] = '\0';
                        cur++;
                    }
                }

                free(word);
                word = expanded;
            }

            if (count + 1 >= cap) {
                cap = cap * 2;
                args = (char **)realloc(args, (size_t)cap * sizeof(char *));
            }

            args[count] = word;
            count++;
        }

        if (redir_syntax_err) {
            printf("syntax error near redirection\n");
            for (int i = 0; i < count; i++) {
                free(args[i]);
            }
            free(args);
            free(in_file);
            free(out_file);
            free(err_file);
            last_status = 1;
            continue;
        }

        args[count] = NULL;

        if (count == 0) {
            if (in_file != NULL || out_file != NULL || err_file != NULL) {
                printf("missing command\n");
                last_status = 1;
            }
            free(args);
            free(in_file);
            free(out_file);
            free(err_file);
            continue;
        }

        int saved_stdin = -1;
        int saved_stdout = -1;
        int saved_stderr = -1;
        int redir_failed = 0;

        if (norder > 0) {
            fflush(stdout);
            saved_stdin = dup(STDIN_FILENO);
            saved_stdout = dup(STDOUT_FILENO);
            saved_stderr = dup(STDERR_FILENO);
            int err_redirected = 0;

            for (int i = 0; i < norder && !redir_failed; i++) {
                int type = order[i];
                char *file = (type == 1) ? in_file : (type == 2) ? out_file : err_file;
                int target = (type == 1) ? STDIN_FILENO : (type == 2) ? STDOUT_FILENO : STDERR_FILENO;
                int fd = (type == 1) ? open(file, O_RDONLY)
                                     : open(file, O_WRONLY | O_CREAT | O_TRUNC, 0644);

                if (fd < 0 || dup2(fd, target) < 0) {
                    const char *msg = strerror(errno);
                    const char *prefix = (type == 1) ? "cannot access " : "";

                    if (err_redirected) {
                        fprintf(stderr, "%s%s: %s\n", prefix, file, msg);
                    } else {
                        dup2(saved_stdout, STDOUT_FILENO);
                        printf("%s%s: %s\n", prefix, file, msg);
                        fflush(stdout);
                    }
                    redir_failed = 1;
                } else if (type == 3) {
                    err_redirected = 1;
                }

                if (fd >= 0 && fd != target) {
                    close(fd);
                }
            }
        }

        if (redir_failed) {
            fflush(stdout);
            if (saved_stdin >= 0) { dup2(saved_stdin, STDIN_FILENO); close(saved_stdin); }
            if (saved_stdout >= 0) { dup2(saved_stdout, STDOUT_FILENO); close(saved_stdout); }
            if (saved_stderr >= 0) { dup2(saved_stderr, STDERR_FILENO); close(saved_stderr); }
            for (int i = 0; i < count; i++) {
                free(args[i]);
            }
            free(args);
            free(in_file);
            free(out_file);
            free(err_file);
            last_status = 1;
            continue;
        }

        if (strcmp(args[0], "exit") == 0) {
            printf("Good Bye\n");
            fflush(stdout);
            if (saved_stdin >= 0) { dup2(saved_stdin, STDIN_FILENO); close(saved_stdin); }
            if (saved_stdout >= 0) { dup2(saved_stdout, STDOUT_FILENO); close(saved_stdout); }
            if (saved_stderr >= 0) { dup2(saved_stderr, STDERR_FILENO); close(saved_stderr); }
            for (int i = 0; i < count; i++) {
                free(args[i]);
            }
            free(args);
            free(in_file);
            free(out_file);
            free(err_file);
            free(line);
            for (int i = 0; i < var_count; i++) {
                free(var_names[i]);
                free(var_values[i]);
            }
            free(var_names);
            free(var_values);
            free(var_exported);
            return last_status;
        }
        else if (strcmp(args[0], "export") == 0) {
            if (count < 2) {
                printf("export: missing variable name\n");
                last_status = 1;
            } else {
                int exp_status = 0;
                for (int idx_arg = 1; idx_arg < count; idx_arg++) {
                    int found = -1;
                    for (int k = 0; k < var_count; k++) {
                        if (strcmp(var_names[k], args[idx_arg]) == 0) {
                            found = k;
                            break;
                        }
                    }
                    if (found != -1) {
                        var_exported[found] = 1;
                    } else {
                        printf("export: %s: not found\n", args[idx_arg]);
                        exp_status = 1;
                    }
                }
                last_status = exp_status;
            }
        }
        else if (strcmp(args[0], "echo") == 0) {
            for (int i = 1; i < count; i++) {
                printf("%s", args[i]);
                if (i < count - 1) {
                    printf(" ");
                }
            }
            printf("\n");
            last_status = 0;
        }
        else if (strcmp(args[0], "pwd") == 0) {
            char cwd[1024];
            if (getcwd(cwd, sizeof(cwd)) != NULL) {
                printf("%s\n", cwd);
                last_status = 0;
            } else {
                printf("pwd: %s\n", strerror(errno));
                last_status = 1;
            }
        }
        else if (strcmp(args[0], "cd") == 0) {
            if (count < 2) {
                printf("cd: missing path\n");
                last_status = 1;
            } else {
                if (chdir(args[1]) != 0) {
                    printf("cd: %s: %s\n", args[1], strerror(errno));
                    last_status = 1;
                } else {
                    last_status = 0;
                }
            }
        }
        else {
            int exp_cnt = 0;
            for (int k = 0; k < var_count; k++) {
                if (var_exported[k]) {
                    exp_cnt++;
                }
            }

            char **child_envp = (char **)malloc((size_t)(exp_cnt + 1) * sizeof(char *));
            int e_pos = 0;
            for (int k = 0; k < var_count; k++) {
                if (var_exported[k]) {
                    size_t nlen = strlen(var_names[k]);
                    size_t vlen = strlen(var_values[k]);
                    char *entry = (char *)malloc(nlen + vlen + 2);
                    memcpy(entry, var_names[k], nlen);
                    entry[nlen] = '=';
                    memcpy(entry + nlen + 1, var_values[k], vlen + 1);
                    child_envp[e_pos++] = entry;
                }
            }
            child_envp[e_pos] = NULL;

            int pid = fork();
            if (pid == 0) {
                if (saved_stdin >= 0) close(saved_stdin);
                if (saved_stdout >= 0) close(saved_stdout);
                if (saved_stderr >= 0) close(saved_stderr);

                const char *path_val = "";
                for (int k = 0; k < var_count; k++) {
                    if (var_exported[k] && strcmp(var_names[k], "PATH") == 0) {
                        path_val = var_values[k];
                        break;
                    }
                }

                if (strchr(args[0], '/') != NULL) {
                    execve(args[0], args, child_envp);
                } else if (path_val[0] != '\0') {
                    const char *pcur = path_val;
                    while (1) {
                        const char *colon = strchr(pcur, ':');
                        size_t dlen = 0;
                        if (colon != NULL) {
                            dlen = (size_t)(colon - pcur);
                        } else {
                            dlen = strlen(pcur);
                        }
                        size_t clen = strlen(args[0]);
                        char *full_path = (char *)malloc(dlen + clen + 2);
                        if (dlen > 0) {
                            memcpy(full_path, pcur, dlen);
                            full_path[dlen] = '/';
                            memcpy(full_path + dlen + 1, args[0], clen + 1);
                        } else {
                            memcpy(full_path, args[0], clen + 1);
                        }
                        execve(full_path, args, child_envp);
                        free(full_path);
                        if (colon == NULL) {
                            break;
                        }
                        pcur = colon + 1;
                    }
                }

                printf("%s: command not found\n", args[0]);
                fflush(stdout);
                _exit(127);
            } else if (pid > 0) {
                int wstatus = 0;
                waitpid(pid, &wstatus, 0);
                if (WIFEXITED(wstatus)) {
                    last_status = WEXITSTATUS(wstatus);
                } else if (WIFSIGNALED(wstatus)) {
                    last_status = 128 + WTERMSIG(wstatus);
                }
            } else {
                printf("fork: %s\n", strerror(errno));
                last_status = 1;
            }

            for (int k = 0; k < e_pos; k++) {
                free(child_envp[k]);
            }
            free(child_envp);
        }

        fflush(stdout);
        if (saved_stdin >= 0) { dup2(saved_stdin, STDIN_FILENO); close(saved_stdin); }
        if (saved_stdout >= 0) { dup2(saved_stdout, STDOUT_FILENO); close(saved_stdout); }
        if (saved_stderr >= 0) { dup2(saved_stderr, STDERR_FILENO); close(saved_stderr); }

        for (int i = 0; i < count; i++) {
            free(args[i]);
        }
        free(args);
        free(in_file);
        free(out_file);
        free(err_file);
    }

    free(line);
    for (int i = 0; i < var_count; i++) {
        free(var_names[i]);
        free(var_values[i]);
    }
    free(var_names);
    free(var_values);
    free(var_exported);
    return last_status;
}
