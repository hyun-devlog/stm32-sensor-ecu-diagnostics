/*
printf가 UART로 가는데 중간에 stdout 버퍼 존재
- C 라이브러리는 출력할 때마다 하드웨어에 접근하면 느리기 때문에, 문자를 버퍼에
모아 두었다가 한꺼번에 내보냄.
- PC에서는 효울적, 마이크로컨트롤러 디버깅용으로는 문제 발생 가능
- STM32 C 라이브러리(newlib)는 stdout을 Line Buffering(줄 단위 버퍼링)으로 처리
  - \n이 들어오거나 버퍼가 가득 차야 _write() 호출
    - 줄바꿈 없으면 출력이 안보이거나 프로그램이 멈추면 마지막 메시지를 일어버림
    - 숨은 메모리 동적할당 발생 (newlib은 첫 printf 때 stdout 버퍼를
malloc()으로 할당, 차량 SW에서는 메모리 단편화와 할당 실패 위험 때문에 동적
할당을 피함)

따라서, 프로그램 시작 시 stdout 버퍼링을 꺼서, printf가 호출되는 즉시
_write()까지 가도록 만듦 -> Console_Init()의 역할
*/

#include "console.h"

#include <errno.h>  // errno, EBADF(오류 코드), EIO
#include <stdint.h> // uint16_t, UINT16_MAX
#include <stdio.h>
#include <unistd.h> // STDOUT_FILENO (1), STDERR_FILENO (2)

#include "usart.h" // huart2 선언, HAL UART 함수

void Console_Init(void) {
#if CONSOLE_ENABLE /* 1일 때 안쪽 코드 컴파일, 0일 때 안쪽 코드 사라지고 빈 \
                      함수만 남음*/
  setvbuf(stdout, NULL, _IONBF, 0); /*버퍼링 끄기*/
#endif
}

/*
printf와 UART 연결하기

newlib은 문자열을 다 만든 다음 _write() 라는 이름의 함수 호출 후 출력 요청
_write()가 호출 연결 담당 - 마이크로컨트롤러에서는 개발자가 만듦

C 라이브러리와 하드웨어 사이를 이어 주는 함수들 - System Call Stub (ex. _write, _read, _sbrk, _close 등)
- PC에서는 운영체제가 제공, 운영체제 없는 마이크로컨트롤러는 개발자가 만듦
- syscalls.c에 있는 _write()는 Weak / console.c에 있는 _write()가 Strong
  - 만약, console.c의 _write()를 끄면, weak _write()가 사용됨 -> 사용 안한다고 끄면 안됨
*/

int _write(int file, char *ptr, int len) {

  /*
  file - 어느 출력 통로인지 나타내는 번호(파일 디스크립터 
  0 = stdin(입력), 1 = stdout(printf), 2 = stderr(오류 출력)) 
  ptr - 출력할 바이트들이 들어 있는 메모리 주소 
  len - 출력할 바이트 수 
  반환값 - 성공하면 실제로 출력한 바이트 수, 실패하면 -1 (+ errno에 오류 종류 저장)
  */

#if CONSOLE_ENABLE /* UART로 전송 */
  if ((file != STDOUT_FILENO) && (file != STDERR_FILENO)) {
    errno = EBADF;
    return -1;
  }

  if (len <= 0) {
    return 0;
  }

  uint16_t chunk = (len > UINT16_MAX) ? UINT16_MAX : (uint16_t)len;
  /*
  &huart2 : 어떤 UART 사용하는지
  (uint8+t *) ptr : 보낼 데이터의 시작 주소
  chunk : 보낼 바이트 수
  CONSOLE_TX_TIMEOUT_MS : 최대 대기 시간
  */

  if (HAL_UART_Transmit(&huart2, (uint8_t *)ptr, chunk,
                        CONSOLE_TX_TIMEOUT_MS) != HAL_OK) { /* UART로 전송 */
    errno = EIO;
    return -1;
  }

  return (int)chunk;
#else /* 버리기 */
  (void)file; // void로 형 변환하면 의도적으로 안 쓰겠다는 것
  (void)ptr;
  return len;
#endif
}
