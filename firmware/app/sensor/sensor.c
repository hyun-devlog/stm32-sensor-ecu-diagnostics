#include "sensor.h"

#include <stdbool.h>
#include <stddef.h>

// 가짜 센서
#ifndef SENSOR_USE_FAKE
#define SENSOR_USE_FAKE     1 
#endif

// 페달 최댓값 100.0% - 가짜, 실제 모두 사용
#define SENSOR_PEDAL_MAX_PERMILLE   1000U

#if SENSOR_USE_FAKE
#define FAKE_PEDAL_STEP_PERMILLE    2U      /* per Sensor_Update() call */
#define FAKE_PEDAL_START_PERMILLE   500U    /* 50.0 % */
#define FAKE_LM35_DECI_C            250     /* 25.0 degC */
#endif

static SensorData s_data;

#if SENSOR_USE_FAKE
static bool s_fake_rising = true;   // 페달이 지금 올라가는 중(true)인지, 내려가는 중(false)인지 기억
#endif 

void Sensor_Init(void) {
    s_data.pedal_permille   = 0U;
    s_data.lm35_deci_c      = 0;
    s_data.valid_flags      = 0U;   // 모든 Sensor를 유효하지 않음으로 변경

#if SENSOR_USE_FAKE
    s_data.pedal_permille = FAKE_PEDAL_START_PERMILLE;
    s_fake_rising = true;
#endif
}

#if SENSOR_USE_FAKE
static void Sensor_UpdateFakePedal(void) {
    // 부호 없는 정수 뺄셈 
    if (s_fake_rising) {
        // 올라갈 때: 다음에 더하면 100을 넘는지 미리 확인 - 넘을 것 같으면 정확히 1000으로 맞추고 방향을 바꿈
        if (s_data.pedal_permille >= (SENSOR_PEDAL_MAX_PERMILLE - FAKE_PEDAL_STEP_PERMILLE)) {
            s_data.pedal_permille = SENSOR_PEDAL_MAX_PERMILLE;
            s_fake_rising = false;
        } else {
            s_data.pedal_permille += FAKE_PEDAL_STEP_PERMILLE;
        }
    } else {
        // 내려갈 때: 빼기 전에 비교를 먼저함 
        // 비교를 하지 않고 뺀다면 underflow 발생 가능 (부호 없는 정수 이므로)
        if (s_data.pedal_permille <= FAKE_PEDAL_STEP_PERMILLE) {
            s_data.pedal_permille = 0U;
            s_fake_rising = true;
        } else {
            s_data.pedal_permille -= FAKE_PEDAL_STEP_PERMILLE;
        }
    }
}
#endif

void Sensor_Update(void) {
#if SENSOR_USE_FAKE
    Sensor_UpdateFakePedal();
    s_data.lm35_deci_c = FAKE_LM35_DECI_C;
    s_data.valid_flags = (uint8_t)(SENSOR_VALID_PEDAL | SENSOR_VALID_LM35);
#else
    /* TODO: read ADC (A0, A2), convert to physical units, filter */
#endif
}


void Sensor_GetData(SensorData *out) {
    if (out == NULL) { // 받을 주소가 없으면 복사하지 않음
        return;
    }
    *out = s_data; // 같은 타입의 구조체끼리 = 로 멤버 전체를 한 번에 복사 가능 
}
