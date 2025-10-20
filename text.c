#include <locale.h>
#include <wctype.h>
#include <sys/time.h>
#include <signal.h>
#include "text.h"

/**
 * Word Processing Program
 * Features:
 *	-Real time editing
 *	-Saving
 *	-Loading
 **/

int y_offset = 0; // TODO: move to local scope
int tab_offset = 0;

// Signal flag for terminal resize
static volatile sig_atomic_t g_screen_resized = 0;

#define DEBUG
#define KEY_BUFFER_SIZE 10
#define KEY_TIMEOUT_MS 2000

// Key buffer for key sequences (Emacs-style)
typedef struct {
    int keys[KEY_BUFFER_SIZE];
    int count;
    struct timeval last_key_time;
    int active;
} KeyBuffer;

KeyBuffer key_buffer = {.count = 0, .active = 0};

// Check if key is a control key (Ctrl+A to Ctrl+Z)
int is_ctrl_key(int key) {
    return (key >= 1 && key <= 26);
}

// Get time difference in milliseconds
long get_time_diff_ms(struct timeval *start) {
    struct timeval now;
    gettimeofday(&now, NULL);
    return (now.tv_sec - start->tv_sec) * 1000 +
           (now.tv_usec - start->tv_usec) / 1000;
}

// Initialize key buffer
void init_key_buffer() {
    key_buffer.count = 0;
    key_buffer.active = 0;
    gettimeofday(&key_buffer.last_key_time, NULL);
}

// Activate key buffer (when Ctrl key is pressed)
void activate_key_buffer(int first_key) {
    key_buffer.active = 1;
    key_buffer.count = 0;
    key_buffer.keys[key_buffer.count++] = first_key;
    gettimeofday(&key_buffer.last_key_time, NULL);
}

// Add key to buffer
void add_key_to_buffer(int key) {
    if (key_buffer.count < KEY_BUFFER_SIZE) {
        key_buffer.keys[key_buffer.count++] = key;
        gettimeofday(&key_buffer.last_key_time, NULL);
    }
}

// Check if key buffer has timed out
int check_key_timeout() {
    if (!key_buffer.active) return 0;
    return get_time_diff_ms(&key_buffer.last_key_time) > KEY_TIMEOUT_MS;
}

// Flush key buffer and display message if needed
void flush_key_buffer() {
    if (key_buffer.count > 0) {
        // Display buffer contents in level3
        char msg[256] = "Invalid key sequence: ";
        for (int i = 0; i < key_buffer.count; i++) {
            char key_name[32];
            if (key_buffer.keys[i] >= 1 && key_buffer.keys[i] <= 26) {
                sprintf(key_name, "Ctrl+%c ", 'A' + key_buffer.keys[i] - 1);
            } else {
                sprintf(key_name, "%d ", key_buffer.keys[i]);
            }
            strcat(msg, key_name);
        }
        update_message(msg);
    }
    init_key_buffer();
}

// Display current key buffer status in level3
void display_key_buffer_status() {
    if (key_buffer.active && key_buffer.count > 0) {
        char msg[256] = "";
        for (int i = 0; i < key_buffer.count; i++) {
            char key_name[32];
            if (key_buffer.keys[i] >= 1 && key_buffer.keys[i] <= 26) {
                sprintf(key_name, "Ctrl+%c ", 'A' + key_buffer.keys[i] - 1);
            } else {
                sprintf(key_name, "%d ", key_buffer.keys[i]);
            }
            strcat(msg, key_name);
        }
        strcat(msg, "- ");
        update_message(msg);
    }
}

// Match key sequence and return action code
// Returns: 0 = no match, 1 = partial match, 2 = complete match
typedef enum {
    KEY_NO_MATCH = 0,
    KEY_PARTIAL_MATCH = 1,
    KEY_COMPLETE_MATCH = 2
} KeyMatchResult;

typedef enum {
    ACTION_NONE = 0,
    ACTION_QUIT,
    ACTION_SAVE,
    ACTION_SAVE_AS,
    ACTION_REDRAW
} KeyAction;

