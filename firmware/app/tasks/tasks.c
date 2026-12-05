#include "tasks.h"

#include <stdio.h>

#include "main.h"
#include "sched.h"
#include "dem.h"

// 주기 상수 
#define TASK_LED_PERIOD_MS          500U   
#define TASK_ALIVE_PERIOD_MS        1000U
#define TASK_DEM_TEST_PERIOD_MS     500U

// TEST 동작 종류
typedef enum {
    DEM_TEST_FAILED = 0,
    DEM_TEST_PASSED,
    DEM_TEST_CYCLE_END,
    DEM_TEST_CLEAR
} DemTestAction;

static void Task_Led(void);
static void Task_Alive(void);
static void Task_DemTest(void);

static Sched_Task s_task_table[] = {
    /* name     run     period_ms       last_run_ms */
    {"led", Task_Led, TASK_LED_PERIOD_MS, 0U},
    {"alive", Task_Alive, TASK_ALIVE_PERIOD_MS, 0U},
    {"demtest", Task_DemTest, TASK_DEM_TEST_PERIOD_MS, 0U},
};

// 작업 개수를 자동으로 계산
// sizeof(s_task_table): 배열 전체의 바이트 수, sizeof(s_task_table[0]): 원소 하나(작업 하나)의 바이트 수
#define TASK_COUNT ((uint8_t)(sizeof(s_task_table) / sizeof(s_task_table[0])))

// 시나리오 배열 
static const DemTestAction s_dem_test_script[] = {
    DEM_TEST_FAILED,      /* 1: 0x27 PENDING */
    DEM_TEST_FAILED,      /* 2: 0x27 PENDING */
    DEM_TEST_FAILED,      /* 3: 0xAF WARNING (confirmed) */
    DEM_TEST_PASSED,      /* 4: 0xAE WARNING */
    DEM_TEST_CYCLE_END,   /* 5: 0xEC WARNING */
    DEM_TEST_PASSED,      /* 6: 0xAC WARNING */
    DEM_TEST_CYCLE_END,   /* 7: 0xE8 WARNING (pending cleared) */
    DEM_TEST_CLEAR,       /* 8: 0x50 OFF */
};

#define DEM_TEST_STEP_COUNT \
    ((uint8_t)(sizeof(s_dem_test_script) / sizeof(s_dem_test_script[0])))

static const char *const s_action_name[] = {
    "FAILED", "PASSED", "CYCLE_END", "CLEAR"
};

static const char *const s_indicator_name[] = {
    "OFF", "PENDING", "WARNING"
};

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

// DTC 코드를 P2123 형식으로 출력
static void PrintDtc(uint32_t dtc)
{
    static const char system_char[4] = { 'P', 'C', 'B', 'U' };
    uint8_t high = (uint8_t)((dtc >> 16) & 0xFFU);
    uint8_t low  = (uint8_t)((dtc >> 8) & 0xFFU);

    printf("%c%u%X%X%X",
           system_char[high >> 6],
           (unsigned int)((high >> 4) & 0x03U),
           (unsigned int)(high & 0x0FU),
           (unsigned int)(low >> 4),
           (unsigned int)(low & 0x0FU));
}

// 상태 출력
static void PrintDemStatus(uint8_t step, const char *action)
{
    printf("[DEM] #%u %-9s ", (unsigned int)step, action);
    PrintDtc(Dem_GetDtcCode(DEM_EVENT_PEDAL_HIGH));
    printf(" status=0x%02X indicator=%s\r\n",
           (unsigned int)Dem_GetDtcStatus(DEM_EVENT_PEDAL_HIGH),
           s_indicator_name[Dem_GetIndicatorStatus()]);
}

// 테스트 작업
static void Task_DemTest(void)
{
    static uint8_t s_step = 0U;

    if (s_step > DEM_TEST_STEP_COUNT) {
        return;
    }

    if (s_step == 0U) {
        PrintDemStatus(0U, "INIT");
        s_step++;
        return;
    }

    DemTestAction action = s_dem_test_script[s_step - 1U];

    switch (action) {
    case DEM_TEST_FAILED:
        Dem_SetEventStatus(DEM_EVENT_PEDAL_HIGH, DEM_EVENT_STATUS_FAILED);
        break;
    case DEM_TEST_PASSED:
        Dem_SetEventStatus(DEM_EVENT_PEDAL_HIGH, DEM_EVENT_STATUS_PASSED);
        break;
    case DEM_TEST_CYCLE_END:
        Dem_OperationCycleEnd();
        break;
    case DEM_TEST_CLEAR:
        Dem_ClearAllDtc();
        break;
    default:
        break;
    }

    PrintDemStatus(s_step, s_action_name[action]);
    s_step++;
}