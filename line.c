#include <wchar.h>
#include "line.h"

void init_line(LINE *s)
{
    s->size = LINE_SIZE;
    s->line = (wchar_t *)malloc(LINE_SIZE * sizeof(wchar_t));
    s->line[0] = L'\0';  // 와이드 문자열 종료 문자	
} // init_line


// Insert char into string.
void insert_char(LINE *s, wchar_t c, int index) {
    int i;
    wchar_t *wstr;
    int len = wcslen((wchar_t*)s->line);

    if(len >= s->size - 2) expand(s);

    wstr = (wchar_t*)s->line;
    for(i = len; i >= index; i--)
        wstr[i + 1] = wstr[i];

    wstr[index] = c;
} // insert



void remove_char(LINE *s, int index)
{
	int i;
	int len = wcslen((wchar_t*)s->line);
	for(i = index; i < len; i++)
		s->line[i] = s->line[i + 1];
	s->line[len-1] = L'\0';
} // remove_char



// expands size of line
void expand(LINE *s)
{
    int new_size = s->size * 2;
    wchar_t *temp = (wchar_t *)malloc(new_size * sizeof(wchar_t));
    
    if (temp == NULL) {
        // 메모리 할당 실패 처리
        return;
    }
    
    wcscpy(temp, s->line);  // strcpy 대신 wcscpy 사용
    free(s->line);
    s->line = temp;
    s->size = new_size;	
} // expand

void add_char(LINE *s, char c)
{
    char temp[MB_CUR_MAX + 1]; // 선언만 하고
    temp[0] = c;               // 개별적으로 초기화
    temp[1] = '\0';
    
    wchar_t wc;
    mbtowc(&wc, temp, MB_CUR_MAX);
    insert_char(s, wc, wcslen((wchar_t*)s->line));	
}
