#ifndef TEXT_H
#define TEXT_H

#include <stdio.h>
#include <stdlib.h> // declared in line.h
#include <ctype.h>
#include <string.h> // declared in line.h
#include <ncurses.h> // -lncurses. declared in page.h
#include <wchar.h> // 추가: wint_t 타입을 위한 헤더

#include "page.h"
#include "prompt.h"

void update_status(char *info);
void update_message(char *info);

int count_lines(FILE *fp);
void load_file(PAGE *p, char* filename);
void save_file(PAGE *p);
int file_exists(char *filename);

void move_left(PAGE *p, int *x, int *y);
void move_right(PAGE *p, int *x, int *y);
void move_up(PAGE *p, int *x, int *y);
void move_down(PAGE *p, int *x, int *y);


#endif

