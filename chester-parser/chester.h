#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <limits.h>

#define MAX_TESTS    1024
#define INIT_STRTAB  128
#define MAX_FILENAME 2048
#define MAX_ARGS     1024

#define TEST_DIFFWIDTH 40

#define TESTFAIL_INPUT  20
#define TESTFAIL_OUTPUT 21
#define TESTFAIL_EXEC   22

typedef enum {
  TEST_NOT_RUN = 0,
  TEST_RUNNING = 1,
  TEST_PASSED  = 2,
  TEST_FAILED  = 3,
} test_state_t;

typedef struct {
  char *title;
  char *description;
  char *program;
  char *input;
  char *infile_name;
  char *output_expect;
  char *output_actual;
  char *outfile_name;
  char *resultfile_name;
  int exit_code_expect;
  int exit_code_actual;
  test_state_t state;
  pid_t child_pid;
} test_t;

typedef struct {
  FILE *infile;
  char *infile_name;
  char *prefix;
  char *testdir;
  test_t tests[MAX_TESTS];
  int tests_count;
  int tests_torun[MAX_TESTS];
  int tests_torun_count;
  int tests_passed;
  int max_procs;
} suite_t;

void Dprintf(const char* format, ...);
int split_into_argv(char *line, char *argv[], int *argc_ptr);
char *test_state_str(test_state_t state);
void suite_init(suite_t *suite);
int suite_init_from_file_peg(suite_t *suite, char *fname);
void suite_dealloc(suite_t *suite);
int suite_do_global_directive(suite_t *suite, const char *key, const char *val);
int suite_do_local_directive(suite_t *suite, const char *key, const char *val);

int suite_create_testdir(suite_t *suite);
int suite_test_set_outfile_name(suite_t *suite, int testnum);
int suite_test_create_infile(suite_t *suite, int testnum);
int suite_test_read_output_actual(suite_t *suite, int testnum);
int suite_test_start(suite_t *suite, int testnum);
int suite_test_finish(suite_t *suite, int testnum, int status);
void print_window(FILE *out, char *str, int center, int lrwidth);
int differing_index(char *strA, char *strB);
int suite_test_make_resultfile(suite_t *suite, int testnum);
int suite_run_tests_singleproc(suite_t *suite);
void suite_print_results_table(suite_t *suite);
int main(int argc, char *argv[]);
int suite_testnum_with_pid(suite_t *suite, pid_t pid);

int suite_run_tests_multiproc(suite_t *suite);
int suite_init_from_file_manual(suite_t *suite, char *fname);
