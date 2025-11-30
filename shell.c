#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <sys/stat.h>
#include <dirent.h>
#include <termios.h>
#include <ctype.h>
#include <time.h>
#include <stdbool.h>


#include <stdint.h>
#include <termios.h>
#include <sys/types.h>

#define MAX_LINE 2048
#define MAX_ARGS 128
#define HISTORY_SIZE 200
#define MAX_JOBS 200
#define MAX_ALIASES 128
#define PATH_BUF 1024

typedef struct Command {
    char *name;
    char *args[MAX_ARGS];
    char *input_file;
    char *output_file;
    int append;
    struct Command *next;
} Command;

typedef enum { RUNNING, STOPPED } JobState;
typedef struct Job {
    int job_id;
    pid_t pid;
    char command[MAX_LINE];
    JobState state;
} Job;

#define MAX_PROCESSES 20
typedef struct Process {
    int pid;
    int arrival_time;
    int burst_time;
    int remaining_time;
    int completion_time;
    int turnaround_time;
    int waiting_time;
} Process;

static void simulate_fcfs(void) {
    printf("\n=== FCFS Scheduling Simulation ===\n");
    printf("Enter number of processes: ");
    int n;
    if (scanf("%d", &n) != 1) {
        while (getchar() != '\n' && getchar() != EOF) {}
        printf("Invalid\n");
        return;
    }
    if (n <= 0 || n > MAX_PROCESSES) {
        printf("Invalid number (1..%d)\n", MAX_PROCESSES);
        return;
    }

    Process p[MAX_PROCESSES];
    memset(p, 0, sizeof(p));
    int time_val = 0;

    for (int i = 0; i < n; ++i) {
        p[i].pid = i + 1;
        printf("Process %d - Arrival Time: ", i+1);
        scanf("%d", &p[i].arrival_time);
        printf("Process %d - Burst Time: ", i+1);
        scanf("%d", &p[i].burst_time);
        p[i].remaining_time = p[i].burst_time;
    }
    while (getchar() != '\n' && !feof(stdin)) {}

    printf("\nGantt Chart: ");
    for (int i = 0; i < n; ++i) {
        while (time_val < p[i].arrival_time) ++time_val;
        printf("| P%d ", p[i].pid);
        time_val += p[i].burst_time;
        p[i].completion_time = time_val;
        p[i].turnaround_time = p[i].completion_time - p[i].arrival_time;
        p[i].waiting_time = p[i].turnaround_time - p[i].burst_time;
    }
    printf("|\n\n");

    printf("%-8s %-12s %-10s %-10s %-10s\n", "PID","Arrival","Burst","Turnaround","Waiting");
    float avg_tat = 0, avg_wt = 0;
    for (int i = 0; i < n; ++i) {
        printf("%-8d %-12d %-10d %-10d %-10d\n",
               p[i].pid, p[i].arrival_time, p[i].burst_time,
               p[i].turnaround_time, p[i].waiting_time);
        avg_tat += p[i].turnaround_time;
        avg_wt += p[i].waiting_time;
    }
    printf("\nAverage Turnaround Time: %.2f\n", avg_tat / n);
    printf("Average Waiting Time: %.2f\n\n", avg_wt / n);
}

static void simulate_rr(int quantum) {
    if (quantum <= 0) {
        printf("Quantum must be > 0\n");
        return;
    }
    printf("\n=== Round Robin (Quantum = %d) Scheduling Simulation ===\n", quantum);
    printf("Enter number of processes: ");
    int n;
    if (scanf("%d", &n) != 1) {
        while (getchar() != '\n' && getchar() != EOF) {}
        printf("Invalid\n");
        return;
    }
    if (n <= 0 || n > MAX_PROCESSES) {
        printf("Invalid number (1..%d)\n", MAX_PROCESSES);
        return;
    }

    Process p[MAX_PROCESSES];
    memset(p, 0, sizeof(p));
    int time_val = 0, completed = 0;
    int queue[MAX_PROCESSES];
    int front = 0, rear = 0;

    for (int i = 0; i < n; ++i) {
        p[i].pid = i + 1;
        printf("Process %d - Arrival Time: ", i+1);
        scanf("%d", &p[i].arrival_time);
        printf("Process %d - Burst Time: ", i+1);
        scanf("%d", &p[i].burst_time);
        p[i].remaining_time = p[i].burst_time;
    }
    while (getchar() != '\n' && !feof(stdin)) {}

    printf("\nGantt Chart: ");
    while (completed < n) {
        for (int i = 0; i < n; ++i) {
            if (p[i].arrival_time <= time_val && p[i].remaining_time > 0) {
                int found = 0;
                for (int j = front; j < rear; ++j) {
                    if (queue[j % MAX_PROCESSES] == i) { found = 1; break; }
                }
                if (!found) { queue[rear++ % MAX_PROCESSES] = i; }
            }
        }

        if (front < rear) {
            int idx = queue[front++ % MAX_PROCESSES];
            int exec = (p[idx].remaining_time > quantum) ? quantum : p[idx].remaining_time;
            for (int t = 0; t < exec; ++t) printf(" P%d ", p[idx].pid);
            time_val += exec;
            p[idx].remaining_time -= exec;
            if (p[idx].remaining_time <= 0) {
                p[idx].completion_time = time_val;
                p[idx].turnaround_time = time_val - p[idx].arrival_time;
                p[idx].waiting_time = p[idx].turnaround_time - p[idx].burst_time;
                ++completed;
            } else {
                queue[rear++ % MAX_PROCESSES] = idx;
            }
        } else {
            printf(" idle ");
            ++time_val;
        }
    }
    printf("|\n\n");

    printf("%-8s %-12s %-10s %-10s %-10s\n", "PID","Arrival","Burst","Turnaround","Waiting");
    float avg_tat = 0, avg_wt = 0;
    for (int i = 0; i < n; ++i) {
        printf("%-8d %-12d %-10d %-10d %-10d\n",
               p[i].pid, p[i].arrival_time, p[i].burst_time,
               p[i].turnaround_time, p[i].waiting_time);
        avg_tat += p[i].turnaround_time;
        avg_wt += p[i].waiting_time;
    }
    printf("\nAverage Turnaround Time: %.2f\n", avg_tat / n);
    printf("Average Waiting Time: %.2f\n\n", avg_wt / n);
}
#define VFS_MAX_FILES 32
#define VFS_BLOCK_SIZE 128
#define VFS_NAME_LEN 32

