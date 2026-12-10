#ifndef CLOCK_H
#define CLOCK_H 1

#define INT_BITS   (sizeof(int)*8)
#define SHORT_BITS (sizeof(short)*8)
#define CHAR_BITS  (sizeof(char)*8)

typedef struct{
  int   day_secs;
  short time_secs;
  short time_mins;
  short time_hours;
  char ampm;
} tod_t;

int set_tod_from_ports(tod_t *tod);
int set_display_from_tod(tod_t tod, int *display);
int clock_update();

extern int CLOCK_TIME_PORT;

extern int CLOCK_DISPLAY_PORT;

void print_clock_display();

char *bitstr(int x, int bits);
char *bitstr_index(int bits);

#endif
