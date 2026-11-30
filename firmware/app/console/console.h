/*
NUCLEO 보드는 ST-LINK가 USART2를 USB로 연결해주기 때문에 (Virtual COM Port), 별도의 장비 없이 USB 케이블 하나로 PC 터미널에 문자를 띄울 수 있음.

Q. printf는 어떻게 UART까지 갈까?
A. 

1. printf("Hello\r\n") - 문자열 만들기 (C 라이브러리 newlib이 처리) 
2. stdout 버퍼 - 실제 출력 요청
3. _write(file, ptr, len) - 연결해야 하는 부분 (이 함수의 본체를 개발자가 만듦)
4. HAL_UART_Transmit(&huart2, ...)
5. USART2 (PA2) -> ST-LINK -> USB -> PC 터미널

- newlib은 STM32 프로젝트가 쓰는 C 표준 라이브러리 (출력 마지막에 _write() 함수 호출)
- CubeMX가 생성한 Core/Src/syscalls.c에도 _write()가 존재 (내부에서 __io_putchar() 함추 호출 하지만 구현이 안되어있음 -> printf 사용 시 아무것도 출력 안되거나, 존재하지 않는 함수 호출로 멈춤)
- _write()를 직접 만들어 받은 문자들을 USART2로 보내도록 연결 필요 (콘솔 모듈의 핵심 역할)

*/

/*
이 header가 정의하는 것

1. 콘솔을 켜고 끄는 스위치 (CONSOLE_ENABLE)
2. 송신 대기 시간 (CONSOLE_TX_TIMEOUT_MS)
3. 초기화 함수 (Console_Init())

*/

#ifndef CONSOLE_H
#define CONSOLE_H

// 기능 스위치
// 1 : printf 출력이 USART2로 나감 
// 0 : 출력 관련 코드가 아예 컴파일되지 않음
#ifndef CONSOLE_ENABLE // 아직 정의되지 않았을 때만 기본값 1 사용 
#define CONSOLE_ENABLE          1
#endif

// 송신 타임아웃 
// HAL_UART_Transmit(): 블로킹 함수 - 모든 바이트를 다 보낼 때까지 함수가 끝나지 않음 
// 만약, HW 문제로 전송이 끝나지 않으면 프로그램 전체가 멈춤 - 최대 대기 시간이 필요
#define CONSOLE_TX_TIMEOUT_MS   100U

void Console_Init(void);

#endif /* CONSOLE_H */