typedef struct VFS_File {
    char name[VFS_NAME_LEN];
    int inode;
    int size;
    time_t created;
    time_t modified;
    char data[VFS_BLOCK_SIZE * 4];
} VFS_File;

static VFS_File vfs_files[VFS_MAX_FILES];
static int vfs_file_count = 0;
static int vfs_initialized = 0;

static void vfs_init(void) {
    if (vfs_initialized) return;
    memset(vfs_files, 0, sizeof(vfs_files));
    vfs_file_count = 0;
    vfs_initialized = 1;
}

static void vfs_create(const char *filename) {
    vfs_init();
    if (!filename) { printf("vfs: no filename\n"); return; }
    if (vfs_file_count >= VFS_MAX_FILES) { printf("vfs: filesystem full\n"); return; }
    for (int i = 0; i < vfs_file_count; ++i) {
        if (strcmp(vfs_files[i].name, filename) == 0) {
            printf("vfs: file '%s' already exists\n", filename);
            return;
        }
    }
    VFS_File *f = &vfs_files[vfs_file_count++];
    memset(f, 0, sizeof(*f));
    strncpy(f->name, filename, VFS_NAME_LEN - 1);
    f->name[VFS_NAME_LEN - 1] = '\0';
    f->inode = vfs_file_count;
    f->size = 0;
    f->created = f->modified = time(NULL);
    printf("vfs: created file '%s'\n", filename);
}

static void vfs_write(const char *filename, const char *data) {
    vfs_init();
    if (!filename) { printf("vfs: no filename\n"); return; }
    for (int i = 0; i < vfs_file_count; ++i) {
        if (strcmp(vfs_files[i].name, filename) == 0) {
            if (!data) data = "";
            snprintf(vfs_files[i].data, sizeof(vfs_files[i].data), "%s", data);
            vfs_files[i].size = (int)strlen(vfs_files[i].data);
            vfs_files[i].modified = time(NULL);
            printf("vfs: wrote to '%s' (%d bytes)\n", filename, vfs_files[i].size);
            return;
        }
    }
    printf("vfs: no such file '%s'\n", filename);
}

static void vfs_cat(const char *filename) {
    vfs_init();
    if (!filename) { printf("vfs: no filename\n"); return; }
    for (int i = 0; i < vfs_file_count; ++i) {
        if (strcmp(vfs_files[i].name, filename) == 0) {
            printf("%s\n", vfs_files[i].data);
            return;
        }
    }
    printf("vfs: no such file '%s'\n", filename);
}

static void vfs_ls(void) {
    vfs_init();
    if (vfs_file_count == 0) { printf("(empty)\n"); return; }
    printf("%-20s %-8s %-12s %s\n", "Name", "Size", "Modified", "Created");
    for (int i = 0; i < vfs_file_count; ++i) {
        char mbuf[64], cbuf[64];
        struct tm mtm, ctm;
        localtime_r(&vfs_files[i].modified, &mtm);
        localtime_r(&vfs_files[i].created, &ctm);
        strftime(mbuf, sizeof(mbuf), "%b %d %H:%M", &mtm);
        strftime(cbuf, sizeof(cbuf), "%b %d %H:%M", &ctm);
        printf("%-20s %-8d %-12s %s\n",
               vfs_files[i].name, vfs_files[i].size, mbuf, cbuf);
    }
}

static void vfs_rm(const char *filename) {
    vfs_init();
    if (!filename) { printf("vfs: no filename\n"); return; }
    for (int i = 0; i < vfs_file_count; ++i) {
        if (strcmp(vfs_files[i].name, filename) == 0) {
            if (i + 1 < vfs_file_count) {
                memmove(&vfs_files[i], &vfs_files[i+1],
                        sizeof(VFS_File) * (vfs_file_count - i - 1));
            }
            --vfs_file_count;
            printf("vfs: removed '%s'\n", filename);
            return;
        }
    }
    printf("vfs: no such file '%s'\n", filename);
}

static int handle_vfs(Command *cmd) {
    if (!cmd || !cmd->name) return 0;
    if (strcmp(cmd->name, "vfs") != 0) return 0;
    if (!cmd->args[1]) {
        printf("vfs: missing subcommand (create/write/ls/cat/rm)\n");
        return 1;
    }

    if (strcmp(cmd->args[1], "create") == 0 && cmd->args[2]) {
        vfs_create(cmd->args[2]);
    } else if (strcmp(cmd->args[1], "write") == 0 && cmd->args[2]) {
        char combined[2048] = {0};
        for (int i = 3; cmd->args[i]; ++i) {
            if (strlen(combined) + strlen(cmd->args[i]) + 2 < sizeof(combined)) {
                if (combined[0]) strcat(combined, " ");
                strcat(combined, cmd->args[i]);
            }
        }
        vfs_write(cmd->args[2], combined);
    } else if (strcmp(cmd->args[1], "ls") == 0) {
        vfs_ls();
    } else if (strcmp(cmd->args[1], "cat") == 0 && cmd->args[2]) {
        vfs_cat(cmd->args[2]);
    } else if (strcmp(cmd->args[1], "rm") == 0 && cmd->args[2]) {
        vfs_rm(cmd->args[2]);
    } else {
        printf("vfs: unknown command. Use: create/write/ls/cat/rm\n");
    }
    return 1;
}
static int handle_schedule(Command *cmd) {
    if (!cmd || !cmd->name) return 0;
    if (strcmp(cmd->name, "schedule") != 0) return 0;
    if (!cmd->args[1]) {
        printf("Usage: schedule fcfs | schedule rr <quantum>\n");
        return 1;
    }

    if (strcmp(cmd->args[1], "fcfs") == 0) {
        simulate_fcfs();
    } else if (strcmp(cmd->args[1], "rr") == 0 && cmd->args[2]) {
        int q = atoi(cmd->args[2]);
        if (q <= 0) {
            printf("Invalid quantum\n");
            return 1;
        }
        simulate_rr(q);
    } else {
        printf("Usage: schedule fcfs | schedule rr <quantum>\n");
    }
    return 1;
}

/* ===================== JOB CONTROL / HISTORY / ALIAS ===================== */

static Job jobs[MAX_JOBS];
static int job_count = 0;
static int next_job_id = 1;

