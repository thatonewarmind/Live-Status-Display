#include <Arduino.h>
#include <LiquidCrystal.h>

// Pins: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

enum ParseState { WAIT_START, READ_TYPE, READ_LEN, READ_PAYLOAD, READ_CHECKSUM };

ParseState state = WAIT_START;
uint8_t pkt_type = 0;
uint8_t pkt_len = 0;
uint8_t payload[16];
uint8_t payload_idx = 0;
uint8_t calc_xor = 0;

void updateDisplay(uint8_t cpu, uint8_t ram) {
    char line1[17];
    char line2[17];
    snprintf(line1, sizeof(line1), "CPU: %3u%%", cpu);
    snprintf(line2, sizeof(line2), "RAM: %3u%%", ram);

    lcd.setCursor(0, 0);
    lcd.print(line1);
    lcd.setCursor(0, 1);
    lcd.print(line2);
}

void processByte(uint8_t b) {
    switch (state) {
        case WAIT_START:
            if (b == 0xAA) state = READ_TYPE;
            break;

        case READ_TYPE:
            pkt_type = b;
            calc_xor = b;
            state = READ_LEN;
            break;

        case READ_LEN:
            pkt_len = b;
            calc_xor ^= b;
            payload_idx = 0;
            if (pkt_len > sizeof(payload)) {
                state = WAIT_START; // Reject oversized packet
            } else if (pkt_len == 0) {
                state = READ_CHECKSUM;
            } else {
                state = READ_PAYLOAD;
            }
            break;

        case READ_PAYLOAD:
            payload[payload_idx++] = b;
            calc_xor ^= b;
            if (payload_idx == pkt_len) state = READ_CHECKSUM;
            break;

        case READ_CHECKSUM:
            if (b == calc_xor && pkt_type == 0x01 && pkt_len == 2) {
                updateDisplay(payload[0], payload[1]);
            }
            state = WAIT_START;
            break;
    }
}

void setup() {
    Serial.begin(115200);
    lcd.begin(16, 2);
    lcd.print("Waiting for PC..");
}

void loop() {
    while (Serial.available() > 0) {
        processByte(Serial.read());
    }
}
