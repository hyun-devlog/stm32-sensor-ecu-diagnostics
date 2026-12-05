#include "tasks.h"

#include <stdio.h>

#include "main.h"
#include "sched.h"
#include "sensor.h"
#include "monitor.h"
#include "dem.h"
#include "warning.h"

#define TASK_SENSOR_PERIOD_MS    10U
#define TASK_MONITOR_PERIOD_MS   100U
#define TASK_WARNING_PERIOD_MS   10U 
#define TASK_STATUS_PERIOD_MS    500U

static void Task_Sensor(void);
static void Task_Monitor(void);
static void Task_Warning(void);
static void Task_Status(void);

// 작업 표 순서를 Monitor 다음, Status 앞에 둬서 Monitor가 판정을 보고한 직후 바로 경고등에 반영
static Sched_Task s_task_table[] = {
    /* name       run            period_ms                last_run_ms */
    { "sensor",   Task_Sensor,   TASK_SENSOR_PERIOD_MS,   0U },
    { "monitor",  Task_Monitor,  TASK_MONITOR_PERIOD_MS,  0U },
    { "warning",  Task_Warning,  TASK_WARNING_PERIOD_MS,  0U },
    { "status",   Task_Status,   TASK_STATUS_PERIOD_MS,   0U },
};

#define TASK_COUNT  ((uint8_t)(sizeof(s_task_table) / sizeof(s_task_table[0])))

// 출력하게 될 이벤트 목록
static const Dem_EventIdType s_status_events[] = {
    DEM_EVENT_PEDAL_LOW,
    DEM_EVENT_PEDAL_HIGH,
    DEM_EVENT_AMB_TEMP_LOW,
    DEM_EVENT_AMB_TEMP_HIGH,
};

#define STATUS_EVENT_COUNT \
    ((uint8_t)(sizeof(s_status_events) / sizeof(s_status_events[0])))

static const char *const s_indicator_name[] = {
    "OFF", "PENDING", "WARNING"
};

void Tasks_Init(uint32_t now_ms)
{
    Sched_Init(s_task_table, TASK_COUNT, now_ms);
}

static void Task_Sensor(void)
{
    Sensor_Update();
}

// snapshot을 받아 판정 
static void Task_Monitor(void)
{
    // 지역 변수 - 판정에만 잠깐 쓰고 함수가 끝나면 사라짐 
    SensorData data;

    // 복사본 받기
    // 이 함수 내부에서 Sensor와 Monitor가 처음 만남
    // 두 모듈은 서로를 모르고, task가 둘을 연결해주는 구조
    // 이런 이어주는 역할을 하는 코드를 glue code 라고 함
    Sensor_GetData(&data);
    Monitor_Run(&data);
}

// 0.1 단위 정수를 소수점으로 출력
static void PrintDeci(int32_t value)
{
    if (value < 0) {
        printf("-");
        value = -value;
    }
    // printf가 %f를 지원하지 않아서, 정수 나눗셈으로 소수점 출력 흉내
    printf("%ld.%ld", (long)(value / 10), (long)(value % 10)); 
}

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

// 진단 상태 출력
static void Task_Status(void)
{
    SensorData data;

    Sensor_GetData(&data);

    printf("[DIAG] %6lu ms  pedal=", (unsigned long)HAL_GetTick());
    PrintDeci((int32_t)data.pedal_permille);
    printf("%%  temp=");
    PrintDeci((int32_t)data.lm35_deci_c);
    printf("C |");

    for (uint8_t i = 0U; i < STATUS_EVENT_COUNT; i++) {
        Dem_EventIdType event_id = s_status_events[i];

        printf(" ");
        PrintDtc(Dem_GetDtcCode(event_id));
        printf("=0x%02X", (unsigned int)Dem_GetDtcStatus(event_id));
    }

    printf(" | %s\r\n", s_indicator_name[Dem_GetIndicatorStatus()]);
}

static void Task_Warning(void)
{
    Warning_Update(Dem_GetIndicatorStatus(), HAL_GetTick());
}