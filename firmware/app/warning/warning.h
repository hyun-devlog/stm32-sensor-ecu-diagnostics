/*
경고 상태를 LED로 표시하기

DEM 경고 상태 | LD4 동작                                 | 의미
------------------------------------------------------------
OFF         | 천천히 깜박임 (0.5 s 켜짐 / 0.5 s 꺼짐)      | 정상. 펌웨어가 살아 있다는 하트비트 역할도 수행
PENDING     | 중간 속도 (0.25 s / 0.25 s)               | 고장 의심
WARNING     | 빠르게 깜빡임 (0.05 s / 0.05 s)            | 고장 확정

- LED가 꺼져 있거나 켜진 채로 멈춰 있으면, 펌웨어가 멈췄다는 뜻
- 정상일 때도 꺼 두지 않고 천천히 깜빡임

설계 결정
1. 경고 상태를 인자로 받음 : Warning 모듈이 DEM을 직접 부르지 않음. Monitor가 센서값을 인자로 받은 것과 같은 이유
2. 현재 시각도 인자로 받음 : 깜빡임 간격을 스케줄러처럼 (now - last) >= 간격 으로 계산. 작업 주기가 바뀌어도 깜빡임
속도는 유지
3. 상태가 바뀌면 즉시 켜고 다시 시작 : OFF에서 WARNING으로 바뀌었는데, 이전 패턴의 0.5초를 기다리면, 경고가 늦게 보임
*/

#ifndef WARNING_H
#define WARNING_H

#include <stdint.h>

#include "dem.h"

void Warning_Init(uint32_t now_ms);
void Warning_Update(Dem_IndicatorType indicator, uint32_t now_ms);

#endif /* WARNING_H */