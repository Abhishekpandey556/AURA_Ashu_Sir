




// #include <Arduino.h>
// #include <bluefruit.h>
// #include <PDM.h>

// #include <Adafruit_LittleFS.h>
// #include <InternalFileSystem.h>
// using namespace Adafruit_LittleFS_Namespace;

// #include <Crypto.h>
// #include <SHA256.h>
// #include <AES.h>
// #include <uECC.h>


// // ================================================================
// // CUSTOM BLE SERVICE (audio + text) — same UUIDs as original
// // ================================================================

// #define SERVICE_UUID   "12345678-1234-1234-1234-123456789abc"
// #define AUDIO_UUID     "12345678-1234-1234-1234-123456789abd"
// #define TEXT_UUID      "12345678-1234-1234-1234-123456789abe"

// BLEService        customService(SERVICE_UUID);
// BLECharacteristic pAudioCharacteristic(AUDIO_UUID);
// BLECharacteristic pTextCharacteristic(TEXT_UUID);

// volatile bool deviceConnected = false;
// volatile uint16_t activeConnHandle = BLE_CONN_HANDLE_INVALID;
// volatile unsigned long connectTimestamp = 0;
// volatile bool mtuDebugPrinted = false;


// // ================================================================
// // AUDIO
// // ================================================================

// #define AUDIO_CHUNK_PAYLOAD 90


// // ================================================================
// // BATTERY SERVICE (Adafruit's built-in Battery Service helper)
// // ================================================================

// BLEBas blebas;

// // XIAO nRF52840 (Sense) onboard battery-read pin + enable pin.
// // VBAT_ENABLE must be pulled LOW to close the resistor-divider
// // read circuit before analogRead(PIN_VBAT).
// #ifndef PIN_VBAT
// #define PIN_VBAT P0_31
// #endif
// #ifndef VBAT_ENABLE
// #define VBAT_ENABLE P0_14  // some cores name this P0_14 / VBAT_ENABLE
// #endif

// unsigned long lastBatteryCheck = 0;
// const unsigned long BATTERY_INTERVAL = 10000;


// // ================================================================
// // BATTERY FILTER
// // ================================================================

// #define FILTER_SAMPLES 30
// uint16_t adcSamplesHistory[FILTER_SAMPLES] = {0};
// int historyIndex = 0;
// bool historyFull = false;


// // ================================================================
// // GOOGLE FAST PAIR
// // ================================================================

// #define FASTPAIR_SERVICE_UUID_16   0xFE2C

// #define MODEL_ID_CHAR_UUID \
//         "FE2C1233-8366-4814-8EB0-01DE32100BEA"

// #define KEYBASED_PAIRING_CHAR_UUID \
//         "FE2C1234-8366-4814-8EB0-01DE32100BEA"

// #define PASSKEY_CHAR_UUID \
//         "FE2C1235-8366-4814-8EB0-01DE32100BEA"

// #define ACCOUNTKEY_CHAR_UUID \
//         "FE2C1236-8366-4814-8EB0-01DE32100BEA"

// const uint8_t MODEL_ID[3] = { 0x23, 0xD0, 0xBB };

// BLEService        fastPairService(FASTPAIR_SERVICE_UUID_16);
// BLECharacteristic pModelIdChar(MODEL_ID_CHAR_UUID);
// BLECharacteristic pKeyBasedPairingChar(KEYBASED_PAIRING_CHAR_UUID);
// BLECharacteristic pPasskeyChar(PASSKEY_CHAR_UUID);
// BLECharacteristic pAccountKeyChar(ACCOUNTKEY_CHAR_UUID);

// #define ANTISPOOF_PRIVKEY_LEN 32
// uint8_t antiSpoofingPrivateKey[ANTISPOOF_PRIVKEY_LEN];
// bool fastPairKeyLoaded = false;


// // ================================================================
// // PDM MICROPHONE (onboard MP34DT05, INMP441 ki jagah)
// // ================================================================

// #define SAMPLE_RATE   16000
// #define CHUNK_SIZE    512     // bytes (256 x int16 samples)

// struct AudioChunk
// {
//     uint8_t data[CHUNK_SIZE];
//     size_t len;
//     uint32_t captureUs;   
// };

// QueueHandle_t audioQueue = NULL;
// TaskHandle_t  bleSendTaskHandle = NULL;

// static int16_t pdmRawBuffer[CHUNK_SIZE / 2];
// volatile bool pdmRunning = false;


// // ================================================================
// // POWER MANAGEMENT
// // ================================================================

// volatile bool lowPowerMode = false;
// volatile bool powerTransitionPending = false;
// volatile bool wakeRequested = false;




// // ================================================================
// // TOUCH CONTROL
// // ================================================================

// #define TOUCH_PIN D1        // TTP223 OUT -> XIAO D1 se connect karein
// #define TOUCH_ACTIVE HIGH

// volatile bool touchWakeArmed = true;
// volatile bool touchControlEnabled = false;   
// unsigned long lastTouchEvent = 0;
// const unsigned long TOUCH_DEBOUNCE_MS = 300;

// // ---- DOUBLE TAP DETECTION (naya) ----
// #define DOUBLE_TAP_WINDOW_MS    600   // dono taps ke beech max gap
// #define TAP_DEBOUNCE_MS         80    // ek hi tap ke glitch ignore
// #define DOUBLE_TAP_COOLDOWN_MS  800   // toggle ke baad itni der naye taps ignore

// volatile uint8_t       tapCount = 0;
// volatile unsigned long firstTapMs = 0;
// volatile unsigned long lastTapMs = 0;
// volatile unsigned long lastDoubleTapMs = 0;
// volatile bool          doubleTapDetected = false;


// // ================================================================
// // LED
// // ================================================================

// // XIAO nRF52840 Sense ka onboard LED (LED_BUILTIN) active-LOW hota hai.
// #define LED_PIN D2
// #define LED_ACTIVE_LOW false


// int ledBrightness = -10;
// int ledFadeAmount = 5;
// unsigned long lastLedUpdate = 0;
// const unsigned long LED_FADE_INTERVAL = 100;

// void writeLed(int brightness)
// {
//     int duty = LED_ACTIVE_LOW ? (255 - brightness) : brightness;
//     analogWrite(LED_PIN, duty);
// }


// // ================================================================
// // CHARGING STATUS LED (D3)
// // ================================================================
// #define CHG_LED_PIN   D3
// #define CHG_STAT_PIN  NRF_GPIO_PIN_MAP(0, 17)   // BQ25101 STAT: LOW = Charging, HIGH = Full/Idle
// #define CHG_CTRL_PIN  NRF_GPIO_PIN_MAP(0, 13)   // BQ25101 CHG_CTRL: HIGH = Fast Charge, LOW = Std Charge

// int chgLedBrightness = 0;
// int chgLedFadeAmount = 5;
// unsigned long lastChgLedUpdate = 0;

// void writeChgLed(int brightness)
// {
//     analogWrite(CHG_LED_PIN, brightness);
// }

// bool isVbusPresent()
// {

//     return (NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk) != 0;
// }


// // ================================================================
// // FAST PAIR KEY STORAGE (InternalFS ki jagah ESP32 ke Preferences ki)
// // ================================================================

// void provision_fastpair_key(const uint8_t* key, size_t len)
// {
//     InternalFS.begin();

//     File file(InternalFS);
//     file.open("/fp_priv.bin", FILE_O_WRITE);
//     file.write(key, len);
//     file.close();

//     Serial.println("Fast Pair private key stored in InternalFS.");
// }

// bool load_fastpair_key()
// {
//     InternalFS.begin();

//     File file(InternalFS);
//     if (!file.open("/fp_priv.bin", FILE_O_READ))
//     {
//         Serial.println("WARNING: Fast Pair key not provisioned yet.");
//         return false;
//     }

//     int32_t n = file.read(antiSpoofingPrivateKey, ANTISPOOF_PRIVKEY_LEN);
//     file.close();

//     if (n != ANTISPOOF_PRIVKEY_LEN)
//     {
//         Serial.println("WARNING: Fast Pair key length mismatch.");
//         return false;
//     }

//     return true;
// }


// // ================================================================
// // CRYPTO - ECDH (micro-ecc, secp256r1) — mbedtls ecdh ki jagah
// // ================================================================

// static int uecc_rng(uint8_t* dest, unsigned size)
// {
//     for (unsigned i = 0; i < size; i++)
//     {
//         dest[i] = (uint8_t)random(0, 256);
//     }
//     return 1;
// }

// bool derive_shared_secret(
//     const uint8_t* peerPublicKey65,  // 0x04 || X(32) || Y(32) format
//     size_t peerPubLen,
//     uint8_t* sharedSecretOut,        // 32 bytes out
//     size_t* outLen
// )
// {
//     if (peerPubLen != 65 || peerPublicKey65[0] != 0x04)
//     {
//         Serial.println("ECDH: unexpected public key format");
//         return false;
//     }

//     // micro-ecc wants raw X||Y (64 bytes), no 0x04 prefix.
//     const uint8_t* rawXY = peerPublicKey65 + 1;

//     const struct uECC_Curve_t* curve = uECC_secp256r1();

//     int ok = uECC_shared_secret(
//         rawXY,
//         antiSpoofingPrivateKey,
//         sharedSecretOut,
//         curve
//     );

//     if (!ok)
//     {
//         Serial.println("ECDH: shared secret computation failed");
//         return false;
//     }

//     *outLen = 32;
//     return true;
// }


// // ================================================================
// // SHA256 (Crypto library)
// // ================================================================

// void sha256_hash(const uint8_t* data, size_t len, uint8_t out[32])
// {
//     SHA256 sha;
//     sha.reset();
//     sha.update(data, len);
//     sha.finalize(out, 32);
// }


// // ================================================================
// // AES ECB (Crypto library, AES128)
// // ================================================================

// void aes_ecb_decrypt(const uint8_t key[16], const uint8_t in[16], uint8_t out[16])
// {
//     AES128 aes;
//     aes.setKey(key, 16);
//     aes.decryptBlock(out, in);
// }

// void aes_ecb_encrypt(const uint8_t key[16], const uint8_t in[16], uint8_t out[16])
// {
//     AES128 aes;
//     aes.setKey(key, 16);
//     aes.encryptBlock(out, in);
// }


// // ================================================================
// // BATTERY
// // ================================================================

// volatile uint8_t lastBatteryPercent = 0;   
// static bool batteryFullLatched = false;    

// uint8_t getBatteryPercentage()
// {
//     digitalWrite(VBAT_ENABLE, LOW);   // divider circuit close karo
//     delayMicroseconds(200);

//     uint32_t currentSum = 0;
//     for (int i = 0; i < 15; i++)
//     {
//         currentSum += analogRead(PIN_VBAT);
//         delayMicroseconds(500);
//     }

//     uint16_t currentAverageSample = currentSum / 15;

//     adcSamplesHistory[historyIndex] = currentAverageSample;
//     historyIndex = (historyIndex + 1) % FILTER_SAMPLES;
//     if (historyIndex == 0) historyFull = true;

//     uint32_t totalHistorySum = 0;
//     int samplesCount = historyFull ? FILTER_SAMPLES : historyIndex;
//     if (samplesCount <= 0) samplesCount = 1;

//     for (int i = 0; i < samplesCount; i++)
//     {
//         totalHistorySum += adcSamplesHistory[i];
//     }

//     float rawValue = (float)totalHistorySum / samplesCount;


// const float ADC_REF_VOLTAGE = 3.6f;
// const float DIVIDER_RATIO   = 2.9608f;
// const float ADC_CALIBRATION = 1.022f;


//     float pinVoltage = ((rawValue * ADC_REF_VOLTAGE) / 4095.0f) * ADC_CALIBRATION;
//     float batteryVoltage = pinVoltage * DIVIDER_RATIO;

//     int percentage;

//     if (batteryVoltage >= 4.20f) percentage = 100;
//     else if (batteryVoltage >= 4.15f) percentage = 95 + (int)(((batteryVoltage - 4.15f) / 0.05f) * 5.0f);
//     else if (batteryVoltage >= 4.10f) percentage = 90 + (int)(((batteryVoltage - 4.10f) / 0.05f) * 5.0f);
//     else if (batteryVoltage >= 4.00f) percentage = 80 + (int)(((batteryVoltage - 4.00f) / 0.10f) * 10.0f);
//     else if (batteryVoltage >= 3.90f) percentage = 65 + (int)(((batteryVoltage - 3.90f) / 0.10f) * 15.0f);
//     else if (batteryVoltage >= 3.80f) percentage = 45 + (int)(((batteryVoltage - 3.80f) / 0.10f) * 20.0f);
//     else if (batteryVoltage >= 3.70f) percentage = 25 + (int)(((batteryVoltage - 3.70f) / 0.10f) * 20.0f);
//     else if (batteryVoltage >= 3.60f) percentage = 10 + (int)(((batteryVoltage - 3.60f) / 0.10f) * 15.0f);
//     else if (batteryVoltage >= 3.30f) percentage = (int)(((batteryVoltage - 3.30f) / 0.30f) * 10.0f);
//     else percentage = 0;

//     if (percentage > 100) percentage = 100;
//     if (percentage < 0) percentage = 0;

//     // Charger laga hone par ek baar 100% reach ho jaaye to usi charge
//     // session ke andar latch kar do — warna ADC/voltage noise ki wajah
//     // se 100% se 99%/98% par bounce karta rehta hai jabki charger
//     // abhi bhi laga hua hai. Charger nikalte hi latch reset ho jaata
//     // hai taaki agli baar sahi se fresh reading le.
//     bool vbusPresentNow = isVbusPresent();

//     if (!vbusPresentNow)
//     {
//         batteryFullLatched = false;
//     }
//     else if (percentage >= 100)
//     {
//         batteryFullLatched = true;
//     }

//     if (batteryFullLatched && vbusPresentNow)
//     {
//         percentage = 100;
//     }

//     digitalWrite(VBAT_ENABLE, HIGH);  // divider band karke leakage current bachao

//     Serial.printf(
//         "[BATTERY] Raw ADC: %.1f | Battery: %.2fV | %d%%\n",
//         rawValue, batteryVoltage, percentage
//     );

//     lastBatteryPercent = (uint8_t)percentage;

//     return (uint8_t)percentage;
// }


// // ================================================================
// // BLE CONNECT / DISCONNECT CALLBACKS
// // ================================================================

// void connect_callback(uint16_t conn_handle)
// {
//     deviceConnected = true;
//     activeConnHandle = conn_handle;
//     connectTimestamp = millis();
//     mtuDebugPrinted = false;
//     Serial.println("Client Connected");


//     BLEConnection* conn = Bluefruit.Connection(conn_handle);
//     if (conn != NULL)
//     {
//         conn->requestMtuExchange(247);
//         conn->requestDataLengthUpdate();
//         Serial.println("Requested MTU exchange (247) + data length update.");
//     }
// }

// void disconnect_callback(uint16_t conn_handle, uint8_t reason)
// {
//     deviceConnected = false;
//     activeConnHandle = BLE_CONN_HANDLE_INVALID;
//     Serial.println("Client Disconnected");

// }


// // ================================================================
// // TEXT / APK CALLBACK
// // ================================================================

// void text_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
// {
//     if (len == 0) return;


//     char buf[65];
//     size_t copyLen = (len < sizeof(buf) - 1) ? len : (sizeof(buf) - 1);
//     memcpy(buf, data, copyLen);
//     buf[copyLen] = '\0';

//     String value(buf);
//     value.trim();

//     Serial.print("BLE command received: [");
//     Serial.print(value);
//     Serial.println("]");

//     if (value.equalsIgnoreCase("SLEEP"))
//     {
//         Serial.println("SLEEP command received.");
//         if (!lowPowerMode)
//         {
//             lowPowerMode = true;
//             powerTransitionPending = true;
//             Serial.println("Entering low-power mode...");
//         }
//         return;
//     }

//     if (value.equalsIgnoreCase("WAKE"))
//     {
//         Serial.println("WAKE command received.");
//         if (lowPowerMode)
//         {
//             lowPowerMode = false;
//             wakeRequested = true;
//             Serial.println("Leaving low-power mode...");
//         }
//         return;
//     }

