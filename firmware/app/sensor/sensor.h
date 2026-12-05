/*
센서 데이터 구조와 인터페이스 정의

Monitor가 판정을 하려면 Sensor 값 필요
- Sensor 값을 어떤 형태로 주고받을지 정의 필요

설계 결정
1. float 대신 정수에 단위를 붙이기 (작은 단위 정수로 표현 - 고정 소수점(fixed-point) 표현)
- FPU가 없음 : Cortex-M0+에는 FPU(실수 계산 하드웨어가 없음), float 계산을 소프트웨어로 흉내
- printf가 %f를 지원하지 않음 : newlib-nano 기본 설정에서는 실수를 출력할 수 없음
- 비교가 정확해짐 : 실수는 0.1을 정확히 표현하지 못함. 경계값 비교에서 예상과 다른 결과가 나올 수 있음

2. 값마다 유효한지 함께 전달
- 센서값이 항상 믿을 수 있는 것은 아님
  - 부팅 직후 아직 한 번도 측정하지 않음
  - ADC 변환이 실패함
  - DHT11이 응답하지 않아 온도를 못 읽음
- 이런 경우, 쓰레기 값으로 판정하면 안됨. 판정할 수 없는 상황에서는 PASSED도 FAILED로 보고하지 않음
- 그래서 값과 함께 valid flag(유효 플래그)를 전달

3. 값을 복사해서 넘김
- Monitor가 센서 데이터를 가져갈 때, Sensor 내부 변수의 주소를 주지 않고 복사본을 전달
- 나중에 ADC가 DMA나 인터럽트로 값을 갱신하게 되면, Monitor가 읽는 도중에 값이 변경될 수 있음
- 한 번 복사해 두면 판정하는 동안 값이 변경되지 않음
- snapshot: 특정 순간의 값을 통째로 찍어두는 것
*/

#ifndef SENSOR_H
#define SENSOR_H

#include <stdint.h>

// 비트 하나가 센서 하나의 유효 여부를 나타냄
#define SENSOR_VALID_PEDAL 0x01U
#define SENSOR_VALID_LM35 0x02U

// 센서 데이터 구조체
typedef struct
{
  uint16_t pedal_permille; /* Pedal position, 0.1 % (0..1000) */
  int16_t lm35_deci_c;     /* LM35 temperature, 0.1 degC (-55...150) */
  uint8_t valid_flags;     /* SENSOR_VALID_xxx (Sensor 8개까지) */
} SensorData;

void Sensor_Init(void);                // 부팅 시 1번 - 센서 준비, 처음에는 모든 값을 유효하지 않음으로 세팅
void Sensor_Update(void);              // 주기 작업 - 센서를 읽고 내부 값을 갱신
void Sensor_GetData(SensorData* out);  // Monitor가 판정할 때 - 최신값의 복사본을 넘겨줌

#endif /* SENSOR_H */