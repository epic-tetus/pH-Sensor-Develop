# 1단계 캐리어 보드 PCB (rev 0.1)

NUCLEO-G031K8을 소켓(CN3/CN4)에 꽂아 쓰는 1단계 시제품용 2층 기판.
회로 내용은 [phase1_circuit.md](phase1_circuit.md)와 같고, 회로도·PCB는 모두 스크립트로 생성한다.

## 생성 방법

```bash
cd hardware/phase1
FREEROUTING_JAR=/path/freerouting-1.9.0.jar ./build.sh        # all: 회로도→ERC→넷 비교→배치→자동배선→DRC→제작파일
./build.sh place                                               # 배치까지만 (배선 없음)
```

- 필요: KiCad 10 (`~/Applications/KiCad` 또는 `/Applications/KiCad`), Java 17, Freerouting 1.9.0
- Freerouting 1.9는 headless로 돌면 예외가 나서 **창이 잠깐 떴다가 닫힌다** (정상).
- 회로·부품·넷의 원본은 `gen/design.py` 하나. 배치 좌표는 `gen/gen_pcb.py`의 `PL` 표.

| 파일 | 내용 |
|---|---|
| `gen/design.py` | 부품 66개, 넷 40개, 커스텀 심볼 핀맵 (데이터시트 대조 완료) |
| `gen/gen_sch.py` | `kicad/phase1.kicad_sch` 생성 |
| `gen/gen_pcb.py` | 외곽·절연 슬롯·배치·실크·입력부 수동배선/가드 → `kicad/phase1.kicad_pcb` |
| `gen/route.py` | DSN 내보내기 / SES 가져오기 + 존 채우기 |
| `gen/check_netlist.py`, `gen/report.py` | 넷 비교, ERC/DRC 요약 |
| `kicad/phase1.pretty/RECOM_RSOK_SIP8` | RSOK-2405SZ 커스텀 풋프린트 |
| `fab/` | 거버·드릴·BOM·좌표·PDF·3D 렌더 |

## 제작 파일 (`hardware/phase1/fab/`)

- `phase1-gerbers.zip`: F/B Cu, Mask, Paste, **Silkscreen**, Edge.Cuts, PTH/NPTH 드릴, job 파일 → JLCPCB/PCBWay 업로드용
- `phase1-bom.csv` (값·풋프린트·MPN 묶음), `phase1-pos.csv` (상면 SMT 좌표)
- `phase1-schematic.pdf`, `phase1-pcb-top.pdf`, `phase1-pcb-bottom.pdf`, `phase1-3d-top.png`

## 기판 사양

| 항목 | 값 |
|---|---|
| 크기 | 100 × 72 mm, 2층, 1.6 mm, M3 홀 4개 (모서리 3.5 mm) |
| 기본 규칙 | 트랙 0.25 / 간격 0.2 / 비아 0.6–0.3 mm, 동박–외곽 0.4 mm (JLC 표준 공정 안) |
| 절연 | x=34 mm 선을 따라 폭 4 mm 동박 금지 구역 + 1.5 mm 슬롯 2개 (PS1·U3 사이, U3 아래). 다리를 걸치는 부품은 PS1(RSOK)과 U3(ISO7731) 둘뿐 |
| 접지 | 케이블 쪽 GNDC, 플로팅 쪽 GND를 각각 양면 푸어. 두 접지는 기판에서 연결 없음 |
| pH 입력 | BNC 중심 → R5 1M → U5(LMP7721) 1번 핀까지 수동배선, 상·하면 GUARD 존(우선순위 10)으로 둘러쌈. 자동배선 중엔 임시 금지구역으로 다른 넷 진입 차단 |

## 검증 결과 (rev 0.1, 2026-12-19)

| 검사 | 결과 |
|---|---|
| ERC | 전기적 위반 0 (전역 라이브러리 테이블 없음 경고 64건은 환경 문제, 무시) |
| 회로도 넷리스트 vs design.py | 40/40 넷 일치 |
| DRC (회로도 패리티 포함) | **에러 0, 미연결 0** |
| 남은 경고 | 실크 겹침/잘림 9건 (참조번호 위치), 자동배선 잔여 짧은 트랙 1건 — 제작에 지장 없음 |

## 주문 전에 사람이 확인해야 할 것

자동 생성·자동배선이라 아래는 **검증하지 못했다**.

1. **Nucleo 방향**: 소켓 핀 번호(UM2591 Table 9)는 맞췄지만 USB가 어느 쪽 끝으로 나오는지는 실물 확인 필요. 위·아래 모두 여유를 두었다. 보드의 D2–GND 점퍼(데모용) 제거 필수.
2. **RSOK-2405SZ 몸체 위치**: 핀 열 기준 몸체가 어느 쪽으로 치우치는지 데이터시트 도면으로 재확인 (지금 코트야드는 대칭으로 넉넉하게 잡음).
3. **절연 거리**: 슬롯 사이 FR4 다리(위·가운데·아래)에서 연면거리가 목표(≥ 4 mm, 3 kV 표기 기준)를 만족하는지. 슬롯을 늘릴지 판단.
4. **아날로그 배선 품질**: Freerouting은 전원/신호 구분 없이 최단으로 깐다. 특히
   - ADS1220 주변 AIN/REF 배선 길이와 GND 리턴,
   - RTD(PT1000) 4선/3선 경로, REFN 별도 리턴,
   - TPS7A2033→FB1→3V3_A 아날로그 전원 경로
   를 KiCad에서 열어 보고 필요하면 손으로 다시 깔 것.
5. **가드 링**: 존 형태가 단순 다각형이다. 유리전극 입력 패드 주변 솔더마스크 개구/세척 후 컨포멀 코팅 계획 확인.
6. **부품 MPN/재고**: BOM의 MPN 칸이 비어 있는 수동소자는 주문 시 지정.

## KiCad에서 열기

`hardware/phase1/kicad/phase1.kicad_pro`를 KiCad 10에서 연다. 처음 실행 시 전역 라이브러리 테이블 생성 창이 뜨면 기본값으로 진행.
손으로 고친 뒤 `build.sh`를 다시 돌리면 **덮어쓰므로**, 수동 수정을 시작하면 그 시점부터는 KiCad 파일을 원본으로 삼을 것.
