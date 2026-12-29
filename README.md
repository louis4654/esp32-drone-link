# esp32-drone-link

- Protocol: ESP-NOW (2.4GHz, Channel 6)
- Interval: 10ms (100Hz) bidirectional test
- Status: 근거리 실패/누락 없이 동작 확인, 보조배터리 거리 테스트 예정

## 2026-12-29 Field Test Log
- Setup: 보조배터리로 보드 A 연결, 노트북에 보드 B 연결
- Result 1: 책상에 보드 B와 노트북 두고 보드 A 들고 문하나 지나서 40걸음 정도 이동후 신호끊김 발생
- Result 2: 장애물없이 보드 A 책상위에 두고 보드 B와 노트북 들고 뒷걸음으로 이동 28걸음 정도 이동후 신호 끊김 발생
- Suspected causes: 두번째가 더 잘나와야하는게 정상인데 일단 보드 안테나 방향각 변화로 인해 신호가 끊길수 있다고 함