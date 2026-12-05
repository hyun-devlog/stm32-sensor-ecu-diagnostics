/*
Monitor는 센서값을 보고 정상 범위 안에 있는가? 를 판단해서 DEM에 보고
- DEM_EVENT_PEDAL_LOW:      DTC(P2122)  | 페달 < 5.0% (고장 조건)       | 페달 센서 단선(전압이 0 V 근처) 모사
- DEM_EVENT_PEDAL_HIGH:     DTC(P2123)  | 페달 > 95.0% (고장 조건)      | 페달 센서 단락(전압이 전원 근처) 모사
- DEM_EVENT_AMB_TEMP_LOW:   DTC(P0072)  | 온도 < -10.0 ℃ (고장 조건)    | LM35 회로 Low
- DEM_EVENT_AMB_TEMP_HIGH:  DTC(P0073)  | 온도 > 80.0 ℃ (고장 조건)     | LM35 회로 High

정상인 센서는 양 끝 근처의 값을 거의 내지 않음.
- 값이 범위 끝에 붙어 있으면 회로 고장(단선·단락)으로 판단
- 이런 진단을 범위 검사(Range Check) 또는 회로 진단(Circuit Diagnosis)

문제 : 경계값 근처에서 판정이 흔들림
- 실제 ADC에는 작은 잡음이 섞여 있음
- 이렇게 되면 다음의 2가지 문제가 생김
  - DEM의 연속 카운터가 계속 초기화됨 : FAILED와 PASSED가 번갈아 나와 3회 연속 실패. 실제로는 고장 상태에 가까운데
확정이 안됨
  - testFailed 비트가 깜박임 : 100 ms마다 On/Off 반복. 진단기 볼 때마다 상태가 달라짐.
- 이런 현상을 chattering 이라고 함 (결과가 빠르게 왔다 갔다 하는 현상)

해결: Hysteresis (고장이 되는 기준과 정상으로 돌아오는 기준을 다르게 설정)
- 현재 값: 95.0% 초과           | 이전 판정: PASSED 일 때, FAILED       | 이전 판정: FAILED 일 때, FAILED
- 현재 값: 93.0 ~ 95.0% (중간)  | 이전 판정: PASSED 일 때, PASSED 유지   | 이전 판정: FAILED 일 때, FAILED 유지
- 현재 값: 93.0% 이하           | 이전 판정: PASSED 일 때, PASSED       | 이전 판정: FAILED 일 때, PASSED

- 949, 951, 950 이렇게 섞여 들어와도 한번 FAILED되면, 93.0% 아래로 확실히 내려올 때까지 FAILED 유지

이 프로젝트에서는 Hysteresis 폭을 (2 %, 2 ℃)로 정함
- 페달 Low      | < 5.0 % (50) - 고장 기준      | >= 7.0 % (70) - 복귀 기준
- 페달 High     | > 95.0 % (950) - 고장 기준    | <= 93.0 % (930) - 복귀 기준
- 온도 Low      | < -10.0 ℃ (-100) - 고장 기준  | >= -8.0 % (-80) - 복귀 기준
- 온도 High     | > 80.0 ℃ (800) - 고장 기준    | <= 78.0 % (780) - 복귀 기준

다바운스와 히스테리시스는 다른 일을 함
- Hysteresis(Monitor) : 값의 크기 기준 - 경계 근처 잡음으로 판정이 왔다 갔다 하는 것을 막아줌
- Debounce(DEM) : 시간·횟수 기준 - 순간적인 튀는 값 한두 번으로 고장이 확정되는 것
*/

#ifndef MONITOR_H
#define MONITOR_H

#include "sensor.h"

void Monitor_Init(void);
void Monitor_Run(const SensorData* data);

#endif /* MONITOR_H */