//     if (value.equalsIgnoreCase("TOUCH_ON"))
//     {
//         touchControlEnabled = true;
//         Serial.println("Touch control ENABLED.");
//         return;
//     }

//     if (value.equalsIgnoreCase("TOUCH_OFF"))
//     {
//         touchControlEnabled = false;
//         Serial.println("Touch control DISABLED.");
//         return;
//     }

//     Serial.print("Transcription Update: ");
//     Serial.println(value.c_str());
// }


// // ================================================================
// // FAST PAIR - KEY BASED PAIRING
// // ================================================================

// void keybased_pairing_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
// {
//     if (!fastPairKeyLoaded)
//     {
//         Serial.println("ERROR: Fast Pair key not loaded.");
//         return;
//     }

//     Serial.printf("KeyBasedPairing write received, %d bytes\n", len);

//     if (len < (16 + 65))
//     {
//         Serial.println("ERROR: Unexpected payload length.");
//         return;
//     }

//     const uint8_t* encryptedRequest = data;
//     const uint8_t* peerPublicKey = data + 16;
//     size_t peerPubLen = 65;

//     uint8_t sharedSecret[32];
//     size_t sharedLen = 0;

//     if (!derive_shared_secret(peerPublicKey, peerPubLen, sharedSecret, &sharedLen))
//     {
//         Serial.println("ERROR: ECDH failed.");
//         return;
//     }

//     uint8_t aesKey[32];
//     sha256_hash(sharedSecret, sharedLen, aesKey);

//     uint8_t decrypted[16];
//     aes_ecb_decrypt(aesKey, encryptedRequest, decrypted);

//     Serial.print("Decrypted request type byte: 0x");
//     Serial.println(decrypted[0], HEX);

//     uint8_t response[16] = {0};
//     response[0] = 0x01;

//     uint8_t encryptedResponse[16];
//     aes_ecb_encrypt(aesKey, response, encryptedResponse);

//     pKeyBasedPairingChar.notify(encryptedResponse, 16);

//     Serial.println("Key-based Pairing response sent.");
// }


// // ================================================================
// // FAST PAIR - PASSKEY
// // ================================================================

// void passkey_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
// {
//     Serial.printf("Passkey characteristic write, %d bytes\n", len);
// }


// // ================================================================
// // FAST PAIR - ACCOUNT KEY
// // ================================================================

// void accountkey_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
// {
//     if (len != 16)
//     {
//         Serial.println("ERROR: Unexpected Account Key length.");
//         return;
//     }

//     Serial.println("Account Key received, storing to InternalFS.");

//     InternalFS.begin();
//     File file(InternalFS);
//     file.open("/fp_account0.bin", FILE_O_WRITE);
//     file.write(data, 16);
//     file.close();
// }



// static uint8_t pdmStagingBuffer[CHUNK_SIZE];
// static size_t  pdmStagingLen = 0;

// void onPDMdata()
// {
//     int bytesAvailable = PDM.available();
//     if (bytesAvailable <= 0) return;

//     if (bytesAvailable > (int)sizeof(pdmRawBuffer))
//     {
//         bytesAvailable = sizeof(pdmRawBuffer);
//     }

//     PDM.read(pdmRawBuffer, bytesAvailable);

//     if (lowPowerMode || !pdmRunning)
//     {
//         pdmStagingLen = 0;   
//         return;
//     }

//     const uint8_t* src = (const uint8_t*)pdmRawBuffer;
//     size_t srcLen = (size_t)bytesAvailable;
//     size_t srcOffset = 0;

//     while (srcOffset < srcLen)
//     {
//         size_t spaceLeft = CHUNK_SIZE - pdmStagingLen;
//         size_t copyNow = (srcLen - srcOffset < spaceLeft)
//                          ? (srcLen - srcOffset)
//                          : spaceLeft;

//         memcpy(pdmStagingBuffer + pdmStagingLen, src + srcOffset, copyNow);
//         pdmStagingLen += copyNow;
//         srcOffset += copyNow;

//         if (pdmStagingLen == CHUNK_SIZE)
//         {
//             AudioChunk chunk;
//             chunk.len = CHUNK_SIZE;
//             chunk.captureUs = micros();   
//             memcpy(chunk.data, pdmStagingBuffer, CHUNK_SIZE);
//             pdmStagingLen = 0;

//             if (audioQueue != NULL)
//             {
                
//                 if (xQueueSend(audioQueue, &chunk, 0) != pdTRUE)
//                 {
                    
//                     AudioChunk discard;
//                     xQueueReceive(audioQueue, &discard, 0);
//                     xQueueSend(audioQueue, &chunk, 0);
//                 }
//             }
//         }
//     }
// }

// bool setup_pdm()
// {
//     Serial.println("Starting PDM mic...");

//     pdmStagingLen = 0; 

//     PDM.onReceive(onPDMdata);
//     PDM.setBufferSize(CHUNK_SIZE);

//     if (!PDM.begin(1, SAMPLE_RATE))   // mono, 16 kHz
//     {
//         Serial.println("PDM init failed!");
//         pdmRunning = false;
//         return false;
//     }

//     pdmRunning = true;
//     Serial.println("PDM mic started.");
//     return true;
// }

// void stop_pdm()
// {
//     if (!pdmRunning) return;

//     Serial.println("Stopping PDM mic for low power...");
//     PDM.end();
//     pdmRunning = false;
//     Serial.println("PDM mic stopped.");
// }


// // ================================================================
// // BLE SETUP
// // ================================================================

// void setup_ble()
// {
   
//     Bluefruit.configPrphBandwidth(BANDWIDTH_MAX);

//     Bluefruit.configPrphConn(
//         247,                                  // max MTU we'll support
//         BLE_GAP_EVENT_LENGTH_MIN,
//         20,                                   // bigger HVN notify queue (was: default ~5)
//         1                                     // max peripheral connections
//     );

   
//     Bluefruit.Periph.setConnInterval(6, 12); // 7.5ms - 15ms

   

//     Bluefruit.begin();
//     Bluefruit.autoConnLed(false);   // onboard blue LED ka auto blink/connect indicator band karo
//     Bluefruit.setTxPower(4);
//     Bluefruit.setName("Aura Pendant");

//     Bluefruit.Periph.setConnectCallback(connect_callback);
//     Bluefruit.Periph.setDisconnectCallback(disconnect_callback);

//     // ------------------------------------------------------------
//     // CUSTOM SERVICE
//     // ------------------------------------------------------------

//     customService.begin();

//     pAudioCharacteristic.setProperties(CHR_PROPS_NOTIFY);
//     pAudioCharacteristic.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
//     pAudioCharacteristic.setMaxLen(AUDIO_CHUNK_PAYLOAD);
//     pAudioCharacteristic.begin();

//     pTextCharacteristic.setProperties(CHR_PROPS_WRITE);
//     pTextCharacteristic.setPermission(SECMODE_NO_ACCESS, SECMODE_OPEN);
//     pTextCharacteristic.setMaxLen(64);
//     pTextCharacteristic.setWriteCallback(text_write_callback);
//     pTextCharacteristic.begin();

//     // ------------------------------------------------------------
//     // BATTERY SERVICE (Adafruit built-in helper — 0x180F/0x2A19)
//     // ------------------------------------------------------------

//     blebas.begin();
//     blebas.write(getBatteryPercentage());

//     // ------------------------------------------------------------
//     // FAST PAIR SERVICE
//     // ------------------------------------------------------------

//     fastPairService.begin();

//     pModelIdChar.setProperties(CHR_PROPS_READ);
//     pModelIdChar.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
//     pModelIdChar.setFixedLen(3);
//     pModelIdChar.begin();
//     pModelIdChar.write(MODEL_ID, 3);

//     pKeyBasedPairingChar.setProperties(CHR_PROPS_WRITE | CHR_PROPS_NOTIFY);
//     pKeyBasedPairingChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
//     pKeyBasedPairingChar.setMaxLen(81);
//     pKeyBasedPairingChar.setWriteCallback(keybased_pairing_write_callback);
//     pKeyBasedPairingChar.begin();

//     pPasskeyChar.setProperties(CHR_PROPS_WRITE | CHR_PROPS_NOTIFY);
//     pPasskeyChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
//     pPasskeyChar.setMaxLen(16);
//     pPasskeyChar.setWriteCallback(passkey_write_callback);
//     pPasskeyChar.begin();

//     pAccountKeyChar.setProperties(CHR_PROPS_WRITE);
//     pAccountKeyChar.setPermission(SECMODE_NO_ACCESS, SECMODE_OPEN);
//     pAccountKeyChar.setMaxLen(16);
//     pAccountKeyChar.setWriteCallback(accountkey_write_callback);
//     pAccountKeyChar.begin();

//     // ------------------------------------------------------------
//     // ADVERTISING
//     // ------------------------------------------------------------

//     Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);

//     // Fast Pair service-data: type 0x16, UUID16 (LE) + Model ID (3 bytes)
//     uint8_t fpAdvData[6];
//     fpAdvData[0] = (uint8_t)(FASTPAIR_SERVICE_UUID_16 & 0xFF);
//     fpAdvData[1] = (uint8_t)(FASTPAIR_SERVICE_UUID_16 >> 8);
//     fpAdvData[2] = MODEL_ID[0];
//     fpAdvData[3] = MODEL_ID[1];
//     fpAdvData[4] = MODEL_ID[2];
//     Bluefruit.Advertising.addData(BLE_GAP_AD_TYPE_SERVICE_DATA, fpAdvData, 5);

//     Bluefruit.Advertising.addTxPower();
//     Bluefruit.Advertising.addService(customService);

   
//     Bluefruit.ScanResponse.addName();

//     Bluefruit.Advertising.restartOnDisconnect(true);
//     Bluefruit.Advertising.setInterval(32, 244);
//     Bluefruit.Advertising.setFastTimeout(30);
//     Bluefruit.Advertising.start(0);

//     Serial.println("Advertising and Services loaded successfully.");
// }



// #define CHUNK_DURATION_MS  (uint32_t)((CHUNK_SIZE / 2) * 1000UL / SAMPLE_RATE)


// #define MIN_SANE_GAP_MS  8
// #define MAX_SANE_GAP_MS  40

// static uint32_t nextChunkDueMs = 0;
// static uint32_t lastCaptureUs = 0;
// static bool     haveLastCapture = false;

// void bleSendTask(void* pvParameters)
// {
//     AudioChunk chunk;

//     for (;;)
//     {
//         if (xQueueReceive(audioQueue, &chunk, pdMS_TO_TICKS(100)) == pdTRUE)
//         {
//             if (lowPowerMode) continue;
//             if (!deviceConnected) continue;

           
//             uint32_t gapMs = CHUNK_DURATION_MS;   // safe default

//             if (haveLastCapture)
//             {
//                 uint32_t gapUs = chunk.captureUs - lastCaptureUs;  // wraparound-safe (unsigned)
//                 uint32_t candidateMs = gapUs / 1000UL;

//                 if (candidateMs >= MIN_SANE_GAP_MS && candidateMs <= MAX_SANE_GAP_MS)
//                 {
//                     gapMs = candidateMs;
//                 }
               
//             }

//             lastCaptureUs = chunk.captureUs;
//             haveLastCapture = true;

//             uint32_t now = millis();

//             if (nextChunkDueMs == 0)
//             {
//                 nextChunkDueMs = now;   // pehla chunk turant bhejo
//             }

//             if (now < nextChunkDueMs)
//             {
//                 vTaskDelay(pdMS_TO_TICKS(nextChunkDueMs - now));
//             }
//             else if (now > nextChunkDueMs + 100)
//             {
                
//                 nextChunkDueMs = now;
//             }

//             // --------------------------------------------------------
          
//             size_t maxPayload = AUDIO_CHUNK_PAYLOAD;

//             BLEConnection* conn = Bluefruit.Connection(activeConnHandle);
//             if (conn != NULL)
//             {
//                 uint16_t mtu = conn->getMtu();
//                 size_t usable = (mtu > 3) ? (size_t)(mtu - 3) : 20;
//                 if (usable < maxPayload) maxPayload = usable;
//             }
//             else
//             {
//                 maxPayload = 20;   // safe fallback = default un-negotiated MTU
//             }

//             size_t offset = 0;

//             while (offset < chunk.len)
//             {
//                 if (!deviceConnected || lowPowerMode) break;

//                 size_t currentLen =
//                     (chunk.len - offset < maxPayload)
//                     ? (chunk.len - offset)
//                     : maxPayload;

//                 bool sent = pAudioCharacteristic.notify(chunk.data + offset, currentLen);

//                 if (!sent)
//                 {
                    
//                     vTaskDelay(pdMS_TO_TICKS(2));
//                     continue;
//                 }

//                 offset += currentLen;
//             }

          
//             nextChunkDueMs += gapMs;
//         }
//     }
// }


// // ================================================================
// // TOUCH SLEEP / WAKE
// // ================================================================

// // Touch interrupt: har tap ka edge pakadta hai (loop ke delay se miss nahi hota)
// void touchTapISR()
// {
//     unsigned long now = millis();

//     if (now - lastTapMs < TAP_DEBOUNCE_MS) return;
//     lastTapMs = now;

//     if (now - lastDoubleTapMs < DOUBLE_TAP_COOLDOWN_MS) return;

//     if (tapCount == 0 || (now - firstTapMs) > DOUBLE_TAP_WINDOW_MS)
//     {
//         // pehla tap (ya pichla tap bahut purana tha)
//         tapCount = 1;
//         firstTapMs = now;
//     }
//     else
//     {
//         // window ke andar doosra tap -> DOUBLE TAP
//         tapCount = 0;
//         lastDoubleTapMs = now;
//         doubleTapDetected = true;
//     }
// }

// void configureTouchWakeup()
// {
//     pinMode(TOUCH_PIN, INPUT);
//     attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchTapISR,
//                     (TOUCH_ACTIVE == HIGH) ? RISING : FALLING);
//     Serial.println("Touch pin configured (D1). SoftDevice auto-wakes on GPIO activity.");
// }

// void handleTouchControl()
// {
//     if (!touchControlEnabled)   // APK se disable kiya hua hai -> touch bilkul ignore
//     {
//         doubleTapDetected = false;   // purane pending taps discard
//         tapCount = 0;
//         return;
//     }

//     // Single tap kuch nahi karta — sirf DOUBLE TAP par toggle
//     if (!doubleTapDetected) return;
//     doubleTapDetected = false;

//     if (!lowPowerMode)
//     {
//         Serial.println("DOUBLE TAP -> SLEEP");
//         lowPowerMode = true;
//         powerTransitionPending = true;
//     }
//     else
//     {
//         Serial.println("DOUBLE TAP -> WAKE");
//         lowPowerMode = false;
//         wakeRequested = true;
//     }
// }


// // ================================================================
// // SMOOTH COSINE BREATHING (Python wale jaisa)
// // 200 steps x 15 ms = 3s fade in + 3s fade out
// // millis() based — koi delay nahi, BLE/audio/touch chalte rehte hain
// // ================================================================

// #define BREATH_STEPS      200
// #define BREATH_STEP_MS    15
// #define BREATH_PERIOD_MS  (2UL * BREATH_STEPS * BREATH_STEP_MS)   // 6000 ms

// int breathCosine(unsigned long elapsedMs)
// {
//     float t = (float)(elapsedMs % BREATH_PERIOD_MS) / BREATH_PERIOD_MS;   // 0..1
//     float b = 255.0f * (1.0f - cosf(2.0f * PI * t)) / 2.0f;              // 0 -> 255 -> 0
//     return (int)(b + 0.5f);
// }


// // ================================================================
// // LED BREATHING EFFECT (D2)
// // ================================================================

// void updateLedBreathing()
// {
//     static bool breathingActive = false;
//     static unsigned long breathStartMs = 0;

//     if (lowPowerMode)
//     {
//         writeLed(0);
//         breathingActive = false;   // wake par fir se 0 se shuru ho
//         return;
//     }

//     unsigned long now = millis();

//     if (!breathingActive)
//     {
//         breathingActive = true;
//         breathStartMs = now;
//     }

//     ledBrightness = breathCosine(now - breathStartMs);
//     writeLed(ledBrightness);
// }


// // ================================================================
// // CHARGING STATUS LED BREATHING / SOLID (D3)
// // ================================================================