static void add_job(pid_t pid, const char *command, JobState state) {
    if (job_count >= MAX_JOBS) return;
    jobs[job_count].job_id = next_job_id++;
    jobs[job_count].pid = pid;
    strncpy(jobs[job_count].command, command ? command : "",
            sizeof(jobs[job_count].command)-1);
    jobs[job_count].command[sizeof(jobs[job_count].command)-1] = '\0';
    jobs[job_count].state = state;
    ++job_count;
}

static void remove_job(pid_t pid) {
    for (int i = 0; i < job_count; ++i) {
        if (jobs[i].pid == pid) {
            for (int j = i; j + 1 < job_count; ++j) jobs[j] = jobs[j+1];
            --job_count;
            return;
        }
    }
}

static Job* find_job(int job_id) {
    for (int i = 0; i < job_count; ++i)
        if (jobs[i].job_id == job_id) return &jobs[i];
    return NULL;
}

static void list_jobs(void) {
    for (int i = 0; i < job_count; ++i) {
        printf("[%d] %s %s\n",
               jobs[i].job_id,
               jobs[i].state==RUNNING ? "Running" : "Stopped",
               jobs[i].command);
    }
}

static char *history[HISTORY_SIZE];
static int history_count = 0;

static void add_history(const char *line) {
    if (!line) return;
    char *copy = strdup(line);
    if (!copy) return;
    if (history_count < HISTORY_SIZE) {
        history[history_count++] = copy;
    } else {
        free(history[0]);
        memmove(history, history + 1, (HISTORY_SIZE - 1) * sizeof(char*));
        history[HISTORY_SIZE - 1] = copy;
    }
}

static void print_history(void) {
    for (int i = 0; i < history_count; ++i) {
        printf("%4d  %s\n", i+1, history[i]);
    }
}

typedef struct Alias {
    char name[64];
    char command[MAX_LINE];
} Alias;

static Alias aliases[MAX_ALIASES];
static int alias_count = 0;

static void add_alias(const char *name, const char *command) {
    if (!name || !command) return;
    for (int i = 0; i < alias_count; ++i) {
        if (strcmp(aliases[i].name, name) == 0) {
            strncpy(aliases[i].command, command,
                    sizeof(aliases[i].command)-1);
            aliases[i].command[sizeof(aliases[i].command)-1] = '\0';
            return;
        }
    }
    if (alias_count < MAX_ALIASES) {
        strncpy(aliases[alias_count].name, name,
                sizeof(aliases[alias_count].name)-1);
        aliases[alias_count].name[sizeof(aliases[alias_count].name)-1]
            = '\0';
        strncpy(aliases[alias_count].command, command,
                sizeof(aliases[alias_count].command)-1);
        aliases[alias_count].command[sizeof(aliases[alias_count].command)-1]
            = '\0';
        ++alias_count;
    }
}

static const char* check_alias(const char *name) {
    if (!name) return NULL;
    for (int i = 0; i < alias_count; ++i)
        if (strcmp(aliases[i].name, name) == 0) return aliases[i].command;
    return NULL;
}
static char* find_command_in_path(const char *cmd) {
    if (!cmd || *cmd == '\0') return NULL;
    if (cmd[0] == '/' || cmd[0] == '.') {
        if (access(cmd, X_OK) == 0) return strdup(cmd);
        return NULL;
    }
    const char *pathenv = getenv("PATH");
    if (!pathenv) return NULL;
    char *pathdup = strdup(pathenv);
    if (!pathdup) return NULL;
    char full[PATH_BUF];
    char *saveptr = NULL;
    char *dir = strtok_r(pathdup, ":", &saveptr);
    while (dir) {
        snprintf(full, sizeof(full), "%s/%s", dir, cmd);
        if (access(full, X_OK) == 0) {
            free(pathdup);
            return strdup(full);
        }
        dir = strtok_r(NULL, ":", &saveptr);
    }
    free(pathdup);
    return NULL;
}

static void sigint_handler(int sig) { (void)sig; printf("\n"); fflush(stdout); }
static void sigtstp_handler(int sig) { (void)sig; printf("\n"); fflush(stdout); }

static void sigchld_handler(int sig) {
    (void)sig;
    int saved = errno;
    while (1) {
        int status;
        pid_t pid = waitpid(-1, &status,
                            WNOHANG | WUNTRACED | WCONTINUED);
        if (pid <= 0) break;
        for (int i = 0; i < job_count; ++i) {
            if (jobs[i].pid == pid) {
                if (WIFEXITED(status) || WIFSIGNALED(status)) {
                    remove_job(pid);
                } else if (WIFSTOPPED(status)) {
                    jobs[i].state = STOPPED;
                } else if (WIFCONTINUED(status)) {
                    jobs[i].state = RUNNING;
                }
                break;
            }
        }
    }
    errno = saved;
}
static void display_prompt(void) {
    char cwd[PATH_BUF];
    if (getcwd(cwd, sizeof(cwd)))
        printf("[my_shell:%s]$ ", cwd);
    else
        printf("[my_shell]$ ");
    fflush(stdout);
}

static char* read_input(void) {
    char *line = NULL;
    size_t n = 0;
    ssize_t r = getline(&line, &n, stdin);
    if (r <= 0) { free(line); return NULL; }
    while (r > 0 && (line[r-1] == '\n' || line[r-1] == '\r')) {
        line[--r] = '\0';
    }
    return line;
}

static void free_tokens(char **tokens) {
    if (!tokens) return;
    for (int i = 0; tokens[i]; ++i) free(tokens[i]);
    free(tokens);
}

