/**
 * SHIDP Raw Serial Passthrough for Arduino UNO Q MCU
 * 
 * This bypasses RouterBridge entirely!
 * 
 * Data flow:
 *   Linux writes raw bytes to /dev/ttyHS1
 *   → MCU receives on internal bridge UART (Serial1)
 *   → MCU forwards to Pin 1 TX (Serial)
 *   → RP2040 receives and outputs USB HID
 * 
 * IMPORTANT: Stop arduino-router before using:
 *   sudo systemctl stop arduino-router
 */

#define SHIDP_BAUD 115200

void setup() {
    // LED for visual feedback
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);
    
    // Serial = Pin 0/1 hardware UART (external, to RP2040)
    Serial.begin(SHIDP_BAUD);
    
    // Serial1 = Internal bridge UART (to Linux /dev/ttyHS1)
    // This is what arduino-router normally uses
    Serial1.begin(SHIDP_BAUD);
    
    // Startup blink (3 times = ready)
    for (int i = 0; i < 3; i++) {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(100);
        digitalWrite(LED_BUILTIN, LOW);
        delay(100);
    }
}

void loop() {
    // Simple passthrough: read from Linux (Serial1) → write to RP2040 (Serial)
    static unsigned long last_data_time = 0;
    static int byte_count = 0;
    
    while (Serial1.available()) {
        uint8_t byte = Serial1.read();
        Serial.write(byte);
        byte_count++;
        last_data_time = millis();
        
        // Quick LED blink on data
        digitalWrite(LED_BUILTIN, HIGH);
    }
    
    // Turn off LED if no data for 10ms
    if (millis() - last_data_time > 10) {
        digitalWrite(LED_BUILTIN, LOW);
    }
    
    // Diagnostic: Blink pattern every 8 bytes received (one frame)
    if (byte_count >= 8) {
        // Blink 2 times quickly to indicate frame received
        for (int i = 0; i < 2; i++) {
            digitalWrite(LED_BUILTIN, HIGH);
            delay(50);
            digitalWrite(LED_BUILTIN, LOW);
            delay(50);
        }
        byte_count = 0;
    }
    
    delay(1);
}