KeyMatchResult match_key_sequence(KeyAction *action) {
    *action = ACTION_NONE;

    if (key_buffer.count == 0) return KEY_NO_MATCH;

    // Ctrl+X prefix
    if (key_buffer.keys[0] == 24) { // Ctrl+X
        if (key_buffer.count == 1) {
            return KEY_PARTIAL_MATCH;
        }
        // Ctrl+X, Ctrl+D: Save
        if (key_buffer.count == 2 && key_buffer.keys[1] == 4) { // Ctrl+D
            *action = ACTION_SAVE;
            return KEY_COMPLETE_MATCH;
        }
        // Ctrl+X, Ctrl+C: Quit
        if (key_buffer.count == 2 && key_buffer.keys[1] == 3) { // Ctrl+C
            *action = ACTION_QUIT;
            return KEY_COMPLETE_MATCH;
        }
        // Ctrl+X, Ctrl+W: Save As
        if (key_buffer.count == 2 && key_buffer.keys[1] == 23) { // Ctrl+W
            *action = ACTION_SAVE_AS;
            return KEY_COMPLETE_MATCH;
        }
        // Ctrl+X, Ctrl+R: Redraw
        if (key_buffer.count == 2 && key_buffer.keys[1] == 18) { // Ctrl+R
            *action = ACTION_REDRAW;
            return KEY_COMPLETE_MATCH;
        }
        return KEY_NO_MATCH;
    }

    return KEY_NO_MATCH;
}

// Signal handler for terminal resize
void signal_handler(int signo)
{
    if (signo == SIGWINCH) {
        g_screen_resized = 1;
    }
}

// Convert character index to screen column (handles wide characters)
int char_to_col(const wchar_t *line, int char_idx)
{
	if (char_idx <= 0) return 0;
	int len = wcslen(line);
	if (char_idx > len) char_idx = len;
	return wcswidth(line, char_idx);
}

void print_loc(int x, int y)
{
	#ifdef DEBUG
	int oldx, oldy;
	getyx(stdscr, oldy, oldx);
	mvprintw(0, COLS - 30, "x: %d y: %d o: %d", x, y, y_offset);
	move(oldy, oldx);
	#endif
}

void print_key(int ch, int result)
{
	#ifdef DEBUG
	int oldx, oldy;
	getyx(stdscr, oldy, oldx);
	mvprintw(0, COLS - 60, "key: %d res: %d F4: %d", ch, result, KEY_F(4));
	move(oldy, oldx);
	#endif
}

