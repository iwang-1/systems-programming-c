#pragma once

#include <stdio.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define MAX_CANDIDATES 128
#define MAX_NAME       128

typedef struct vote_node {
  int id;
  int pos;
  int candidate_order[MAX_CANDIDATES];
  struct vote_node *next;
} vote_t;

typedef struct {
  int candidate_count;
  char candidate_names[MAX_CANDIDATES][MAX_NAME];
  char candidate_status[MAX_CANDIDATES];
  int candidate_vote_counts[MAX_CANDIDATES];
  vote_t *candidate_votes[MAX_CANDIDATES];
  vote_t *invalid_votes;
  int invalid_vote_count;
} tally_t;

#define NO_CANDIDATE   -1

#define CAND_UNKNOWN  0
#define CAND_ACTIVE   1
#define CAND_MINVOTES 2
#define CAND_DROPPED  3

#define TALLY_ERROR    1
#define TALLY_WINNER   2
#define TALLY_TIE      3
#define TALLY_CONTINUE 4

#define LOG_DROP_MINVOTES  1
#define LOG_MINVOTE        2
#define LOG_SHOWVOTES      3
#define LOG_VOTE_TRANSFERS 4
#define LOG_FILEIO         5

extern int LOG_LEVEL;
void vote_print(vote_t *vote);
int vote_next_candidate(vote_t *vote, char *candidate_status);
void tally_print_table(tally_t *tally);
void tally_set_minvote_candidates(tally_t *tally);
int tally_condition(tally_t *tally);
vote_t *vote_make_empty();
void tally_add_vote(tally_t *tally, vote_t *vote);
void tally_print_votes(tally_t *tally);
void tally_free(tally_t *tally);
void tally_transfer_first_vote(tally_t *tally, int candidate_index);
void tally_drop_minvote_candidates(tally_t *tally);
void tally_election(tally_t *tally);
tally_t *tally_from_file(char *fname);