// void updateChargeLed()
// {
//     static bool chgBreathActive = false;
//     static unsigned long chgBreathStartMs = 0;

//     bool vbusPresent = isVbusPresent();

//     if (!vbusPresent)
//     {
//         chgLedBrightness = 0;
//         chgBreathActive = false;
//         writeChgLed(0);
//         return;
//     }

//     if (lastBatteryPercent >= 100)
//     {
//         chgLedBrightness = 255;
//         chgBreathActive = false;
//         writeChgLed(255);
//         return;
//     }

//     bool isCharging = (digitalRead(CHG_STAT_PIN) == LOW);   // Low = Charging

//     if (isCharging)
//     {
//         unsigned long now = millis();

//         if (!chgBreathActive)
//         {
//             chgBreathActive = true;
//             chgBreathStartMs = now;
//         }

//         chgLedBrightness = breathCosine(now - chgBreathStartMs);
//         writeChgLed(chgLedBrightness);
//     }
//     else
//     {
//         // VBUS + STAT = HIGH -> charging complete (Full) -> solid ON
//         chgLedBrightness = 255;
//         chgBreathActive = false;
//         writeChgLed(255);
//     }
// }


// // ================================================================
// // ENTER / EXIT LOW POWER
// // ================================================================

// void enterLowPowerMode()
// {
//     Serial.println("================================");
//     Serial.println("ENTERING LOW POWER MODE");
//     Serial.println("================================");

//     if (bleSendTaskHandle != NULL) vTaskSuspend(bleSendTaskHandle);
//     if (audioQueue != NULL) xQueueReset(audioQueue);

//     stop_pdm();

//     writeLed(0);

//     Serial.println("PDM mic released.");
//     Serial.println("BLE remains active.");
//     Serial.println("SoftDevice automatic sleep will now take over.");

//     powerTransitionPending = false;
// }

// void exitLowPowerMode()
// {
//     Serial.println("================================");
//     Serial.println("EXITING LOW POWER MODE");
//     Serial.println("================================");

//     setup_pdm();

//     if (bleSendTaskHandle != NULL) vTaskResume(bleSendTaskHandle);

//     writeLed(0);
//     ledBrightness = 0;
//     ledFadeAmount = 5;

//     Serial.println("PDM mic restarted.");
//     Serial.println("Normal operation restored.");

//     wakeRequested = false;
// }


// // ================================================================
// // CHARGER LAGNE PAR AUTO SLEEP
// // (charger hatne par auto-wake NAHI — sirf double tap se wake)
// // ================================================================

// #define CHARGER_DEBOUNCE_MS  500   // charger state itni der stable rahe tabhi maano

// void handleChargerSleep()
// {
//     static bool chargerState  = false;   // last confirmed charger state
//     static bool changePending = false;
//     static unsigned long changeStartMs = 0;

//     bool vbusNow = isVbusPresent();
//     unsigned long now = millis();

//     // State same hai -> kuch nahi karna
//     if (vbusNow == chargerState)
//     {
//         changePending = false;
//         return;
//     }

//     // State badli -> thodi der stable rehne do (connector ka jhatka ignore)
//     if (!changePending)
//     {
//         changePending = true;
//         changeStartMs = now;
//         return;
//     }
//     if (now - changeStartMs < CHARGER_DEBOUNCE_MS) return;

//     changePending = false;
//     chargerState = vbusNow;

//     if (chargerState)
//     {
//         // ---- CHARGER LAGA -> SLEEP ----
//         Serial.println("CHARGER CONNECTED -> SLEEP");
//         if (!lowPowerMode)
//         {
//             lowPowerMode = true;
//             powerTransitionPending = true;
//         }
//     }
//     else
//     {
//         // ---- CHARGER HATA -> sleep mein hi raho, double tap ka wait ----
//         Serial.println("CHARGER REMOVED -> double tap to wake");
//     }
// }


// // ================================================================
// // SETUP
// // ================================================================

// void setup()
// {
//     Serial.begin(115200);
//     delay(500);

//     Serial.println();
//     Serial.println("================================");
//     Serial.println("AURA PENDANT (XIAO nRF52840 Sense)");
//     Serial.println("BLE + PDM AUDIO + BATTERY");
//     Serial.println("APK LOW-POWER CONTROL");
//     Serial.println("================================");

//     // ------------------------------------------------------------
//     // LED
//     // ------------------------------------------------------------

//     pinMode(LED_PIN, OUTPUT);
//     writeLed(0);
//     ledBrightness = 0;
//     ledFadeAmount = 5;

//     // ------------------------------------------------------------
//     // CHARGING STATUS LED (D3)
//     // ------------------------------------------------------------

//     pinMode(CHG_LED_PIN, OUTPUT);
//     writeChgLed(0);

//     pinMode(CHG_STAT_PIN, INPUT);

//     pinMode(CHG_CTRL_PIN, OUTPUT);
//     digitalWrite(CHG_CTRL_PIN, HIGH);   // Fast Charge enable
//     Serial.println("Fast charging enabled (CHG_CTRL = HIGH).");

//     // ------------------------------------------------------------
//     // TOUCH
//     // ------------------------------------------------------------

//     configureTouchWakeup();
//     delay(1000);

//     // ------------------------------------------------------------
//     // ADC
//     // ------------------------------------------------------------

//     pinMode(VBAT_ENABLE, OUTPUT);
//     digitalWrite(VBAT_ENABLE, HIGH);   // start disabled
//     analogReadResolution(12);          // 0-4095, ESP32 code ke jaisa

//     // ------------------------------------------------------------
//     // RANDOM SEED (uECC RNG ke liye)
//     // ------------------------------------------------------------

//     randomSeed(analogRead(PIN_VBAT) ^ micros());
//     uECC_set_rng(&uecc_rng);

//     // ------------------------------------------------------------
//     // FAST PAIR KEY
//     // ------------------------------------------------------------


//     uint8_t myKey[ANTISPOOF_PRIVKEY_LEN] = {0x73, 0xD5, 0x54, 0xC4, 0x58, 0x53, 0xCA, 0x3A, 0xCD, 0x42, 0x5B, 0x25, 0xA6, 0xF9, 0xF2, 0x7B, 0xF4, 0xAD, 0x22, 0x50, 0x0C, 0x55, 0x28, 0x76, 0x3F, 0xDA, 0x98, 0x87, 0xD1, 0xBB, 0x92, 0x56};
//     provision_fastpair_key(myKey, ANTISPOOF_PRIVKEY_LEN);


//     fastPairKeyLoaded = load_fastpair_key();

//     // ------------------------------------------------------------
//     // BATTERY FILTER INIT
//     // ------------------------------------------------------------

//     Serial.println("Initializing battery filter...");
//     for (int i = 0; i < FILTER_SAMPLES; i++)
//     {
//         getBatteryPercentage();
//         delay(10);
//     }

//     // ------------------------------------------------------------
//     // PDM MIC
//     // ------------------------------------------------------------

//     setup_pdm();

//     // ------------------------------------------------------------
//     // BLE
//     // ------------------------------------------------------------

//     setup_ble();

//     // ------------------------------------------------------------
//     // AUDIO QUEUE
//     // ------------------------------------------------------------

//     audioQueue = xQueueCreate(24, sizeof(AudioChunk));
//     if (audioQueue == NULL)
//     {
//         Serial.println("ERROR: Audio queue creation failed!");
//     }

   
//     xTaskCreate(
//         bleSendTask,
//         "ble_send",
//         4096,
//         NULL,
//         1,
//         &bleSendTaskHandle
//     );

//     Serial.println();
//     Serial.println("================================");
//     Serial.println("LIVE STREAMING MODE READY");
//     Serial.println("APK / TOUCH POWER CONTROL:");
//     Serial.println("  SLEEP -> Low Power Mode");
//     Serial.println("  WAKE  -> Normal Mode");
//     Serial.println("  TOUCH -> Toggle Sleep/Wake");
//     Serial.println("================================");
// }


// // ================================================================
// // LOOP
// // ================================================================

// void loop()
// {
//     unsigned long currentMillis = millis();

//     handleTouchControl();
//     handleChargerSleep();
//     updateLedBreathing();
//     updateChargeLed();

    
//     if (deviceConnected && !mtuDebugPrinted && (currentMillis - connectTimestamp > 3000))
//     {
//         BLEConnection* mtuConn = Bluefruit.Connection(activeConnHandle);
//         if (mtuConn != NULL)
//         {
//             Serial.println("================================");
//             Serial.printf("[DEBUG] Negotiated MTU after connect: %d bytes\n", mtuConn->getMtu());
//             Serial.println("================================");
//             mtuDebugPrinted = true;
//         }
//     }

//     if (lowPowerMode && powerTransitionPending)
//     {
//         enterLowPowerMode();
//     }

//     if (!lowPowerMode && wakeRequested)
//     {
//         exitLowPowerMode();
//     }

//     if (currentMillis - lastBatteryCheck >= BATTERY_INTERVAL)
//     {
//         lastBatteryCheck = currentMillis;

//         uint8_t batPercent = getBatteryPercentage();

//         if (deviceConnected)
//         {
//             blebas.write(batPercent);
//             blebas.notify(batPercent);
//             Serial.println("Battery level notified to client.");

//             BLEConnection* dbgConn = Bluefruit.Connection(activeConnHandle);
//             if (dbgConn != NULL)
//             {
//                 Serial.printf("[DEBUG] Current negotiated MTU: %d bytes\n", dbgConn->getMtu());
//             }
//         }
//     }

//     if (lowPowerMode)
//     {
        
//         delay(100);
//         return;
//     }

//     delay(10);
// }


















// #include <Arduino.h>
// #include <bluefruit.h>
// #include <PDM.h>

// #include <Adafruit_LittleFS.h>
// #include <InternalFileSystem.h>
// using namespace Adafruit_LittleFS_Namespace;

// #include <Crypto.h>
// #include <SHA256.h>
// #include <AES.h>
// #include <uECC.h>


// // ================================================================
// // CUSTOM BLE SERVICE (audio + text) — same UUIDs as original
// // ================================================================

// #define SERVICE_UUID   "12345678-1234-1234-1234-123456789abc"
// #define AUDIO_UUID     "12345678-1234-1234-1234-123456789abd"
// #define TEXT_UUID      "12345678-1234-1234-1234-123456789abe"

// BLEService        customService(SERVICE_UUID);
// BLECharacteristic pAudioCharacteristic(AUDIO_UUID);
// BLECharacteristic pTextCharacteristic(TEXT_UUID);

// volatile bool deviceConnected = false;
// volatile uint16_t activeConnHandle = BLE_CONN_HANDLE_INVALID;
// volatile unsigned long connectTimestamp = 0;
// volatile bool mtuDebugPrinted = false;


// // ================================================================
// // AUDIO
// // ================================================================

// #define AUDIO_CHUNK_PAYLOAD 90


// // ================================================================
// // BATTERY SERVICE (Adafruit's built-in Battery Service helper)
// // ================================================================

// BLEBas blebas;

// // XIAO nRF52840 (Sense) onboard battery-read pin + enable pin.
// // VBAT_ENABLE must be pulled LOW to close the resistor-divider
// // read circuit before analogRead(PIN_VBAT).
// #ifndef PIN_VBAT
// #define PIN_VBAT P0_31
// #endif
// #ifndef VBAT_ENABLE
// #define VBAT_ENABLE P0_14  // some cores name this P0_14 / VBAT_ENABLE
// #endif

// unsigned long lastBatteryCheck = 0;
// const unsigned long BATTERY_INTERVAL = 10000;


// // ================================================================
// // BATTERY FILTER
// // ================================================================

// #define FILTER_SAMPLES 30
// uint16_t adcSamplesHistory[FILTER_SAMPLES] = {0};
// int historyIndex = 0;
// bool historyFull = false;


// // ================================================================
// // GOOGLE FAST PAIR
// // ================================================================

// #define FASTPAIR_SERVICE_UUID_16   0xFE2C

// #define MODEL_ID_CHAR_UUID \
//         "FE2C1233-8366-4814-8EB0-01DE32100BEA"

// #define KEYBASED_PAIRING_CHAR_UUID \
//         "FE2C1234-8366-4814-8EB0-01DE32100BEA"

// #define PASSKEY_CHAR_UUID \
//         "FE2C1235-8366-4814-8EB0-01DE32100BEA"

// #define ACCOUNTKEY_CHAR_UUID \
//         "FE2C1236-8366-4814-8EB0-01DE32100BEA"

// const uint8_t MODEL_ID[3] = { 0x23, 0xD0, 0xBB };

// BLEService        fastPairService(FASTPAIR_SERVICE_UUID_16);
// BLECharacteristic pModelIdChar(MODEL_ID_CHAR_UUID);
// BLECharacteristic pKeyBasedPairingChar(KEYBASED_PAIRING_CHAR_UUID);
// BLECharacteristic pPasskeyChar(PASSKEY_CHAR_UUID);
// BLECharacteristic pAccountKeyChar(ACCOUNTKEY_CHAR_UUID);

// #define ANTISPOOF_PRIVKEY_LEN 32
// uint8_t antiSpoofingPrivateKey[ANTISPOOF_PRIVKEY_LEN];
// bool fastPairKeyLoaded = false;


// // ================================================================
// // PDM MICROPHONE (onboard MP34DT05, INMP441 ki jagah)
// // ================================================================

// #define SAMPLE_RATE   16000
// #define CHUNK_SIZE    512     // bytes (256 x int16 samples)

// struct AudioChunk
// {
//     uint8_t data[CHUNK_SIZE];
//     size_t len;
//     uint32_t captureUs;   
// };

// QueueHandle_t audioQueue = NULL;
// TaskHandle_t  bleSendTaskHandle = NULL;

// static int16_t pdmRawBuffer[CHUNK_SIZE / 2];
// volatile bool pdmRunning = false;


// // ================================================================
// // POWER MANAGEMENT
// // ================================================================

// volatile bool lowPowerMode = false;
// volatile bool powerTransitionPending = false;
// volatile bool wakeRequested = false;




// // ================================================================
// // TOUCH CONTROL
// // ================================================================

// #define TOUCH_PIN D1        // TTP223 OUT -> XIAO D1 se connect karein
// #define TOUCH_ACTIVE HIGH

// volatile bool touchWakeArmed = true;
// volatile bool touchControlEnabled = false;   
// unsigned long lastTouchEvent = 0;
// const unsigned long TOUCH_DEBOUNCE_MS = 300;

// // ---- DOUBLE TAP DETECTION (naya) ----
// #define DOUBLE_TAP_WINDOW_MS    600   // dono taps ke beech max gap
// #define TAP_DEBOUNCE_MS         80    // ek hi tap ke glitch ignore
// #define DOUBLE_TAP_COOLDOWN_MS  800   // toggle ke baad itni der naye taps ignore

// volatile uint8_t       tapCount = 0;
// volatile unsigned long firstTapMs = 0;
// volatile unsigned long lastTapMs = 0;
// volatile unsigned long lastDoubleTapMs = 0;
// volatile bool          doubleTapDetected = false;


// // ================================================================
// // LED
// // ================================================================

// // XIAO nRF52840 Sense ka onboard LED (LED_BUILTIN) active-LOW hota hai.
// #define LED_PIN D2
// #define LED_ACTIVE_LOW false


// int ledBrightness = -10;
// int ledFadeAmount = 5;
// unsigned long lastLedUpdate = 0;
// const unsigned long LED_FADE_INTERVAL = 100;

// void writeLed(int brightness)
// {
//     int duty = LED_ACTIVE_LOW ? (255 - brightness) : brightness;
//     analogWrite(LED_PIN, duty);
// }


// // ================================================================
// // CHARGING STATUS LED (D3)
// // ================================================================
// #define CHG_LED_PIN   D3
// #define CHG_STAT_PIN  NRF_GPIO_PIN_MAP(0, 17)   // BQ25101 STAT: LOW = Charging, HIGH = Full/Idle
// #define CHG_CTRL_PIN  NRF_GPIO_PIN_MAP(0, 13)   // BQ25101 CHG_CTRL: HIGH = Fast Charge, LOW = Std Charge

// int chgLedBrightness = 0;
// int chgLedFadeAmount = 5;
// unsigned long lastChgLedUpdate = 0;

