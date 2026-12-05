/*
DEM은 이벤트마다 2종류의 정보를 가지고 있어야 함 
1. Configuration(설정) : 이 이벤트의 DTC 코드 - 설계할 때 결정  
2. Runtime Data(상태) : 상태 바이트, 연속 고장 횟수 - 계속 변경됨, 판정할 때마다 갱신

설정과 상태를 나누는 이유
- 스케줄러에는 작업 표 하나에 설정(이름, 주기)과 상태(last_run_ms)를 함께 넣음 (구조 단순화를 위해)

설정: 저장 위치(const -> Flash) - RAM을 사용하지 않아 실수로 변경 불가 
상태: RAM - 판정할 때마다 변경 가능
- AUTOSAR 설계 방식 차용
*/

#include "dem.h"

#define DEM_DEBOUNCE_FAIL_THRESHOLD 3U // 연속 FAILED가 몇 번이면 확정할지 
#define DEM_UDS_STATUS_INIT (DEM_UDS_STATUS_TNCSLC | DEM_UDS_STATUS_TNCTOC) // 시작할 때와 삭제했을 때의 상태 바이트

// 설정 구조체 
typedef struct {
    uint32_t dtc_code;
} Dem_EventConfigType;

// 상태 구조체 
typedef struct {    
    uint8_t status;         // ISO 14229-1 상태 바이트 (8비트)
    uint8_t fail_counter;   // 연속 FAILED 횟수. 3이 되면 확정 
} Dem_EventDataType;

/*
DTC 코드 계산 (SAE J2012 인코딩)

P2123 - 첫 바이트: [시스템 2비트][첫 숫자 2비트][둘째 숫자 4비트]
                  P = 00     2 = 10      1 = 0001
        둘째 바이트: 2 = 0010, 3 - 0010 -> 0x23
        셋째 바이트: Failure Type Byte = 0x00
        -> 0x212300

첫 글자
P - 00 - Powertrain
C - 01 - Chassis 
B - 10 - Body
U - 11 - Network

ex. P1A10 = 00(P) + 01(1) + 1010(A) = 0001 1010 = 0x1A

UL 접미사: unsigned long
*/
static const Dem_EventConfigType s_event_config[DEM_EVENT_COUNT] = {
    [DEM_EVENT_PEDAL_LOW]      = { 0x212200UL },   /* P2122 */
    [DEM_EVENT_PEDAL_HIGH]     = { 0x212300UL },   /* P2123 */
    [DEM_EVENT_LIGHT_LOW]      = { 0x1A1000UL },   /* P1A10 */
    [DEM_EVENT_LIGHT_HIGH]     = { 0x1A1100UL },   /* P1A11 */
    [DEM_EVENT_AMB_TEMP_LOW]   = { 0x007200UL },   /* P0072 */
    [DEM_EVENT_AMB_TEMP_HIGH]  = { 0x007300UL },   /* P0073 */
    [DEM_EVENT_AMB_TEMP_PLAUS] = { 0x007100UL },   /* P0071 */
    [DEM_EVENT_DHT11_COMM]     = { 0x1A2000UL },   /* P1A20 */
};

// 이벤트 상태 (RAM에 있음) - 상태 바이트는 반드시 DEM 함수를 통해서만 변경 가능 
static Dem_EventDataType s_event_data[DEM_EVENT_COUNT];

void Dem_Init(void) {
    for (uint8_t i = 0U; i < (uint8_t)DEM_EVENT_COUNT; i++) {
        // 0x50: 아직 판정하지 않은 상태 
        s_event_data[i].status          = DEM_UDS_STATUS_INIT;  // 모든 상태를 0x50으로 맞춤
        s_event_data[i].fail_counter    = 0U;                   // 모든 상태를 카운터 0으로 맞춤 
    }
}

uint32_t Dem_GetDtcCode(Dem_EventIdType event_id) {
    if ((uint32_t)event_id >= (uint32_t)DEM_EVENT_COUNT) {
        return 0UL;
    }
    return s_event_config[event_id].dtc_code;
}

