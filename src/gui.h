#pragma once
enum{GUI_W=960,GUI_H=540};
void*gui_open(void*parent,int w,int h,void(*cb)(void*,const char*),void*ctx);
void gui_close(void*);void gui_eval(void*,const char*js);