static char **tokenize_line(char *line, int *tok_count_out) {
    if (!line) {
        if (tok_count_out) *tok_count_out = 0;
        return NULL;
    }
    size_t cap = 64;
    char **tokens = malloc(cap * sizeof(char*));
    if (!tokens) return NULL;
    int tcount = 0;
    char *p = line;
    while (*p) {
        while (isspace((unsigned char)*p)) ++p;
        if (!*p) break;
        if (tcount + 4 >= (int)cap) {
            cap *= 2;
            char **tmp = realloc(tokens, cap * sizeof(char*));
            if (!tmp) { free_tokens(tokens); return NULL; }
            tokens = tmp;
        }
        if (*p == '\"' || *p == '\'') {
            char q = *p++;
            char *start = p;
            while (*p && *p != q) ++p;
            size_t len = (size_t)(p - start);
            char *tok = malloc(len + 1);
            if (!tok) { free_tokens(tokens); return NULL; }
            memcpy(tok, start, len);
            tok[len] = '\0';
            tokens[tcount++] = tok;
            if (*p == q) ++p;
        } else if (*p == '>' || *p == '<' || *p == '|') {
            if (*p == '>' && *(p+1) == '>') {
                tokens[tcount++] = strdup(">>");
                p += 2;
            } else {
                char tmp[2] = {*p, '\0'};
                tokens[tcount++] = strdup(tmp);
                ++p;
            }
        } else {
            char *start = p;
            while (*p && !isspace((unsigned char)*p)
                   && *p != '>' && *p != '<' && *p != '|') ++p;
            size_t len = (size_t)(p - start);
            char *tok = malloc(len + 1);
            if (!tok) { free_tokens(tokens); return NULL; }
            memcpy(tok, start, len);
            tok[len] = '\0';
            tokens[tcount++] = tok;
        }
    }
    tokens[tcount] = NULL;
    if (tok_count_out) *tok_count_out = tcount;
    return tokens;
}

static void free_command(Command *cmd) {
    while (cmd) {
        Command *n = cmd->next;
        if (cmd->name) free(cmd->name);
        for (int i = 0; i < MAX_ARGS && cmd->args[i]; ++i)
            free(cmd->args[i]);
        if (cmd->input_file) free(cmd->input_file);
        if (cmd->output_file) free(cmd->output_file);
        free(cmd);
        cmd = n;
    }
}

static Command* parse_input(const char *rawline) {
    if (!rawline) return NULL;
    char *line = strdup(rawline);
    if (!line) return NULL;
    int tcount = 0;
    char **tokens = tokenize_line(line, &tcount);
    free(line);
    if (!tokens) return NULL;

    if (tcount > 0) {
        const char *alias_cmd = check_alias(tokens[0]);
        if (alias_cmd) {
            int acount = 0;
            char *alias_dup = strdup(alias_cmd);
            char **alias_tokens = tokenize_line(alias_dup, &acount);
            free(alias_dup);
            int newcap = acount + (tcount - 1) + 1;
            char **combined = malloc(newcap * sizeof(char*));
            if (!combined) {
                free_tokens(alias_tokens);
                free_tokens(tokens);
                return NULL;
            }
            int idx = 0;
            for (int i = 0; i < acount; ++i)
                combined[idx++] = strdup(alias_tokens[i]);
            for (int i = 1; i < tcount; ++i)
                combined[idx++] = strdup(tokens[i]);
            combined[idx] = NULL;
            free_tokens(alias_tokens);
            free_tokens(tokens);
            tokens = combined;
            tcount = idx;
        }
    }

    Command *head = NULL;
    Command *cur = NULL;
    int i = 0;
    while (i < tcount) {
        if (!cur) {
            cur = calloc(1, sizeof(Command));
            if (!cur) break;
            for (int k = 0; k < MAX_ARGS; ++k) cur->args[k] = NULL;
            cur->input_file = NULL;
            cur->output_file = NULL;
            cur->append = 0;
            cur->next = NULL;
            if (!head) head = cur;
            else {
                Command *tmp = head;
                while (tmp->next) tmp = tmp->next;
                tmp->next = cur;
            }
        }
        char *tok = tokens[i];
        if (strcmp(tok, "|") == 0) {
            cur = NULL;
            ++i;
            continue;
        } else if (strcmp(tok, "<") == 0) {
            ++i;
            if (i >= tcount) {
                fprintf(stderr,"syntax error: expected filename after '<'\n");
                break;
            }
            free(cur->input_file);
            cur->input_file = strdup(tokens[i]);
            ++i;
            continue;
        } else if (strcmp(tok, ">") == 0 || strcmp(tok, ">>") == 0) {
            int is_append = (strcmp(tok, ">>") == 0);
            ++i;
            if (i >= tcount) {
                fprintf(stderr,"syntax error: expected filename after '>' or '>>'\n");
                break;
            }
            free(cur->output_file);
            cur->output_file = strdup(tokens[i]);
            cur->append = is_append;
            ++i;
            continue;
        } else {
            char *arg = tokens[i];
            if (arg[0] == '$') {
                char *val = getenv(arg + 1);
                arg = val ? val : "";
            }
            int aidx = 0;
            while (aidx < MAX_ARGS - 1 && cur->args[aidx]) ++aidx;
            if (aidx >= MAX_ARGS - 1) {
                fprintf(stderr,"too many arguments\n");
                ++i;
                continue;
            }
            cur->args[aidx] = strdup(arg);
            cur->args[aidx + 1] = NULL;
            if (!cur->name) cur->name = strdup(cur->args[0]);
            ++i;
            continue;
        }
    }

    free_tokens(tokens);
    return head;
}

static int fat_fd = -1;
static off_t img_size = 0;

struct fat12_info {
    unsigned short bytes_per_sector;
    unsigned char  sectors_per_cluster;
    unsigned short reserved_sector_count;
    unsigned char  num_fats;
    unsigned short max_root_dir_entries;
    unsigned short total_sectors_16;
    unsigned short sectors_per_fat;
    unsigned int   total_sectors;
    unsigned int   root_dir_sectors;
    unsigned int   first_data_sector;
    unsigned int   first_root_dir_sector;
    unsigned int   data_sectors;
    unsigned int   total_clusters;
    unsigned int   root_dir_bytes;
};

static struct fat12_info fatinfo;

