#pragma once
enum{GUI_W=960,GUI_H=584};
void*gui_open(void*parent,int w,int h,void(*cb)(void*,const char*),void*ctx);
void gui_close(void*);void gui_arm(void*,const char*file); // file to hand over on the next mouse drag, or null
void gui_eval(void*,const char*js);
