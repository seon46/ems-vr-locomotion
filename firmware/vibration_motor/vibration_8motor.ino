/*
 * 振動モーター制御（8モーター版 / MOSFET方式）
 * Board: Adafruit HUZZAH32 (ESP32 Feather)
 * Driver: IRLZ44N N-ch MOSFET × 8
 * Motor: ERM coin motor × 8 (2V-5V)
 *
 * 配線（各モーター共通）:
 *   ESP32 GPIO → 1kΩ抵抗(省略可) → MOSFET Gate
 *   USB 5V → モーター(+) → モーター(-) → MOSFET Drain
 *   MOSFET Source → GND
 *   1N4148ダイオード: モーター(-)→モーター(+) 方向に並列接続（フライバック保護）
 *
 * モーター配置（片足4個 × 左右）:
 *   HI = 踵内側 (Heel Inner)
 *   HO = 踵外側 (Heel Outer)
 *   BB = 母趾球 (Big-toe Ball)
 *   LB = 小趾球 (Little-toe Ball)
 *
 * ピン割り当て:
 *   GPIO32      → 右踵内側 (RHI)
 *   GPIO33      → 右踵外側 (RHO)
 *   GPIO15      → 右母趾球 (RBB)
 *   GPIO14      → 右小趾球 (RLB)
 *   GPIO25 (A1) → 左踵内側 (LHI)
 *   GPIO26 (A0) → 左踵外側 (LHO)
 *   GPIO21      → 左母趾球 (LBB)
 *   GPIO4  (A5) → 左小趾球 (LLB)
 *
 * UDPコマンド:
 *   "VIB,rhi,rho,rbb,rlb,lhi,lho,lbb,llb" → 各モーター強度 (0-255)
 *   "T,値"                                  → 全モーター同一強度でテスト
 *   "T1,値" ~ "T8,値"                       → 個別モーターテスト
 *   "STOP"                                  → 全モーター停止
 *   "STATUS"                                → 現在のPWM値を返信
 */

#include <WiFi.h>
#include <WiFiUdp.h>

// ===== WiFi設定 =====
const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";
const int   udpPort  = 8266;

// ===== 固定IP設定 =====
IPAddress localIP(192, 168, 11, 2);
IPAddress gateway(192, 168, 11, 1);
IPAddress subnet(255, 255, 255, 0);

WiFiUDP udp;

// ===== モーターピン設定 =====
#define M_RHI  32   // 右踵内側 (Right Heel Inner)
#define M_RHO  33   // 右踵外側 (Right Heel Outer)
#define M_RBB  15   // 右母趾球 (Right Big-toe Ball)
#define M_RLB  14   // 右小趾球 (Right Little-toe Ball)
#define M_LHI  25   // 左踵内側 (Left Heel Inner)
#define M_LHO  26   // 左踵外側 (Left Heel Outer)
#define M_LBB  21   // 左母趾球 (Left Big-toe Ball)
#define M_LLB   4   // 左小趾球 (Left Little-toe Ball)

const int motorPins[] = {M_RHI, M_RHO, M_RBB, M_RLB, M_LHI, M_LHO, M_LBB, M_LLB};
const char* motorNames[] = {"RHI", "RHO", "RBB", "RLB", "LHI", "LHO", "LBB", "LLB"};
const int NUM_MOTORS = 8;

// ===== PWM設定 =====
#define PWM_FREQ  1000  // 1kHz
#define PWM_RES   8     // 8bit (0-255)

// 現在のPWM値を保持
int currentPWM[8] = {0, 0, 0, 0, 0, 0, 0, 0};

