# pH-Sensor-Develop

배액통에 상시로 담가 두는 **다회용(보충형 전극) RS485 Modbus pH 센서** 개발 저장소입니다. 기존 BOQU IOT-485-pH는 전극이 마르면 통째로 버려야 했습니다. 이 센서는 전극을 분리할 수 있고, KCl을 보충할 수 있으며, 회로를 절연해서 이 문제를 해결합니다. 게이트웨이는 BOQU 호환 레지스터로 그대로 쓸 수 있습니다.

## 문서
| 문서 | 내용 |
|---|---|
| [docs/HANDOVER_custom_ph_sensor.md](docs/HANDOVER_custom_ph_sensor.md) | 배경, 설계 방향, 단계별 계획, 진행 현황 |
| [docs/custom_ph_modbus_map.md](docs/custom_ph_modbus_map.md) | Modbus 레지스터 맵 v0.2 |
| [docs/electrode_survey.md](docs/electrode_survey.md) | 보충형 전극 조사와 파일럿 후보 |
| [docs/hw/phase1_circuit.md](docs/hw/phase1_circuit.md) | 1단계 회로 설계 |
| [docs/hw/parts_check.md](docs/hw/parts_check.md) | 부품 상태·가격·Nucleo 핀맵 |
| [docs/hw/mcu_selection.md](docs/hw/mcu_selection.md) | MCU 재고·가격 비교 (양산: STM32G030K8T6) |
| [docs/hw/phase1_pcb.md](docs/hw/phase1_pcb.md) | 1단계 캐리어 보드 PCB: 생성 방법·제작 파일(거버)·검증 결과·주문 전 확인 사항 |
| [hardware/enclosure/README.md](hardware/enclosure/README.md) | 보충형 일체형 외함(OpenSCAD): 구조·출력 설정·조립·포팅·구매 부품 |
| [hardware/phase1/BOM.csv](hardware/phase1/BOM.csv) | 1단계 BOM |
| [firmware/README.md](firmware/README.md) | 펌웨어 구조, 테스트, 빌드 |
| docs/datasheets/ | BOQU IOT-485-pH 매뉴얼, 외형 치수도 |

## 단계
1. **기본 측정 (진행 중):** pH·온도, 교정, BOQU 호환, 절연 RS485
2. 임피던스 진단, 건조 감지
3. KCl 잔량, 전극 수명

## 빠른 시작
```bash
cd firmware && make test
```