// void writeChgLed(int brightness)
// {
//     analogWrite(CHG_LED_PIN, brightness);
// }

// bool isVbusPresent()
// {

//     return (NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk) != 0;
// }


// // ================================================================
// // FAST PAIR KEY STORAGE (InternalFS ki jagah ESP32 ke Preferences ki)
// // ================================================================

// void provision_fastpair_key(const uint8_t* key, size_t len)
// {
//     InternalFS.begin();

//     File file(InternalFS);
//     file.open("/fp_priv.bin", FILE_O_WRITE);
//     file.write(key, len);
//     file.close();

//     Serial.println("Fast Pair private key stored in InternalFS.");
// }

// bool load_fastpair_key()
// {
//     InternalFS.begin();

//     File file(InternalFS);
//     if (!file.open("/fp_priv.bin", FILE_O_READ))
//     {
//         Serial.println("WARNING: Fast Pair key not provisioned yet.");
//         return false;
//     }

//     int32_t n = file.read(antiSpoofingPrivateKey, ANTISPOOF_PRIVKEY_LEN);
//     file.close();

//     if (n != ANTISPOOF_PRIVKEY_LEN)
//     {
//         Serial.println("WARNING: Fast Pair key length mismatch.");
//         return false;
//     }

//     return true;
// }


// // ================================================================
// // CRYPTO - ECDH (micro-ecc, secp256r1) — mbedtls ecdh ki jagah
// // ================================================================

// static int uecc_rng(uint8_t* dest, unsigned size)
// {
//     for (unsigned i = 0; i < size; i++)
//     {
//         dest[i] = (uint8_t)random(0, 256);
//     }
//     return 1;
// }

// bool derive_shared_secret(
//     const uint8_t* peerPublicKey65,  // 0x04 || X(32) || Y(32) format
//     size_t peerPubLen,
//     uint8_t* sharedSecretOut,        // 32 bytes out
//     size_t* outLen
// )
// {
//     if (peerPubLen != 65 || peerPublicKey65[0] != 0x04)
//     {
//         Serial.println("ECDH: unexpected public key format");
//         return false;
//     }

//     // micro-ecc wants raw X||Y (64 bytes), no 0x04 prefix.
//     const uint8_t* rawXY = peerPublicKey65 + 1;

//     const struct uECC_Curve_t* curve = uECC_secp256r1();

//     int ok = uECC_shared_secret(
//         rawXY,
//         antiSpoofingPrivateKey,
//         sharedSecretOut,
//         curve
//     );

//     if (!ok)
//     {
//         Serial.println("ECDH: shared secret computation failed");
//         return false;
//     }

//     *outLen = 32;
//     return true;
// }


// // ================================================================
// // SHA256 (Crypto library)
// // ================================================================

// void sha256_hash(const uint8_t* data, size_t len, uint8_t out[32])
// {
//     SHA256 sha;
//     sha.reset();
//     sha.update(data, len);
//     sha.finalize(out, 32);
// }


// // ================================================================
// // AES ECB (Crypto library, AES128)
// // ================================================================

// void aes_ecb_decrypt(const uint8_t key[16], const uint8_t in[16], uint8_t out[16])
// {
//     AES128 aes;
//     aes.setKey(key, 16);
//     aes.decryptBlock(out, in);
// }

// void aes_ecb_encrypt(const uint8_t key[16], const uint8_t in[16], uint8_t out[16])
// {
//     AES128 aes;
//     aes.setKey(key, 16);
//     aes.encryptBlock(out, in);
// }


// // ================================================================
// // BATTERY
// // ================================================================

// volatile uint8_t lastBatteryPercent = 0;   
// static bool batteryFullLatched = false;    

// uint8_t getBatteryPercentage()
// {
//     digitalWrite(VBAT_ENABLE, LOW);   // divider circuit close karo
//     delayMicroseconds(200);

//     uint32_t currentSum = 0;
//     for (int i = 0; i < 15; i++)
//     {
//         currentSum += analogRead(PIN_VBAT);
//         delayMicroseconds(500);
//     }

//     uint16_t currentAverageSample = currentSum / 15;

//     adcSamplesHistory[historyIndex] = currentAverageSample;
//     historyIndex = (historyIndex + 1) % FILTER_SAMPLES;
//     if (historyIndex == 0) historyFull = true;

//     uint32_t totalHistorySum = 0;
//     int samplesCount = historyFull ? FILTER_SAMPLES : historyIndex;
//     if (samplesCount <= 0) samplesCount = 1;

//     for (int i = 0; i < samplesCount; i++)
//     {
//         totalHistorySum += adcSamplesHistory[i];
//     }

//     float rawValue = (float)totalHistorySum / samplesCount;


// const float ADC_REF_VOLTAGE = 3.6f;
// const float DIVIDER_RATIO   = 2.9608f;
// const float ADC_CALIBRATION = 1.022f;


//     float pinVoltage = ((rawValue * ADC_REF_VOLTAGE) / 4095.0f) * ADC_CALIBRATION;
//     float batteryVoltage = pinVoltage * DIVIDER_RATIO;

//     int percentage;

//     if (batteryVoltage >= 4.20f) percentage = 100;
//     else if (batteryVoltage >= 4.15f) percentage = 95 + (int)(((batteryVoltage - 4.15f) / 0.05f) * 5.0f);
//     else if (batteryVoltage >= 4.10f) percentage = 90 + (int)(((batteryVoltage - 4.10f) / 0.05f) * 5.0f);
//     else if (batteryVoltage >= 4.00f) percentage = 80 + (int)(((batteryVoltage - 4.00f) / 0.10f) * 10.0f);
//     else if (batteryVoltage >= 3.90f) percentage = 65 + (int)(((batteryVoltage - 3.90f) / 0.10f) * 15.0f);
//     else if (batteryVoltage >= 3.80f) percentage = 45 + (int)(((batteryVoltage - 3.80f) / 0.10f) * 20.0f);
//     else if (batteryVoltage >= 3.70f) percentage = 25 + (int)(((batteryVoltage - 3.70f) / 0.10f) * 20.0f);
//     else if (batteryVoltage >= 3.60f) percentage = 10 + (int)(((batteryVoltage - 3.60f) / 0.10f) * 15.0f);
//     else if (batteryVoltage >= 3.30f) percentage = (int)(((batteryVoltage - 3.30f) / 0.30f) * 10.0f);
//     else percentage = 0;

//     if (percentage > 100) percentage = 100;
//     if (percentage < 0) percentage = 0;

//     // Charger laga hone par ek baar 100% reach ho jaaye to usi charge
//     // session ke andar latch kar do — warna ADC/voltage noise ki wajah
//     // se 100% se 99%/98% par bounce karta rehta hai jabki charger
//     // abhi bhi laga hua hai. Charger nikalte hi latch reset ho jaata
//     // hai taaki agli baar sahi se fresh reading le.
//     bool vbusPresentNow = isVbusPresent();

//     if (!vbusPresentNow)
//     {
//         batteryFullLatched = false;
//     }
//     else if (percentage >= 100)
//     {
//         batteryFullLatched = true;
//     }

//     if (batteryFullLatched && vbusPresentNow)
//     {
//         percentage = 100;
//     }

//     digitalWrite(VBAT_ENABLE, HIGH);  // divider band karke leakage current bachao

//     Serial.printf(
//         "[BATTERY] Raw ADC: %.1f | Battery: %.2fV | %d%%\n",
//         rawValue, batteryVoltage, percentage
//     );

//     lastBatteryPercent = (uint8_t)percentage;

//     return (uint8_t)percentage;
// }


// // ================================================================
// // BLE CONNECT / DISCONNECT CALLBACKS
// // ================================================================

// void connect_callback(uint16_t conn_handle)
// {
//     deviceConnected = true;
//     activeConnHandle = conn_handle;
//     connectTimestamp = millis();
//     mtuDebugPrinted = false;
//     Serial.println("Client Connected");


//     BLEConnection* conn = Bluefruit.Connection(conn_handle);
//     if (conn != NULL)
//     {
//         conn->requestMtuExchange(247);
//         conn->requestDataLengthUpdate();
//         Serial.println("Requested MTU exchange (247) + data length update.");
//     }
// }

// void disconnect_callback(uint16_t conn_handle, uint8_t reason)
// {
//     deviceConnected = false;
//     activeConnHandle = BLE_CONN_HANDLE_INVALID;
//     Serial.println("Client Disconnected");

// }


// // ================================================================
// // TEXT / APK CALLBACK
// // ================================================================

// void text_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
// {
//     if (len == 0) return;


//     char buf[65];
//     size_t copyLen = (len < sizeof(buf) - 1) ? len : (sizeof(buf) - 1);
//     memcpy(buf, data, copyLen);
//     buf[copyLen] = '\0';

//     String value(buf);
//     value.trim();

//     Serial.print("BLE command received: [");
//     Serial.print(value);
//     Serial.println("]");

//     if (value.equalsIgnoreCase("SLEEP"))
//     {
//         Serial.println("SLEEP command received.");
//         if (!lowPowerMode)
//         {
//             lowPowerMode = true;
//             powerTransitionPending = true;
//             Serial.println("Entering low-power mode...");
//         }
//         return;
//     }

//     if (value.equalsIgnoreCase("WAKE"))
//     {
//         Serial.println("WAKE command received.");
//         if (lowPowerMode)
//         {
//             lowPowerMode = false;
//             wakeRequested = true;
//             Serial.println("Leaving low-power mode...");
//         }
//         return;
//     }

//     if (value.equalsIgnoreCase("TOUCH_ON"))
//     {
//         touchControlEnabled = true;
//         Serial.println("Touch control ENABLED.");
//         return;
//     }

//     if (value.equalsIgnoreCase("TOUCH_OFF"))
//     {
//         touchControlEnabled = false;
//         Serial.println("Touch control DISABLED.");
//         return;
//     }

//     Serial.print("Transcription Update: ");
//     Serial.println(value.c_str());
// }


// // ================================================================
// // FAST PAIR - KEY BASED PAIRING
// // ================================================================

// void keybased_pairing_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
// {
//     if (!fastPairKeyLoaded)
//     {
//         Serial.println("ERROR: Fast Pair key not loaded.");
//         return;
//     }

//     Serial.printf("KeyBasedPairing write received, %d bytes\n", len);

//     if (len < (16 + 65))
//     {
//         Serial.println("ERROR: Unexpected payload length.");
//         return;
//     }

//     const uint8_t* encryptedRequest = data;
//     const uint8_t* peerPublicKey = data + 16;
//     size_t peerPubLen = 65;

//     uint8_t sharedSecret[32];
//     size_t sharedLen = 0;

//     if (!derive_shared_secret(peerPublicKey, peerPubLen, sharedSecret, &sharedLen))
//     {
//         Serial.println("ERROR: ECDH failed.");
//         return;
//     }

//     uint8_t aesKey[32];
//     sha256_hash(sharedSecret, sharedLen, aesKey);

//     uint8_t decrypted[16];
//     aes_ecb_decrypt(aesKey, encryptedRequest, decrypted);

//     Serial.print("Decrypted request type byte: 0x");
//     Serial.println(decrypted[0], HEX);

//     uint8_t response[16] = {0};
//     response[0] = 0x01;

//     uint8_t encryptedResponse[16];
//     aes_ecb_encrypt(aesKey, response, encryptedResponse);

//     pKeyBasedPairingChar.notify(encryptedResponse, 16);

//     Serial.println("Key-based Pairing response sent.");
// }


// // ================================================================
// // FAST PAIR - PASSKEY
// // ================================================================

// void passkey_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
// {
//     Serial.printf("Passkey characteristic write, %d bytes\n", len);
// }


// // ================================================================
// // FAST PAIR - ACCOUNT KEY
// // ================================================================

// void accountkey_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
// {
//     if (len != 16)
//     {
//         Serial.println("ERROR: Unexpected Account Key length.");
//         return;
//     }

//     Serial.println("Account Key received, storing to InternalFS.");

//     InternalFS.begin();
//     File file(InternalFS);
//     file.open("/fp_account0.bin", FILE_O_WRITE);
//     file.write(data, 16);
//     file.close();
// }



// static uint8_t pdmStagingBuffer[CHUNK_SIZE];
// static size_t  pdmStagingLen = 0;


// // ================================================================
// // AUDIO CLEANUP (naya) — sirf DC / low hum hatata hai, voice ko nahi chhedta
// // ================================================================

// // High-pass filter: DC offset aur low "thump/hum" hatata hai (~80 Hz se neeche)
// #define AUDIO_HPF_ALPHA         0.969f

// // Mic start hone ke baad shuru ka itna audio phenk do (startup pop)
// #define PDM_STARTUP_DISCARD_MS  150

// static float    hpfPrevIn  = 0.0f;
// static float    hpfPrevOut = 0.0f;
// static uint32_t pdmStartMs = 0;

// volatile uint32_t audioChunksDropped = 0;   // debug: queue full hone par kitne chunk gire

// static void resetAudioFilters()
// {
//     hpfPrevIn  = 0.0f;
//     hpfPrevOut = 0.0f;
// }

// static void cleanAudio(int16_t* samples, size_t count)
// {
//     for (size_t i = 0; i < count; i++)
//     {
//         float x = (float)samples[i];

//         // --- High-pass (DC blocker) ---
//         float y = AUDIO_HPF_ALPHA * (hpfPrevOut + x - hpfPrevIn);
//         hpfPrevIn  = x;
//         hpfPrevOut = y;

//         float out = y;

//         if (out > 32767.0f)  out = 32767.0f;
//         if (out < -32768.0f) out = -32768.0f;

//         samples[i] = (int16_t)out;
//     }
// }

// void onPDMdata()
// {
//     int bytesAvailable = PDM.available();
//     if (bytesAvailable <= 0) return;

//     if (bytesAvailable > (int)sizeof(pdmRawBuffer))
//     {
//         bytesAvailable = sizeof(pdmRawBuffer);
//     }

//     PDM.read(pdmRawBuffer, bytesAvailable);

//     if (lowPowerMode || !pdmRunning)
//     {
//         pdmStagingLen = 0;   
//         return;
//     }

//     // Mic start hone ke turant baad ka audio phenk do (pop/click)
//     if (millis() - pdmStartMs < PDM_STARTUP_DISCARD_MS)
//     {
//         pdmStagingLen = 0;
//         return;
//     }

//     cleanAudio(pdmRawBuffer, (size_t)bytesAvailable / 2);

//     const uint8_t* src = (const uint8_t*)pdmRawBuffer;
//     size_t srcLen = (size_t)bytesAvailable;
//     size_t srcOffset = 0;

//     while (srcOffset < srcLen)
//     {
//         size_t spaceLeft = CHUNK_SIZE - pdmStagingLen;
//         size_t copyNow = (srcLen - srcOffset < spaceLeft)
//                          ? (srcLen - srcOffset)
//                          : spaceLeft;

//         memcpy(pdmStagingBuffer + pdmStagingLen, src + srcOffset, copyNow);
//         pdmStagingLen += copyNow;
//         srcOffset += copyNow;

//         if (pdmStagingLen == CHUNK_SIZE)
//         {
//             AudioChunk chunk;
//             chunk.len = CHUNK_SIZE;
//             chunk.captureUs = micros();   
//             memcpy(chunk.data, pdmStagingBuffer, CHUNK_SIZE);
//             pdmStagingLen = 0;

//             if (audioQueue != NULL)
//             {
//                 // PDM callback interrupt se chalta hai -> FromISR wale functions
//                 BaseType_t woken = pdFALSE;

//                 if (xQueueSendFromISR(audioQueue, &chunk, &woken) != pdTRUE)
//                 {
//                     static AudioChunk discard;
//                     xQueueReceiveFromISR(audioQueue, &discard, &woken);
//                     xQueueSendFromISR(audioQueue, &chunk, &woken);
//                     audioChunksDropped++;
//                 }

//                 portYIELD_FROM_ISR(woken);
//             }
//         }
//     }
// }

// bool setup_pdm()
// {
//     Serial.println("Starting PDM mic...");

//     pdmStagingLen = 0; 
//     resetAudioFilters();
//     pdmStartMs = millis();

//     PDM.onReceive(onPDMdata);
//     PDM.setBufferSize(CHUNK_SIZE);

