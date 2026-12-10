#include "colnorm.h"

#include <pthread.h>
#include <math.h>
#include <stdlib.h>

typedef struct {
    int row_start;
    int row_end;
    int col_start;
    int col_end;
    pthread_barrier_t *barrier;
    pthread_mutex_t *mutex;
} thread_context_t;

int cn_verA(matrix_t mat, vector_t avg, vector_t std, int thread_count) {

  pthread_barrier_t barrier;
  pthread_barrier_init(&barrier,NULL,thread_count);

  pthread_mutex_t mutex;
  pthread_mutex_init(&mutex,NULL);

  pthread_t threads[thread_count];
  thread_context_t ctxs[thread_count];

  int rows_per_thread=mat.rows/thread_count;
  int row_remainder=mat.rows%thread_count;
  
  int cols_per_thread = mat.cols / thread_count;
  int col_remainder = mat.cols % thread_count;

  for (int i = 0; i < avg.len; i++) {
    VSET(avg, i, 0.0);
    VSET(std, i, 0.0);
  }
  
  void *worker_thread(void *arg) {
    thread_context_t *ctx = (thread_context_t *)arg;

    double *local_avg = malloc(mat.cols * sizeof(double));
    double *local_std = malloc(mat.cols * sizeof(double));

    for (int j = 0; j < mat.cols; j++) {
      local_avg[j] = 0.0;
      local_std[j] = 0.0;
    }

    for (int i = ctx->row_start; i < ctx->row_end; i++) {
      for (int j = 0; j < mat.cols; j++) {
        local_avg[j] += MGET(mat, i, j);
      }
    }

    pthread_mutex_lock(ctx->mutex);
    for (int j = 0; j < mat.cols; j++) {
     VSET(avg, j, VGET(avg, j) + local_avg[j]); 
    }
    pthread_mutex_unlock(ctx->mutex);
    
    pthread_barrier_wait(ctx->barrier);

    for (int j = ctx->col_start; j < ctx->col_end; j++) {
      VSET(avg, j, VGET(avg,j)/mat.rows);
    }

    pthread_barrier_wait(ctx->barrier);

    for (int i = ctx->row_start; i < ctx->row_end; i++) {
      for (int j = 0; j < mat.cols; j++) {

        double diff = (double)MGET(mat, i, j) - VGET(avg,j);
        local_std[j] += diff * diff;
      }
    }

    pthread_mutex_lock(ctx->mutex);
    for (int j = 0; j < mat.cols; j++) {
     VSET(std, j, VGET(std, j) + local_std[j]);
    }
    pthread_mutex_unlock(ctx->mutex);
    
    pthread_barrier_wait(ctx->barrier);

    for (int j = ctx->col_start; j < ctx->col_end; j++) {
      VSET(std, j, sqrt(VGET(std,j) / mat.rows));
    }

    pthread_barrier_wait(ctx->barrier);

    for (int i = ctx->row_start; i < ctx->row_end; i++) {
      for (int j = 0; j < mat.cols; j++) {
        MSET(mat, i, j, (MGET(mat, i, j) - VGET(avg, j)) / VGET(std, j));
      }
    }

    free(local_avg);
    free(local_std);
    return NULL;
  }

  int current_row_start = 0;
  int current_col_start = 0;

  for (int t = 0; t < thread_count; t++) {

    ctxs[t].row_start = current_row_start;
    ctxs[t].row_end = current_row_start + rows_per_thread + (t < row_remainder ? 1 : 0);
    ctxs[t].col_start = current_col_start;
    ctxs[t].col_end = current_col_start + cols_per_thread + (t < col_remainder ? 1 : 0);
    ctxs[t].barrier = &barrier;
    ctxs[t].mutex = &mutex;

    pthread_create(&threads[t], NULL, worker_thread, &ctxs[t]);

    current_row_start = ctxs[t].row_end;
    current_col_start = ctxs[t].col_end;
  }

  for (int t = 0; t < thread_count; t++) {
    pthread_join(threads[t], NULL);
  }

  pthread_barrier_destroy(&barrier);
  pthread_mutex_destroy(&mutex);

  return 0;
}

int cn_verB(matrix_t mat, vector_t avg, vector_t std, int thread_count) {
  for(int i=0; i<avg.len; i++){
    VSET(avg, i, 0.0);
    VSET(std, i, 0.0);
  }
                                         
  for(int i=0;i<mat.rows;i++) {
    for(int j=0;j<mat.cols;j++) {
      VSET(avg,j,VGET(avg,j)+MGET(mat,i,j));
    }
  }

  for(int i = 0; i < avg.len; i++) {
    VSET(avg,i,VGET(avg,i)/mat.rows);
  }

  for(int i = 0; i < mat.rows; i++) {
    for(int j = 0; j < mat.cols; j++) {
      VSET(std,j, VGET(std,j)+((double)MGET(mat,i,j)-VGET(avg,j))*((double)MGET(mat,i,j)-VGET(avg,j)));
    }
  }

  for(int i=0;i<avg.len;i++) {
    VSET(std,i,sqrt(VGET(std,i)/mat.rows));
  }

  for(int i=0;i<mat.rows;i++) {
    for(int j=0;j<mat.cols;j++) {
      MSET(mat,i,j,(MGET(mat,i,j)-VGET(avg,j))/VGET(std,j));
    }
  }

  return 0;

}

int colnorm_OPTM(matrix_t mat, vector_t avg, vector_t std, int thread_count){
  return cn_verA(mat, avg, std, thread_count);
}