/*
Dem_SetEventStatus() - 디바운스와 상태 바이트 갱신
- DEM의 핵심
- Monitor가 판정할 때마다 결과를 이 함수로 보고하고, DEM은 그 때마다 다음 2가지 일을 수행 
1. 디바운스 : 연속 FAILED 횟수를 세서, 3회가 되면 고장을 확정 
2. 상태 바이트 갱신 : ISO 14229-1의 8비트 중 해당하는 비트를 켜거나 끔

디바운스가 필요한 이유

판정 :  P   P   F   P   P   P   F   F   F   P
                    |                   |
                순간 잡음 1회       진짜 고장 (3회 연속)

센서 값이 잡음으로 한 번 튀었을 때 바로 확정하면, 정상인 차에 경고등이 켜지고 고장 기록이 남음.
그래서 연속으로 3번 FAILED가 나와야 확정됨. 판정 주기가 100 ms이면, 고장이 최소 300 ms 동안 계속되어야 확정됨.

연속 횟수 구현 방식을 사용 - 중간에 PASSED가 한 번이라도 나면 카운터를 0으로 되돌림.
- AUTOSAR에서는 FAILED에서 올리고 PASSED에서 조금씩 내리는 더 정교한 카운터 방식

0(testFailed)                           : FAILED 들어오면 On, PASSED 들어오면 Off
1(testFailedThisOperationCycle)         : FAILED 들어오면 On, PASSED 들어오면 그대로
2(pendingDTC)                           : FAILED 들어오면 On, PASSED 들어오면 그대로 (운전 사이클 종료 시 정리)
3(confirmedDTC)                         : FAILED 들어오면 3회 연속이면 On, PASSED 들어오면 그대로 (삭제할 때만 꺼짐)
4(testNotCompletedSinceLastClear)       : FAILED 들어오면 Off(판정했으므로), PASSED 들어오면 Off
5(testFailedSinceLastClear)             : FAILED 들어오면 On, PASSED 들어오면 그대로
6(testNotCompletedThisOperationCycle)   : FAILED 들어오면 Off, PASSED 들어오면 Off
7(warningIndicatorRequested)            : FAILED 들어오면 3회 연속이면 On, PASSED 들어오면 그대로 (삭제할 때만 꺼짐)

7(warningIndicatorRequested)에서 PASSED가 들어와도 Off를 하지 않는 이유는 확정된 고장은 사용자가 삭제할 때까지 경고등을 유지


비트 켜기 : status |= MASK;         (MASK에서 1인 비트를 1로 만들기, 나머지는 그대로)
비트 끄기 : status &= ~MASK;        (MASK에서 1인 비트를 0으로 만들기, 나머지는 그대로)
비트 확인 : (status & MASK) != 0U   (MASK의 비트가 켜져 있는지 확인)
*/

void Dem_SetEventStatus(Dem_EventIdType event_id, Dem_EventStatusType status) {
    // 이벤트 번호 검사 
    if ((uint32_t) event_id >= (uint32_t)DEM_EVENT_COUNT) {
        return;
    }

    // 이벤트 상태 가리키는 포인터 (복사본이 아닌 원래 배열의 칸을 직접 가리킴)
    Dem_EventDataType *event = &s_event_data[event_id];

    if (status == DEM_EVENT_STATUS_FAILED) {
        // 판정함 - 비트 4와 6을 Off (판정했다는 사실로 꺼지는 비트)
        event -> status &= (uint8_t)~(DEM_UDS_STATUS_TNCSLC | DEM_UDS_STATUS_TNCTOC);

        // 연속 고장 횟수 세기
        if (event->fail_counter < DEM_DEBOUNCE_FAIL_THRESHOLD) {
            event->fail_counter++;
        }

        // 고장 비트 켜기 - FAILED가 한 번이라도 들어오면 켜지는 비트 (0, 1, 2, 5)
        event->status |= (uint8_t)(DEM_UDS_STATUS_TF 
                                | DEM_UDS_STATUS_TFTOC 
                                | DEM_UDS_STATUS_PDTC 
                                | DEM_UDS_STATUS_TFSLC);

        // 3회 연속일 때 확정 - 비트 3, 7 On
        if (event->fail_counter >= DEM_DEBOUNCE_FAIL_THRESHOLD) {
            event->status |= (uint8_t)(DEM_UDS_STATUS_CDTC | DEM_UDS_STATUS_WIR);
        }
    } else if (status == DEM_EVENT_STATUS_PASSED) {
        // PASSED 처리 - 판정했음 (4, 6 Off)
        event->status &= (uint8_t)~(DEM_UDS_STATUS_TNCSLC | DEM_UDS_STATUS_TNCTOC);

        // counter를 0으로 돌림 
        event->fail_counter = 0U;
        // 지금 고장 (0 비트) Off
        // 명시적으로 형 변환
        event->status &= (uint8_t)~DEM_UDS_STATUS_TF;
    } else { // 알 수 없는 값은 무시 - 의도적으로 아무것도 하지 않음을 보여줌
        /* Unknown status: ignore */
    }
}

