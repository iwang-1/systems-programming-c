#include <string.h>
#include <stdlib.h>
#include "chester.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/wait.h>

int suite_create_testdir(suite_t *suite){
    struct stat sb;

    if(stat(suite->testdir,&sb)==0){
        if (!S_ISDIR(sb.st_mode)) {
            printf("ERROR: Could not create test directory '%s'\n       Non-directory file with that name already exists\n",suite->testdir);
            return -1;
        }
        return 0;
    }
    else{
        mkdir(suite->testdir,S_IRUSR | S_IWUSR | S_IXUSR);
        return 1;
    }

   
}

int suite_test_set_outfile_name(suite_t *suite, int testnum){
    char temp[100]; 

    sprintf(temp,"%s/%s-output-%02d.txt",suite->testdir,suite->prefix,testnum);
    suite->tests[testnum].outfile_name=strdup(temp);

    return 0;
}

int suite_test_create_infile(suite_t *suite, int testnum){
    if(suite->tests[testnum].input==NULL){
        return -1;
    }
    char temp[100]; 

    sprintf(temp,"%s/%s-input-%02d.txt",suite->testdir,suite->prefix,testnum);
    suite->tests[testnum].infile_name=strdup(temp);
    
    int out_fd = open(suite->tests[testnum].infile_name,O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    
    if(out_fd==-1){
        perror("Could not create input file");
        return -1;
    }

    write(out_fd,suite->tests[testnum].input,strlen(suite->tests[testnum].input));
    close(out_fd);

    return 0;
}

int suite_test_read_output_actual(suite_t *suite, int testnum){
    struct stat sb;
    stat(suite->tests[testnum].outfile_name,&sb);
    int out_fd = open(suite->tests[testnum].outfile_name,O_RDONLY,S_IXUSR| S_IRUSR | S_IWUSR);
    
    if(out_fd==-1){
        perror("Couldn't open file");
        return -1;
    }

    suite->tests[testnum].output_actual=malloc(sb.st_size+1);
    ssize_t bytes_read=read(out_fd,suite->tests[testnum].output_actual,sb.st_size);
    close(out_fd);

    suite->tests[testnum].output_actual[sb.st_size] = '\0';
    return bytes_read;
}

int suite_test_start(suite_t *suite, int testnum){

    suite_test_set_outfile_name(suite,testnum);
    suite_test_create_infile(suite,testnum);
    suite->tests[testnum].child_pid=fork();
    
    suite->tests[testnum].state=TEST_RUNNING;
    if(suite->tests[testnum].child_pid==0){
        int out_fd = open(suite->tests[testnum].outfile_name,O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
        
        if (out_fd < 0) {
            exit(TESTFAIL_OUTPUT);
        }
        
        dup2(out_fd, STDOUT_FILENO);
        dup2(out_fd, STDERR_FILENO);
        close(out_fd);

        if(suite->tests[testnum].infile_name!=NULL){
            int in_fd = open(suite->tests[testnum].infile_name,O_RDONLY,S_IXUSR| S_IRUSR | S_IWUSR);
            if (in_fd < 0) {
                
                exit(TESTFAIL_INPUT);
            }

            dup2(in_fd, STDIN_FILENO);
            close(in_fd);
        }
        char *child_argv[100];
        int size;

        split_into_argv(suite->tests[testnum].program,child_argv,&size);
        execvp(suite->tests[testnum].program,child_argv);
        perror("ERROR: test program failed to exec");
        exit(TESTFAIL_EXEC);
        
        
    }

    return 0;
}

int suite_test_finish(suite_t *suite, int testnum, int status){

    wait(&status);
    suite_test_read_output_actual(suite,testnum);
    
    if(WIFEXITED(status)){
        suite->tests[testnum].exit_code_actual=WEXITSTATUS(status);
    } 
    else if(WIFSIGNALED(status)){
        suite->tests[testnum].exit_code_actual=-WTERMSIG(status);
    }

    if(suite->tests[testnum].output_expect==NULL||strcmp(suite->tests[testnum].output_expect,suite->tests[testnum].output_actual)==0){
        if(suite->tests[testnum].exit_code_actual==suite->tests[testnum].exit_code_expect){
            suite->tests[testnum].state=TEST_PASSED;
            suite->tests_passed++;
            return 0;
        }
            
    }

    suite->tests[testnum].state=TEST_FAILED;
    return 0;
}

void print_window(FILE *out, char *str, int center, int lrwidth){
    
    int start = center - lrwidth;
    int end = center + lrwidth;
    
    if (start < 0) {
        start = 0;
    }

    if (end >= strlen(str)) {
        end = strlen(str) - 1;
    }
    char temp[end-start+2];

    strncpy(temp,str+start,end-start+1);

    temp[end - start + 1] = '\0';

    fprintf(out, "%s", temp);
}

int differing_index(char *strA, char *strB){

    if(strA==NULL){
        return -1;
    }

    int max=strlen(strA);
    if(max<strlen(strB)){
        max=strlen(strB);
    }
    int i=0;

    for(i=0;i<max;i++){
        if(strA[i]!=strB[i]){
            return i;
        }
    }

    if(i<max){
        return i;
    }
    return -1;
}

int suite_test_make_resultfile(suite_t *suite, int testnum){
    
    suite->tests[testnum].resultfile_name = malloc(100);
    snprintf(suite->tests[testnum].resultfile_name, 100, "%s/%s-result-%02d.md",suite->testdir, suite->prefix, testnum);
    FILE *file = fopen(suite->tests[testnum].resultfile_name, "w");

    if (file == NULL) {
        printf("ERROR: Could not create result file '%s'\n",suite->tests[testnum].resultfile_name);
        return -1;
    }
   
    fprintf(file, "# TEST %d: %s (%s)\n", testnum,suite->tests[testnum].title,suite->tests[testnum].state == TEST_PASSED ? "ok" : "FAIL");
    fprintf(file, "## DESCRIPTION\n%s", suite->tests[testnum].description);
    fprintf(file, "## PROGRAM: %s\n\n", suite->tests[testnum].program);

    if (suite->tests[testnum].input) {
        fprintf(file, "## INPUT:\n%s\n\n", suite->tests[testnum].input);
    } else {
        fprintf(file, "## INPUT: None\n\n");
    }

    if (suite->tests[testnum].output_expect == NULL) {
        fprintf(file, "## OUTPUT: skipped check\n\n");
    } 
    else {
        int diff_pos = differing_index(suite->tests[testnum].output_actual,suite->tests[testnum].output_expect);
        if (diff_pos == -1) {
            fprintf(file, "## OUTPUT: ok\n\n");
        } else {
            fprintf(file, "## OUTPUT: MISMATCH at char position %d\n", diff_pos);
            fprintf(file, "### Expect\n");
            print_window(file, suite->tests[testnum].output_expect, diff_pos, TEST_DIFFWIDTH);
            fprintf(file, "\n### Actual\n");
            print_window(file, suite->tests[testnum].output_actual, diff_pos, TEST_DIFFWIDTH);
            fprintf(file, "\n");
        }
    }

    if (suite->tests[testnum].exit_code_expect == suite->tests[testnum].exit_code_actual) {
        fprintf(file, "## EXIT CODE: ok\n\n");
    } else {
        fprintf(file, "## EXIT CODE: MISMATCH\n");
        fprintf(file, "- Expect: %d\n", suite->tests[testnum].exit_code_expect);
        fprintf(file, "- Actual: %d\n\n", suite->tests[testnum].exit_code_actual);
    }

    fprintf(file, "## RESULT: %s\n",suite->tests[testnum].state == TEST_PASSED ? "ok":"FAIL");

    fclose(file);
    return 0;
}

int suite_run_tests_singleproc(suite_t *suite) {

    if (suite_create_testdir(suite) == -1) {
        printf("ERROR: Failed to create test directory\n");
        return -1;
    }
    printf("Running with single process: ");

    for (int i = 0; i <suite->tests_torun_count; i++) {
        int status;
        
        suite_test_start(suite,suite->tests_torun[i]);
       
        wait(&status);
        suite_test_finish(suite,suite->tests_torun[i],status);
        
        if (WIFEXITED(status)) {
                int exit_code = WEXITSTATUS(status);
                suite->tests[suite->tests_torun[i]].exit_code_actual = exit_code;
                
        }
        suite_test_make_resultfile(suite,suite->tests_torun[i]);
        printf(".");

    }
    printf(" Done\n");

    
    return 0;
}

void suite_print_results_table(suite_t *suite){

    for (int i = 0; i < suite->tests_torun_count; i++) {

        printf("%2d) ", suite->tests_torun[i]);
        printf("%-20s", suite->tests[suite->tests_torun[i]].title);
        if (suite->tests[suite->tests_torun[i]].state==TEST_PASSED) {
            printf(" : ok\n");
        } else {
            printf(" : FAIL -> see %s\n", suite->tests[suite->tests_torun[i]].resultfile_name);
        }
    }
}

int main(int argc, char *argv[]);