int main(int argc, char *argv[])
{
	setlocale(LC_ALL, "");	
	PAGE page;

	if(argc > 1)
	{
        if(file_exists(argv[1]))
        {
		    load_file(&page, argv[1]);
        }
        else
        {
            init_page(&page, argv[1], PAGE_SIZE);
            page.numlines = 1;
        }
	}
	else // initialize
	{
		init_page(&page, "untitled.txt", PAGE_SIZE);
		page.numlines = 1;
	}
	
	/* curses interface */
	initscr();
	noecho();
	keypad(stdscr, true);

	// Register signal handler for terminal resize
	signal(SIGWINCH, signal_handler);

	// Initialize key buffer
	init_key_buffer();
	
	int beg = 0;
	int end = WIN_SIZE;
	int y, x; // position on screen
    int i;

	char status_text[NAME_LIMIT + 50];
	snprintf(status_text, sizeof(status_text), "File: %ls", page.filename);
	update_status(status_text);
	update_message("Ctrl+X Ctrl+C: Quit | Ctrl+X Ctrl+D: Save | Ctrl+X Ctrl+W: Save As | Ctrl+X Ctrl+R: Redraw");

	print_page(&page, beg, end);
	// Initialize cursor at first text line (line 1, column 0)
	y = 0;  // logical line 0
	x = 0;  // character index 0
	int col = char_to_col(page.text[y + y_offset].line, x);
	move(y + 1, col);  // screen position

    int ch;
    wint_t wch;

    char status[NAME_LIMIT + 10];
	while(true)
	{
		print_loc(x, y);
		beg = 0 + y_offset;
		end = WIN_SIZE + y_offset;

		// Check for terminal resize
		if (g_screen_resized) {
			g_screen_resized = 0;

			// Reinitialize screen with new size
			endwin();
			refresh();
			clear();

			// Restore ncurses settings
			noecho();
			keypad(stdscr, true);

			// Recalculate window bounds
			beg = 0 + y_offset;
			end = WIN_SIZE + y_offset;

			// Redraw all three levels
			update_status(status_text);
			print_page(&page, beg, end);
			update_message("Ctrl+X Ctrl+C: Quit | Ctrl+X Ctrl+D: Save | Ctrl+X Ctrl+W: Save As | Ctrl+X Ctrl+R: Redraw");

			// Restore cursor position
			int col = char_to_col(page.text[y + y_offset].line, x);
			move(y + 1, col);
			refresh();
		}

		// Check for key buffer timeout
		if (check_key_timeout()) {
			flush_key_buffer();
		}

		// Set timeout for get_wch if key buffer is active
		if (key_buffer.active) {
			timeout(100); // 100ms timeout to check for key buffer timeout
		} else {
			timeout(-1); // Block indefinitely
		}

		int result = get_wch(&wch);
		if (result == ERR) {
			// Timeout occurred, continue to check key buffer timeout
			continue;
		}

		if (result == KEY_CODE_YES) {
			// 특수 키 처리
			ch = wch;
		} else {
			// 일반 문자 처리
			ch = wch;
		}

		print_key(ch, result);

		// Handle key buffer logic
		if (is_ctrl_key(ch) && !key_buffer.active) {
			// Activate key buffer when Ctrl key is pressed
			activate_key_buffer(ch);
			display_key_buffer_status();

			// Check if this single key matches a sequence
			KeyAction action;
			KeyMatchResult match = match_key_sequence(&action);

			if (match == KEY_PARTIAL_MATCH) {
				// Wait for more keys
				continue;
			} else if (match == KEY_NO_MATCH) {
				// No match, process as normal key
				init_key_buffer();
				// Continue to normal processing
			}
		} else if (key_buffer.active) {
			// Add key to buffer and try to match key sequence
			add_key_to_buffer(ch);
			display_key_buffer_status(); // Always show keys for debugging

			KeyAction action;
			KeyMatchResult match = match_key_sequence(&action);

			if (match == KEY_COMPLETE_MATCH) {
				// Execute the action
				init_key_buffer();

				// Perform the action based on the matched sequence
				if (action == ACTION_QUIT) {
					if(prompt_yesno("Are you sure you want to quit?")) {
						goto endnc;
					}
					print_page(&page, beg, end);
				} else if (action == ACTION_SAVE) {
					save_file(&page);
					snprintf(status, sizeof(status), "Saved as \'%ls\'", page.filename);
					snprintf(status_text, sizeof(status_text), "File: %ls", page.filename);
					update_status(status_text);
					update_message(status);
				} else if (action == ACTION_SAVE_AS) {
					if(prompt_string("Save As:", page.filename, NAME_LIMIT)) {
						save_file(&page);
						snprintf(status, sizeof(status), "Saved as \'%ls\'", page.filename);
						snprintf(status_text, sizeof(status_text), "File: %ls", page.filename);
						update_status(status_text);
						update_message(status);
					} else {
						update_message("Save cancelled");
					}
					print_page(&page, beg, end);
				} else if (action == ACTION_REDRAW) {
					// Force screen redraw
					clear();
					update_status(status_text);
					print_page(&page, beg, end);
					update_message("Screen redrawn");
					int col = char_to_col(page.text[y + y_offset].line, x);
					move(y + 1, col);
					refresh();
				}
				continue;
			} else if (match == KEY_PARTIAL_MATCH) {
				// Wait for more keys
				continue;
			} else {
				// No match, flush buffer and show error
				flush_key_buffer();
				continue;
			}
		}

		// Normal key processing (when key buffer is not active)
		update_message("Ctrl+X Ctrl+C: Quit | Ctrl+X Ctrl+D: Save | Ctrl+X Ctrl+W: Save As | Ctrl+X Ctrl+R: Redraw"); // default text

		switch(ch)
		{
			// Removed single Ctrl+Q, Ctrl+S, Ctrl+W
			// Now only key sequences (Ctrl+X Ctrl+C, Ctrl+X Ctrl+S, Ctrl+X Ctrl+W) work
			case KEY_F(4):
		                if(prompt_yesno("Are you sure you want to quit?"))
			goto endnc;
				print_page(&page, beg, end);
				break;
			case KEY_F(5):
				save_file(&page);
                		snprintf(status, sizeof(status), "Saved as \'%ls\'", page.filename);
				snprintf(status_text, sizeof(status_text), "File: %ls", page.filename);
				update_status(status_text);
				update_message(status);
				break;
			case KEY_F(6):
				if(prompt_string("Save As:", page.filename, NAME_LIMIT)) {
					save_file(&page);
					snprintf(status, sizeof(status), "Saved as \'%ls\'", page.filename);
					snprintf(status_text, sizeof(status_text), "File: %ls", page.filename);
					update_status(status_text);
					update_message(status);
				} else {
					update_message("Save cancelled");
				}
				print_page(&page, beg, end);
                break;
			case KEY_UP:
				move_up(&page, &x, &y);
				break;
			case KEY_DOWN:
				move_down(&page, &x, &y);
				break;
			case KEY_LEFT:
				move_left(&page, &x, &y);
				break;
			case KEY_RIGHT:
				move_right(&page, &x, &y);
				break;
			case KEY_DC:
			case 127: // backspace key...
			case KEY_BACKSPACE:
				if(wcslen((wchar_t*)page.text[y + y_offset].line) == 0)
				{	// can only delete blank lines for now
					remove_line(&page, y + y_offset);
					move_up(&page, &x, &y);
				}
				else if( x > 0 )
				{
					remove_char(&page.text[y + y_offset], x - 1); // delete
					move_left(&page, &x, &y);				  // char behind cursor
				}
				print_page(&page, beg, end);
				int col = char_to_col(page.text[y + y_offset].line, x);
				move(y + 1, col);
				break;
            case '\t':
                for(i = 0; i < TAB_WIDTH; i++)
                {
                    insert_char(&page.text[y + y_offset], ' ', x);
                    print_page(&page, beg, end);
		    refresh();
                    move_right(&page, &x, &y);
                }
                break;
			case '\n': // newline
				insert_line(&page, y + y_offset + 1);
				print_page(&page, beg, end);
				move_down(&page, &x, &y);
				break;
			default: // all other chars
				if( iswprint(wch) )
				{
					insert_char(&page.text[y + y_offset], wch, x);
					print_page(&page, beg, end);
					refresh();
					move_right(&page, &x, &y);
				}
		}
	}
endnc:	
	/* end curses */
    endwin();
	dest_page(&page);
	return EXIT_SUCCESS;
} // main

