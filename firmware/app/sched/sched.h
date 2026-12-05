/*
스케줄러가 필요한 이유
- 작업이 많아지면 main.c에 if 블록으로 작성했을 때, 같은 코드 반복 / main.c가 비대해짐 / 테스트의 어려움

→ 언제 실행할 지 판단하는 부분을 스케줄러 하나로 모으고, 각 작업은 무엇을 할지만 담당하게 나누는 것이 좋음

- 변경 전: main.c 안에서 [시간 확인 + 실행]을 작업마다 반복
- 변경 후 : 작업 목표 → 스케줄러 → 실행 

스케줄러 타입: 협력형 시간 기반 스케줄러 (Cooperative Time-Triggered Scheduler) 
- 협력형(Cooperative): 실행 중인 작업이 끝나야 다음 작업이 실행, 작업이 스스로 빨리 끝나 주는 "협력"이 필요.
  - 작업 안에 HAL_Delay() 같은 블로킹 코드를 쓰면 안됨.

- 시간 기반(Time-Triggered): 정해진 주기마다 실행

- 선점형(Preemptive): 작업 중간에 끼어들어 다른 작업으로 바꿀 수 있음
*/

/*
설계

1. 작업 하나 - 구조체 표현 (무엇을 실행, 얼마나 실행, 마지막으로 언제 실행)
2. 작업 목록은 스케줄러 밖에서 만들어 넘겨주기 (스케줄러는 작업 목록을 직접 만들지 않고, main.c가 만든 배열을 받아씀)
  - 스케줄러는 어떤 작업이 있는지 몰라도 괜찮음. (배열은 컴파일할 때 크기가 정해지는 정적 배열로 만듦. malloc() 같은 동적 메모리 할당 사용 안 함)
3. 현재 시각을 인자로 받음 (스케줄러 안에서 HAL_GetTick()을 직접 부르지 않고, 호출하는 쪽이 현재 시각을 넘겨줌)
  - 스케줄러가 HAL에 의존하지 않게 함
  - 따라서, HAL 헤더를 포함하지 않음
*/

#ifndef SCHED_H
#define SCHED_H

#include <stdint.h> // uint32_t, uint8_t 사용 

/*
함수 포인터 타입 - 함수의 주소를 저장하는 변수 (이 주소를 통해 함수를 호출할 수 있음)

함수 포인터가 필요한 이유: 스케줄러는 시간이 된 작업을 실행. 스케줄러를 만드는 시점에는 어떤 작업들이 있는지 모름.
→ 함수의 이름을 직접 쓰는 대신, 호출할 함수의 주소를 작업 목록에 담아 두고 그 주소로 호출

스케줄러는 표에 적힌 함수를 찾아 호출하는 것
*/
typedef void (*Sched_TaskFn)(void); // Sched_TaskFn에 함수의 주소를 저장

typedef struct {
    const char      *name;          // 작업 이름
    Sched_TaskFn    run;            // 실행할 함수 
    uint32_t        period_ms;      // 실행 주기(ms)
    uint32_t        last_run_ms;    // 마지막 실행 시각
} Sched_Task;


// 부팅할 때 한번 - 작업 목록 등록, 모든 작업의 last_run_ms를 현재 시각으로 초기화 
// tasks: 작업 배열의 시작 주소
// task_count: 작업 개수 
// now_ms: 현재 시각 
void Sched_Init(Sched_Task *tasks, uint8_t task_count, uint32_t now_ms);
// 메인 루프에서 계속 - 시간이 된 작업을 찾아서 실행 (루프를 돌 때마다 현재 시각 받기)
// Sched_Run() 에는 작업 목록을 넘기지 않고, Sched_Init() 에서 받은 목록을 스케줄러가 기억해 두었다가 사용
void Sched_Run(uint32_t now_ms);

#endif /* SCHED_H */