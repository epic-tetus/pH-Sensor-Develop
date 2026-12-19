# 보충형(Refillable) pH 전극 조사

- 작성일: 2026-12-19
- 목적: 배액(드레인) 탱크에 상시 설치하는 RS485 Modbus pH 센서에 쓸 **교체형 + KCl 보충형 전극** 후보 선정
- 조건: 3M KCl 액체 보충형, 가능하면 외부 저장통(수두차/가압, flowing junction) 연결, 이중 액락(double junction), PTFE ring 또는 sleeve/open 액락 선호, PG13.5, 120 mm 또는 225 mm, Ø12 mm, 0–45 °C, 전극 예산 3만–10만 원
- 조사 방법: 공개 웹페이지만 열람함(업체 문의·견적·구매 없음). 표의 내용은 **직접 본 페이지 기준**이며, 페이지에서 확인하지 못한 항목은 "미확인"으로 표시함.
- 환율 가정: 1 USD ≈ 1,400 KRW, 1 EUR ≈ 1,500 KRW (대략치, 비교용)

---

## 1) 요약 및 추천

### 핵심 결론

1. **"PG13.5 + 액체 KCl 보충구 + 10만 원 이하" 세 조건을 모두 만족한다고 페이지에서 확인된 제품은 찾지 못했다.**
   - PG13.5 산업용 전극 중 저가(5만–10만 원대) 중국 OEM 제품은 대부분 **겔/폴리머/고체 전해질(비보충형)** 이다 (Daxin DX-100, GAOTek PHM-201, Delfino, Nengshi, Artang APS11, Swan, JUMO ecoLine 등).
   - PG13.5 보충형(가압 가능)은 Mettler Toledo InPro 2000, Endress+Hauser CPS41, JUMO tecLine(KCl 연결구), Yokogawa SC21, BOQU PH5805 등에 있으나, 서구 브랜드는 대당 수십만~백만 원대이다.
   - 저가 보충형(1–3만 원)은 **실험실형(BNC, 유리/에폭시 몸체, 보충구 있음)** 뿐이며 PG13.5 나사가 없다 → 3D 프린팅 하우징으로 고정하는 방식이 필요하다.
2. 따라서 파일럿은 **(a) 중국 OEM 산업용 보충형(BOQU PH5805) 견적**, **(b) 국내 즉시 구매 가능한 보충형(천세)**, **(c) 저가 실험실형 보충 전극 + 자체 하우징/저장통** 세 갈래로 병행하는 것이 현실적이다.
3. 100대 양산 단계에서는 중국 OEM에 "PG13.5 + 액체 3M KCl + 측면 보충 포트(호스 니플) + PTFE ring 액락 + PT1000" 사양으로 **커스텀 견적**을 받는 것이 단가 목표(10만 원 이하)에 맞을 가능성이 가장 높다(BOQU·Daxin 모두 OEM/ODM 가능을 페이지에 표기).

### 파일럿 샘플 Top 3

| 순위 | 후보 | 가격(확인일 2026-12-19) | 추천 이유 | 주의점 |
|---|---|---|---|---|
| 1 | **BOQU PH5805** (Shanghai BOQU) | 페이지 가격 없음 → 견적 필요 | 페이지에 "refillable", **3M KCl, 가압 가능(pressurizable) 기준 전해질**, **PG13.5**, Ø12 mm, 길이 120/150/200/250/450 mm, PT1000 내장 옵션, 130 °C / 6 bar 명시. 기존 IOT-485-pH와 같은 회사라 거래 경로가 이미 있음. OEM/ODM 가능 | 고온·바이오공정용이라 단가가 예산을 넘을 수 있음. 액락 종류(세라믹/PTFE) 미기재. 225 mm는 목록에 없음(200/250). 커넥터 S7/VP |
| 2 | **천세(CHEONSEI) GS-5 → 대체 GR-1 / GST-5(PT1000)** (국내) | GS-5 140,000원, GST-5 210,000원 (VAT 포함, 스마트인스트 표기) | **국내에서 바로 구매 가능한 보충형** 산업용 pH 전극. 내부액 KCl 3.3 mol, GST-5는 PT1000 내장, 케이블 5 m(Y단자). 보충 → 재사용 시나리오를 빠르게 검증 가능 | GS-5는 단종(대체 GR-1, 사양 미확인). 나사가 PG13.5인지 미확인(1/2"·3/4" 피팅 언급). 사용온도 0–40 °C로 여름 온실 45 °C에 여유 없음. 예산 초과 |
| 3 | **저가 실험실형 보충 전극(REX/Leici E-201 계열 "refillable" 표기 제품) + 3D 프린팅 PG13.5 어댑터 + 외부 저장통** | Alibaba 검색 요약 기준 약 US$16–20(≈2.2–2.8만 원), 타 사이트 E-201 refillable US$9.90 (모두 **미확인**: 상세 페이지 직접 열람 실패) | 1단계 회로·펌웨어·캘리브레이션과 **보충/외부 저장통 개념 검증**을 가장 싸게 할 수 있음. 수십 개를 사도 부담이 적음 | 유리/에폭시 몸체 실험실용이라 상시 침지·건조 반복 내구성 낮음. BNC. 액락은 대부분 단일 세라믹 핀(막힘 취약). "E-201-C"는 겔/비보충(사용자 언급대로 회로 시험용) → 반드시 "보충구 있음" 제품인지 확인 |