// prints a message at the top of the window
void update_status(char *info)
{
	int oldy, oldx; getyx(stdscr, oldy, oldx);

	attron(A_REVERSE);
	move(0, 0);
	clrtoeol();
	printw("%s", info);
	attroff(A_REVERSE);

	move(oldy, oldx);
} // update_status

// prints a message at the bottom of the window
void update_message(char *info)
{
	int oldy, oldx; getyx(stdscr, oldy, oldx);

	attron(A_REVERSE);
	move(LINES - 1, 0);
	clrtoeol();
	printw("%s", info);
	attroff(A_REVERSE);

	move(oldy, oldx);
} // update_message

/* movement */
void move_left(PAGE *p, int *x, int *y)
{
	if(*x > 0) {
		--(*x);
		int col = char_to_col(p->text[*y + y_offset].line, *x);
		move(*y + 1, col);
	}
}


void move_right(PAGE *p, int *x, int *y)
{
	if(*x < (int)wcslen((wchar_t*)p->text[*y + y_offset].line))
    {
        ++(*x);
        int col = char_to_col(p->text[*y + y_offset].line, *x);
        move(*y + 1, col);
    }
}

void move_up(PAGE *p, int *x, int *y)
{
	if( *y > 0 )
	{
		--(*y);
	}
	else if (y_offset > 0)
	{
		--(y_offset);
		print_page(p, 0 + y_offset, WIN_SIZE + y_offset);
	}
	if( *x > (int)wcslen((wchar_t*)p->text[*y + y_offset].line) ) // cursor adjusts
		*x = (int)wcslen((wchar_t*)p->text[*y + y_offset].line);  // to smaller lines
	int col = char_to_col(p->text[*y + y_offset].line, *x);
	move(*y + 1, col);
}
void move_down(PAGE *p, int *x, int *y)
{
	if( *y < WIN_SIZE - 1 && *y < p->numlines  - 1 )
	{
		 ++(*y);
	}
	else if ( *y + y_offset < p->numlines - 1 )
	{
		++(y_offset);
		print_page(p, 0 + y_offset, WIN_SIZE + y_offset);
	}

	if( *x > (int)wcslen((wchar_t*)p->text[*y + y_offset].line) )
		*x = (int)wcslen((wchar_t*)p->text[*y + y_offset].line);
	int col = char_to_col(p->text[*y + y_offset].line, *x);
	move(*y + 1, col);
}
/* movement */