//     if (!PDM.begin(1, SAMPLE_RATE))   // mono, 16 kHz
//     {
//         Serial.println("PDM init failed!");
//         pdmRunning = false;
//         return false;
//     }

//     pdmRunning = true;
//     Serial.println("PDM mic started.");
//     return true;
// }

// void stop_pdm()
// {
//     if (!pdmRunning) return;

//     Serial.println("Stopping PDM mic for low power...");
//     PDM.end();
//     pdmRunning = false;
//     Serial.println("PDM mic stopped.");
// }


// // ================================================================
// // BLE SETUP
// // ================================================================

// void setup_ble()
// {
   
//     Bluefruit.configPrphBandwidth(BANDWIDTH_MAX);

//     Bluefruit.configPrphConn(
//         247,                                  // max MTU we'll support
//         BLE_GAP_EVENT_LENGTH_MIN,
//         20,                                   // bigger HVN notify queue (was: default ~5)
//         1                                     // max peripheral connections
//     );

   
//     Bluefruit.Periph.setConnInterval(6, 12); // 7.5ms - 15ms

   

//     Bluefruit.begin();
//     Bluefruit.autoConnLed(false);   // onboard blue LED ka auto blink/connect indicator band karo
//     Bluefruit.setTxPower(4);
//     Bluefruit.setName("Aura Pendant");

//     Bluefruit.Periph.setConnectCallback(connect_callback);
//     Bluefruit.Periph.setDisconnectCallback(disconnect_callback);

//     // ------------------------------------------------------------
//     // CUSTOM SERVICE
//     // ------------------------------------------------------------

//     customService.begin();

//     pAudioCharacteristic.setProperties(CHR_PROPS_NOTIFY);
//     pAudioCharacteristic.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
//     pAudioCharacteristic.setMaxLen(AUDIO_CHUNK_PAYLOAD);
//     pAudioCharacteristic.begin();

//     pTextCharacteristic.setProperties(CHR_PROPS_WRITE);
//     pTextCharacteristic.setPermission(SECMODE_NO_ACCESS, SECMODE_OPEN);
//     pTextCharacteristic.setMaxLen(64);
//     pTextCharacteristic.setWriteCallback(text_write_callback);
//     pTextCharacteristic.begin();

//     // ------------------------------------------------------------
//     // BATTERY SERVICE (Adafruit built-in helper — 0x180F/0x2A19)
//     // ------------------------------------------------------------

//     blebas.begin();
//     blebas.write(getBatteryPercentage());

//     // ------------------------------------------------------------
//     // FAST PAIR SERVICE
//     // ------------------------------------------------------------

//     fastPairService.begin();

//     pModelIdChar.setProperties(CHR_PROPS_READ);
//     pModelIdChar.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
//     pModelIdChar.setFixedLen(3);
//     pModelIdChar.begin();
//     pModelIdChar.write(MODEL_ID, 3);

//     pKeyBasedPairingChar.setProperties(CHR_PROPS_WRITE | CHR_PROPS_NOTIFY);
//     pKeyBasedPairingChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
//     pKeyBasedPairingChar.setMaxLen(81);
//     pKeyBasedPairingChar.setWriteCallback(keybased_pairing_write_callback);
//     pKeyBasedPairingChar.begin();

//     pPasskeyChar.setProperties(CHR_PROPS_WRITE | CHR_PROPS_NOTIFY);
//     pPasskeyChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
//     pPasskeyChar.setMaxLen(16);
//     pPasskeyChar.setWriteCallback(passkey_write_callback);
//     pPasskeyChar.begin();

//     pAccountKeyChar.setProperties(CHR_PROPS_WRITE);
//     pAccountKeyChar.setPermission(SECMODE_NO_ACCESS, SECMODE_OPEN);
//     pAccountKeyChar.setMaxLen(16);
//     pAccountKeyChar.setWriteCallback(accountkey_write_callback);
//     pAccountKeyChar.begin();

//     // ------------------------------------------------------------
//     // ADVERTISING
//     // ------------------------------------------------------------

//     Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);

//     // Fast Pair service-data: type 0x16, UUID16 (LE) + Model ID (3 bytes)
//     uint8_t fpAdvData[6];
//     fpAdvData[0] = (uint8_t)(FASTPAIR_SERVICE_UUID_16 & 0xFF);
//     fpAdvData[1] = (uint8_t)(FASTPAIR_SERVICE_UUID_16 >> 8);
//     fpAdvData[2] = MODEL_ID[0];
//     fpAdvData[3] = MODEL_ID[1];
//     fpAdvData[4] = MODEL_ID[2];
//     Bluefruit.Advertising.addData(BLE_GAP_AD_TYPE_SERVICE_DATA, fpAdvData, 5);

//     Bluefruit.Advertising.addTxPower();
//     Bluefruit.Advertising.addService(customService);

   
//     Bluefruit.ScanResponse.addName();

//     Bluefruit.Advertising.restartOnDisconnect(true);
//     Bluefruit.Advertising.setInterval(32, 244);
//     Bluefruit.Advertising.setFastTimeout(30);
//     Bluefruit.Advertising.start(0);

//     Serial.println("Advertising and Services loaded successfully.");
// }



// #define CHUNK_DURATION_MS  (uint32_t)((CHUNK_SIZE / 2) * 1000UL / SAMPLE_RATE)


// #define MIN_SANE_GAP_MS  8
// #define MAX_SANE_GAP_MS  40

// static uint32_t nextChunkDueMs = 0;
// static uint32_t lastCaptureUs = 0;
// static bool     haveLastCapture = false;

// void bleSendTask(void* pvParameters)
// {
//     AudioChunk chunk;

//     for (;;)
//     {
//         if (xQueueReceive(audioQueue, &chunk, pdMS_TO_TICKS(100)) == pdTRUE)
//         {
//             if (lowPowerMode) continue;
//             if (!deviceConnected) continue;

           
//             uint32_t gapMs = CHUNK_DURATION_MS;   // safe default

//             if (haveLastCapture)
//             {
//                 uint32_t gapUs = chunk.captureUs - lastCaptureUs;  // wraparound-safe (unsigned)
//                 uint32_t candidateMs = gapUs / 1000UL;

//                 if (candidateMs >= MIN_SANE_GAP_MS && candidateMs <= MAX_SANE_GAP_MS)
//                 {
//                     gapMs = candidateMs;
//                 }
               
//             }

//             lastCaptureUs = chunk.captureUs;
//             haveLastCapture = true;

//             uint32_t now = millis();

//             if (nextChunkDueMs == 0)
//             {
//                 nextChunkDueMs = now;   // pehla chunk turant bhejo
//             }

//             if (now < nextChunkDueMs)
//             {
//                 vTaskDelay(pdMS_TO_TICKS(nextChunkDueMs - now));
//             }
//             else if (now > nextChunkDueMs + 100)
//             {
                
//                 nextChunkDueMs = now;
//             }

//             // --------------------------------------------------------
          
//             size_t maxPayload = AUDIO_CHUNK_PAYLOAD;

//             BLEConnection* conn = Bluefruit.Connection(activeConnHandle);
//             if (conn != NULL)
//             {
//                 uint16_t mtu = conn->getMtu();
//                 size_t usable = (mtu > 3) ? (size_t)(mtu - 3) : 20;
//                 if (usable < maxPayload) maxPayload = usable;
//             }
//             else
//             {
//                 maxPayload = 20;   // safe fallback = default un-negotiated MTU
//             }

//             size_t offset = 0;

//             while (offset < chunk.len)
//             {
//                 if (!deviceConnected || lowPowerMode) break;

//                 size_t currentLen =
//                     (chunk.len - offset < maxPayload)
//                     ? (chunk.len - offset)
//                     : maxPayload;

//                 bool sent = pAudioCharacteristic.notify(chunk.data + offset, currentLen);

//                 if (!sent)
//                 {
                    
//                     vTaskDelay(pdMS_TO_TICKS(2));
//                     continue;
//                 }

//                 offset += currentLen;
//             }

          
//             nextChunkDueMs += gapMs;
//         }
//     }
// }


// // ================================================================
// // TOUCH SLEEP / WAKE
// // ================================================================

// // Touch interrupt: har tap ka edge pakadta hai (loop ke delay se miss nahi hota)
// void touchTapISR()
// {
//     unsigned long now = millis();

//     if (now - lastTapMs < TAP_DEBOUNCE_MS) return;
//     lastTapMs = now;

//     if (now - lastDoubleTapMs < DOUBLE_TAP_COOLDOWN_MS) return;

//     if (tapCount == 0 || (now - firstTapMs) > DOUBLE_TAP_WINDOW_MS)
//     {
//         // pehla tap (ya pichla tap bahut purana tha)
//         tapCount = 1;
//         firstTapMs = now;
//     }
//     else
//     {
//         // window ke andar doosra tap -> DOUBLE TAP
//         tapCount = 0;
//         lastDoubleTapMs = now;
//         doubleTapDetected = true;
//     }
// }

// void configureTouchWakeup()
// {
//     pinMode(TOUCH_PIN, INPUT);
//     attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchTapISR,
//                     (TOUCH_ACTIVE == HIGH) ? RISING : FALLING);
//     Serial.println("Touch pin configured (D1). SoftDevice auto-wakes on GPIO activity.");
// }

// void handleTouchControl()
// {
//     if (!touchControlEnabled)   // APK se disable kiya hua hai -> touch bilkul ignore
//     {
//         doubleTapDetected = false;   // purane pending taps discard
//         tapCount = 0;
//         return;
//     }

//     // Single tap kuch nahi karta — sirf DOUBLE TAP par toggle
//     if (!doubleTapDetected) return;
//     doubleTapDetected = false;

//     if (!lowPowerMode)
//     {
//         Serial.println("DOUBLE TAP -> SLEEP");
//         lowPowerMode = true;
//         powerTransitionPending = true;
//     }
//     else
//     {
//         Serial.println("DOUBLE TAP -> WAKE");
//         lowPowerMode = false;
//         wakeRequested = true;
//     }
// }


// // ================================================================
// // SMOOTH COSINE BREATHING (Python wale jaisa)
// // 200 steps x 15 ms = 3s fade in + 3s fade out
// // millis() based — koi delay nahi, BLE/audio/touch chalte rehte hain
// // ================================================================

// #define BREATH_STEPS      200
// #define BREATH_STEP_MS    15
// #define BREATH_PERIOD_MS  (2UL * BREATH_STEPS * BREATH_STEP_MS)   // 6000 ms

// int breathCosine(unsigned long elapsedMs)
// {
//     float t = (float)(elapsedMs % BREATH_PERIOD_MS) / BREATH_PERIOD_MS;   // 0..1
//     float b = 255.0f * (1.0f - cosf(2.0f * PI * t)) / 2.0f;              // 0 -> 255 -> 0
//     return (int)(b + 0.5f);
// }


// // ================================================================
// // LED BREATHING EFFECT (D2)
// // ================================================================

// void updateLedBreathing()
// {
//     static bool breathingActive = false;
//     static unsigned long breathStartMs = 0;

//     if (lowPowerMode)
//     {
//         writeLed(0);
//         breathingActive = false;   // wake par fir se 0 se shuru ho
//         return;
//     }

//     unsigned long now = millis();

//     if (!breathingActive)
//     {
//         breathingActive = true;
//         breathStartMs = now;
//     }

//     if (now - lastLedUpdate < BREATH_STEP_MS) return;
//     lastLedUpdate = now;

//     int newBrightness = breathCosine(now - breathStartMs);
//     if (newBrightness != ledBrightness)   // value badli ho tabhi PWM likho
//     {
//         ledBrightness = newBrightness;
//         writeLed(ledBrightness);
//     }
// }


// // ================================================================
// // CHARGING STATUS LED BREATHING / SOLID (D3)
// // ================================================================

// void updateChargeLed()
// {
//     static bool chgBreathActive = false;
//     static unsigned long chgBreathStartMs = 0;

//     bool vbusPresent = isVbusPresent();

//     if (!vbusPresent)
//     {
//         chgLedBrightness = 0;
//         chgBreathActive = false;
//         writeChgLed(0);
//         return;
//     }

//     if (lastBatteryPercent >= 100)
//     {
//         chgLedBrightness = 255;
//         chgBreathActive = false;
//         writeChgLed(255);
//         return;
//     }

//     bool isCharging = (digitalRead(CHG_STAT_PIN) == LOW);   // Low = Charging

//     if (isCharging)
//     {
//         unsigned long now = millis();

//         if (!chgBreathActive)
//         {
//             chgBreathActive = true;
//             chgBreathStartMs = now;
//         }

//         if (now - lastChgLedUpdate < BREATH_STEP_MS) return;
//         lastChgLedUpdate = now;

//         int newBrightness = breathCosine(now - chgBreathStartMs);
//         if (newBrightness != chgLedBrightness)   // value badli ho tabhi PWM likho
//         {
//             chgLedBrightness = newBrightness;
//             writeChgLed(chgLedBrightness);
//         }
//     }
//     else
//     {
//         // VBUS + STAT = HIGH -> charging complete (Full) -> solid ON
//         chgLedBrightness = 255;
//         chgBreathActive = false;
//         writeChgLed(255);
//     }
// }


// // ================================================================
// // ENTER / EXIT LOW POWER
// // ================================================================

// void enterLowPowerMode()
// {
//     Serial.println("================================");
//     Serial.println("ENTERING LOW POWER MODE");
//     Serial.println("================================");

//     if (bleSendTaskHandle != NULL) vTaskSuspend(bleSendTaskHandle);
//     if (audioQueue != NULL) xQueueReset(audioQueue);

//     stop_pdm();

//     writeLed(0);

//     Serial.println("PDM mic released.");
//     Serial.println("BLE remains active.");
//     Serial.println("SoftDevice automatic sleep will now take over.");

//     powerTransitionPending = false;
// }

// void exitLowPowerMode()
// {
//     Serial.println("================================");
//     Serial.println("EXITING LOW POWER MODE");
//     Serial.println("================================");

//     setup_pdm();

//     if (bleSendTaskHandle != NULL) vTaskResume(bleSendTaskHandle);

//     writeLed(0);
//     ledBrightness = 0;
//     ledFadeAmount = 5;

//     Serial.println("PDM mic restarted.");
//     Serial.println("Normal operation restored.");

//     wakeRequested = false;
// }


// // ================================================================
// // CHARGER LAGNE PAR AUTO SLEEP
// // (charger hatne par auto-wake NAHI — sirf double tap se wake)
// // ================================================================

// #define CHARGER_DEBOUNCE_MS  500   // charger state itni der stable rahe tabhi maano

// void handleChargerSleep()
// {
//     static bool chargerState  = false;   // last confirmed charger state
//     static bool changePending = false;
//     static unsigned long changeStartMs = 0;

//     bool vbusNow = isVbusPresent();
//     unsigned long now = millis();

//     // State same hai -> kuch nahi karna
//     if (vbusNow == chargerState)
//     {
//         changePending = false;
//         return;
//     }

//     // State badli -> thodi der stable rehne do (connector ka jhatka ignore)
//     if (!changePending)
//     {
//         changePending = true;
//         changeStartMs = now;
//         return;
//     }
//     if (now - changeStartMs < CHARGER_DEBOUNCE_MS) return;

//     changePending = false;
//     chargerState = vbusNow;

//     if (chargerState)
//     {
//         // ---- CHARGER LAGA -> SLEEP ----
//         Serial.println("CHARGER CONNECTED -> SLEEP");
//         if (!lowPowerMode)
//         {
//             lowPowerMode = true;
//             powerTransitionPending = true;
//         }
//     }
//     else
//     {
//         // ---- CHARGER HATA -> sleep mein hi raho, double tap ka wait ----
//         Serial.println("CHARGER REMOVED -> double tap to wake");
//     }
// }


// // ================================================================
// // SETUP
// // ================================================================

// void setup()
// {
//     Serial.begin(115200);
//     delay(500);

//     Serial.println();
//     Serial.println("================================");
//     Serial.println("AURA PENDANT (XIAO nRF52840 Sense)");
//     Serial.println("BLE + PDM AUDIO + BATTERY");
//     Serial.println("APK LOW-POWER CONTROL");
//     Serial.println("================================");

//     // ------------------------------------------------------------
//     // LED
//     // ------------------------------------------------------------