static ssize_t pread_full(int fd, void *buf, size_t count, off_t offset) {
    size_t done = 0;
    while (done < count) {
        ssize_t r = pread(fd, (char*)buf + done, count - done, offset + done);
        if (r < 0) return -1;
        if (r == 0) break;
        done += (size_t)r;
    }
    return (ssize_t)done;
}
static int fat12_mount(const char *path) {
    if (!path) return -1;

    if (fat_fd >= 0) {
        close(fat_fd);
        fat_fd = -1;
        img_size = 0;
        memset(&fatinfo, 0, sizeof(fatinfo));
    }

    fat_fd = open(path, O_RDONLY);
    if (fat_fd < 0) {
        perror("fatmount: open");
        return -1;
    }

    struct stat st;
    if (fstat(fat_fd, &st) == 0) img_size = st.st_size;

    unsigned char bpb[512];
    if (pread_full(fat_fd, bpb, sizeof(bpb), 0) != (ssize_t)sizeof(bpb)) {
        perror("fatmount: read boot sector");
        close(fat_fd);
        fat_fd = -1;
        img_size = 0;
        memset(&fatinfo, 0, sizeof(fatinfo));
        return -1;
    }

    fatinfo.bytes_per_sector     = (unsigned short)(bpb[11] | (bpb[12] << 8));
    fatinfo.sectors_per_cluster  = bpb[13];
    fatinfo.reserved_sector_count= (unsigned short)(bpb[14] | (bpb[15] << 8));
    fatinfo.num_fats             = bpb[16];
    fatinfo.max_root_dir_entries = (unsigned short)(bpb[17] | (bpb[18] << 8));
    fatinfo.total_sectors_16     = (unsigned short)(bpb[19] | (bpb[20] << 8));
    fatinfo.sectors_per_fat      = (unsigned short)(bpb[22] | (bpb[23] << 8));

    unsigned int total_sectors_32 =
        (unsigned int)(bpb[32] |
                      (bpb[33] << 8) |
                      (bpb[34] << 16) |
                      (bpb[35] << 24));
    fatinfo.total_sectors = fatinfo.total_sectors_16 ?
                            fatinfo.total_sectors_16 :
                            total_sectors_32;

    fatinfo.root_dir_sectors =
        ((fatinfo.max_root_dir_entries * 32U) +
         (fatinfo.bytes_per_sector - 1U)) /
        fatinfo.bytes_per_sector;

    fatinfo.first_root_dir_sector =
        fatinfo.reserved_sector_count +
        (fatinfo.num_fats * fatinfo.sectors_per_fat);

    fatinfo.first_data_sector =
        fatinfo.first_root_dir_sector + fatinfo.root_dir_sectors;

    fatinfo.data_sectors = fatinfo.total_sectors -
        (fatinfo.reserved_sector_count +
         (fatinfo.num_fats * fatinfo.sectors_per_fat) +
         fatinfo.root_dir_sectors);

    fatinfo.total_clusters = fatinfo.sectors_per_cluster ?
                             (fatinfo.data_sectors /
                              fatinfo.sectors_per_cluster) : 0;

    fatinfo.root_dir_bytes =
        fatinfo.root_dir_sectors * fatinfo.bytes_per_sector;

    if (fatinfo.total_clusters >= 4085) {
        fprintf(stderr,
                "fatmount: warning: clusters=%u (may not be FAT12)\n",
                fatinfo.total_clusters);
    }

    printf("fatmount: mounted '%s' (bytes/sector=%u, sectors/cluster=%u,"
           " reserved=%u, fats=%u, root_entries=%u,"
           " sectors/fat=%u, total_sectors=%u)\n",
           path,
           fatinfo.bytes_per_sector,
           fatinfo.sectors_per_cluster,
           fatinfo.reserved_sector_count,
           fatinfo.num_fats,
           fatinfo.max_root_dir_entries,
           fatinfo.sectors_per_fat,
           fatinfo.total_sectors);
    return 0;
}

static void fat12_unmount(void) {
    if (fat_fd >= 0) {
        close(fat_fd);
        fat_fd = -1;
    }
    img_size = 0;
    memset(&fatinfo, 0, sizeof(fatinfo));
}

static int fat12_read_fat_entry(unsigned int cluster, unsigned int *out) {
    if (fat_fd < 0 || !out) return -1;

    off_t fat_offset =
        (off_t)fatinfo.reserved_sector_count * fatinfo.bytes_per_sector;
    unsigned int entry_offset = (cluster * 3U) / 2U;
    unsigned char buf[2];

    if (pread_full(fat_fd, buf, 2, fat_offset + (off_t)entry_offset) != 2) {
        return -1;
    }

    unsigned int value;
    if (cluster & 0x1U) {
        value = ((buf[1] << 8) | buf[0]) >> 4;
    } else {
        value = ((buf[1] << 8) | buf[0]) & 0x0FFFU;
    }
    *out = value;
    return 0;
}
static off_t fat12_cluster_to_offset(unsigned int cluster) {
    if (cluster < 2) return -1;
    unsigned int sector =
        fatinfo.first_data_sector +
        (cluster - 2U) * fatinfo.sectors_per_cluster;
    return (off_t)sector * fatinfo.bytes_per_sector;
}

struct dir_entry {
    char name[13];          
    unsigned char attr;
    unsigned short time_val;
    unsigned short date_val;
    unsigned short first_cluster;
    unsigned int size;
};

static void fat12_parse_short_name(const unsigned char *raw, char *out) {
    int ni = 0;
    for (int i = 0; i < 8; ++i) {
        if (raw[i] == ' ') continue;
        out[ni++] = (char)raw[i];
    }
    if (raw[8] != ' ' || raw[9] != ' ' || raw[10] != ' ') {
        out[ni++] = '.';
        for (int i = 8; i < 11; ++i) {
            if (raw[i] == ' ') continue;
            out[ni++] = (char)raw[i];
        }
    }
    out[ni] = '\0';
}

