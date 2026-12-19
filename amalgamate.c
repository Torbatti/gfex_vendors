/* amalgamate.c - amalgamate C source by inlining #include "..." directives.
 * Compile with:  zig cc -std=c89 -Wall amalgamate.c -o amalgamate.exe
 * Usage:         amalgamate <input.c/.h> <output.c/.h>
 *
 * Notes / limitations:
 * - Comments and string literals: a #include "x" that happens to sit inside a \/\* ... \*\/ comment or 
 *   inside a multi-line string literal would still be expanded. Well-written code doesn't do this.
 * - Include guards are preserved in the output, so a header that is reachable through two different paths
 *   will be textually emitted twice but the preprocessor will still only execute its body once — correct 
 *   behaviour.
 * - X-macro patterns (a header intentionally included multiple times with different macro definitions) 
 *   will be broken by the cycle check, since the file is skipped on the second include. If you rely on that,
 *   you'd need to pass a flag or remove the is_on_stack guard.
 * - Trailing comments on the include line (#include "a.h" \/\* foo \*\/) cause the directive not to be 
 *   expanded; it's emitted verbatim so the compiler still sees it.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

#define MAX_PATH   2048   /* max length of a resolved path */
#define MAX_LINE   8192   /* buffer per fgets() read        */
#define MAX_DEPTH  64     /* guard against include cycles   */

/* disabling errors for fopen,etc.. modern replacements that aren't supported in stdc89 */
#ifdef _MSC_VER
#  pragma warning(disable: 4996)
#endif

/* Stack of files currently being expanded (cycle detection). */
static char resolved_stack[MAX_DEPTH][MAX_PATH];
static int  stack_depth = 0;

/* ------------------------------------------------------------------ */
/* Return 1 if `line` is of the form `[ws]#[ws]include[ws]"path"[ws]\n`
 * and copy the path into `incfile`.  Return 0 otherwise.             */
/* ------------------------------------------------------------------ */
static int parse_include(const char *line, char *incfile, size_t incsize)
{
    const char *p, *start, *end;
    size_t len;

    p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '#') return 0;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (strncmp(p, "include", 7) != 0) return 0;
    p += 7;
    /* Require whitespace between "include" and '"' */
    if (*p != ' ' && *p != '\t') return 0;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '"') return 0;                /* <...> is left alone */
    p++;
    start = p;
    while (*p && *p != '"' && *p != '\n') p++;
    if (*p != '"') return 0;
    end = p;
    p++;
    /* After the closing quote only whitespace is allowed. */
    while (*p == ' ' || *p == '\t' || *p == '\r') p++;
    if (*p != '\n' && *p != '\0') return 0;

    len = (size_t)(end - start);
    if (len == 0 || len >= incsize) return 0;
    memcpy(incfile, start, len);
    incfile[len] = '\0';
    return 1;
}

/* ------------------------------------------------------------------ */
/* Try to resolve `incfile` relative to the directory of `current_file`.
 * Fall back to the current working directory.  Return 1 on success.  */
/* ------------------------------------------------------------------ */
static int resolve_path(const char *current_file, const char *incfile,
                        char *out, size_t outsize)
{
    const char *slash;
    FILE *test;

    slash = strrchr(current_file, '/');
    if (slash) {
        size_t dirlen = (size_t)(slash - current_file) + 1;
        if (dirlen + strlen(incfile) + 1 <= outsize) {
            memcpy(out, current_file, dirlen);
            strcpy(out + dirlen, incfile);
            test = fopen(out, "r");
            if (test) { fclose(test); return 1; }
        }
    }
    if (strlen(incfile) + 1 <= outsize) {
        strcpy(out, incfile);
        test = fopen(out, "r");
        if (test) { fclose(test); return 1; }
    }
    return 0;
}

static int is_on_stack(const char *path)
{
    int i;
    for (i = 0; i < stack_depth; i++)
        if (strcmp(resolved_stack[i], path) == 0) return 1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Recursively emit `path`, replacing quoted includes with their body. */
/* ------------------------------------------------------------------ */
static void process_file(const char *path, FILE *out)
{
    FILE  *in;
    char  *line;
    char   incfile[MAX_PATH];
    char   resolved[MAX_PATH];
    int    last_was_newline = 1;

    if (stack_depth >= MAX_DEPTH) {
        fprintf(stderr, "Warning: max include depth reached at %s\n", path);
        return;
    }
    if (is_on_stack(path)) return;      /* cycle - skip silently */

    in = fopen(path, "r");
    if (!in) {
        fprintf(stderr, "Warning: cannot open %s\n", path);
        return;
    }

    line = (char *)malloc(MAX_LINE);
    if (!line) {
        fprintf(stderr, "Out of memory\n");
        fclose(in);
        return;
    }

    strncpy(resolved_stack[stack_depth], path, MAX_PATH - 1);
    resolved_stack[stack_depth][MAX_PATH - 1] = '\0';
    stack_depth++;

    while (fgets(line, MAX_LINE, in)) {
        size_t len      = strlen(line);
        int    complete = (len > 0 && line[len - 1] == '\n') || feof(in);

        if (complete && parse_include(line, incfile, sizeof(incfile))) {
            if (resolve_path(path, incfile, resolved, sizeof(resolved))) {
                process_file(resolved, out);       /* recurse       */
                last_was_newline = 1;
            } else {
                fprintf(stderr,
                        "Warning: cannot resolve \"%s\" from %s\n",
                        incfile, path);
                fputs(line, out);                  /* leave as-is   */
                last_was_newline = (len > 0 && line[len - 1] == '\n');
            }
        } else {
            fputs(line, out);
            last_was_newline = (len > 0 && line[len - 1] == '\n');
        }

        /* Drain the rest of a very long line in chunks. */
        while (!complete) {
            if (!fgets(line, MAX_LINE, in)) break;
            fputs(line, out);
            len      = strlen(line);
            complete = (len > 0 && line[len - 1] == '\n') || feof(in);
            last_was_newline = (len > 0 && line[len - 1] == '\n');
        }
    }

    /* Guarantee the expansion ends with a newline so the next
       include/line is not concatenated onto our last line. */
    if (!last_was_newline) fputc('\n', out);

    stack_depth--;
    free(line);
    fclose(in);
}

int main(int argc, char **argv)
{
    FILE *out;

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input.c> <output.c>\n", argv[0]);
        return 1;
    }
    out = fopen(argv[2], "w");
    if (!out) {
        fprintf(stderr, "Cannot open output file %s\n", argv[2]);
        return 1;
    }
    process_file(argv[1], out);
    fclose(out);
    return 0;
}