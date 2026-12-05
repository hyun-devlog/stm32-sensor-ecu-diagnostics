#include "sched.h"

#include <stddef.h> // NULL(아무것도 가리키지 않는 포인터) 사용

/*
함수 밖에서 선언: Sched_Init()이 이미 저장한 값을 나중에 Sched_Run()에서 사용해야 함. 
- 함수 안의 지역 변수는 함수가 끝날 때 사라짐. 
- 두 함수가 함께 볼 수 있고 프로그램이 끝날 때까지 유지되는 변수

static: 함수 밖 변수에 static을 붙이면 sched.c 안에서만 보이는 변수가 됨
- 스케줄러의 상태는 스케줄러 함수만 변경해야 함
- 다른 파일이 실수로 s_tack_count를 바꾸면, 배열 범위를 넘어 접근하는 심각한 버그 발생 가능
- static으로 숨기면, compile 단계에서 버그 예방 가능 
- 만약, static이 함수 내부 지역 변수에 있다면, 함수가 끝나도 유지되는 값
*/
static Sched_Task *s_tasks = NULL;
static uint8_t s_task_count = 0U;

void Sched_Init(Sched_Task *tasks, uint8_t task_count, uint32_t now_ms) {
    // s_ 접두어 : static 변수 표시 
    // 기존 상태 비우기 - 문제가 생기면 아무것도 안하는 쪽 설계 (Fail-Safe)
    s_tasks = NULL; // 기존 상태 비우기
    s_task_count = 0U; // 기존 상태 비우기

    if ((tasks == NULL) || (task_count == 0U)) {
        /*마이크로컨트롤러에서 NULL이 위험한 이유
        - PC에서는 NULL 주소에 접근하면 운영체제가 프로그램을 바로 멈춤
        - STM32에서 주소 0은 실제로 존재하는 메모리(시작 시 Flash가 연결된 영역) 
          - NULL 주소를 읽어도 멈추지 않고 엉뚱한 값 읽음
        */
        return;
    }

    for (uint8_t i = 0U; i < task_count; i++) {
        // 마지막 실행 시각 초기화
        tasks[i].last_run_ms = now_ms;
    }

    // 목록 기억하기
    s_tasks = tasks;
    s_task_count = task_count;
}

// 시간이 된 작업 실행 - scheduler의 핵심 (메인 루프가 계속 호출하면, 그때마다 작업 목록을 훑어서 시간이 된 작업만 골라 실행)
void Sched_Run(uint32_t now_ms) {
    if (s_tasks == NULL) {
        return; // Fail-Safe : 잘못되어도 아무것도 실행하지 않음
    }

    for (uint8_t i = 0U; i < s_task_count; i++) {
        Sched_Task *task = &s_tasks[i];

        if (task -> run == NULL) { // 실행할 수 없는 작업 건너뛰기
            continue;
        }

        // 흐른 시간
        uint32_t elapsed_ms = now_ms - task -> last_run_ms;

        // 아직 시간이 안 됐으면 건너뛰기
        if (elapsed_ms < task -> period_ms) {
            continue;
        }

        // 다음 기준 시각 정하기 
        if (elapsed_ms >= (2U * task -> period_ms)) {
            task -> last_run_ms = now_ms;
        } else {
            task -> last_run_ms += task->period_ms;
        }

        // 작업 실행 
        task->run();
    }
}