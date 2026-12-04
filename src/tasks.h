#ifndef MY_TASKS_H_
#define MY_TASKS_H_

#include <zephyr/kernel.h>
#include <stdbool.h>

struct button_msg {
    bool pressed;
};

extern const k_tid_t task_id_1;
extern const k_tid_t task_id_2;

int system_init();

#endif