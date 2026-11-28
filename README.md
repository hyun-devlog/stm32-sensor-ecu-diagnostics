# STM32 Sensor ECU Diagnostics

> STM32G0B1 기반 센서 ECU 진단 시스템. 
>
> 센서의 이상 상태를 감지하여 Diagnostic Trouble Code(DTC)로 관리하고, PC-Based Diagnostic Tester를 통해 UDS(Unified Diagnostic Services) 기반 진단 기능을 제공합니다.

![CI](https://github.com/hyun-devlog/stm32-sensor-ecu-diagnostics/actions/workflows/ci.yml/badge.svg)

## Overview

본 프로젝트는 STM32G0B1 마이크로컨트롤러를 기반으로 차량용 센서 ECU를 모사하고, 이상 감지, 고장 판정, 진단 정보 관리 및 외부 진단 통신 기능을 구현하는 것을 목표로 합니다.

센서 데이터를 주기적으로 수집하여 이상 상태를 감지하고, 감지된 고장을 DTC와 Status Byte로 관리합니다. Diagnostic Tester는 UDS 기반 진단 서비스를 통해 ECU의 고장 정보 및 센서 데이터를 조회하고 진단 정보를 초기화할 수 있습니다.

ISO 14229-1, ISO15765-2, SAE J2012 및 AUTOSAR Clasic Platform의 진단 소프트웨어 구조를 참고하여 설계하며, UART 기반 통신 환경에서 진단 기능의 동작을 검증합니다.

### Design Basis

| 표준 및 기술 명세 | 주요 정의 및 범위 | 프로젝트 적용 사항 |
|---|---|---|
| ISO 14229-1 (UDS) | 차량 진단 서비스, 요청·응답 메시지 형식, DTC 상태 관리 및 Data Identifier(DID) 정의 | 진단 서비스(`0x19`, `0x14`, `0x22`), DTC Status Byte, Negative Response Code(NRC), ECU 식별 정보 DID(`0xF190`, `0xF195`) 및 제조사 정의 DID 영역 활용 |
| ISO 15765-2 (ISO-TP) | CAN 기반 진단 메시지의 전송, 분할·재조립 및 흐름 제어 방식 | 프레임 유형(SF, FF, FC, CF), 메시지 분할·재조립, 흐름 제어 및 타임아웃 관리, UART Link Layer를 통한 기존 ISO-TP 구현 재사용 | 
| ISO 15765-4 (OBD over CAN) | 배출가스 관련 OBD 진단을 위한 CAN 통신 요구사항 및 진단 주소 체계 | 물리적 진단 요청·응답 식별자(`0x7E0`, `0x7E8`)를 참조한 논리적 주소 체계 구성 |
| SAE J2012 | Diagnostic Trouble Code(DTC)의 분류 체계, 인코딩 방식 및 표준 고장 진단 코드 정의 | DTC 표기 체계(`P2123` 등), 2바이트 인코딩, 표준 DTC 및 제조사 정의 영역 (`P1xxx`) 활용 | 
| AUTOSAR Classic Platform | 차량 ECU 소프트웨어 아키텍처, 모듈별 기능 및 인터페이스 명세 | DCM, DEM, NvM의 역할에 따른 묘듈별 책임 분리, 모듈 접두어 명명 규칙(`Dcm_`, `Dem_`) 및 E2E Protection 설계 원칙 적용 |

---

## Demo

<!-- 구현 완료 후 고장 주입, 경고 출력 및 DTC 조회 결과를 포함한 시연 영상 추가 -->

---

## Features

- **Fault Detection**: 센서 입력 범위 이탈 감지(단선·단락 모사), 온도 센서 간 데이터 타당성(Plausibility) 검증, DHT11 통신 타임아웃 감지
- **DTC Management**: SAE J2012 기반 DTC 정의, ISO 14229-1 기반 Status Byte 관리, 3회 연속 고장 감지 기반 Debouncing 및 Operation Cycle 관리
- **Non-Volatile Storage**: Confirmed DTC를 내부 Flash 메모리에 저장하여 전원 재인가 이후에도 진단 정보 유지
- **UDS over UART**: UART Link Frame에 CAN Frame을 캡슐화하여, 표준 ISO-TP(ISO 15765-2) 및 UDS 구현을 수정 없이 UART 환경에 적용 
- **Shared Implementation**: ECU와 PC-Based Diagnostic Tester가 ISO-TP, UDS 및 E2E Protection 공통 코드를 공유
- **Warning Output**: 고장 상태에 따른 RGB LED 및 부저 제어
- **Host-Based Testing**: 물리적 ECU 보드 없이 호스트 환경에서 진단 로직(DEM, Diagnostic Monitor)과 통신 스택의 동작을 검증하는 단위 테스트 및 통합 테스트

---

## Sensor ECU Diagnostic System Architecture

![Sensor ECU Diagnostic System Architecture](docs/media/system_architecture.png)

PC와 ECU는 NUCLEO 보드에 내장된 ST-LINK의 Virtual COM Port로 연결됩니다. ST-LINK가 USB-to-UART Bridge 역할을 수행하므로 별도의 USB-UART 변환기 없이 USB 케이블 하나로 펌웨어 다운로드와 진단 통신을 모두 수행합니다.

### ECU Application

센서 데이터를 주기적으로 수집하고, 정의된 진단 조건에 따라 고장 여부를 판단합니다. 감지된 고장은 DEM에서 관리하며, 고장 상태에 따라 경고 출력을 제어합니다.

`Sensor Drivers → Diagnostic Monitor → DEM → Warning Output`

### Diagnostic Request Flow

Diagnostic Tester의 요청을 UART Link Layer 및 ISO-TP를 통해 수신합니다. DCM은 요청된 UDS 서비스에 따라 DTC 정보 또는 센서 데이터를 조회하고 진단 응답을 반환합니다.

`Diagnostic Tester → UART Link Layer → ISO-TP → DCM → DEM / Sensor Data`

---

## Diagnostic Communication

ISO 14229-1에서 정의하는 UDS 서비스를 기반으로 다음과 같은 진단 기능을 구현합니다.

### Supported UDS Services 

| SID | Service | Sub-function / Parameter | Source |
|---|---|---|---|
| `0x19` | ReadDTCInformation | `0x01` reportNumberOfDTCByStatusMask<br> `0x02` reportDTCByStatusMask | ISO 14229-1 | 
| `0x14` | ClearDiagnosticInformation | groupOfDTC `0xFFFFFF` (All DTCs) | ISO 14229-1 | 
| `0x22` | ReadDataByIdentifier | `0x0100` - `0x0104` Sensor Data<br> `0xF190` VIN<br> `0xF195` ECU Software Version | ISO 14229-1 (`0xF1xx`)<br> Project-defined (`0x01xx`) | 

- 서비스 식별자(Service Identifier, SID), Sub-function 및 전체 DTC를 지정하는 groupOfDTC 값(`0xFFFFFF`)은 ISO 14229-1의 정의를 따릅니다.
- DID `0xF190` 및 `0xF195`는 ISO 14229-1에서 정의하는 ECU 식별 정보 영역(`0xF180` - `0xF19F`)에 해당합니다.
- 센서 데이터 조회를 위한 DID(`0x0100` - `0x0104`)는 ISO 14229-1에서 규정한 차량 제조사 정의 영역(vehicleManufacturerSpecific) 내에서 프로젝트 요구사항에 따라 정의합니다.

DID별 데이터 형식 및 세부 정의는 [DID Table](docs/did_table.md)을 참고하시기 바랍니다.

### Diagnostic Addressing 

| Direction | Virtual CAN Identifier | Source |
|---|---|---|
| Tester → ECU (Physical Request) | `0x7E0` | ISO 15765-4 |
| ECU → Tester (Physical Response) | `0x7E8` | ISO 15765-4 |

- ISO 14229-1은 진단 서비스의 애플리케이션 계층을 정의하며, CAN Identifier의 할당은 규정하지 않습니다. 제조사 고유 진단(Enhanced Diagnostics)의 식별자는 차량 제조사의 네트워크 설계 및 주소 할당 정책에 따라 결정됩니다.
- 본 프로젝트는 단일 ECU 환경을 대상으로 하며, ISO 15765-4(OBD on CAN)에서 정의하는 첫 번째 ECU의 물리적 진단 요청 및 응답 식별자(`0x7E0`, `0x7E8`)을 참조하여 주소 체계를 구성합니다.
- 해당 식별자는 UART 기반 진단 통신 환경에서 가상 CAN Identifier(Virtual CAN Identifier)로 사용하며, UART Link Layer의 프레임 내 식별자 필드를 통해 진단 요청과 응답을 구분합니다.

UART 프레임 구조 및 필드별 정의는 [UART Frame Specification](docs/uart_frame.md)을 참고하시기 바랍니다.


### Diagnostic Communication Sequence

다음은 ReadDTCInformation (`0x19`) 서비스의 reportDTCByStatusMask (`0x02`)를 이용한 DTC 조회 시퀀스입니다. 응답 데이터가 단일 프레임의 최대 데이터 길이(7 byte)를 초과하는 경우, ISO-TP의 메시지 분할·재조립 및 흐름 제어 메커니즘을 통해 다중 프레임으로 전송합니다.

![Sequence Diagram](docs/media/sequence_diagram.png)

| Frame Type | Description |
|---|---|
| Single Frame (SF) | Tester가 ECU에 DTC 정보 조회 요청 |
| First Frame (FF) | ECU가 전체 응답 데이터 길이와 초기 데이터 전송 |
| Flow Control (FC) | Tester가 후속 프레임 전송 허용 |
| Consecutive Frame (CF) | ECU가 나머지 DTC 데이터 전송 |

- [UDS Services](docs/uds_services.md)
- [UART Frame Specification](docs/uart_frame.md)
- [Data Identifier (DID) Table](docs/did_table.md)


---

## Fault Diagnosis

센서 입력값의 유효 범위, 센서 간 측정값의 타당성(Plausibility) 및 통신 상태를 기반으로 고장을 감지합니다.

각 진단 이벤트에 대응하는 DTC(Diagnostic Trouble Code)는 SAE J2012의 코드 체계를 참고하여 정의하며, ISO 14229-1에서 정의하는 DTC Status Byte를 기반으로 고장 상태 및 진단 이력을 관리합니다.

### Diagnostic Trouble Codes 

| DTC | Description | Detection Condition |
|---|---|---|
| P2122 / P2123 | Pedal Position Sensor Circuit Low / High | Pedal Position < 5 % / > 95 % | 
| P1A10 / P1A11 | Light Sensor Circuit Low / High | ADC Value Below / Above Defined Threshold | 
| P0072 / P0073 | Ambient Temperature Sensor (LM35) Circuit Low / High | Temperature < -10 ℃ / > 80 ℃ |
| P0071 | Ambient Temperature Sensor Range/Performance | \|LM35 - DHT11\| > 5℃ |
| P1A20 | Temperature / Humidity Sensor (DHT11) Communication Failure | Communication Timeout or Checksum Error |

### DTC State Management 

일시적인 센서 이상으로 인한 불필요한 고장 확정을 방지하기 위해 카운터 기반 디바운싱(Counter-Based Debouncing)을 적용합니다.

동일한 진단 이벤트에 대해 3회 연속 고장 판정(FAILED)이 발생하면 해당 DTC를 Confirmed 상태로 전환합니다. 확정된 DTC는 내부 Flash 메모리에 저장하여 ECU의 전원 재인가 이후에도 진단 정보가 유지되도록 설계합니다.

DTC 정의, 상태 전이 및 관리 정책에 대한 상세 내용은 [DTC Specification](docs/dtc_table.md)을 참고하시기 바랍니다.

---

## Hardware 

### Hardware Components

| Component | Description |
|---|---|
| NUCLEO-G0B1RE | Sensor ECU Platform (Arm Cortex-M0+, 64 HMz) |
| Easy Module Shield | Sensor Inputs (Potentiometer, LDR, LM35, DHT11), User Inputs (Buttons), and Warning Outputs (RGB LED, Buzzer) | 
| 10 kΩ / 18 kΩ Resistors | Voltage Divider Circuit for A0 and A1 Analog Inputs |

### Electrical Considerations

Easy Module Shield의 아날로그 센서는 5 V 전원으로 구동됩니다. STM32G0B1의 ADC 입력 전압이 아날로그 전원 전압(VDDA, 3.3 V)을 초과하지 않도록 A0 및 A1 입력에 분압 회로(Voltage Divider)를 적용합니다. 

하드웨어 구성, 핀 할당 및 전압 제약 조건에 대한 상세 내용은 [Hardware Configuration](docs/hardware.md)을 참고하시기 바랍니다.

---

## Repository Structure



---

## Build & Run 


### Clone Repository 

### Build Firmware 

### Build Diagnostic Tester and Run Tests

### Run Diagnostic CLI 



---

## Demo Scenario

### Expected Diagnostic Output (Step 4)


---

## References
