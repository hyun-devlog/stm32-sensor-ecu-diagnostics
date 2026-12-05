#include "monitor.h"

#include <stdbool.h>
#include <stddef.h>

#include "dem.h"

// 범위 설정 구조체
typedef struct {
    // 어떤 이벤트로 보고하는지 
    Dem_EventIdType event_low;
    Dem_EventIdType event_high;

    // 기준값
    int32_t     low_fail;           /* value <  low_fail     -> FAILED */
    int32_t     low_recover;        /* value >= low_recover  -> PASSED */
    int32_t     high_fail;          /* value >  high_fail    -> FAILED */
    int32_t     high_recover;       /* value <= high_recover -> PASSED */
} Monitor_RangeConfig;

// 범위 상태 구조체 - Hysteresis는 이전 판정을 기억해야 중간 구간에서 결과 유지 가능
typedef struct {
    bool low_failed;
    bool high_failed;
} Monitor_RangeState;

// 센서별 설정(지정 초기화)
static const Monitor_RangeConfig s_pedal_range = {
    .event_low          = DEM_EVENT_PEDAL_LOW,
    .event_high         = DEM_EVENT_PEDAL_HIGH,
    .low_fail           = 50,   /*  5.0 % */
    .low_recover        = 70,   /*  7.0 % */
    .high_fail          = 950,  /* 95.0 % */
    .high_recover       = 930,  /* 93.0 % */
};

static const Monitor_RangeConfig s_lm35_range = {
    .event_low          = DEM_EVENT_AMB_TEMP_LOW,
    .event_high         = DEM_EVENT_AMB_TEMP_HIGH,
    .low_fail           = -100,   /* -10.0 degC */
    .low_recover        = -80,    /*  -8.0 degC */
    .high_fail          = 800,    /*  80.0 degC */
    .high_recover       = 780,    /*  78.0 degC */
};

static Monitor_RangeState s_pedal_state;
static Monitor_RangeState s_lm35_state;

// Hysteresis 판정
// failed : 이전 판정을 기억하는 변수의 주소. 함수에서 직접 갱신
// fail_cond: 고장 기준을 넘었는가
// recover_cond: 복귀 기준 안으로 들어왔는가
static Dem_EventStatusType Monitor_EvalLimit(bool *failed, bool fail_cond, bool recover_cond) {
    if (fail_cond) {
        *failed = true; // 고장 조건 참 FAILED
    } else if (recover_cond) {
        *failed = false; // 복귀 조건 참 PASSED
    } else { // 중간 구간이라면 변하지 않음
        // 중간 구간도 보고해야 DEM이 이번 사이클도 판정했다고 기록
        /* Hysteresis band: keep previous result */
    }

    return (*failed) ? DEM_EVENT_STATUS_FAILED : DEM_EVENT_STATUS_PASSED;
}

// 범위 검사
static void Monitor_CheckRange(const Monitor_RangeConfig *cfg,
                                Monitor_RangeState *state,
                                int32_t value) {
    Dem_SetEventStatus(cfg->event_low, Monitor_EvalLimit(
        &state->low_failed, value < cfg->low_fail, value >= cfg->low_recover
    ));

    Dem_SetEventStatus(cfg->event_high, Monitor_EvalLimit(
        &state->high_failed, value > cfg->high_fail, value <= cfg->high_recover
    ));
}

// 모든 판정을 고장 아님(false)로 시작
void Monitor_Init(void) {
    s_pedal_state.low_failed = false;
    s_pedal_state.high_failed = false;
    s_lm35_state.low_failed = false;
    s_lm35_state.high_failed = false;
}

// 유효한 센서만 검사 
void Monitor_Run(const SensorData *data) {
    if (data == NULL) {
        return;
    }

    if ((data->valid_flags & SENSOR_VALID_PEDAL) != 0U) {
        Monitor_CheckRange(&s_pedal_range, &s_pedal_state, (int32_t)data->pedal_permille);
    }

    if ((data->valid_flags & SENSOR_VALID_LM35) != 0U) {
        Monitor_CheckRange(&s_lm35_range, &s_lm35_state, (int32_t)data->lm35_deci_c);
    }
}