int count_lines(FILE *fp)
{
	char ch = '\0';
	int count = 0;
	while((ch = fgetc(fp)) != EOF)
		if( ch == '\n' )
			count++;

    fseek(fp, 0, SEEK_SET); // go to beginning of file
	return count;
} // count_lines

/* saving and loading */
void load_file(PAGE *p, char *filename)
{
    FILE *fp = fopen(filename, "r");

    if (fp == NULL) {
	// 파일 열기 실패 처리
	p->numlines = 1;
	return;
    }

    int size = count_lines(fp) * 2;
    char ch = '\0';
    int line;

    if(size < PAGE_SIZE) {
        size = PAGE_SIZE;
    }

	init_page(p, filename, size);

    if(fp == NULL) // file doesn't exist yet. don't bother reading
    {
        p->numlines = 1;
        return;
    }


    for(line = 0; line < size && ch != EOF; line++)
    {
        ch = fgetc(fp);
        while(ch != '\n' && ch != EOF)
        {
            LINE *currline = &(p->text[line]);
            if(ch != '\t')
            {
		wchar_t wc;
		char temp[2] = {ch, '\0'};
		mbtowc(&wc, temp, MB_CUR_MAX); // char를 wchar_t로 변환
		insert_char(currline, wc, wcslen((wchar_t*)currline->line));		    
            }
            else // tab. add 4 spaces instead
            {
                int i;
                for(i = 0; i < TAB_WIDTH; i++)
                {
                    add_char(currline, ' ');
                }
            }
            ch = fgetc(fp);
        }

        p->numlines++;
    }

	fclose(fp);

} // load_file

void save_file(PAGE *p)
{
	char filename_mb[NAME_LIMIT];
	wcstombs(filename_mb, p->filename, NAME_LIMIT);
	FILE *fp = fopen(filename_mb, "w");
	int line, col;

	for(line = 0; line < p->numlines; line++)
	{
		col = 0;
		while(p->text[line].line[col] != '\0')
		{
			char mb[MB_CUR_MAX + 1];
			int len = wctomb(mb, p->text[line].line[col]);
			if (len > 0) {
				mb[len] = '\0';
				fputs(mb, fp);
			}
			col++;
		}		
		fputc('\n', fp);
	}

	fclose(fp);

} // save_file

int file_exists(char *filename)
{
    FILE *fp = fopen(filename, "r");
    if(fp != NULL) {
        fclose(fp);
        return 1;
    }
    return 0;
}
/* saving and loading */
