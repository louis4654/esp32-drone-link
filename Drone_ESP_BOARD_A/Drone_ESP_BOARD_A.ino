#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// ===== 설정 상수 =====
const char* BOARD_NAME = "Board_A";
const uint8_t WIFI_CHANNEL = 6;                 // 1, 6, 11 등 주변 간섭이 적은 채널로 통일
const unsigned long SEND_INTERVAL_MS = 10;      // 50ms=20Hz, 20ms=50Hz, 10ms=100Hz
const unsigned long REPORT_INTERVAL_MS = 1000;  // 시리얼 요약 출력 주기

// 상대 보드(Board_B) MAC 주소
uint8_t PEER_MAC[6] = {0xB4, 0xA6, 0x4A, 0x73, 0x54, 0xF4};

// ===== 패킷 구조체 =====
typedef struct __attribute__((packed)) {
  uint32_t counter;
  int32_t value;
} Packet;

// ===== 상태 및 통계 변수 =====
unsigned long lastSendMs = 0;
unsigned long lastReportMs = 0;

uint32_t txCounter = 0;
uint32_t txAttempts = 0;
uint32_t txSuccess = 0;
uint32_t txFail = 0;

uint32_t rxCount = 0;
uint32_t rxMissing = 0;
bool hasLastRxCounter = false;
uint32_t lastRxCounter = 0;

// 송신 완료(ACK) 콜백 - Arduino ESP32 v3.x 시그니처 기준
void onDataSent(const wifi_tx_info_t* info, esp_now_send_status_t status) {
  (void)info;
  if (status == ESP_NOW_SEND_SUCCESS) {
    txSuccess++;
  } else {
    txFail++;
  }
}

// 수신 콜백 - Arduino ESP32 v3.x 시그니처 기준
void onDataRecv(const esp_now_recv_info_t* recv_info, const uint8_t* data, int len) {
  if (len != sizeof(Packet)) return;

  Packet pkt;
  memcpy(&pkt, data, sizeof(Packet));

  rxCount++;
  if (hasLastRxCounter && pkt.counter > lastRxCounter + 1) {
    rxMissing += (pkt.counter - lastRxCounter - 1);
  }
  lastRxCounter = pkt.counter;
  hasLastRxCounter = true;

  (void)recv_info;
}

void printMac(const uint8_t* mac) {
  Serial.printf("%02x:%02x:%02x:%02x:%02x:%02x",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  esp_err_t chErr = esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
  if (chErr != ESP_OK) {
    Serial.printf("[%s] 채널 설정 실패: %d\n", BOARD_NAME, chErr);
  }

  if (esp_now_init() != ESP_OK) {
    Serial.printf("[%s] ESP-NOW 초기화 실패\n", BOARD_NAME);
    return;
  }

  esp_now_register_send_cb(onDataSent);
  esp_now_register_recv_cb(onDataRecv);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, PEER_MAC, 6);
  peerInfo.channel = WIFI_CHANNEL;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.printf("[%s] 피어 등록 실패\n", BOARD_NAME);
    return;
  }

  uint8_t myMac[6];
  WiFi.macAddress(myMac);
  Serial.printf("[%s] 시작 | 내 MAC: ", BOARD_NAME);
  printMac(myMac);
  Serial.printf(" | 채널: %u | 주기: %lu ms\n", WIFI_CHANNEL, SEND_INTERVAL_MS);
}

void loop() {
  unsigned long now = millis();

  if (now - lastSendMs >= SEND_INTERVAL_MS) {
    lastSendMs = now;

    txCounter++;
    Packet pkt;
    pkt.counter = txCounter;
    pkt.value = (int32_t)(txCounter * 10);

    txAttempts++;
    esp_err_t res = esp_now_send(PEER_MAC, (uint8_t*)&pkt, sizeof(pkt));
    if (res != ESP_OK) {
      txFail++;
    }
  }

  if (now - lastReportMs >= REPORT_INTERVAL_MS) {
    lastReportMs = now;
    Serial.printf("[%s] TX 시도:%lu ACK성공:%lu 실패:%lu | RX 수신:%lu 누락:%lu (lastCounter:%lu)\n",
                  BOARD_NAME, txAttempts, txSuccess, txFail, rxCount, rxMissing, lastRxCounter);
  }
}