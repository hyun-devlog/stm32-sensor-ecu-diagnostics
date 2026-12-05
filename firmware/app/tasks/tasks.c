#include "tasks.h"

#include <stdio.h>

#include "main.h"
#include "sched.h"

// 주기 상수 
#define TASK_LED_PERIOD_MS      500U   
#define TASK_ALIVE_PERIOD_MS    1000U

static void Task_Led(void);
static void Task_Alive(void);

static Sched_Task s_task_table[] = {
    /* name     run     period_ms       last_run_ms */
    {"led", Task_Led, TASK_LED_PERIOD_MS, 0U},
    {"alive", Task_Alive, TASK_ALIVE_PERIOD_MS, 0U},
};

// 작업 개수를 자동으로 계산
// sizeof(s_task_table): 배열 전체의 바이트 수, sizeof(s_task_table[0]): 원소 하나(작업 하나)의 바이트 수
#define TASK_COUNT ((uint8_t)(sizeof(s_task_table) / sizeof(s_task_table[0])))

void Tasks_Init(uint32_t now_ms)
{
    Sched_Init(s_task_table, TASK_COUNT, now_ms);
}

static void Task_Led(void)
{
    HAL_GPIO_TogglePin(LD4_GPIO_Port, LD4_Pin);
}

static void Task_Alive(void)
{
    static uint32_t s_alive_count = 0U;

    printf("[ALIVE] %lu ms, count = %lu\r\n", (unsigned long)HAL_GetTick(), (unsigned long)s_alive_count);
    s_alive_count++;
}