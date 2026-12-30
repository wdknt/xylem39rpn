#ifndef MX39_OLED_H
#define MX39_OLED_H

void oled_init(void);
void oled_show(const char *x, const char *y, const char *status, const char *error);
void oled_show_stack(const char *x, const char *y, const char *z, const char *t);

#endif