void setup() {
    Serial.begin(115200);
    Serial.println("=== Vibration Motor Controller (8ch MOSFET) ===");

    // PWM設定（全8チャンネル）
    for (int i = 0; i < NUM_MOTORS; i++) {
        ledcAttach(motorPins[i], PWM_FREQ, PWM_RES);
        ledcWrite(motorPins[i], 0);
    }

    // WiFi接続（固定IP）
    WiFi.config(localIP, gateway, subnet);
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    Serial.println("Connected! IP: " + WiFi.localIP().toString());

    udp.begin(udpPort);
    Serial.printf("Listening on UDP port %d\n", udpPort);

    // === 起動テスト: 8モーター順番に振動 ===
    Serial.println("Startup test...");
    for (int i = 0; i < NUM_MOTORS; i++) {
        Serial.printf("  Testing %s (GPIO%d)\n", motorNames[i], motorPins[i]);
        ledcWrite(motorPins[i], 200);
        delay(250);
        ledcWrite(motorPins[i], 0);
        delay(100);
    }
    Serial.println("Ready!");
}

void setMotor(int index, int value) {
    if (index < 0 || index >= NUM_MOTORS) return;
    value = constrain(value, 0, 255);
    currentPWM[index] = value;
    ledcWrite(motorPins[index], value);
}

void stopAll() {
    for (int i = 0; i < NUM_MOTORS; i++) {
        setMotor(i, 0);
    }
}

void loop() {
    // WiFi再接続チェック
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected! Reconnecting...");
        stopAll();
        WiFi.reconnect();
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        Serial.println("\nReconnected!");
    }

    int packetSize = udp.parsePacket();
    if (packetSize) {
        char buf[128];
        int len = udp.read(buf, sizeof(buf) - 1);
        buf[len] = '\0';

        // "VIB,rhi,rho,rbb,rlb,lhi,lho,lbb,llb" をパース
        if (strncmp(buf, "VIB,", 4) == 0) {
            int vals[8];
            if (sscanf(buf + 4, "%d,%d,%d,%d,%d,%d,%d,%d",
                       &vals[0], &vals[1], &vals[2], &vals[3],
                       &vals[4], &vals[5], &vals[6], &vals[7]) == 8) {
                for (int i = 0; i < NUM_MOTORS; i++) {
                    setMotor(i, vals[i]);
                }
                Serial.printf("VIB: RHI=%d RHO=%d RBB=%d RLB=%d LHI=%d LHO=%d LBB=%d LLB=%d\n",
                              vals[0], vals[1], vals[2], vals[3],
                              vals[4], vals[5], vals[6], vals[7]);
            }
        }

        // テスト用: "T,値" で全モーター同一強度
        if (buf[0] == 'T' && buf[1] == ',') {
            int val = constrain(atoi(buf + 2), 0, 255);
            for (int i = 0; i < NUM_MOTORS; i++) {
                setMotor(i, val);
            }
            Serial.printf("TEST ALL: PWM=%d\n", val);
        }

        // 個別テスト: "T1,値" ~ "T8,値"
        if (buf[0] == 'T' && buf[1] >= '1' && buf[1] <= '8' && buf[2] == ',') {
            int ch = buf[1] - '1';  // 0-7
            int val = constrain(atoi(buf + 3), 0, 255);
            setMotor(ch, val);
            Serial.printf("TEST %s (CH%d): PWM=%d\n", motorNames[ch], ch + 1, val);
        }

        // "STOP" で全停止
        if (strcmp(buf, "STOP") == 0) {
            stopAll();
            Serial.println("STOPPED ALL");
        }

        // "STATUS" で現在値を返す
        if (strcmp(buf, "STATUS") == 0) {
            char reply[128];
            snprintf(reply, sizeof(reply),
                     "PWM: RHI=%d RHO=%d RBB=%d RLB=%d LHI=%d LHO=%d LBB=%d LLB=%d",
                     currentPWM[0], currentPWM[1], currentPWM[2], currentPWM[3],
                     currentPWM[4], currentPWM[5], currentPWM[6], currentPWM[7]);
            udp.beginPacket(udp.remoteIP(), udp.remotePort());
            udp.print(reply);
            udp.endPacket();
            Serial.println(reply);
        }
    }
}