> 참고용 비교 기준(비보충, 저가 PG13.5): **Daxin DX-100** US$61.54(1–10개)/US$43.07(101개+), 대면적 PCE 액락, PG13.5, NTC10K/PT100/PT1000 옵션. 보충은 안 되지만 "건조 후 수명" 비교 대조군으로 1–2개 같이 사 볼 만하다.

---

## 2) 비교표

범례: O = 페이지에서 확인, X = 페이지에서 아님 확인, ? = 미확인

| # | 업체 / 모델 | 전해질 | 보충구 | 외부 저장통/호스 | 액락 | 나사 | 길이 / Ø | 커넥터 | 온도센서 | 접지핀(SG) | 온도/압력 | 가격 (확인일 2026-12-19) | 국내 구매 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | BOQU PH5805 | 3M KCl 액체, 가압 가능 | O | ? (가압 가능 표기만) | ? (은이온 트랩 언급) | PG13.5 | 120/150/200/250/450 mm, Ø12 | S7 / VP 케이블 | PT1000 (옵션) | ? | ≤130 °C, ≤6 bar | 견적 필요 | 기존 BOQU 거래선 / 직수입 |
| 2 | 천세 GS-5 (단종) / GR-1 | KCl 3.3M 액체 | O ("보충형") | ? | ? | ? | ? | 케이블(Y단자) | X | ? | ? | 140,000원 | 스마트인스트 등 국내 |
| 3 | 천세 GST-5 | KCl 3.3M 액체 | O | ? (홀더 내부 KCl 충전 언급) | ? | ? (1/2"·3/4" 피팅 언급) | 본체 ?, 케이블 5 m | Y단자 | PT1000 | ? | 0–40 °C | 210,000원 | 스마트인스트 |
| 4 | 삼산코리아 SPH-100G | ? ("내부액 보충형") | O | **"KCl 대기 가압형 Holder 사용"** 표기 | ? (sleeve 언급, 대응 불명확) | ? | Ø12 × 155 mm, 케이블 5 m | Y-Terminal | X (온도보상저항 없음) | ? | ? | 176,000원 (품절 표시) | 랩마당 / 제조사 직접 |
| 5 | REX/Leici E-201 계열 refillable (실험실형) | 액체 KCl (표기) | O (표기) | X | 단일 세라믹 추정(?) | X (실험실형) | ? | BNC | X | X | ? | US$16–20 (Alibaba, 미확인), US$9.90 (타사이트, 미확인) | AliExpress/Alibaba, 국내 오픈마켓 유사품 |
| 6 | Daxin DX-100 (Dongguan) | "solid dielectric" (보충형 표기 없음) | ? (사실상 X 추정) | X | 대면적 PCE 액락 | PG13.5 + 3/4" NPT | 케이블 3–50 m | BNC / Y / pin | NTC10K/PT100/PT1000 옵션 | ? | 0–80 °C, 0.6 MPa | US$61.54(1–10) / 53.85 / 49.23 / 43.07(101+) | Made-in-China 직수입 |
| 7 | GAOTek PHM-201 | "KCl 보충 불필요" (비보충) | X | X | PTFE 환형, 이중 액락 | PG13.5 | 케이블 5 m | ? | X | ? | 0–80 °C, 0.6 MPa | 견적 | 해외 |
| 8 | Mettler Toledo InPro 2000 (/120, /250, /450) | 9823 = 3M KCl 액체(고유출), 9848 Friscolyt, 9816 Viscolyt | O (보충형 — 검색 요약 기준) | 가압 가능(제조사 설명, 수치 **미확인**) | 세라믹(?) | PG13.5 (**미확인**, 업계 표준) | 120/250/450 mm | (아날로그) ? | PT100 / PT1000 | ? | ? | "Call for quote" | 한국 메틀러토레도 |
| 9 | Endress+Hauser Ceraliquid CPS41 (아날로그) / CPS41E (Memosens) | 액체 KCl, "지속 보충되는 KCl 브리지" | O | **O — CPY7B 저장통 전용** | 세라믹 | ? (PG13.5 확인 못함) | ? | 아날로그/Memosens | 옵션 | ? | ? | CPS41E US$958.11~ (Instrumart), £625.74 (RS UK) | 한국 E+H |
| 10 | JUMO tecLine (201020 / 201030 계열, KCl 연결구 사용) | 액체 KCl (KCl 연결구는 액체 KCl 전극 전제) | O | **O — KCl 연결 스피곳 + 6 mm 호스 → 저장통** | ? (DOKA 2챔버 KCl/KCl 브리지 옵션 838) | Pg13.5 | 120 mm 표준 | ? | ? | ? | 체결 토크 3 Nm | tecLine 800089 €197.62~ (Heyl, 보충형 여부 미확인) | JUMO Korea |
| 11 | Yokogawa SC21 (flowing, PG13.5 DIN) | 3.3 mol KCl 액체 | O | **O — K1500YA 가압 저장통** (별매) | 세라믹 | PG13.5 | ? | DIN | ? | ? | ? | CAD 1,308 (Yodify) | 한국요꼬가와 |
| 12 | Hamilton ChemoTrode | 보충형 액체 + Everef-F 카트리지 | O (서비스 포트) | 포트 가압 최대 6 bar | ? | ? (확인 못함) | ? | ? | ? | ? | 6 bar | ? | 국내 대리점 |
| 13 | Hamilton IonoTrode | 보충형 액체 | O (사이드암) | 사이드암 가압 시 상향 | ? | ? | ? | S7 | ? | ? | 0–0.5 bar (기본) | ? | 국내 대리점 |
| 14 | Hanna HI1135B (실험실형) | 3.5M KCl (HI7082, 무은) 액체 | O | **O — 사이드암, "remote filling" 연속 모니터링용** | 이중 세라믹, 30–40 µL/h | X | ? | BNC | X | X | 0–100 °C | US$359.99 | 한나 코리아 |
| 15 | Hanna HI1110T | ? | ? | ? | 이중 액락 | PG13.5 | ? | ? | ? | ? | ? | US$229.99 (Omni Controls) | 한나 코리아 |

