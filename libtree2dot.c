/*
 * libtree2dot — convert `libtree` text output to Graphviz DOT format.
 *
 * Usage:
 *   libtree <binary> | libtree2dot
 *   libtree2dot < libtree_output.txt
 *   libtree2dot libtree_output.txt
 *
 * Build:
 *   cc -O2 -Wall -Wextra -o libtree2dot libtree2dot.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <libgen.h>

#define MAX_DEPTH   256
#define MAX_NAME    512
#define MAX_NODES  4096
#define MAX_EDGES 16384
#define MAX_LINE   4096

/* ── storage ────────────────────────────────────────────────────────────── */

static char nodes[MAX_NODES][MAX_NAME];
static int  nnode;

static struct { char f[MAX_NAME], t[MAX_NAME]; } edges[MAX_EDGES];
static int  nedge;

static char stk[MAX_DEPTH][MAX_NAME];   /* stk[d] = last node seen at depth d */

/* ── helpers ────────────────────────────────────────────────────────────── */

/* Copy src into a fixed MAX_NAME buffer, always NUL-terminated. */
#define SCOPY(dst, src)  (strncpy(dst, src, MAX_NAME-1), (dst)[MAX_NAME-1] = '\0')

static void intern(const char *name)
{
    for (int i = 0; i < nnode; i++)
        if (!strcmp(nodes[i], name)) return;
    if (nnode >= MAX_NODES) { fputs("error: too many nodes\n", stderr); exit(1); }
    strncpy(nodes[nnode], name, MAX_NAME-1);
    nodes[nnode++][MAX_NAME-1] = '\0';
}

static void add_edge(const char *f, const char *t)
{
    for (int i = 0; i < nedge; i++)
        if (!strcmp(edges[i].f, f) && !strcmp(edges[i].t, t)) return;
    if (nedge >= MAX_EDGES) { fputs("error: too many edges\n", stderr); exit(1); }
    SCOPY(edges[nedge].f, f);
    SCOPY(edges[nedge].t, t);
    nedge++;
}

/* Print a DOT-escaped double-quoted string. */
static void qprint(const char *s)
{
    putchar('"');
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') putchar('\\');
        putchar(*s);
    }
    putchar('"');
}

/* Normalise a raw token: strip path prefix and ".so[.N]" suffix. */
static void normalise(char *name)
{
    char tmp[MAX_NAME];
    SCOPY(tmp, name);
    SCOPY(name, basename(tmp));
    char *p = strstr(name, ".so");
    if (p) *p = '\0';
}

/*
 * Parse one libtree output line.
 *
 * libtree box-drawing characters (UTF-8):
 *   ├ E2 94 9C   └ E2 94 94   │ E2 94 82   ─ E2 94 80
 *
 * Each indent level is a 4-byte slot: "│   " or "    ".
 * A tree entry starts with "├── " or "└── " (10 bytes).
 *
 * Returns: depth ≥ 0 (child), -1 (root), -2 (skip).
 * Fills *name on depth ≥ -1.
 */
static int parse_line(const char *line, char *name)
{
    const unsigned char *p = (const unsigned char *)line;

    /* skip blank lines */
    const unsigned char *q = p;
    while (*q && isspace(*q)) q++;
    if (!*q) return -2;

    int depth = 0;
    while (1) {
        /* ├ or └ — both followed by ── (E2 94 80 twice) then space */
        if (p[0]==0xE2 && p[1]==0x94 && (p[2]==0x9C || p[2]==0x94)) {
            if (p[3]==0xE2 && p[4]==0x94 && p[5]==0x80 &&
                p[6]==0xE2 && p[7]==0x94 && p[8]==0x80 && p[9]==0x20) {
                p += 10; break;
            }
            return -2;
        }
        /* │ continuation slot */
        if (p[0]==0xE2 && p[1]==0x94 && p[2]==0x82) {
            p += 3;
            int sp = 0; while (sp < 3 && *p == 0x20) { p++; sp++; }
            depth++; continue;
        }
        /* 4-space continuation slot */
        if (p[0]==0x20 && p[1]==0x20 && p[2]==0x20 && p[3]==0x20) {
            p += 4; depth++; continue;
        }
        /* no box-drawing prefix → root */
        if (depth != 0) return -2;
        depth = -1; break;
    }

    /* extract name: up to first whitespace or '[' */
    size_t i = 0;
    while (*p && !isspace(*p) && *p != '[' && i + 1 < MAX_NAME)
        name[i++] = (char)*p++;
    name[i] = '\0';
    if (!i) return -2;

    normalise(name);
    if (!name[0]) return -2;   /* name reduced to empty (e.g. ".so.3") — skip */
    return depth;   /* -1 = root, ≥0 = child */
}

/* ── main ───────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[])
{
    FILE *in = stdin;
    if (argc == 2) {
        if (!(in = fopen(argv[1], "r"))) { perror(argv[1]); return 1; }
    } else if (argc > 2) {
        fprintf(stderr, "usage: %s [file]\n", argv[0]); return 1;
    }

    char line[MAX_LINE], name[MAX_NAME];
    int root_seen = 0;

    while (fgets(line, sizeof line, in)) {
        char *nl = line + strlen(line);
        while (nl > line && (nl[-1]=='\n' || nl[-1]=='\r')) *--nl = '\0';

        int d = parse_line(line, name);
        if (d == -2) continue;

        if (d == -1) {
            intern(name); SCOPY(stk[0], name); root_seen = 1; continue;
        }
        if (!root_seen) {
            fprintf(stderr, "warning: entry before root: %s\n", name); continue;
        }
        intern(name); add_edge(stk[d], name); SCOPY(stk[d + 1], name);
    }

    if (in != stdin) fclose(in);

    puts("digraph libtree {");
    puts("    rankdir=LR;");
    puts("    node [shape=box, style=\"filled,rounded\", fontname=\"monospace\", fontsize=10];");
    puts("    edge [color=\"#555555\"];\n");

    for (int i = 0; i < nnode; i++) {
        printf("    "); qprint(nodes[i]);
        printf(" [fillcolor=\"%s\", fontcolor=\"white\"];\n",
               i == 0 ? "#1e3a5f" : "#3d3d4f");
    }
    putchar('\n');
    for (int i = 0; i < nedge; i++) {
        printf("    "); qprint(edges[i].f);
        printf(" -> ");  qprint(edges[i].t);
        puts(";");
    }
    puts("}");
    return 0;
}
