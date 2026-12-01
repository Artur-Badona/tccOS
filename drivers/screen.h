#ifndef SCREEN_H
#define SCREEN_H

#define WHITE_ON_RED 0x4F
#define VIDEO_ADDRESS 0xb8000
#define MAX_ROWS 25
#define MAX_COLS 80
#define WHITE_ON_BLACK 0x0f
#define RED_ON_WHITE 0xf4
#define WHITE_ON_BLUE 0x1F

#define REG_SCREEN_CTRL 0x3d4
#define REG_SCREEN_DATA 0x3d5

void clear_screen();
void kprint_at(char *message, int col, int row);
void kprint(char *message);
void kprint_backspace();

void set_top_margin(int rows);
void kprint_raw_at(char *message, int col, int row, char attr);
void clear_rows(int start_row, int end_row, char attr);

#endif