//     pinMode(LED_PIN, OUTPUT);
//     writeLed(0);
//     ledBrightness = 0;
//     ledFadeAmount = 5;

//     // ------------------------------------------------------------
//     // CHARGING STATUS LED (D3)
//     // ------------------------------------------------------------

//     pinMode(CHG_LED_PIN, OUTPUT);
//     writeChgLed(0);

//     pinMode(CHG_STAT_PIN, INPUT);

//     pinMode(CHG_CTRL_PIN, OUTPUT);
//     digitalWrite(CHG_CTRL_PIN, HIGH);   // Fast Charge enable
//     Serial.println("Fast charging enabled (CHG_CTRL = HIGH).");

//     // ------------------------------------------------------------
//     // TOUCH
//     // ------------------------------------------------------------

//     configureTouchWakeup();
//     delay(1000);

//     // ------------------------------------------------------------
//     // ADC
//     // ------------------------------------------------------------

//     pinMode(VBAT_ENABLE, OUTPUT);
//     digitalWrite(VBAT_ENABLE, HIGH);   // start disabled
//     analogReadResolution(12);          // 0-4095, ESP32 code ke jaisa

//     // ------------------------------------------------------------
//     // RANDOM SEED (uECC RNG ke liye)
//     // ------------------------------------------------------------

//     randomSeed(analogRead(PIN_VBAT) ^ micros());
//     uECC_set_rng(&uecc_rng);

//     // ------------------------------------------------------------
//     // FAST PAIR KEY
//     // ------------------------------------------------------------


//     uint8_t myKey[ANTISPOOF_PRIVKEY_LEN] = {0x73, 0xD5, 0x54, 0xC4, 0x58, 0x53, 0xCA, 0x3A, 0xCD, 0x42, 0x5B, 0x25, 0xA6, 0xF9, 0xF2, 0x7B, 0xF4, 0xAD, 0x22, 0x50, 0x0C, 0x55, 0x28, 0x76, 0x3F, 0xDA, 0x98, 0x87, 0xD1, 0xBB, 0x92, 0x56};
//     provision_fastpair_key(myKey, ANTISPOOF_PRIVKEY_LEN);


//     fastPairKeyLoaded = load_fastpair_key();

//     // ------------------------------------------------------------
//     // BATTERY FILTER INIT
//     // ------------------------------------------------------------

//     Serial.println("Initializing battery filter...");
//     for (int i = 0; i < FILTER_SAMPLES; i++)
//     {
//         getBatteryPercentage();
//         delay(10);
//     }

//     // ------------------------------------------------------------
//     // PDM MIC
//     // ------------------------------------------------------------

//     setup_pdm();

//     // ------------------------------------------------------------
//     // BLE
//     // ------------------------------------------------------------

//     setup_ble();

//     // ------------------------------------------------------------
//     // AUDIO QUEUE
//     // ------------------------------------------------------------

//     audioQueue = xQueueCreate(24, sizeof(AudioChunk));
//     if (audioQueue == NULL)
//     {
//         Serial.println("ERROR: Audio queue creation failed!");
//     }

   
//     xTaskCreate(
//         bleSendTask,
//         "ble_send",
//         4096,
//         NULL,
//         1,
//         &bleSendTaskHandle
//     );

//     Serial.println();
//     Serial.println("================================");
//     Serial.println("LIVE STREAMING MODE READY");
//     Serial.println("APK / TOUCH POWER CONTROL:");
//     Serial.println("  SLEEP -> Low Power Mode");
//     Serial.println("  WAKE  -> Normal Mode");
//     Serial.println("  TOUCH -> Toggle Sleep/Wake");
//     Serial.println("================================");
// }


// // ================================================================
// // LOOP
// // ================================================================

// void loop()
// {
//     unsigned long currentMillis = millis();

//     handleTouchControl();
//     handleChargerSleep();
//     updateLedBreathing();
//     updateChargeLed();

    
//     if (deviceConnected && !mtuDebugPrinted && (currentMillis - connectTimestamp > 3000))
//     {
//         BLEConnection* mtuConn = Bluefruit.Connection(activeConnHandle);
//         if (mtuConn != NULL)
//         {
//             Serial.println("================================");
//             Serial.printf("[DEBUG] Negotiated MTU after connect: %d bytes\n", mtuConn->getMtu());
//             Serial.println("================================");
//             mtuDebugPrinted = true;
//         }
//     }

//     if (lowPowerMode && powerTransitionPending)
//     {
//         enterLowPowerMode();
//     }

//     if (!lowPowerMode && wakeRequested)
//     {
//         exitLowPowerMode();
//     }

//     if (currentMillis - lastBatteryCheck >= BATTERY_INTERVAL)
//     {
//         lastBatteryCheck = currentMillis;

//         uint8_t batPercent = getBatteryPercentage();

//         if (deviceConnected)
//         {
//             blebas.write(batPercent);
//             blebas.notify(batPercent);
//             Serial.println("Battery level notified to client.");

//             BLEConnection* dbgConn = Bluefruit.Connection(activeConnHandle);
//             if (dbgConn != NULL)
//             {
//                 Serial.printf("[DEBUG] Current negotiated MTU: %d bytes\n", dbgConn->getMtu());
//             }

//             Serial.printf("[DEBUG] Audio chunks dropped: %lu\n", (unsigned long)audioChunksDropped);
//         }
//     }

//     if (lowPowerMode)
//     {
        
//         delay(100);
//         return;
//     }

//     delay(10);
// }

























#include <Arduino.h>
#include <bluefruit.h>
#include <PDM.h>

#include <Adafruit_LittleFS.h>
#include <InternalFileSystem.h>
using namespace Adafruit_LittleFS_Namespace;

#include <Crypto.h>
#include <SHA256.h>
#include <AES.h>
#include <uECC.h>


// ================================================================
// CUSTOM BLE SERVICE (audio + text) — same UUIDs as original
// ================================================================

#define SERVICE_UUID   "12345678-1234-1234-1234-123456789abc"
#define AUDIO_UUID     "12345678-1234-1234-1234-123456789abd"
#define TEXT_UUID      "12345678-1234-1234-1234-123456789abe"

BLEService        customService(SERVICE_UUID);
BLECharacteristic pAudioCharacteristic(AUDIO_UUID);
BLECharacteristic pTextCharacteristic(TEXT_UUID);

volatile bool deviceConnected = false;
volatile uint16_t activeConnHandle = BLE_CONN_HANDLE_INVALID;
volatile unsigned long connectTimestamp = 0;
volatile bool mtuDebugPrinted = false;


// ================================================================
// AUDIO
// ================================================================

#define AUDIO_CHUNK_PAYLOAD 244   // was 90: 3 notifications per 512-byte chunk instead of 6 (AuraONE throughput fix 2026-12-05)


// ================================================================
// BATTERY SERVICE (Adafruit's built-in Battery Service helper)
// ================================================================

BLEBas blebas;

// XIAO nRF52840 (Sense) onboard battery-read pin + enable pin.
// VBAT_ENABLE must be pulled LOW to close the resistor-divider
// read circuit before analogRead(PIN_VBAT).
#ifndef PIN_VBAT
#define PIN_VBAT P0_31
#endif
#ifndef VBAT_ENABLE
#define VBAT_ENABLE P0_14  // some cores name this P0_14 / VBAT_ENABLE
#endif

unsigned long lastBatteryCheck = 0;
const unsigned long BATTERY_INTERVAL = 10000;


// ================================================================
// BATTERY FILTER
// ================================================================

#define FILTER_SAMPLES 30
uint16_t adcSamplesHistory[FILTER_SAMPLES] = {0};
int historyIndex = 0;
bool historyFull = false;


// ================================================================
// GOOGLE FAST PAIR
// ================================================================

#define FASTPAIR_SERVICE_UUID_16   0xFE2C

#define MODEL_ID_CHAR_UUID \
        "FE2C1233-8366-4814-8EB0-01DE32100BEA"

#define KEYBASED_PAIRING_CHAR_UUID \
        "FE2C1234-8366-4814-8EB0-01DE32100BEA"

#define PASSKEY_CHAR_UUID \
        "FE2C1235-8366-4814-8EB0-01DE32100BEA"

#define ACCOUNTKEY_CHAR_UUID \
        "FE2C1236-8366-4814-8EB0-01DE32100BEA"

const uint8_t MODEL_ID[3] = { 0x23, 0xD0, 0xBB };

BLEService        fastPairService(FASTPAIR_SERVICE_UUID_16);
BLECharacteristic pModelIdChar(MODEL_ID_CHAR_UUID);
BLECharacteristic pKeyBasedPairingChar(KEYBASED_PAIRING_CHAR_UUID);
BLECharacteristic pPasskeyChar(PASSKEY_CHAR_UUID);
BLECharacteristic pAccountKeyChar(ACCOUNTKEY_CHAR_UUID);

#define ANTISPOOF_PRIVKEY_LEN 32
uint8_t antiSpoofingPrivateKey[ANTISPOOF_PRIVKEY_LEN];
bool fastPairKeyLoaded = false;


// ================================================================
// PDM MICROPHONE (onboard MP34DT05, INMP441 ki jagah)
// ================================================================

#define SAMPLE_RATE   16000
#define CHUNK_SIZE    512     // bytes (256 x int16 samples)

struct AudioChunk
{
    uint8_t data[CHUNK_SIZE];
    size_t len;
    uint32_t captureUs;   
};

QueueHandle_t audioQueue = NULL;
TaskHandle_t  bleSendTaskHandle = NULL;

static int16_t pdmRawBuffer[CHUNK_SIZE / 2];
volatile bool pdmRunning = false;


// ================================================================
// POWER MANAGEMENT
// ================================================================

volatile bool lowPowerMode = false;
volatile bool powerTransitionPending = false;
volatile bool wakeRequested = false;




// ================================================================
// TOUCH CONTROL
// ================================================================

#define TOUCH_PIN D1        // TTP223 OUT -> XIAO D1 se connect karein
#define TOUCH_ACTIVE HIGH

volatile bool touchWakeArmed = true;
volatile bool touchControlEnabled = false;   
unsigned long lastTouchEvent = 0;
const unsigned long TOUCH_DEBOUNCE_MS = 300;

// ---- DOUBLE TAP DETECTION (naya) ----
#define DOUBLE_TAP_WINDOW_MS    600   // dono taps ke beech max gap
#define TAP_DEBOUNCE_MS         80    // ek hi tap ke glitch ignore
#define DOUBLE_TAP_COOLDOWN_MS  800   // toggle ke baad itni der naye taps ignore

volatile uint8_t       tapCount = 0;
volatile unsigned long firstTapMs = 0;
volatile unsigned long lastTapMs = 0;
volatile unsigned long lastDoubleTapMs = 0;
volatile bool          doubleTapDetected = false;


// ================================================================
// LED
// ================================================================

// XIAO nRF52840 Sense ka onboard LED (LED_BUILTIN) active-LOW hota hai.
#define LED_PIN D2
#define LED_ACTIVE_LOW false


int ledBrightness = -10;
int ledFadeAmount = 5;
unsigned long lastLedUpdate = 0;
const unsigned long LED_FADE_INTERVAL = 100;

void writeLed(int brightness)
{
    int duty = LED_ACTIVE_LOW ? (255 - brightness) : brightness;
    analogWrite(LED_PIN, duty);
}


// ================================================================
// CHARGING STATUS LED (D3)
// ================================================================
#define CHG_LED_PIN   D3
#define CHG_STAT_PIN  NRF_GPIO_PIN_MAP(0, 17)   // BQ25101 STAT: LOW = Charging, HIGH = Full/Idle
#define CHG_CTRL_PIN  NRF_GPIO_PIN_MAP(0, 13)   // BQ25101 CHG_CTRL: HIGH = Fast Charge, LOW = Std Charge

int chgLedBrightness = 0;
int chgLedFadeAmount = 5;
unsigned long lastChgLedUpdate = 0;

void writeChgLed(int brightness)
{
    analogWrite(CHG_LED_PIN, brightness);
}

bool isVbusPresent()
{

    return (NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk) != 0;
}


// ================================================================
// FAST PAIR KEY STORAGE (InternalFS ki jagah ESP32 ke Preferences ki)
// ================================================================

void provision_fastpair_key(const uint8_t* key, size_t len)
{
    InternalFS.begin();

    File file(InternalFS);
    file.open("/fp_priv.bin", FILE_O_WRITE);
    file.write(key, len);
    file.close();

    Serial.println("Fast Pair private key stored in InternalFS.");
}

bool load_fastpair_key()
{
    InternalFS.begin();

    File file(InternalFS);
    if (!file.open("/fp_priv.bin", FILE_O_READ))
    {
        Serial.println("WARNING: Fast Pair key not provisioned yet.");
        return false;
    }

    int32_t n = file.read(antiSpoofingPrivateKey, ANTISPOOF_PRIVKEY_LEN);
    file.close();

    if (n != ANTISPOOF_PRIVKEY_LEN)
    {
        Serial.println("WARNING: Fast Pair key length mismatch.");
        return false;
    }

    return true;
}


// ================================================================
// CRYPTO - ECDH (micro-ecc, secp256r1) — mbedtls ecdh ki jagah
// ================================================================

static int uecc_rng(uint8_t* dest, unsigned size)
{
    for (unsigned i = 0; i < size; i++)
    {
        dest[i] = (uint8_t)random(0, 256);
    }
    return 1;
}

bool derive_shared_secret(
    const uint8_t* peerPublicKey65,  // 0x04 || X(32) || Y(32) format
    size_t peerPubLen,
    uint8_t* sharedSecretOut,        // 32 bytes out
    size_t* outLen
)
{
    if (peerPubLen != 65 || peerPublicKey65[0] != 0x04)
    {
        Serial.println("ECDH: unexpected public key format");
        return false;
    }

    // micro-ecc wants raw X||Y (64 bytes), no 0x04 prefix.
    const uint8_t* rawXY = peerPublicKey65 + 1;

    const struct uECC_Curve_t* curve = uECC_secp256r1();

    int ok = uECC_shared_secret(
        rawXY,
        antiSpoofingPrivateKey,
        sharedSecretOut,
        curve
    );

    if (!ok)
    {
        Serial.println("ECDH: shared secret computation failed");
        return false;
    }

    *outLen = 32;
    return true;
}


// ================================================================
// SHA256 (Crypto library)
// ================================================================

void sha256_hash(const uint8_t* data, size_t len, uint8_t out[32])
{
    SHA256 sha;
    sha.reset();
    sha.update(data, len);
    sha.finalize(out, 32);
}


// ================================================================
// AES ECB (Crypto library, AES128)
// ================================================================

void aes_ecb_decrypt(const uint8_t key[16], const uint8_t in[16], uint8_t out[16])
{
    AES128 aes;
    aes.setKey(key, 16);
    aes.decryptBlock(out, in);
}

void aes_ecb_encrypt(const uint8_t key[16], const uint8_t in[16], uint8_t out[16])
{
    AES128 aes;
    aes.setKey(key, 16);
    aes.encryptBlock(out, in);
}


// ================================================================
// BATTERY
// ================================================================

volatile uint8_t lastBatteryPercent = 0;   
static bool batteryFullLatched = false;    

