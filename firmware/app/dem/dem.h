/*
dem.h - 이벤트 상태와 정의

DEM(Diagnostic Event Manager)이 필요한 이유
- 센서가 이상한 값을 한 번 냈다고 바로 "고장"이라고 판단하면 안됨.
- 전기 잡음이나 순간적인 흔들림으로도 값이 튈 수 있음.

DEM은 Monitor와 사용하는 쪽 사이를 관리하는 모듈
- 구조는 AUTOSAR의 Dem 모듈 구조를 그대로 따른 것
- 역할 분리가 핵심
- Monitor: "지금 이 값이 정상인가?"만 판단, 매번 PASSED 또는 FAILED를 DEM에 알려줌
- DEM : 이 고장을 확정할 지, 기록을 어떻게 남길지를 결정

Monitor(판정)               DEM(관리)               사용하는 쪽
-----------------------------------------------------------
"페달 값 98 %, FAILED"  ->  3회 연속인지 (디바운스)  ->  경고등: 켤까?
"페달 값 98 %, FAILED"  ->  고장 상태를 비트로 기록  ->  DCM: PC가 DTC를 물으면 응답
"페달 값 98 %, FAILED"  ->  화정되면 경고등 요청    ->  NvM: 확정 DTC 저장 (나중에)

Event vs. DTC
- Event: SW 안에서 감시하는 고장 하나 (번호로 구분), ex. DEM_EVENT_PEDAL_HIGH
- DTC: 외부(정비사, 진단기)에 보여 주는 고장 코드, ex. P2123 (UDS에서는 3바이트 0x212300)

DTC 상태 바이트 (ISO 14229-1)
- DTC마다 8비트짜리 상태 정보가 붙음.
- 각 비트가 고장의 한 측면을 나타냄

0 (0x01) : testFailed                           - 지금 고장(가장 최근 판정이 FAILED)
1 (0x02) : testFailedThisOperationCycle         - 이번 운전 사이클에 고장이 한 번이라도 있었음
2 (0x04) : pendingDTC                           - 고장 의심 (아직 확정전)
3 (0x08) : confirmedDTC                         - 고장이 확정
4 (0x10) : textNotCompletedSinceLastClear       - 마지막 삭제 후 아직 한 번도 판정 안됨
5 (0x20) : testFailedSinceLastClear             - 마지막 삭제 후 고장이 한 번이라도 있었음
6 (0x40) : testNotCompletedThisOperationCycle   - 이번 운전 사이클에 아직 판정 안함
7 (0x80) : warningIndicatorRequested            - 경고등을 켜달라는 요청

- 운전 사이클(Operation Cycle): 자동차로 치면 "시동을 켜고 끄는 한 번"
*/

#ifndef DEM_H
#define DEM_H

#include <stdint.h>

// 이벤트 번호
typedef enum
{
  DEM_EVENT_PEDAL_LOW = 0,  /* P2122 */
  DEM_EVENT_PEDAL_HIGH,     /* P2123 */
  DEM_EVENT_LIGHT_LOW,      /* P1A10 */
  DEM_EVENT_LIGHT_HIGH,     /* P1A11 */
  DEM_EVENT_AMB_TEMP_LOW,   /* P0072 */
  DEM_EVENT_AMB_TEMP_HIGH,  /* P0073 */
  DEM_EVENT_AMB_TEMP_PLAUS, /* P0071 */
  DEM_EVENT_DHT11_COMM,     /* P1A20 */
  DEM_EVENT_COUNT
} Dem_EventIdType;

// 판정 결과
// AUTOSAR에는 PREFAILED, PREPASSED 같은 값도 있지만, 이 프로젝트는 디바운스를 DEM이 직접 함
typedef enum
{
  DEM_EVENT_STATUS_PASSED = 0,
  DEM_EVENT_STATUS_FAILED
} Dem_EventStatusType;

// 경고등 상태
typedef enum
{
  DEM_INDICATOR_OFF = 0,  // 고장 의심도, 확정도 없음 - LED GREEN
  DEM_INDICATOR_PENDING,  // 의심(pendingDTC)인 DTC가 있음 - LED YELLOW
  DEM_INDICATOR_WARNING   // 경고등 요청(warningIndicatorRequested)인 DTC가 있음 - LED RED
} Dem_IndicatorType;

// AUTOSAR에서 사용하는 약어 차용
// DEM 밖에서도 필요하기 때문에 header에 위치
#define DEM_UDS_STATUS_TF 0x01U  // TF = testFailed
#define DEM_UDS_STATUS_TFTOC 0x02U
#define DEM_UDS_STATUS_PDTC 0x04U  // PDTC = pendingDTC
#define DEM_UDS_STATUS_CDTC 0x08U  // CDTC = confirmedDTC
#define DEM_UDS_STATUS_TNCSLC 0x10U
#define DEM_UDS_STATUS_TFSLC 0x20U
#define DEM_UDS_STATUS_TNCTOC 0x40U
#define DEM_UDS_STATUS_WIR 0x80U  // WIR = warningIndicatorRequested

void Dem_Init(void);  // 부팅 시 main에서 호출 - 모든 DTC를 0x50, 카운터를 0으로 초기화
void Dem_SetEventStatus(Dem_EventIdType event_id,
                        Dem_EventStatusType status);  // Monitor에서 호출 - 판정 결과 보고 -> 디바이스, 상태 갱신
uint8_t Dem_GetDtcStatus(Dem_EventIdType event_id);   // DCM, 테스트 - 이벤트의 상태 바이트 조회
uint32_t Dem_GetDtcCode(Dem_EventIdType event_id);    // DCM, 테스트 - 이벤트의 DTC 코드(3바이트) 조회
void Dem_ClearAllDtc(void);                           // DCM(UDS 0x14) - 모든 DTC 삭제
void Dem_OperationCycleEnd(void);                     // 버튼 처리 - 운전 사이클 종료 처리
Dem_IndicatorType Dem_GetIndicatorStatus(void);       // 경고 출력 - 경고등 상태 조회

#endif /* DEM_H */