#include "warning.h"

#include <stdbool.h>

#include "main.h"

// 토글 간격 - 한 번 깜빡이는 주기는 이 값의 2배
#define WARNING_OFF_TOGGLE_MS       500U
#define WARNING_PENDING_TOGGLE_MS   250U
#define WARNING_WARNING_TOGGLE_MS   50U

static Dem_IndicatorType s_indicator        = DEM_INDICATOR_OFF;    // 지금 표시 중인 경고, 바뀌었는지 비교하고 기억
static uint32_t          s_last_toggle_ms   = 0U;                   // 마지막으로 LED를 바꾼 시각 
static bool              s_led_on           = false;                // 지금 LED가 켜져 있는지

// 하드웨어 접근은 한 함수에만
static void Warning_SetLed(bool on) {
    // Toggle은 지금의 반대로 바꿔서 실제 LED 상태와 s_led_on이 한번 어긋나면 계속 어긋남
    // 켤지 끌지를 직접 정하면 항상 s_led_on과 일치함 
    HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static uint32_t Warning_GetToggleMs(Dem_IndicatorType indicator) {
    uint32_t toggle_ms;

    // 상태별 간격 고르기
    switch (indicator) {
        case DEM_INDICATOR_WARNING:
            toggle_ms = WARNING_WARNING_TOGGLE_MS;
            break;
        case DEM_INDICATOR_PENDING:
            toggle_ms = WARNING_WARNING_TOGGLE_MS;
            break;
        case DEM_INDICATOR_OFF:
        default: 
            toggle_ms = WARNING_OFF_TOGGLE_MS;
            break;
    }

    return toggle_ms;
}

void Warning_Init(uint32_t now_ms) {
    s_indicator         = DEM_INDICATOR_OFF;
    s_last_toggle_ms    = now_ms;
    s_led_on            = false;
    Warning_SetLed(false);
}

void Warning_Update(Dem_IndicatorType indicator, uint32_t now_ms) {
    if (indicator != s_indicator) { // 경고 상태 바뀜 
        // 새 상태를 기억하고, 즉시 LED를 켜고 시간 재기 시작. 고장이 확정되는 순간 바로 눈에 보임 
        s_indicator         = indicator;
        s_last_toggle_ms    = now_ms;
        s_led_on            = true;
        Warning_SetLed(true);
    } else if ((now_ms - s_last_toggle_ms) >= Warning_GetToggleMs(indicator)) { // 간격 만큼 시간이 지남
        // LED를 반대로 바꿈 
        s_last_toggle_ms    = now_ms;
        s_led_on            = !s_led_on;
        Warning_SetLed(s_led_on);
    } else { // 둘다 아님 
        /* Keep current LED state */
    }
}