uint8_t getBatteryPercentage()
{
    digitalWrite(VBAT_ENABLE, LOW);   // divider circuit close karo
    delayMicroseconds(200);

    uint32_t currentSum = 0;
    for (int i = 0; i < 15; i++)
    {
        currentSum += analogRead(PIN_VBAT);
        delayMicroseconds(500);
    }

    uint16_t currentAverageSample = currentSum / 15;

    adcSamplesHistory[historyIndex] = currentAverageSample;
    historyIndex = (historyIndex + 1) % FILTER_SAMPLES;
    if (historyIndex == 0) historyFull = true;

    uint32_t totalHistorySum = 0;
    int samplesCount = historyFull ? FILTER_SAMPLES : historyIndex;
    if (samplesCount <= 0) samplesCount = 1;

    for (int i = 0; i < samplesCount; i++)
    {
        totalHistorySum += adcSamplesHistory[i];
    }

    float rawValue = (float)totalHistorySum / samplesCount;


const float ADC_REF_VOLTAGE = 3.6f;
const float DIVIDER_RATIO   = 2.9608f;
const float ADC_CALIBRATION = 1.022f;


    float pinVoltage = ((rawValue * ADC_REF_VOLTAGE) / 4095.0f) * ADC_CALIBRATION;
    float batteryVoltage = pinVoltage * DIVIDER_RATIO;

    int percentage;

    if (batteryVoltage >= 4.20f) percentage = 100;
    else if (batteryVoltage >= 4.15f) percentage = 95 + (int)(((batteryVoltage - 4.15f) / 0.05f) * 5.0f);
    else if (batteryVoltage >= 4.10f) percentage = 90 + (int)(((batteryVoltage - 4.10f) / 0.05f) * 5.0f);
    else if (batteryVoltage >= 4.00f) percentage = 80 + (int)(((batteryVoltage - 4.00f) / 0.10f) * 10.0f);
    else if (batteryVoltage >= 3.90f) percentage = 65 + (int)(((batteryVoltage - 3.90f) / 0.10f) * 15.0f);
    else if (batteryVoltage >= 3.80f) percentage = 45 + (int)(((batteryVoltage - 3.80f) / 0.10f) * 20.0f);
    else if (batteryVoltage >= 3.70f) percentage = 25 + (int)(((batteryVoltage - 3.70f) / 0.10f) * 20.0f);
    else if (batteryVoltage >= 3.60f) percentage = 10 + (int)(((batteryVoltage - 3.60f) / 0.10f) * 15.0f);
    else if (batteryVoltage >= 3.30f) percentage = (int)(((batteryVoltage - 3.30f) / 0.30f) * 10.0f);
    else percentage = 0;

    if (percentage > 100) percentage = 100;
    if (percentage < 0) percentage = 0;

    // Charger laga hone par ek baar 100% reach ho jaaye to usi charge
    // session ke andar latch kar do — warna ADC/voltage noise ki wajah
    // se 100% se 99%/98% par bounce karta rehta hai jabki charger
    // abhi bhi laga hua hai. Charger nikalte hi latch reset ho jaata
    // hai taaki agli baar sahi se fresh reading le.
    bool vbusPresentNow = isVbusPresent();

    if (!vbusPresentNow)
    {
        batteryFullLatched = false;
    }
    else if (percentage >= 100)
    {
        batteryFullLatched = true;
    }

    if (batteryFullLatched && vbusPresentNow)
    {
        percentage = 100;
    }

    digitalWrite(VBAT_ENABLE, HIGH);  // divider band karke leakage current bachao

    Serial.printf(
        "[BATTERY] Raw ADC: %.1f | Battery: %.2fV | %d%%\n",
        rawValue, batteryVoltage, percentage
    );

    lastBatteryPercent = (uint8_t)percentage;

    return (uint8_t)percentage;
}


// ================================================================
// BLE CONNECT / DISCONNECT CALLBACKS
// ================================================================

void connect_callback(uint16_t conn_handle)
{
    deviceConnected = true;
    activeConnHandle = conn_handle;
    connectTimestamp = millis();
    mtuDebugPrinted = false;
    Serial.println("Client Connected");


    BLEConnection* conn = Bluefruit.Connection(conn_handle);
    if (conn != NULL)
    {
        conn->requestMtuExchange(247);
        conn->requestDataLengthUpdate();
        Serial.println("Requested MTU exchange (247) + data length update.");
    }
}

void disconnect_callback(uint16_t conn_handle, uint8_t reason)
{
    deviceConnected = false;
    activeConnHandle = BLE_CONN_HANDLE_INVALID;
    Serial.println("Client Disconnected");

}


// ================================================================
// TEXT / APK CALLBACK
// ================================================================

void text_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
{
    if (len == 0) return;


    char buf[65];
    size_t copyLen = (len < sizeof(buf) - 1) ? len : (sizeof(buf) - 1);
    memcpy(buf, data, copyLen);
    buf[copyLen] = '\0';

    String value(buf);
    value.trim();

    Serial.print("BLE command received: [");
    Serial.print(value);
    Serial.println("]");

    if (value.equalsIgnoreCase("SLEEP"))
    {
        Serial.println("SLEEP command received.");
        if (!lowPowerMode)
        {
            lowPowerMode = true;
            powerTransitionPending = true;
            Serial.println("Entering low-power mode...");
        }
        return;
    }

    if (value.equalsIgnoreCase("WAKE"))
    {
        Serial.println("WAKE command received.");
        if (lowPowerMode)
        {
            lowPowerMode = false;
            wakeRequested = true;
            Serial.println("Leaving low-power mode...");
        }
        return;
    }

    if (value.equalsIgnoreCase("TOUCH_ON"))
    {
        touchControlEnabled = true;
        Serial.println("Touch control ENABLED.");
        return;
    }

    if (value.equalsIgnoreCase("TOUCH_OFF"))
    {
        touchControlEnabled = false;
        Serial.println("Touch control DISABLED.");
        return;
    }

    Serial.print("Transcription Update: ");
    Serial.println(value.c_str());
}


// ================================================================
// FAST PAIR - KEY BASED PAIRING
// ================================================================

void keybased_pairing_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
{
    if (!fastPairKeyLoaded)
    {
        Serial.println("ERROR: Fast Pair key not loaded.");
        return;
    }

    Serial.printf("KeyBasedPairing write received, %d bytes\n", len);

    if (len < (16 + 65))
    {
        Serial.println("ERROR: Unexpected payload length.");
        return;
    }

    const uint8_t* encryptedRequest = data;
    const uint8_t* peerPublicKey = data + 16;
    size_t peerPubLen = 65;

    uint8_t sharedSecret[32];
    size_t sharedLen = 0;

    if (!derive_shared_secret(peerPublicKey, peerPubLen, sharedSecret, &sharedLen))
    {
        Serial.println("ERROR: ECDH failed.");
        return;
    }

    uint8_t aesKey[32];
    sha256_hash(sharedSecret, sharedLen, aesKey);

    uint8_t decrypted[16];
    aes_ecb_decrypt(aesKey, encryptedRequest, decrypted);

    Serial.print("Decrypted request type byte: 0x");
    Serial.println(decrypted[0], HEX);

    uint8_t response[16] = {0};
    response[0] = 0x01;

    uint8_t encryptedResponse[16];
    aes_ecb_encrypt(aesKey, response, encryptedResponse);

    pKeyBasedPairingChar.notify(encryptedResponse, 16);

    Serial.println("Key-based Pairing response sent.");
}


// ================================================================
// FAST PAIR - PASSKEY
// ================================================================

void passkey_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
{
    Serial.printf("Passkey characteristic write, %d bytes\n", len);
}


// ================================================================
// FAST PAIR - ACCOUNT KEY
// ================================================================

void accountkey_write_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len)
{
    if (len != 16)
    {
        Serial.println("ERROR: Unexpected Account Key length.");
        return;
    }

    Serial.println("Account Key received, storing to InternalFS.");

    InternalFS.begin();
    File file(InternalFS);
    file.open("/fp_account0.bin", FILE_O_WRITE);
    file.write(data, 16);
    file.close();
}



static uint8_t pdmStagingBuffer[CHUNK_SIZE];
static size_t  pdmStagingLen = 0;


// ================================================================
// AUDIO CLEANUP (naya) — sirf DC / low hum hatata hai, voice ko nahi chhedta
// ================================================================

// High-pass filter: DC offset aur low "thump/hum" hatata hai (~80 Hz se neeche)
#define AUDIO_HPF_ALPHA         0.969f

// Mic start hone ke baad shuru ka itna audio phenk do (startup pop)
#define PDM_STARTUP_DISCARD_MS  150

// ---- VOLUME ----
// Mic ka hardware gain (nRF52 PDM): 0x28 = 0 dB, har +1 = +0.5 dB
//   0x28 =  0 dB | 0x32 = +5 dB | 0x3C = +10 dB | 0x46 = +15 dB | 0x50 = +20 dB (max)
#define MIC_PDM_GAIN            0x3C

// Extra digital volume (1.0 = koi badlav nahi, 2.0 = double)
#define AUDIO_DIGITAL_GAIN      1.0f

// Limiter: is level ke upar awaz dheere-dheere dabti hai (phatne/crackle se bachav)
#define AUDIO_LIMIT_LEVEL       26000.0f

static float    hpfPrevIn  = 0.0f;
static float    hpfPrevOut = 0.0f;
static uint32_t pdmStartMs = 0;

volatile uint32_t audioChunksDropped = 0;   // debug: queue full hone par kitne chunk gire

static void resetAudioFilters()
{
    hpfPrevIn  = 0.0f;
    hpfPrevOut = 0.0f;
}

static void cleanAudio(int16_t* samples, size_t count)
{
    for (size_t i = 0; i < count; i++)
    {
        float x = (float)samples[i];

        // --- High-pass (DC blocker) ---
        float y = AUDIO_HPF_ALPHA * (hpfPrevOut + x - hpfPrevIn);
        hpfPrevIn  = x;
        hpfPrevOut = y;

        // --- Volume + soft limiter ---
        float out = y * AUDIO_DIGITAL_GAIN;

        if (out >  AUDIO_LIMIT_LEVEL) out =  AUDIO_LIMIT_LEVEL + (out - AUDIO_LIMIT_LEVEL) * 0.2f;
        if (out < -AUDIO_LIMIT_LEVEL) out = -AUDIO_LIMIT_LEVEL + (out + AUDIO_LIMIT_LEVEL) * 0.2f;

        if (out > 32767.0f)  out = 32767.0f;
        if (out < -32768.0f) out = -32768.0f;

        samples[i] = (int16_t)out;
    }
}

void onPDMdata()
{
    int bytesAvailable = PDM.available();
    if (bytesAvailable <= 0) return;

    if (bytesAvailable > (int)sizeof(pdmRawBuffer))
    {
        bytesAvailable = sizeof(pdmRawBuffer);
    }

    PDM.read(pdmRawBuffer, bytesAvailable);

    if (lowPowerMode || !pdmRunning)
    {
        pdmStagingLen = 0;   
        return;
    }

    // Mic start hone ke turant baad ka audio phenk do (pop/click)
    if (millis() - pdmStartMs < PDM_STARTUP_DISCARD_MS)
    {
        pdmStagingLen = 0;
        return;
    }

    cleanAudio(pdmRawBuffer, (size_t)bytesAvailable / 2);

    const uint8_t* src = (const uint8_t*)pdmRawBuffer;
    size_t srcLen = (size_t)bytesAvailable;
    size_t srcOffset = 0;

    while (srcOffset < srcLen)
    {
        size_t spaceLeft = CHUNK_SIZE - pdmStagingLen;
        size_t copyNow = (srcLen - srcOffset < spaceLeft)
                         ? (srcLen - srcOffset)
                         : spaceLeft;

        memcpy(pdmStagingBuffer + pdmStagingLen, src + srcOffset, copyNow);
        pdmStagingLen += copyNow;
        srcOffset += copyNow;

        if (pdmStagingLen == CHUNK_SIZE)
        {
            AudioChunk chunk;
            chunk.len = CHUNK_SIZE;
            chunk.captureUs = micros();   
            memcpy(chunk.data, pdmStagingBuffer, CHUNK_SIZE);
            pdmStagingLen = 0;

            if (audioQueue != NULL)
            {
                // PDM callback interrupt se chalta hai -> FromISR wale functions
                BaseType_t woken = pdFALSE;

                if (xQueueSendFromISR(audioQueue, &chunk, &woken) != pdTRUE)
                {
                    static AudioChunk discard;
                    xQueueReceiveFromISR(audioQueue, &discard, &woken);
                    xQueueSendFromISR(audioQueue, &chunk, &woken);
                    audioChunksDropped++;
                }

                portYIELD_FROM_ISR(woken);
            }
        }
    }
}

bool setup_pdm()
{
    Serial.println("Starting PDM mic...");

    pdmStagingLen = 0; 
    resetAudioFilters();
    pdmStartMs = millis();

    PDM.onReceive(onPDMdata);
    PDM.setBufferSize(CHUNK_SIZE);
    PDM.setGain(MIC_PDM_GAIN);   // mic volume

    if (!PDM.begin(1, SAMPLE_RATE))   // mono, 16 kHz
    {
        Serial.println("PDM init failed!");
        pdmRunning = false;
        return false;
    }

    pdmRunning = true;
    Serial.println("PDM mic started.");
    return true;
}

void stop_pdm()
{
    if (!pdmRunning) return;

    Serial.println("Stopping PDM mic for low power...");
    PDM.end();
    pdmRunning = false;
    Serial.println("PDM mic stopped.");
}


// ================================================================
// BLE SETUP
// ================================================================

void setup_ble()
{
   
    Bluefruit.configPrphBandwidth(BANDWIDTH_MAX);

    Bluefruit.configPrphConn(
        247,                                  // max MTU we'll support
        12,                                   // event length 12 x 1.25 ms = 15 ms (was BLE_GAP_EVENT_LENGTH_MIN = 2.5 ms:
                                              // ~2.4 notifications per event, 43% of the audio reached the phone,
                                              // queue overflow dropped the rest - AuraONE throughput fix 2026-12-05)
        20,                                   // bigger HVN notify queue (was: default ~5)
        1                                     // max peripheral connections
    );

   
    Bluefruit.Periph.setConnInterval(6, 12); // 7.5ms - 15ms

   

    Bluefruit.begin();
    Bluefruit.autoConnLed(false);   // onboard blue LED ka auto blink/connect indicator band karo
    Bluefruit.setTxPower(4);
    Bluefruit.setName("Aura Pendant");

    Bluefruit.Periph.setConnectCallback(connect_callback);
    Bluefruit.Periph.setDisconnectCallback(disconnect_callback);

    // ------------------------------------------------------------
    // CUSTOM SERVICE
    // ------------------------------------------------------------

    customService.begin();

    pAudioCharacteristic.setProperties(CHR_PROPS_NOTIFY);
    pAudioCharacteristic.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
    pAudioCharacteristic.setMaxLen(AUDIO_CHUNK_PAYLOAD);
    pAudioCharacteristic.begin();

    pTextCharacteristic.setProperties(CHR_PROPS_WRITE);
    pTextCharacteristic.setPermission(SECMODE_NO_ACCESS, SECMODE_OPEN);
    pTextCharacteristic.setMaxLen(64);
    pTextCharacteristic.setWriteCallback(text_write_callback);
    pTextCharacteristic.begin();

    // ------------------------------------------------------------
    // BATTERY SERVICE (Adafruit built-in helper — 0x180F/0x2A19)
    // ------------------------------------------------------------

    blebas.begin();
    blebas.write(getBatteryPercentage());

    // ------------------------------------------------------------
    // FAST PAIR SERVICE
    // ------------------------------------------------------------

    fastPairService.begin();

    pModelIdChar.setProperties(CHR_PROPS_READ);
    pModelIdChar.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
    pModelIdChar.setFixedLen(3);
    pModelIdChar.begin();
    pModelIdChar.write(MODEL_ID, 3);

    pKeyBasedPairingChar.setProperties(CHR_PROPS_WRITE | CHR_PROPS_NOTIFY);
    pKeyBasedPairingChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    pKeyBasedPairingChar.setMaxLen(81);
    pKeyBasedPairingChar.setWriteCallback(keybased_pairing_write_callback);
    pKeyBasedPairingChar.begin();

    pPasskeyChar.setProperties(CHR_PROPS_WRITE | CHR_PROPS_NOTIFY);
    pPasskeyChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    pPasskeyChar.setMaxLen(16);
    pPasskeyChar.setWriteCallback(passkey_write_callback);
    pPasskeyChar.begin();

    pAccountKeyChar.setProperties(CHR_PROPS_WRITE);
    pAccountKeyChar.setPermission(SECMODE_NO_ACCESS, SECMODE_OPEN);
    pAccountKeyChar.setMaxLen(16);
    pAccountKeyChar.setWriteCallback(accountkey_write_callback);
    pAccountKeyChar.begin();

    // ------------------------------------------------------------
    // ADVERTISING
    // ------------------------------------------------------------

    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);

    // Fast Pair service-data: type 0x16, UUID16 (LE) + Model ID (3 bytes)
    uint8_t fpAdvData[6];
    fpAdvData[0] = (uint8_t)(FASTPAIR_SERVICE_UUID_16 & 0xFF);
    fpAdvData[1] = (uint8_t)(FASTPAIR_SERVICE_UUID_16 >> 8);
    fpAdvData[2] = MODEL_ID[0];
    fpAdvData[3] = MODEL_ID[1];
    fpAdvData[4] = MODEL_ID[2];
    Bluefruit.Advertising.addData(BLE_GAP_AD_TYPE_SERVICE_DATA, fpAdvData, 5);

    Bluefruit.Advertising.addTxPower();
    Bluefruit.Advertising.addService(customService);

   
    Bluefruit.ScanResponse.addName();

    Bluefruit.Advertising.restartOnDisconnect(true);
    Bluefruit.Advertising.setInterval(32, 244);
    Bluefruit.Advertising.setFastTimeout(30);
    Bluefruit.Advertising.start(0);

    Serial.println("Advertising and Services loaded successfully.");
}