static int fat12_list_root(void) {
    if (fat_fd < 0) {
        printf("fatls: no image mounted\n");
        return -1;
    }

    if (fatinfo.root_dir_bytes == 0) {
        printf("fatls: root dir size is 0\n");
        return -1;
    }

    unsigned char *buf = malloc(fatinfo.root_dir_bytes);
    if (!buf) {
        perror("fatls: malloc");
        return -1;
    }

    off_t root_off =
        (off_t)fatinfo.first_root_dir_sector * fatinfo.bytes_per_sector;
    if (pread_full(fat_fd, buf, fatinfo.root_dir_bytes, root_off) !=
        (ssize_t)fatinfo.root_dir_bytes) {
        perror("fatls: read root");
        free(buf);
        return -1;
    }

    printf("%-12s %-10s %-8s\n", "Name", "Size", "Cluster");
    for (unsigned int off = 0;
         off + 32 <= fatinfo.root_dir_bytes;
         off += 32) {
        unsigned char *de = buf + off;
        if (de[0] == 0x00) break;  
        if (de[0] == 0xE5) continue;
        unsigned char attr = de[11];
        if (attr == 0x0F) continue; 
        if (attr & 0x08) continue;  

        char name[13];
        fat12_parse_short_name(de, name);
        unsigned short first =
            (unsigned short)(de[26] | (de[27] << 8));
        unsigned int size =
            (unsigned int)(de[28]        |
                           (de[29] << 8) |
                           (de[30] << 16)|
                           (de[31] << 24));
        printf("%-12s %-10u %-8u\n", name, size, first);
    }

    free(buf);
    return 0;
}
static int fat12_find_root_entry(const char *filename,
                                 struct dir_entry *out) {
    if (fat_fd < 0 || !filename) return -1;
    if (fatinfo.root_dir_bytes == 0) return -1;

    unsigned char *buf = malloc(fatinfo.root_dir_bytes);
    if (!buf) return -1;

    off_t root_off =
        (off_t)fatinfo.first_root_dir_sector * fatinfo.bytes_per_sector;
    if (pread_full(fat_fd, buf, fatinfo.root_dir_bytes, root_off) !=
        (ssize_t)fatinfo.root_dir_bytes) {
        free(buf);
        return -1;
    }
    char target[11];
    memset(target, ' ', sizeof(target));

    int tpos = 0;
    for (int i = 0; filename[i] && filename[i] != '.' && tpos < 8; ++i) {
        target[tpos++] =
            (char)toupper((unsigned char)filename[i]);
    }

    const char *dot = strchr(filename, '.');
    if (dot) {
        int j = 0;
        for (const char *p = dot + 1; *p && j < 3; ++p, ++j) {
            target[8 + j] =
                (char)toupper((unsigned char)*p);
        }
    }

    for (unsigned int off = 0;
         off + 32 <= fatinfo.root_dir_bytes;
         off += 32) {
        unsigned char *de = buf + off;
        if (de[0] == 0x00) break;
        if (de[0] == 0xE5) continue;
        unsigned char attr = de[11];
        if (attr == 0x0F) continue;
        if (attr & 0x08) continue;

        if (memcmp(de, target, 11) == 0) {
            if (out) {
                fat12_parse_short_name(de, out->name);
                out->attr = attr;
                out->time_val =
                    (unsigned short)(de[22] | (de[23] << 8));
                out->date_val =
                    (unsigned short)(de[24] | (de[25] << 8));
                out->first_cluster =
                    (unsigned short)(de[26] | (de[27] << 8));
                out->size =
                    (unsigned int)(de[28]        |
                                   (de[29] << 8) |
                                   (de[30] << 16)|
                                   (de[31] << 24));
            }
            free(buf);
            return 0;
        }
    }

    free(buf);
    return -1;
}

static int fat12_cat(const char *filename) {
    if (fat_fd < 0) {
        printf("fatcat: no image mounted\n");
        return -1;
    }
    if (!filename) {
        printf("fatcat: filename required\n");
        return -1;
    }

    struct dir_entry de;
    if (fat12_find_root_entry(filename, &de) != 0) {
        printf("fatcat: file '%s' not found in root\n", filename);
        return -1;
    }

    if (de.size == 0 || de.first_cluster == 0) {
        return 0;
    }

    size_t cluster_bytes =
        fatinfo.sectors_per_cluster * fatinfo.bytes_per_sector;
    unsigned char *cluster_buf = malloc(cluster_bytes);
    if (!cluster_buf) {
        perror("fatcat: malloc");
        return -1;
    }

    unsigned int cluster = de.first_cluster;
    unsigned int remaining = de.size;

    while (remaining > 0) {
        off_t coff = fat12_cluster_to_offset(cluster);
        if (coff < 0) {
            fprintf(stderr,
                    "fatcat: invalid cluster %u\n", cluster);
            break;
        }

        size_t toread = cluster_bytes;
        if (toread > remaining) toread = remaining;

        ssize_t r = pread_full(fat_fd, cluster_buf, toread, coff);
        if (r < 0 || (size_t)r < toread) {
            perror("fatcat: read cluster");
            break;
        }

        fwrite(cluster_buf, 1, toread, stdout);
        remaining -= (unsigned int)toread;
        if (remaining == 0) break;

        unsigned int next;
        if (fat12_read_fat_entry(cluster, &next) != 0) {
            fprintf(stderr,
                    "fatcat: cannot read FAT for cluster %u\n",
                    cluster);
            break;
        }
        if (next >= 0xFF8) break; 
        if (next == 0x000) {
            fprintf(stderr,
                    "fatcat: cluster chain broken at %u\n",
                    cluster);
            break;
        }
        cluster = next;
    }

    free(cluster_buf);
    return 0;
}