비보충(참고, 제외): Sentek OI10/SG/S8(겔, 이중액락, salt ring), Hamilton Liq-Glass PG(점성 3M KCl-LR, 보충 불필요), SI Analytics ProcessLine PL80/PL90(Duralid 고체/RheoLid, 보충 불필요; PL 80-120 £316, PL 99-225 Pt €635), JUMO ecoLine 800059M(고체 KCl, €142.80), Sensorex S650CD(sealed), Swan PG13.5(겔), Artang APS11(겔), Atlas Scientific Industrial pH(3/4" NPT, 보충형 표기 없음).

---

## 3) 모델별 메모

### 3.1 BOQU PH5805 — 1순위 견적 대상
- BOQU 사이트 두 페이지에서 "refillable industrial pH electrode", "3M KCl pressurizable reference electrolyte", "continuous self-cleaning of the diaphragm", PG13.5, Ø12 mm, 길이 120/150/200/250/450 mm, PT1000(맞춤 가능), 130 °C/6 bar, 납기 7–10 영업일, OEM/ODM 가능 확인.
- 가압 가능 = 외부 저장통/호스 연결을 전제로 한 구조일 가능성이 높으나 **보충 포트 형상(측면 니플인지, 상부 마개인지)은 페이지에 없음**.
- 원래 고온 멸균(바이오/제약)용 모델이라 가격이 높을 수 있음. 같은 회사 PH5806(겔, 이중액락, 비보충)과 혼동 주의.
- 기존 IOT-485-pH와 같은 공급사이므로 "같은 전극의 보충형/커스텀 버전"을 문의하기 쉬움.

### 3.2 천세(CHEONSEI) GS-5 / GR-1 / GST-5 — 국내 즉시 구매
- 스마트인스트 쇼핑몰: GS-5 "보충형 pH 복합전극 산업현장 및 각종 수질분야"(단종, 대체 GR-1), 140,000원(VAT 포함, 검색 요약 기준), 내부액 KCl 3.3M.
- GST-5: KCl 3.3 mol, PT1000, 케이블 5 m(Y단자), 사용온도 0–40 °C, 210,000원(VAT 포함). 홀더 내부에 KCl을 채워 쓰는 방식 언급, 1/2"·3/4" 피팅.
- 예산 초과지만 "건조 → 보충 → 재사용"이 실제로 되는지 2–3주 안에 검증하기에 가장 빠른 경로. PG13.5 여부와 GR-1 사양은 판매처에 확인 필요.

### 3.3 삼산코리아 SPH-100G
- 랩마당: "전극 내부액 보충형", Ø12×155 mm, 5 m 케이블(10 m 옵션 +44,000원), Y-Terminal, 온도보상저항 없음, 176,000원, 품절 표시. 사용압력 항목에 **"KCl 대기 가압형 Holder 사용"** 이라는 문구가 있어, 국내에서도 대기압(수두) 방식 KCl 저장 홀더 구조가 쓰이고 있음을 보여줌. 국산 제조사라 커스텀 문의 여지 있음.

### 3.4 저가 실험실형 보충 전극 (E-201 계열 "refillable")
- Alibaba 검색 결과 요약에 Shanghai REX "E-201-L pH Combination Sensor Refillable KCl Solution" US$16–20, BOQU 판매처의 "refillable KCl-solution pH sensor, BNC" US$16–20, AquaEnergy Expo의 E-201 refillable US$9.90가 언급됨. **상세 페이지는 열지 못했으므로 모두 미확인.**
- 사용자가 갖고 있는 E-201(겔)과 외형은 같고 상부에 보충구가 있는 버전이 존재하는 것으로 보임. 1단계 회로/펌웨어 개발과 "외부 저장통 → 실리콘/PTFE 튜브 → 보충구" 개념 시험용으로 적합.
- 단점: 유리관 또는 에폭시 몸체, 단일 세라믹 액락, 상시 설치 내구성 불확실.

### 3.5 Daxin DX-100 (Dongguan Daxin) — 비교 대조군
- Made-in-China: PG13.5 + 위/아래 3/4" NPT, 대면적 PCE 액락(장거리 기준 확산), "solid dielectric", 0–80 °C, 0.6 MPa, 온도센서 NTC10K/PT100/PT1000 선택, 커넥터 BNC/Y/pin, 케이블 3–50 m. 가격 US$61.54(1–10) → US$43.07(101+).
- 보충형 아님(표기 없음). 단, 가격대가 목표 단가와 맞으므로 **동일 공급사에 보충형 커스텀 가능 여부**를 문의할 가치 있음.

### 3.6 GAOTek PHM-201
- PTFE 환형 액락 + 이중 액락, PG13.5, 0–80 °C, 0.6 MPa. 그러나 "KCl solution does not need to be supplemented" → 비보충. 막힘 방지 구조(PTFE ring) 참고용.

### 3.7 Mettler Toledo InPro 2000 (서구 기준 모델)
- mt.com 페이지 목록에서 InPro2000/120, /250, /450, PT100/PT1000, 전해질 9823(3M KCl, "high outflow for improved diaphragm cleaning"), 9848(Friscolyt), 9816(Viscolyt, "limited outflow for long maintenance intervals") 확인. 가격은 "Call for Quote". 페이지 본문 직접 열람은 차단(406)되어 **가압 한도·나사·커넥터는 미확인**.
- "액체 KCl 보충 + 가압"의 업계 표준 레퍼런스. 국산화 사양을 정할 때 기준으로 삼을 만함.

### 3.8 Endress+Hauser CPS41 + CPY7B
- E+H 설명: "Resistant to poisoning due to constant refilling of KCl bridge electrolyte and separate reference lead".
- CPY7B 저장통이 CPS41(E)/CPS42(E)/CPS47E 전용. 외부 저장통 방식의 완성형 예시.
- CPS41E(디지털) Instrumart US$958.11~, RS UK £625.74. 예산과 거리가 멂(참고용).

### 3.9 JUMO tecLine + KCl 연결 스피곳
- JUMO 매뉴얼: Pg13.5로 전극을 KCl 연결구에 체결(토크 3 Nm), 주입구는 **6 mm 호스로 KCl 저장통 연결**, 압력 공기 연결이 있는 내압 KCl 저장통(침지 피팅 202820). 액체 KCl 전극 필수. 120 mm 표준 길이, salt reserve(837), DOKA 2챔버(838) 옵션.
- 우리 설계(외부 저장통 + PG13.5 + 하우징)의 기계적 구조 레퍼런스로 가장 유용함.

### 3.10 Yokogawa SC21
- Yodify(캐나다 유통) 페이지 요약: PG13.5 DIN 모델 CAD 1,308, 세라믹 액락, 3.3 mol KCl, 가압 저장통 K1500YA 별매. Yokogawa GS: "Refillable, large KCl reservoir", 70 °C 이상은 증점 전해질 권장. 고가(참고용).

### 3.11 Hamilton ChemoTrode / IonoTrode
- ChemoTrode: 보충형 액체 전해질 + Everef-F 기준 카트리지, 통합 서비스 포트로 보충 및 최대 6 bar 가압. 나사 미확인.
- IonoTrode: 사이드암 보충, 0–0.5 bar(사이드암 가압 시 상향), S7 커넥터.
- Liq-Glass PG는 PG13.5지만 점성 겔(보충 불필요) → 제외.

### 3.12 Hanna HI1135B
- 사이드암, "continuous monitoring with remote filling", 이중 세라믹 30–40 µL/h, 3.5M KCl(무은, 막힘 침전 방지), 0–100 °C, BNC, US$359.99.
- **외부 저장통 + 사이드암 + 이중 액락 + 무은 전해질** 조합이 우리 요구와 가장 비슷한 "구조" 예시. 다만 유리 실험실형이고 비쌈.

---

## 4) 외부 KCl 저장통 / 액세서리

| 품목 | 내용 (페이지 확인) | 가격 | 비고 |
|---|---|---|---|
| Endress+Hauser **CPY7B** KCl 저장통 | 약 200 ml 폴리카보네이트 압력 용기, 11 bar abs(30 °C), EPDM O-ring, **PTFE 호스 ID 4.0 / OD 6.0 mm**, CPS41(E)/42(E)/47E용. 구형 CPY7(약 150 ml, 8 bar)은 단종 | "Price on request" | 저전도·점성·침착성 매질에 권장한다고 명시 |
| Yokogawa **K1500YA** 가압 저장통 | SC21용 가압 KCl 저장통 | 미확인 | 별매 |
| JUMO KCl 연결 스피곳 + 202820 침지 피팅 내압 저장통 | Pg13.5 체결, 6 mm 호스, 압축공기 연결, 0–95 °C, 1 bar(90 °C까지) | 미확인 | 기계 구조 참고 |
| 삼산코리아 "KCl 대기 가압형 Holder" | SPH-100G 사양에 사용 홀더로 표기 | 미확인 | 국내 업체, 수두(대기압) 방식 |
| 보충용 KCl 용액 | TOA-DKK RE-4 KCl 3.3 mol 500 ml 약 24,200원(국내, 검색 요약), Sensorex S020 3.5M KCl 등 | 2–3만 원/500 ml | 3M KCl은 시약으로 자체 조제도 가능(무은 전해질은 이중 액락에만) |

**DIY 저가 대안(설계 제안, 제품 아님):** 50–250 ml PP/PE 병을 전극 보충구보다 10 cm 이상 높게 설치 → ID 4 mm PTFE 또는 실리콘 튜브 → 전극 측면 니플(또는 3D 프린팅 캡에 니플 삽입). 수두압으로 KCl이 액락을 통해 천천히 유출되어 배액 유입·막힘을 줄임. 상용품 중 가격이 공개된 저가 저장통은 찾지 못했다.

---

## 5) 구매 시 확인할 질문 (업체 문의용 체크리스트)

1. **보충 포트**: 위치(상부 마개 / 측면), 형상(니플 외경, 나사), 호스 연결 가능 여부, 외부 저장통(수두/가압) 사용을 보증하는지, 최대 허용 가압(bar).
2. **전해질**: 3M KCl(또는 3.3M) 액체인지, AgCl 포화 여부, 무은(double junction 외측) 전해질 사용 가능 여부, 증점/겔 혼합 여부.
3. **액락**: 종류(세라믹 핀 / PTFE ring / sleeve / open), 개수(single/double), 유출량(µL/h), 오염 매질(비료염·유기물·조류·미세입자) 사용 실적.
4. **건조 내성**: 탱크가 마른 뒤 재보충·재수화로 회복되는지, 유리막 건조 후 성능 보증 조건.
5. **기계 사양**: PG13.5 여부, 몸체 길이 120 / 225 mm 가능 여부, Ø12 mm, 몸체 재질(유리/PPS/에폭시), O-ring 재질.
6. **커넥터**: S8 / VP / K8 / BNC / 직결 케이블 선택 가능 여부, 케이블 길이·차폐.
7. **온도센서**: PT100 / PT1000 / NTC10K 선택, 배선(2선/3선), 커넥터 핀 배정.
8. **용액 접지(SG, potential matching pin)** 내장 가능 여부.
9. **온도/압력 범위**: 0–45 °C 상시, 최대 압력.
10. **사양 성능**: 기울기(%), 영점(mV), 응답시간, 내부 저항, 보관 수명.
11. **가격/물량**: 샘플 1–5개 단가, 100개 단가, MOQ, OEM 로고/커스텀 사양 가능 여부.
12. **납기/배송**: 샘플·양산 리드타임, 한국 배송비/통관(HS 코드), 국내 대리점 유무.
13. **보증/교체 정책**, 데이터시트·도면(STEP) 제공 여부(3D 프린팅 하우징 설계용).

---

## 6) 출처 링크 (모두 2026-12-19 열람 또는 검색 결과 기준)

- BOQU PH5805: https://www.boquinstrument.com/p-boqu-ph-level-sensor-ph-level-sensor-manufacturing.html
- BOQU PH5805 (다른 페이지): https://www.boquinstrument.com/p-sensor-ph-ph-orp-sensor-wholesale-boqu.html
- BOQU PH5806: https://www.boquinstrument.com/p-best-price-industrial-ph-electrode-company.html
- BOQU Made-in-China (refillable BNC US$16–20, 검색 요약): https://shboqu.en.made-in-china.com/product/UOlGqCZoQjcI/China-Wholesale-Good-Quality-Low-Cost-pH-Combination-Probe-pH-Sensor.html
- REX(Shanghai) Alibaba 전극 목록 (E-201-L refillable, 검색 요약; 직접 열람 실패): https://shrex.en.alibaba.com/productgrouplist-826468909/pH_Electrodes.html
- E-201 refillable US$9.90 (검색 요약): https://www.aquaenergyexpo.com/product/5498/PH_Measurement/Sensor_PH_Electrode
- 천세 GS-5: https://www.smartinst.co.kr/shop/item.php?it_id=1648554380&ca_id=208042&page=1
- 천세 GST-5: https://smartinst.co.kr/shop/item.php?it_id=1648556477&ca_id=208042
- 삼산 SPH-100G (랩마당): https://labmadang.co.kr/product/ph%EC%A0%84%EA%B7%B9sph-100g/1698/
- 삼산코리아 pH 센서 시리즈 (코머신): https://www.komachine.com/ko/companies/samsankorea/products/61122-ph-sensor-sensors-sph-100g
- Daxin DX-100: https://dgdaxi.en.made-in-china.com/product/BmbUfAVvvEku/China-Daxin-Factory-Supplier-Pg13-5-pH-Electrode-Glass-Meter-Electrode-pH-Sensor.html
- GAOTek PHM-201: https://gaotek.com/?p=327545
- Mettler Toledo InPro 2000 개요: https://mt.com/int/en/home/products/Process-Analytics/pH-probe/InPro2000-InPro2000i.html
- InPro2000/250/PT100/9823: https://www.mt.com/us/en/home/products/Process-Analytics/pH-probe/in-line-pH-probe/inpro-2000-250-pt100-9823.html
- E+H CPS41: https://www.it.endress.com/en/field-instruments-overview/liquid-analysis-product-overview/pH-analog-sensor-cps41
- E+H CPS41E 가격 (Instrumart): https://www.instrumart.com/products/49370/eh-memosens-cps41e-digital-ph-sensor
- E+H CPS41E 가격 (RS UK): https://uk.rs-online.com/web/p/ph-probes/2871683
- E+H CPY7B: https://www.au.endress.com/en/field-instruments-overview/CPY7B
- JUMO KCl 연결 소개: https://www.labmate-online.com/news/laboratory-products/3/jumo/new-ph-and-redox-electrodes-with-a-new-kcl-connection/392
- JUMO tecLine 매뉴얼 (KCl 연결, 6 mm 호스): https://www.manualslib.fr/manual/123385/Jumo-Tecline-Ph.html?page=12
- JUMO 202820 침지 피팅 매뉴얼: https://www.jumo.net/attachments/JUMO/attachmentdownload?id=2932
- Heyl Neomeris 숍 (JUMO 가격): https://www.heylneomeris.shop/en/Electrodes-and-sensors/Typical-application-selection-guide-for-pH-ORP/Water-and-process-measurement-technology/Glass-electrodes/
- Yokogawa SC21 (Yodify): https://automation.yodify.com/Product/s/nrGDE/SC21-Electrode-for-pH-Redox-Flow?c=KJEA
- Yokogawa 산업용 전극 GS: https://web-material3.yokogawa.com/GS12B06J01-E-E.pdf
- Hamilton 보충형 센서: https://www.hamiltoncompany.com/de/process-analytics/sensors/ph-and-orp-probes/refillable-ph-sensors
- Hamilton ChemoTrode: https://www.hamiltoncompany.com/sensors/ph-sensors/chemotrode
- Hamilton IonoTrode: https://www.hamiltoncompany.com/sensors/ph-sensors/ionotrode
- Hamilton Liq-Glass PG: https://www.hamiltoncompany.com/sensors/ph-sensors/liq-glass-pg
- Hamilton 기준전극 설계 (가압 flowing junction 설명): https://www.hamiltoncompany.com/knowledge-base/article/ph-and-orp-sensor-reference-design
- Hanna HI1135B: https://hannainst.com/hi1135b-refillable-combination-ph-electrode-with-side-arm-construction.html
- Hanna HI1110T (Omni Controls): https://www.omnicontrols.com/product/glass-ph-electrode-double-junction-pg13-5-thread/
- Sentek OI10/SG/S8: https://www.directindustry.com/prod/sentek-ltd/product-105283-2289590.html
- SI Analytics ProcessLine (Avantor): https://www.avantorsciences.com/uk/en/product/EU2669140/ph-combination-electrodes-processline
- Sensorex S650CD (Govets): https://govets.com/sensorex-226-cxg-16z012.html
- Atlas Scientific Industrial pH (RobotShop): https://www.robotshop.com/products/atlas-scientific-industrial-ph-probe-w-temp
- TOA-DKK KCl 3.3 mol RE-4: https://willsci.com/product/toadkk-%ED%86%A0%EC%95%84dkk-143f234-toa-ph%EC%A0%84%EA%B7%B9-%EB%82%B4%EB%B6%80%EC%95%A1-toa-ph%EC%A0%84%EA%B7%B9-%EB%B3%B4%EC%B6%A9%EC%95%A1-toa-ph%EC%A0%84%EA%B7%B9-%EB%B3%B4%EA%B4%80%EC%95%A1-kcl%EC%9A%A9%EC%95%A1-kcl3/614/

### 미확인/한계
- mt.com, hamiltoncompany.com, rs-online, directindustry, Yodify, Alibaba 상세 페이지는 자동 열람이 차단(403/406)되거나 내용이 비어 있어, 해당 항목은 검색 결과 요약에 의존했다(표에 "?" 또는 "미확인"으로 표시).
- 디바이스마트·엘레파츠·네이버 스마트스토어에서 PG13.5 보충형 산업 전극은 이번 조사에서 확인하지 못했다(실험실형 BNC 전극은 흔함).
- 중국어 검색(补液式 PG13.5)으로도 구체 모델은 찾지 못했다. 1688/타오바오 직접 검색은 하지 않았다.
