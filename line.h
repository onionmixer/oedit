#ifndef LINE_H
#define LINE_H
/* LINE struct and functions */

#include <string.h>
#include <stdlib.h>
#include <wchar.h>

#define LINE_SIZE 128 /* Max characters in a line. Expandable */
#define TAB_WIDTH 4

typedef struct
{
	wchar_t *line;
	int size; // size of array, not string
} LINE;

void init_line(LINE *s);
void insert_char(LINE *s, wchar_t c, int index); // inserts char to string
void remove_char(LINE *s, int index);
void expand(LINE *s); // doubles the size of the line
void add_char(LINE *s, char c); // add to end of line

#endif