static int handle_builtin(Command *cmd) {
    if (!cmd || !cmd->name) return 0;
    if (handle_vfs(cmd)) return 1;
    if (handle_schedule(cmd)) return 1;
    if (strcmp(cmd->name, "fat12") == 0) {
        const char *sub = cmd->args[1];
        if (!sub) {
            printf("Usage: fat12 mount <img> | fat12 umount | fat12 ls | fat12 cat <file>\n");
            return 1;
        }
        if (strcmp(sub, "mount") == 0) {
            if (!cmd->args[2]) {
                printf("fat12: image path required\n");
            } else {
                fat12_mount(cmd->args[2]);
            }
            return 1;
        } else if (strcmp(sub, "umount") == 0) {
            fat12_unmount();
            printf("fat12: unmounted\n");
            return 1;
        } else if (strcmp(sub, "ls") == 0) {
            fat12_list_root();
            return 1;
        } else if (strcmp(sub, "cat") == 0) {
            if (!cmd->args[2]) {
                printf("fat12: filename required\n");
            } else {
                fat12_cat(cmd->args[2]);
            }
            return 1;
        } else {
            printf("fat12: unknown subcommand\n");
            return 1;
        }
    }

    if (strcmp(cmd->name, "cd") == 0) {
        char *dir = cmd->args[1] ? cmd->args[1] : getenv("HOME");
        if (!dir) dir = "/";
        if (chdir(dir) != 0) perror("cd");
        return 1;
    }
    if (strcmp(cmd->name, "exit") == 0) {
        for (int i = 0; i < history_count; ++i) free(history[i]);
        fat12_unmount();
        exit(0);
    }
    if (strcmp(cmd->name, "pwd") == 0) {
        char cwd[PATH_BUF];
        if (getcwd(cwd, sizeof(cwd))) printf("%s\n", cwd);
        else perror("pwd");
        return 1;
    }
    if (strcmp(cmd->name, "history") == 0) { print_history(); return 1; }
    if (strcmp(cmd->name, "jobs") == 0) { list_jobs(); return 1; }
    if (strcmp(cmd->name, "alias") == 0) {
        if (cmd->args[1]) {
            char *eq = strchr(cmd->args[1], '=');
            if (eq) {
                *eq = '\0';
                char *val = eq + 1;
                size_t len = strlen(val);
                if (len >= 2 && val[0] == '"' && val[len-1] == '"') {
                    val[len-1] = '\0';
                    ++val;
                }
                add_alias(cmd->args[1], val);
            } else {
                printf("alias: bad format. Use alias name=\"command\"\n");
            }
        } else {
            for (int i = 0; i < alias_count; ++i)
                printf("alias %s=\"%s\"\n",
                       aliases[i].name,
                       aliases[i].command);
        }
        return 1;
    }
    if (strncmp(cmd->name, "set", 3) == 0 && cmd->args[1]) {
        char *eq = strchr(cmd->args[1], '=');
        if (eq) {
            *eq = '\0';
            setenv(cmd->args[1], eq+1, 1);
        }
        return 1;
    }
    if (strcmp(cmd->name, "fg") == 0 || strcmp(cmd->name, "bg") == 0) {
        if (!cmd->args[1]) {
            printf("%s: job id required (e.g. %%1)\n", cmd->name);
            return 1;
        }
        int jid = atoi(cmd->args[1] + 1);
        Job *job = find_job(jid);
        if (!job) {
            printf("%s: no such job\n", cmd->name);
            return 1;
        }
        kill(-job->pid, SIGCONT);
        job->state = RUNNING;
        if (strcmp(cmd->name, "fg") == 0) {
            tcsetpgrp(STDIN_FILENO, job->pid);
            int status;
            waitpid(job->pid, &status, WUNTRACED);
            tcsetpgrp(STDIN_FILENO, getpid());
            if (WIFSTOPPED(status)) job->state = STOPPED;
            else remove_job(job->pid);
        }
        return 1;
    }
    return 0;
}
static int execute_pipeline(Command *cmd_list, int background,
                            const char *full_line) {
    if (!cmd_list) return 0;
    Command *cmd = cmd_list;
    int prev_fd = -1;
    int pipefd[2];
    pid_t last_pid = -1;
    pid_t pgid = 0;

    while (cmd) {
        int has_next = (cmd->next != NULL);
        if (has_next) {
            if (pipe(pipefd) < 0) { perror("pipe"); return -1; }
        } else {
            pipefd[0] = pipefd[1] = -1;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            return -1;
        }
        if (pid == 0) {
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            if (pgid == 0) pgid = getpid();
            setpgid(0, pgid);

            if (prev_fd != -1) {
                dup2(prev_fd, STDIN_FILENO);
                close(prev_fd);
            }
            if (cmd->input_file) {
                int fd = open(cmd->input_file, O_RDONLY);
                if (fd < 0) { perror("open input"); _exit(127); }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            if (has_next) {
                close(pipefd[0]);
                dup2(pipefd[1], STDOUT_FILENO);
                close(pipefd[1]);
            }
            if (cmd->output_file) {
                int flags = O_WRONLY | O_CREAT |
                            (cmd->append ? O_APPEND : O_TRUNC);
                int fd = open(cmd->output_file, flags, 0644);
                if (fd < 0) { perror("open output"); _exit(127); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }
            char *full = find_command_in_path(cmd->name);
            if (!full) {
                fprintf(stderr, "%s: command not found\n", cmd->name);
                _exit(127);
            }
            execv(full, cmd->args);
            perror("execv");
            free(full);
            _exit(127);
        } else {
            if (pgid == 0) pgid = pid;
            setpgid(pid, pgid);
            last_pid = pid;
            if (has_next) {
                close(pipefd[1]);
                if (prev_fd != -1) close(prev_fd);
                prev_fd = pipefd[0];
            } else if (prev_fd != -1) {
                close(prev_fd);
                prev_fd = -1;
            }
            cmd = cmd->next;
        }
    }

    if (!background) {
        tcsetpgrp(STDIN_FILENO, pgid);
        int status;
        waitpid(last_pid, &status, WUNTRACED);
        tcsetpgrp(STDIN_FILENO, getpid());
        if (WIFSTOPPED(status)) {
            add_job(last_pid, full_line, STOPPED);
            printf("\n[%d] Stopped\n", next_job_id - 1);
        }
    } else {
        add_job(last_pid, full_line, RUNNING);
        printf("[%d] %d\n", next_job_id - 1, last_pid);
    }
    return 1;
}

static int execute_command(Command *cmd_list, int background,
                           const char *full_line) {
    if (!cmd_list) return 0;
    if (handle_builtin(cmd_list)) return 1;
    if (cmd_list->next) return execute_pipeline(cmd_list, background, full_line);

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return -1; }
    if (pid == 0) {
        signal(SIGINT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);
        setpgid(0, 0);
        if (cmd_list->input_file) {
            int fd = open(cmd_list->input_file, O_RDONLY);
            if (fd < 0) { perror("open input"); _exit(127); }
            dup2(fd, STDIN_FILENO);
            close(fd);
        }
        if (cmd_list->output_file) {
            int flags = O_WRONLY | O_CREAT |
                        (cmd_list->append ? O_APPEND : O_TRUNC);
            int fd = open(cmd_list->output_file, flags, 0644);
            if (fd < 0) { perror("open output"); _exit(127); }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }
        char *full = find_command_in_path(cmd_list->name);
        if (!full) {
            fprintf(stderr, "%s: command not found\n", cmd_list->name);
            _exit(127);
        }
        execv(full, cmd_list->args);
        perror("execv");
        free(full);
        _exit(127);
    } else {
        setpgid(pid, pid);
        if (background) {
            add_job(pid, full_line, RUNNING);
            printf("[%d] %d\n", next_job_id - 1, pid);
        } else {
            tcsetpgrp(STDIN_FILENO, pid);
            int status;
            waitpid(pid, &status, WUNTRACED);
            tcsetpgrp(STDIN_FILENO, getpid());
            if (WIFSTOPPED(status)) {
                add_job(pid, full_line, STOPPED);
                printf("\n[%d] Stopped\n", next_job_id - 1);
            }
        }
    }
    return 1;
}
#pragma pack(push,1)
typedef struct {
    uint8_t  jmp[3];
    uint8_t  oem[8];
    uint16_t bytesPerSector;
    uint8_t  sectorsPerCluster;
    uint16_t reservedSectors;
    uint8_t  numFATs;
    uint16_t maxRootEntries;
    uint16_t totalSectors16;
    uint8_t  media;
    uint16_t sectorsPerFAT;
} BootSector;
#pragma pack(pop)

#pragma pack(push,1)
typedef struct {
    char     name[8];
    char     ext[3];
    uint8_t  attr;
    uint8_t  reserved[10];
    uint16_t time;
    uint16_t date;
    uint16_t firstCluster;
    uint32_t fileSize;
} DirEntry;
#pragma pack(pop)
int readBootSector(FILE *fp, BootSector *bs) {
    fseek(fp, 0, SEEK_SET);
    return fread(bs, sizeof(BootSector), 1, fp) == 1;
}

uint8_t* readFAT(FILE *fp, uint32_t fatStartLBA, uint16_t sectorsPerFAT, uint16_t bytesPerSector) {
    uint32_t size = sectorsPerFAT * bytesPerSector;
    uint8_t *fat = malloc(size);
    if (!fat) return NULL;
    fseek(fp, fatStartLBA * bytesPerSector, SEEK_SET);
    fread(fat, 1, size, fp);
    return fat;
}

DirEntry* readRootDir(FILE *fp, uint32_t rootStartLBA, uint16_t maxRootEntries, uint16_t bytesPerSector) {
    uint32_t size = maxRootEntries * sizeof(DirEntry);
    DirEntry *root = malloc(size);
    if (!root) return NULL;
    fseek(fp, rootStartLBA * bytesPerSector, SEEK_SET);
    fread(root, 1, size, fp);
    return root;
}

void filenameToFAT(const char *input, char *out) {
    memset(out, ' ', 11);
    const char *dot = strchr(input, '.');
    int n = dot ? (dot - input) : strlen(input);
    for (int i = 0; i < n && i < 8; i++) out[i] = toupper((unsigned char)input[i]);
    if (dot) {
        for (int i = 0; i < 3 && dot[1+i]; i++) out[8+i] = toupper((unsigned char)dot[1+i]);
    }
}

int findFile(DirEntry *root, uint16_t maxRootEntries, const char *fatName, uint16_t *firstCluster, uint32_t *fileSize) {
    char name[12];
    for (int i = 0; i < maxRootEntries; i++) {
        if ((uint8_t)root[i].name[0] == 0x00) break;
        if ((uint8_t)root[i].name[0] == 0xE5) continue;
        memcpy(name, root[i].name, 8);
        memcpy(name+8, root[i].ext, 3);
        name[11] = 0;
        for(int j=0;j<11;j++) name[j] = toupper((unsigned char)name[j]);
        if (strncmp(name, fatName, 11) == 0) {
            *firstCluster = root[i].firstCluster;
            *fileSize = root[i].fileSize;
            return 1;
        }
    }
    return 0;
}

uint8_t* loadFile(FILE *fp, uint8_t *fat, uint16_t firstCluster, uint32_t fileSize, uint32_t dataStartLBA, uint8_t sectorsPerCluster, uint16_t bytesPerSector) {
    uint8_t *buf = malloc(fileSize);
    if (!buf) return NULL;

    uint32_t cluster = firstCluster;
    uint32_t offset = 0;
    while (cluster < 0xFF8) { 
        uint32_t lba = dataStartLBA + (cluster - 2) * sectorsPerCluster;
        fseek(fp, lba * bytesPerSector, SEEK_SET);

        uint32_t toRead = sectorsPerCluster * bytesPerSector;
        if (offset + toRead > fileSize) toRead = fileSize - offset;
        fread(buf + offset, 1, toRead, fp);
        offset += toRead;

        uint16_t next = cluster + 1;  
        cluster = next;
        if (offset >= fileSize) break;
    }
    return buf;
}
int main(void) {
    struct sigaction sa;
    sa.sa_handler = SIG_IGN; 
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa, NULL);
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);

    pid_t shell_pgid = getpid();
    setpgid(shell_pgid, shell_pgid);
    tcsetpgrp(STDIN_FILENO, shell_pgid);
    setenv("SHELL", "my_shell", 1);

    while (1) {
        display_prompt();
        char *line = read_input();
        if (!line) break;
        if (line[0] == '\0') { free(line); continue; }

        if (strncmp(line, "fat12", 5) == 0) {
            char img[256], filename[12];
            printf("Enter FAT12 image file name: ");
            scanf("%255s", img);
            printf("Enter filename to extract: ");
            scanf("%11s", filename);

            FILE *fp = fopen(img, "rb");
            if (!fp) { printf("Cannot open image\n"); free(line); continue; }

            BootSector bs;
            if (!readBootSector(fp, &bs)) { printf("Failed to read boot sector\n"); fclose(fp); free(line); continue; }

            uint32_t fatStartLBA = bs.reservedSectors;
            uint32_t rootStartLBA = fatStartLBA + bs.numFATs * bs.sectorsPerFAT;
            uint32_t rootSizeBytes = bs.maxRootEntries * sizeof(DirEntry);
            uint32_t rootSizeSectors = rootSizeBytes / bs.bytesPerSector;
            uint32_t dataStartLBA = rootStartLBA + rootSizeSectors;

            uint8_t *fat = readFAT(fp, fatStartLBA, bs.sectorsPerFAT, bs.bytesPerSector);
            DirEntry *root = readRootDir(fp, rootStartLBA, bs.maxRootEntries, bs.bytesPerSector);

            char fatName[11];
            filenameToFAT(filename, fatName);

            uint16_t firstCluster = 0;
            uint32_t fileSize = 0;

            if (!findFile(root, bs.maxRootEntries, fatName, &firstCluster, &fileSize)) {
                printf("File not found\n");
            } else {
                uint8_t *buffer = loadFile(fp, fat, firstCluster, fileSize, dataStartLBA, bs.sectorsPerCluster, bs.bytesPerSector);
                printf("\n--- FILE CONTENT (%u bytes) ---\n", fileSize);
                fwrite(buffer, 1, fileSize, stdout);
                printf("\n-------------------------------\n");
                free(buffer);
            }

            free(fat);
            free(root);
            fclose(fp);
        }
        else {
            Command *cmd = parse_input(line);
            if (cmd) {
                execute_command(cmd, 0, line);
                free_command(cmd);
            }
        }

        free(line);
    }

    printf("\nExiting my_shell.\n");
    fat12_unmount();
    return 0;
}