#define CHUNK_DURATION_MS  (uint32_t)((CHUNK_SIZE / 2) * 1000UL / SAMPLE_RATE)


#define MIN_SANE_GAP_MS  8
#define MAX_SANE_GAP_MS  40

static uint32_t nextChunkDueMs = 0;
static uint32_t lastCaptureUs = 0;
static bool     haveLastCapture = false;

void bleSendTask(void* pvParameters)
{
    AudioChunk chunk;

    for (;;)
    {
        if (xQueueReceive(audioQueue, &chunk, pdMS_TO_TICKS(100)) == pdTRUE)
        {
            if (lowPowerMode) continue;
            if (!deviceConnected) continue;

           
            uint32_t gapMs = CHUNK_DURATION_MS;   // safe default

            if (haveLastCapture)
            {
                uint32_t gapUs = chunk.captureUs - lastCaptureUs;  // wraparound-safe (unsigned)
                uint32_t candidateMs = gapUs / 1000UL;

                if (candidateMs >= MIN_SANE_GAP_MS && candidateMs <= MAX_SANE_GAP_MS)
                {
                    gapMs = candidateMs;
                }
               
            }

            lastCaptureUs = chunk.captureUs;
            haveLastCapture = true;

            uint32_t now = millis();

            if (nextChunkDueMs == 0)
            {
                nextChunkDueMs = now;   // pehla chunk turant bhejo
            }

            if (now < nextChunkDueMs)
            {
                vTaskDelay(pdMS_TO_TICKS(nextChunkDueMs - now));
            }
            else if (now > nextChunkDueMs + 100)
            {
                
                nextChunkDueMs = now;
            }

            // --------------------------------------------------------
          
            size_t maxPayload = AUDIO_CHUNK_PAYLOAD;

            BLEConnection* conn = Bluefruit.Connection(activeConnHandle);
            if (conn != NULL)
            {
                uint16_t mtu = conn->getMtu();
                size_t usable = (mtu > 3) ? (size_t)(mtu - 3) : 20;
                if (usable < maxPayload) maxPayload = usable;
            }
            else
            {
                maxPayload = 20;   // safe fallback = default un-negotiated MTU
            }

            size_t offset = 0;

            while (offset < chunk.len)
            {
                if (!deviceConnected || lowPowerMode) break;

                size_t currentLen =
                    (chunk.len - offset < maxPayload)
                    ? (chunk.len - offset)
                    : maxPayload;

                bool sent = pAudioCharacteristic.notify(chunk.data + offset, currentLen);

                if (!sent)
                {
                    
                    vTaskDelay(pdMS_TO_TICKS(2));
                    continue;
                }

                offset += currentLen;
            }

          
            nextChunkDueMs += gapMs;
        }
    }
}


// ================================================================
// TOUCH SLEEP / WAKE
// ================================================================

// Touch interrupt: har tap ka edge pakadta hai (loop ke delay se miss nahi hota)
void touchTapISR()
{
    unsigned long now = millis();

    if (now - lastTapMs < TAP_DEBOUNCE_MS) return;
    lastTapMs = now;

    if (now - lastDoubleTapMs < DOUBLE_TAP_COOLDOWN_MS) return;

    if (tapCount == 0 || (now - firstTapMs) > DOUBLE_TAP_WINDOW_MS)
    {
        // pehla tap (ya pichla tap bahut purana tha)
        tapCount = 1;
        firstTapMs = now;
    }
    else
    {
        // window ke andar doosra tap -> DOUBLE TAP
        tapCount = 0;
        lastDoubleTapMs = now;
        doubleTapDetected = true;
    }
}

void configureTouchWakeup()
{
    pinMode(TOUCH_PIN, INPUT);
    attachInterrupt(digitalPinToInterrupt(TOUCH_PIN), touchTapISR,
                    (TOUCH_ACTIVE == HIGH) ? RISING : FALLING);
    Serial.println("Touch pin configured (D1). SoftDevice auto-wakes on GPIO activity.");
}

void handleTouchControl()
{
    if (!touchControlEnabled)   // APK se disable kiya hua hai -> touch bilkul ignore
    {
        doubleTapDetected = false;   // purane pending taps discard
        tapCount = 0;
        return;
    }

    // Single tap kuch nahi karta — sirf DOUBLE TAP par toggle
    if (!doubleTapDetected) return;
    doubleTapDetected = false;

    if (!lowPowerMode)
    {
        Serial.println("DOUBLE TAP -> SLEEP");
        lowPowerMode = true;
        powerTransitionPending = true;
    }
    else
    {
        Serial.println("DOUBLE TAP -> WAKE");
        lowPowerMode = false;
        wakeRequested = true;
    }
}


// ================================================================
// SMOOTH COSINE BREATHING (Python wale jaisa)
// 200 steps x 15 ms = 3s fade in + 3s fade out
// millis() based — koi delay nahi, BLE/audio/touch chalte rehte hain
// ================================================================

#define BREATH_STEPS      200
#define BREATH_STEP_MS    15
#define BREATH_PERIOD_MS  (2UL * BREATH_STEPS * BREATH_STEP_MS)   // 6000 ms

int breathCosine(unsigned long elapsedMs)
{
    float t = (float)(elapsedMs % BREATH_PERIOD_MS) / BREATH_PERIOD_MS;   // 0..1
    float b = 255.0f * (1.0f - cosf(2.0f * PI * t)) / 2.0f;              // 0 -> 255 -> 0
    return (int)(b + 0.5f);
}


// ================================================================
// LED BREATHING EFFECT (D2)
// ================================================================

void updateLedBreathing()
{
    static bool breathingActive = false;
    static unsigned long breathStartMs = 0;

    if (lowPowerMode)
    {
        writeLed(0);
        breathingActive = false;   // wake par fir se 0 se shuru ho
        return;
    }

    unsigned long now = millis();

    if (!breathingActive)
    {
        breathingActive = true;
        breathStartMs = now;
    }

    if (now - lastLedUpdate < BREATH_STEP_MS) return;
    lastLedUpdate = now;

    int newBrightness = breathCosine(now - breathStartMs);
    if (newBrightness != ledBrightness)   // value badli ho tabhi PWM likho
    {
        ledBrightness = newBrightness;
        writeLed(ledBrightness);
    }
}


// ================================================================
// CHARGING STATUS LED BREATHING / SOLID (D3)
// ================================================================

void updateChargeLed()
{
    static bool chgBreathActive = false;
    static unsigned long chgBreathStartMs = 0;

    bool vbusPresent = isVbusPresent();

    if (!vbusPresent)
    {
        chgLedBrightness = 0;
        chgBreathActive = false;
        writeChgLed(0);
        return;
    }

    if (lastBatteryPercent >= 100)
    {
        chgLedBrightness = 255;
        chgBreathActive = false;
        writeChgLed(255);
        return;
    }

    bool isCharging = (digitalRead(CHG_STAT_PIN) == LOW);   // Low = Charging

    if (isCharging)
    {
        unsigned long now = millis();

        if (!chgBreathActive)
        {
            chgBreathActive = true;
            chgBreathStartMs = now;
        }

        if (now - lastChgLedUpdate < BREATH_STEP_MS) return;
        lastChgLedUpdate = now;

        int newBrightness = breathCosine(now - chgBreathStartMs);
        if (newBrightness != chgLedBrightness)   // value badli ho tabhi PWM likho
        {
            chgLedBrightness = newBrightness;
            writeChgLed(chgLedBrightness);
        }
    }
    else
    {
        // VBUS + STAT = HIGH -> charging complete (Full) -> solid ON
        chgLedBrightness = 255;
        chgBreathActive = false;
        writeChgLed(255);
    }
}


// ================================================================
// ENTER / EXIT LOW POWER
// ================================================================

void enterLowPowerMode()
{
    Serial.println("================================");
    Serial.println("ENTERING LOW POWER MODE");
    Serial.println("================================");

    if (bleSendTaskHandle != NULL) vTaskSuspend(bleSendTaskHandle);
    if (audioQueue != NULL) xQueueReset(audioQueue);

    stop_pdm();

    writeLed(0);

    Serial.println("PDM mic released.");
    Serial.println("BLE remains active.");
    Serial.println("SoftDevice automatic sleep will now take over.");

    powerTransitionPending = false;
}

void exitLowPowerMode()
{
    Serial.println("================================");
    Serial.println("EXITING LOW POWER MODE");
    Serial.println("================================");

    setup_pdm();

    if (bleSendTaskHandle != NULL) vTaskResume(bleSendTaskHandle);

    writeLed(0);
    ledBrightness = 0;
    ledFadeAmount = 5;

    Serial.println("PDM mic restarted.");
    Serial.println("Normal operation restored.");

    wakeRequested = false;
}


// ================================================================
// CHARGER LAGNE PAR AUTO SLEEP
// (charger hatne par auto-wake NAHI — sirf double tap se wake)
// ================================================================

#define CHARGER_DEBOUNCE_MS  500   // charger state itni der stable rahe tabhi maano

void handleChargerSleep()
{
    static bool chargerState  = false;   // last confirmed charger state
    static bool changePending = false;
    static unsigned long changeStartMs = 0;

    bool vbusNow = isVbusPresent();
    unsigned long now = millis();

    // State same hai -> kuch nahi karna
    if (vbusNow == chargerState)
    {
        changePending = false;
        return;
    }

    // State badli -> thodi der stable rehne do (connector ka jhatka ignore)
    if (!changePending)
    {
        changePending = true;
        changeStartMs = now;
        return;
    }
    if (now - changeStartMs < CHARGER_DEBOUNCE_MS) return;

    changePending = false;
    chargerState = vbusNow;

    if (chargerState)
    {
        // ---- CHARGER LAGA -> SLEEP ----
        Serial.println("CHARGER CONNECTED -> SLEEP");
        if (!lowPowerMode)
        {
            lowPowerMode = true;
            powerTransitionPending = true;
        }
    }
    else
    {
        // ---- CHARGER HATA -> sleep mein hi raho, double tap ka wait ----
        Serial.println("CHARGER REMOVED -> double tap to wake");
    }
}


// ================================================================
// SETUP
// ================================================================

void setup()
{
    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("================================");
    Serial.println("AURA PENDANT (XIAO nRF52840 Sense)");
    Serial.println("BLE + PDM AUDIO + BATTERY");
    Serial.println("APK LOW-POWER CONTROL");
    Serial.println("================================");

    // ------------------------------------------------------------
    // LED
    // ------------------------------------------------------------

    pinMode(LED_PIN, OUTPUT);
    writeLed(0);
    ledBrightness = 0;
    ledFadeAmount = 5;

    // ------------------------------------------------------------
    // CHARGING STATUS LED (D3)
    // ------------------------------------------------------------

    pinMode(CHG_LED_PIN, OUTPUT);
    writeChgLed(0);

    pinMode(CHG_STAT_PIN, INPUT);

    pinMode(CHG_CTRL_PIN, OUTPUT);
    digitalWrite(CHG_CTRL_PIN, HIGH);   // Fast Charge enable
    Serial.println("Fast charging enabled (CHG_CTRL = HIGH).");

    // ------------------------------------------------------------
    // TOUCH
    // ------------------------------------------------------------

    configureTouchWakeup();
    delay(1000);

    // ------------------------------------------------------------
    // ADC
    // ------------------------------------------------------------

    pinMode(VBAT_ENABLE, OUTPUT);
    digitalWrite(VBAT_ENABLE, HIGH);   // start disabled
    analogReadResolution(12);          // 0-4095, ESP32 code ke jaisa

    // ------------------------------------------------------------
    // RANDOM SEED (uECC RNG ke liye)
    // ------------------------------------------------------------

    randomSeed(analogRead(PIN_VBAT) ^ micros());
    uECC_set_rng(&uecc_rng);

    // ------------------------------------------------------------
    // FAST PAIR KEY
    // ------------------------------------------------------------


    uint8_t myKey[ANTISPOOF_PRIVKEY_LEN] = {0x73, 0xD5, 0x54, 0xC4, 0x58, 0x53, 0xCA, 0x3A, 0xCD, 0x42, 0x5B, 0x25, 0xA6, 0xF9, 0xF2, 0x7B, 0xF4, 0xAD, 0x22, 0x50, 0x0C, 0x55, 0x28, 0x76, 0x3F, 0xDA, 0x98, 0x87, 0xD1, 0xBB, 0x92, 0x56};
    provision_fastpair_key(myKey, ANTISPOOF_PRIVKEY_LEN);


    fastPairKeyLoaded = load_fastpair_key();

    // ------------------------------------------------------------
    // BATTERY FILTER INIT
    // ------------------------------------------------------------

    Serial.println("Initializing battery filter...");
    for (int i = 0; i < FILTER_SAMPLES; i++)
    {
        getBatteryPercentage();
        delay(10);
    }

    // ------------------------------------------------------------
    // PDM MIC
    // ------------------------------------------------------------

    setup_pdm();

    // ------------------------------------------------------------
    // BLE
    // ------------------------------------------------------------

    setup_ble();

    // ------------------------------------------------------------
    // AUDIO QUEUE
    // ------------------------------------------------------------

    audioQueue = xQueueCreate(24, sizeof(AudioChunk));
    if (audioQueue == NULL)
    {
        Serial.println("ERROR: Audio queue creation failed!");
    }

   
    xTaskCreate(
        bleSendTask,
        "ble_send",
        4096,
        NULL,
        1,
        &bleSendTaskHandle
    );

    Serial.println();
    Serial.println("================================");
    Serial.println("LIVE STREAMING MODE READY");
    Serial.println("APK / TOUCH POWER CONTROL:");
    Serial.println("  SLEEP -> Low Power Mode");
    Serial.println("  WAKE  -> Normal Mode");
    Serial.println("  TOUCH -> Toggle Sleep/Wake");
    Serial.println("================================");
}


// ================================================================
// LOOP
// ================================================================

void loop()
{
    unsigned long currentMillis = millis();

    handleTouchControl();
    handleChargerSleep();
    updateLedBreathing();
    updateChargeLed();

    
    if (deviceConnected && !mtuDebugPrinted && (currentMillis - connectTimestamp > 3000))
    {
        BLEConnection* mtuConn = Bluefruit.Connection(activeConnHandle);
        if (mtuConn != NULL)
        {
            Serial.println("================================");
            Serial.printf("[DEBUG] Negotiated MTU after connect: %d bytes\n", mtuConn->getMtu());
            Serial.println("================================");
            mtuDebugPrinted = true;
        }
    }

    if (lowPowerMode && powerTransitionPending)
    {
        enterLowPowerMode();
    }

    if (!lowPowerMode && wakeRequested)
    {
        exitLowPowerMode();
    }

    if (currentMillis - lastBatteryCheck >= BATTERY_INTERVAL)
    {
        lastBatteryCheck = currentMillis;

        uint8_t batPercent = getBatteryPercentage();

        if (deviceConnected)
        {
            blebas.write(batPercent);
            blebas.notify(batPercent);
            Serial.println("Battery level notified to client.");

            BLEConnection* dbgConn = Bluefruit.Connection(activeConnHandle);
            if (dbgConn != NULL)
            {
                Serial.printf("[DEBUG] Current negotiated MTU: %d bytes\n", dbgConn->getMtu());
            }

            Serial.printf("[DEBUG] Audio chunks dropped: %lu\n", (unsigned long)audioChunksDropped);
        }
    }

    if (lowPowerMode)
    {
        
        delay(100);
        return;
    }

    delay(10);
}
