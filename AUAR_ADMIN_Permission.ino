///////////////////////////////////////////////////////  *********Final code for AuraOne Pendant**************  ///////////////////////////////////////////////////////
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

// ADDED: STATUS characteristic (READ + NOTIFY). The pendant tells the phone
// its state: "<WAKE|SLEEP>;<TOUCH_ON|TOUCH_OFF>;<BAT|CHG|FULL>", sent after
// every app command, whenever that state changes, and ~1.5 s after connect.
#define STATUS_UUID    "12345678-1234-1234-1234-123456789abf"
BLECharacteristic pStatusCharacteristic(STATUS_UUID);

volatile bool deviceConnected = false;
volatile uint16_t activeConnHandle = BLE_CONN_HANDLE_INVALID;
volatile unsigned long connectTimestamp = 0;
volatile bool mtuDebugPrinted = false;
volatile bool statusOnConnectPending = false;   // ADDED: first STATUS after connect


// ================================================================
// AUDIO
// ================================================================

#define AUDIO_CHUNK_PAYLOAD 244   // was 90: 3 notifications per 512-byte chunk instead of 6 (AuraONE throughput fix 2026-12-05)

// AUDIO FIX (2026-12-11): every AUDIO notification starts with one sequence
// byte (wraps at 255); the PCM follows from byte 1. The AuraONE app reads the
// STATUS characteristic as "protocol v2" and then ALWAYS strips byte 0 of each
// audio notification. Without this byte the app threw away one real audio
// byte per packet, the 16-bit samples slid out of line and every recording
// was noise: no live transcript, "no speech" on the server.
#define AUDIO_SEQ_HEADER 1
volatile uint8_t audioSeq = 0;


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
// TAP FIX (2026-12-11): ON by default and saved in /touch.cfg. This sketch
// has the STATUS characteristic, so the AuraONE app treats it as v2+ firmware
// and NO LONGER sends TOUCH_ON on connect (it expects the pendant to remember
// it). With the old default (false, not saved) every double tap was thrown
// away after each boot. TOUCH_OFF from the app is still obeyed and saved.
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
// ADDED: SECURE LINK + NAME / ADVERTISING + SERIAL NUMBER + STATUS
//
//   SECURE LINK (optional, OFF by default): `LOCK ON` over USB, stored in
//   /lock.cfg, applied at the next boot. When ON, AUDIO / TEXT / STATUS
//   need an encrypted + MITM link: the phone pairs with the printed
//   6-digit passkey (`PASSKEY nnnnnn`, /passkey.cfg). Owner lock: once a
//   phone has bonded, any other phone is dropped 8 s after connecting
//   unless it completes the passkey. `UNBOND` forgets every phone.
//
//   NAME: `NAME <text>` (/name.cfg) or DEFAULT_NAME. The scan response
//   carries the name + manufacturer data FF FF A1 <battery %> <flags>
//   (bit0 charging, bit1 full on charger, bit2 named), rebuilt when the
//   battery or power state changes.
//
//   SERIAL NUMBER: `SERIAL AP-XXXXXX` (/serial.cfg); without one the unit
//   derives a stable AP- + 6 characters from the chip's FICR DEVICEID.
// ================================================================

#define FW_REVISION   "dev"                 // set your own firmware version here
#define MODEL_NAME    "AuraONE Pendant"
#define DEFAULT_NAME  "AuraONE Pendant"     // advertised when no NAME is set
#define NAME_MAX      22                    // 2+22 name + 2+5 manufacturer data = 31-byte scan response

char  pendantPasskey[7] = "000000";
bool  passkeyLoaded = false;
bool  ownerBonded = false;                  // a phone has completed pairing at least once
bool  lockEnabled = false;                  // secure link, off unless LOCK ON
unsigned long pendingAuthDeadlineMs = 0;    // unbonded phone must secure the link by this time

char  pendantSerial[13] = "AP-UNSET";
bool  serialDerived = false;
char  chipIdHex[17] = "";
char  pendantName[NAME_MAX + 1] = "";       // "" = unnamed -> DEFAULT_NAME

// VBAT reads high while charging; CHGOFS <mV> takes that back off.
// 0 = off, so the battery reading is unchanged until you set it.
int   chargeOffsetMv = 0;

// Power state, as the charge LED shows it: on battery / charging / full.
#define POWER_BAT  0
#define POWER_CHG  1
#define POWER_FULL 2
volatile uint8_t powerState = POWER_BAT;

int advBattery = -1;                        // what the scan response last carried
int advFlags = -1;

extern volatile uint8_t lastBatteryPercent;   // defined in the BATTERY section below

// ---- small InternalFS helpers (FILE_O_WRITE appends, so remove first) ----

static bool fs_write_small(const char* path, const uint8_t* data, size_t len)
{
    InternalFS.begin();
    InternalFS.remove(path);
    File file(InternalFS);
    if (!file.open(path, FILE_O_WRITE)) return false;
    file.write(data, len);
    file.close();
    return true;
}

static size_t fs_read_small(const char* path, uint8_t* out, size_t cap)
{
    InternalFS.begin();
    File file(InternalFS);
    if (!file.open(path, FILE_O_READ)) return 0;
    int n = file.read(out, cap);
    file.close();
    return (n > 0) ? (size_t)n : 0;
}

bool load_passkey()
{
    uint8_t buf[6];
    if (fs_read_small("/passkey.cfg", buf, 6) != 6) return false;
    for (int i = 0; i < 6; i++) if (buf[i] < '0' || buf[i] > '9') return false;
    memcpy(pendantPasskey, buf, 6);
    pendantPasskey[6] = 0;
    return true;
}

bool save_passkey(const char* six) { return fs_write_small("/passkey.cfg", (const uint8_t*)six, 6); }

void load_serial()
{
    uint8_t buf[12];
    size_t n = fs_read_small("/serial.cfg", buf, 12);
    if (n == 0) return;
    memcpy(pendantSerial, buf, n);
    pendantSerial[n] = 0;
}

bool save_serial(const char* s) { return fs_write_small("/serial.cfg", (const uint8_t*)s, strlen(s)); }

void save_bonded_flag(bool v) { uint8_t b = v ? 1 : 0; fs_write_small("/bonded.cfg", &b, 1); }
bool load_bonded_flag() { uint8_t b = 0; return fs_read_small("/bonded.cfg", &b, 1) == 1 && b == 1; }

void load_lock() { uint8_t b = 0; lockEnabled = fs_read_small("/lock.cfg", &b, 1) == 1 && b == 1; }
void save_lock(bool v) { uint8_t b = v ? 1 : 0; fs_write_small("/lock.cfg", &b, 1); }

void load_charge_offset()
{
    uint8_t b[2];
    if (fs_read_small("/chgofs.cfg", b, 2) == 2) chargeOffsetMv = b[0] | (b[1] << 8);
    if (chargeOffsetMv < 0 || chargeOffsetMv > 400) chargeOffsetMv = 0;
}

// TAP FIX: touch pad on/off survives a reboot (no file = ON).
void load_touch_config()
{
    uint8_t b = 1;
   //touchControlEnabled = (fs_read_small("/touch.cfg", &b, 1) == 1) ? (b != 0) : true;

    touchControlEnabled = (fs_read_small("/touch.cfg", &b, 1) == 1) ? (b != 0) : false;
}
void save_touch_config(bool v) { uint8_t b = v ? 1 : 0; fs_write_small("/touch.cfg", &b, 1); }

const char* advertisedName() { return pendantName[0] ? pendantName : DEFAULT_NAME; }

// Letters, digits, space and ( ) - _ . / # only: safe in JSON and every UI.
bool validName(const String& v)
{
    if (v.length() < 1 || v.length() > NAME_MAX) return false;
    for (unsigned i = 0; i < v.length(); i++)
    {
        char c = v[i];
        if (!(isAlphaNumeric(c) || c == ' ' || c == '(' || c == ')' || c == '-' ||
              c == '_' || c == '.' || c == '/' || c == '#')) return false;
    }
    return true;
}

void load_name()
{
    uint8_t buf[NAME_MAX + 1];
    size_t n = fs_read_small("/name.cfg", buf, NAME_MAX);
    pendantName[0] = 0;
    if (n == 0) return;
    buf[n] = 0;
    String v((char*)buf);
    if (validName(v))
    {
        strncpy(pendantName, v.c_str(), NAME_MAX);
        pendantName[NAME_MAX] = 0;
    }
}

void read_chip_id()
{
    snprintf(chipIdHex, sizeof(chipIdHex), "%08lX%08lX",
             (unsigned long)NRF_FICR->DEVICEID[1], (unsigned long)NRF_FICR->DEVICEID[0]);
}

// No provisioned serial: AP- + 6 Crockford base32 characters of an
// FNV-1a hash of the chip's DEVICEID (stable for this chip).
void derive_serial_if_unset()
{
    if (strcmp(pendantSerial, "AP-UNSET") != 0 && pendantSerial[0]) { serialDerived = false; return; }
    uint32_t h = 2166136261u;
    uint32_t words[2] = { NRF_FICR->DEVICEID[0], NRF_FICR->DEVICEID[1] };
    const uint8_t* b = (const uint8_t*)words;
    for (int i = 0; i < 8; i++) { h ^= b[i]; h *= 16777619u; }
    static const char* AL = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    char out[10] = "AP-";
    for (int i = 0; i < 6; i++) { out[3 + i] = AL[h & 31]; h >>= 5; }
    out[9] = 0;
    strncpy(pendantSerial, out, sizeof(pendantSerial) - 1);
    serialDerived = true;
}

void formatMac(char* out, size_t cap)
{
    ble_gap_addr_t a = Bluefruit.getAddr();
    snprintf(out, cap, "%02X:%02X:%02X:%02X:%02X:%02X",
             a.addr[5], a.addr[4], a.addr[3], a.addr[2], a.addr[1], a.addr[0]);
}

void clear_all_bonds(const char* why)
{
    Bluefruit.Periph.clearBonds();
    ownerBonded = false;
    save_bonded_flag(false);
    Serial.printf("BONDS CLEARED (%s) - open for pairing again.\n", why);
}

// no USB power = on battery; USB + charger STAT low = charging;
// USB with the charger idle or the gauge at 100% = full.
uint8_t readPowerState()
{
    if (!isVbusPresent()) return POWER_BAT;
    if (lastBatteryPercent >= 100) return POWER_FULL;
    return (digitalRead(CHG_STAT_PIN) == LOW) ? POWER_CHG : POWER_FULL;
}

const char* powerToken()
{
    return powerState == POWER_CHG ? "CHG" : powerState == POWER_FULL ? "FULL" : "BAT";
}

// ---- STATUS characteristic ----

static char lastPublishedStatus[40] = "";

static void buildStatus(char* buf, size_t cap)
{
    snprintf(buf, cap, "%s;%s;%s",
             lowPowerMode ? "SLEEP" : "WAKE",
             touchControlEnabled ? "TOUCH_ON" : "TOUCH_OFF",
             powerToken());
}

void publishStatus()
{
    char buf[40];
    buildStatus(buf, sizeof(buf));
    strncpy(lastPublishedStatus, buf, sizeof(lastPublishedStatus) - 1);

    pStatusCharacteristic.write(buf);   // READ value

    if (!deviceConnected) return;

    if (pStatusCharacteristic.notifyEnabled(activeConnHandle))
    {
        pStatusCharacteristic.notify(activeConnHandle, buf);
    }

    Serial.print("STATUS -> ");
    Serial.println(buf);
}

// Called from loop(): sends STATUS when touch / charger / app changed it.
void publishStatusIfChanged()
{
    char buf[40];
    buildStatus(buf, sizeof(buf));
    if (strcmp(buf, lastPublishedStatus) != 0) publishStatus();
}

// ---- scan response: name + FF FF A1 <battery> <flags> ----

uint8_t advertFlags()
{
    uint8_t f = 0;
    if (powerState == POWER_CHG) f |= 0x01;
    if (powerState == POWER_FULL) f |= 0x02;
    if (pendantName[0]) f |= 0x04;
    return f;
}

// Company id 0xFFFF = unassigned/test until there is a Bluetooth SIG id.
void buildScanResponse()
{
    Bluefruit.ScanResponse.clearData();
    Bluefruit.ScanResponse.addName();
    uint8_t mfg[5] = { 0xFF, 0xFF, 0xA1, lastBatteryPercent, advertFlags() };
    Bluefruit.ScanResponse.addManufacturerData(mfg, sizeof(mfg));
    advBattery = lastBatteryPercent;
    advFlags = mfg[4];
}

// Rebuild and restart advertising so scanners see the new data at once.
// While a phone is connected the pendant does not advertise; the new data
// goes out when advertising restarts after the disconnect.
void refreshAdvertising()
{
    buildScanResponse();
    if (!deviceConnected && Bluefruit.Advertising.isRunning())
    {
        Bluefruit.Advertising.stop();
        Bluefruit.Advertising.start(0);
    }
}

void applyAdvertisedName()
{
    Bluefruit.setName(advertisedName());
    refreshAdvertising();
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

// FULL FIX: BQ25101 charge poora hone par cell ~4.19 V par rukta hai (charger
// ki tolerance + ADC calibration), 4.20 V tak nahi pahunchta - isliye pehle
// 98-99% par atak jaata tha. Is voltage ya usse upar = 100%.
#define BATTERY_FULL_VOLTAGE   4.18f

// FULL FIX: charger (BQ25101) khud batata hai ki charge poora hua: USB laga ho
// aur STAT pin HIGH ho. Itni baar lagatar (10 s wali reading) aisa dikhe aur
// voltage kam se kam CHARGER_DONE_MIN_V ho, tab 100% latch karo.
#define CHARGER_DONE_READS     2
#define CHARGER_DONE_MIN_V     4.10f
static uint8_t chargerDoneCount = 0;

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

    // ADDED: CHGOFS <mV> - while the charger pushes current in, VBAT reads
    // above the cell's resting voltage. 0 (default) = no correction.
    if (chargeOffsetMv > 0 && isVbusPresent() && digitalRead(CHG_STAT_PIN) == LOW)
    {
        batteryVoltage -= chargeOffsetMv / 1000.0f;
    }

    int percentage;

    if (batteryVoltage >= BATTERY_FULL_VOLTAGE) percentage = 100;
    else if (batteryVoltage >= 4.15f) percentage = 95 + (int)(((batteryVoltage - 4.15f) / (BATTERY_FULL_VOLTAGE - 4.15f)) * 5.0f);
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

    // FULL FIX: charger ne "charge complete" bola (USB + STAT HIGH)?
    bool chargerSaysDone = vbusPresentNow &&
                           digitalRead(CHG_STAT_PIN) == HIGH &&
                           batteryVoltage >= CHARGER_DONE_MIN_V;
    if (chargerSaysDone)
    {
        if (chargerDoneCount < 255) chargerDoneCount++;
    }
    else
    {
        chargerDoneCount = 0;
    }

    if (!vbusPresentNow)
    {
        batteryFullLatched = false;
    }
    else if (percentage >= 100 || chargerDoneCount >= CHARGER_DONE_READS)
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

    // ADDED: owner lock - once a phone has bonded, anyone else gets 8 s to
    // complete the passkey pairing, then is dropped (checked in loop()).
    pendingAuthDeadlineMs = 0;
    if (conn != NULL && lockEnabled && ownerBonded && !conn->bonded())
    {
        pendingAuthDeadlineMs = millis() + 8000;
        Serial.println("Unbonded phone connected - must pair within 8 s.");
    }

    // ADDED: send STATUS once the phone has had time to subscribe (loop, ~1.5 s).
    statusOnConnectPending = true;
}

void disconnect_callback(uint16_t conn_handle, uint8_t reason)
{
    deviceConnected = false;
    activeConnHandle = BLE_CONN_HANDLE_INVALID;
    Serial.println("Client Disconnected");

}

// ADDED: pairing finished (success or failure).
void pair_complete_callback(uint16_t conn_hdl, uint8_t auth_status)
{
    if (auth_status == BLE_GAP_SEC_STATUS_SUCCESS)
    {
        ownerBonded = true;
        save_bonded_flag(true);
        pendingAuthDeadlineMs = 0;
        Serial.println("PAIRED + bonded. This pendant now belongs to that phone.");
    }
    else
    {
        Serial.printf("PAIRING FAILED (status 0x%02X) - dropping link.\n", auth_status);
        BLEConnection* conn = Bluefruit.Connection(conn_hdl);
        if (conn != NULL) conn->disconnect();
    }
}

// ADDED: the link is now encrypted - the phone can read STATUS / subscribe AUDIO.
void secured_callback(uint16_t conn_hdl)
{
    pendingAuthDeadlineMs = 0;
    Serial.println("Link secured (encrypted, MITM).");
    publishStatus();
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
        publishStatus();   // ADDED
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
        publishStatus();   // ADDED
        return;
    }

    if (value.equalsIgnoreCase("TOUCH_ON"))
    {
        touchControlEnabled = true;
        save_touch_config(true);   // TAP FIX: remembered across reboots
        Serial.println("Touch control ENABLED.");
        publishStatus();   // ADDED
        return;
    }

    if (value.equalsIgnoreCase("TOUCH_OFF"))
    {
        touchControlEnabled = false;
        save_touch_config(false);  // TAP FIX: remembered across reboots
        Serial.println("Touch control DISABLED.");
        publishStatus();   // ADDED
        return;
    }

    // ADDED: the app asks for the current state.
    if (value.equalsIgnoreCase("STATUS?"))
    {
        publishStatus();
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
int pdmGain = MIC_PDM_GAIN;   // ADDED: starts at MIC_PDM_GAIN, `GAIN <0..80>` over USB changes it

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
    if (!PDM.begin(1, SAMPLE_RATE))   // mono, 16 kHz
    {
        Serial.println("PDM init failed!");
        pdmRunning = false;
        return false;
    }

    // MIC FIX (2026-12-11): mic volume AFTER begin(). The Seeed core's
    // PDM.begin() calls setGain(DEFAULT_PDM_GAIN = 20, i.e. -10 dB), so a
    // setGain() before it was overwritten: the mic ran 20 dB quieter than
    // MIC_PDM_GAIN, on every boot and every wake. People a metre or two away
    // ended up far below a phone playing next to the pendant.
    PDM.setGain(pdmGain);        // mic volume (MIC_PDM_GAIN unless changed with GAIN)

    pdmRunning = true;
    Serial.printf("PDM mic started (gain %d/80, %+.1f dB).\n", pdmGain, (pdmGain - 40) * 0.5);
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
// ADDED: SERIAL COMMANDS (USB, 115200, one command per line)
//   FPKEY <64 hex>      store the Fast Pair anti-spoofing private key
//   FPKEY?              is a key provisioned?
//   GAIN <0..80>        mic gain (40 = 0 dB, +1 = +0.5 dB)
//   STATUS              print current state
//   PASSKEY <6 digits>  pairing passkey printed on the card
//   PASSKEY?            is a passkey provisioned?
//   SERIAL <AP-XXXXXX>  unit serial
//   ID?                 every identifier as one JSON line
//   NAME <text> | NAME- advertised name / back to default
//   LOCK ON|OFF|?       secure link (applied at next boot)
//   CHGOFS <mV>         VBAT correction while charging (0..400)
//   UNBOND              forget every bonded phone
//   REBOOT              restart
// ================================================================

static char   serialLine[100];
static size_t serialLen = 0;

static int hexNibble(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

void handleSerialProvisioning()
{
    while (Serial.available())
    {
        char c = (char)Serial.read();
        if (c == '\r') continue;
        if (c != '\n')
        {
            if (serialLen < sizeof(serialLine) - 1) serialLine[serialLen++] = c;
            continue;
        }

        serialLine[serialLen] = '\0';
        serialLen = 0;

        String line(serialLine);
        line.trim();
        if (line.length() == 0) continue;

        if (line.equalsIgnoreCase("FPKEY?"))
        {
            Serial.println(fastPairKeyLoaded ? "FPKEY: provisioned" : "FPKEY: NOT provisioned");
            continue;
        }

        if (line.startsWith("FPKEY ") || line.startsWith("fpkey "))
        {
            String hex = line.substring(6);
            hex.trim();
            if (hex.length() != ANTISPOOF_PRIVKEY_LEN * 2)
            {
                Serial.println("FPKEY: need exactly 64 hex characters");
                continue;
            }

            uint8_t key[ANTISPOOF_PRIVKEY_LEN];
            bool ok = true;
            for (int i = 0; i < ANTISPOOF_PRIVKEY_LEN; i++)
            {
                int hi = hexNibble(hex[2 * i]);
                int lo = hexNibble(hex[2 * i + 1]);
                if (hi < 0 || lo < 0) { ok = false; break; }
                key[i] = (uint8_t)((hi << 4) | lo);
            }
            if (!ok)
            {
                Serial.println("FPKEY: invalid hex");
                continue;
            }

            // provision_fastpair_key() appends, so remove the old file first:
            // the new key must be the first 32 bytes load_fastpair_key() reads.
            InternalFS.begin();
            InternalFS.remove("/fp_priv.bin");
            provision_fastpair_key(key, ANTISPOOF_PRIVKEY_LEN);
            fastPairKeyLoaded = load_fastpair_key();
            Serial.println(fastPairKeyLoaded ? "FPKEY: stored" : "FPKEY: store FAILED");
            continue;
        }

        if (line.startsWith("GAIN ") || line.startsWith("gain "))
        {
            int g = line.substring(5).toInt();
            if (g < 0 || g > 80) { Serial.println("GAIN: range 0..80"); continue; }
            pdmGain = g;
            if (pdmRunning) PDM.setGain(pdmGain);
            Serial.printf("GAIN: %d/80 (%+.1f dB)\n", pdmGain, (pdmGain - 40) * 0.5);
            continue;
        }

        if (line.equalsIgnoreCase("STATUS"))
        {
            Serial.printf("STATUS: %s;%s;%s battery=%d%% connected=%d fastpair=%d serial=%s passkey=%d bonded=%d lock=%d name=\"%s\" gain=%d fw=" FW_REVISION "\n",
                          lowPowerMode ? "SLEEP" : "WAKE",
                          touchControlEnabled ? "TOUCH_ON" : "TOUCH_OFF",
                          powerToken(),
                          lastBatteryPercent, deviceConnected ? 1 : 0,
                          fastPairKeyLoaded ? 1 : 0,
                          pendantSerial, passkeyLoaded ? 1 : 0, ownerBonded ? 1 : 0,
                          lockEnabled ? 1 : 0, advertisedName(), pdmGain);
            continue;
        }

        if (line.startsWith("PASSKEY ") || line.startsWith("passkey "))
        {
            String v = line.substring(8); v.trim();
            bool ok = (v.length() == 6);
            for (unsigned i = 0; ok && i < 6; i++) ok = isDigit(v[i]);
            if (!ok) { Serial.println("PASSKEY: need exactly 6 digits"); continue; }
            save_passkey(v.c_str());
            passkeyLoaded = load_passkey();
            // Apply live too (the SoftDevice reads it at pairing time).
            if (passkeyLoaded)
            {
                ble_opt_t opt;
                memset(&opt, 0, sizeof(opt));
                opt.gap_opt.passkey.p_passkey = (uint8_t*)pendantPasskey;
                sd_ble_opt_set(BLE_GAP_OPT_PASSKEY, &opt);
            }
            Serial.println(passkeyLoaded ? "PASSKEY: stored and active" : "PASSKEY: store FAILED");
            continue;
        }
        if (line.equalsIgnoreCase("PASSKEY?"))
        {
            Serial.println(passkeyLoaded ? "PASSKEY: provisioned" : "PASSKEY: NOT provisioned (pairing uses 000000)");
            continue;
        }

        if (line.startsWith("SERIAL ") || line.startsWith("serial "))
        {
            String v = line.substring(7); v.trim(); v.toUpperCase();
            if (v.length() < 4 || v.length() > 12) { Serial.println("SERIAL: 4..12 characters"); continue; }
            save_serial(v.c_str());
            load_serial();
            serialDerived = false;
            Serial.printf("SERIAL: stored %s\n", pendantSerial);
            continue;
        }

        if (line.equalsIgnoreCase("ID?"))
        {
            char mac[18];
            formatMac(mac, sizeof(mac));
            Serial.printf("ID {\"chip_id\":\"%s\",\"mac\":\"%s\",\"serial\":\"%s\",\"serial_source\":\"%s\","
                          "\"fw\":\"" FW_REVISION "\",\"model\":\"" MODEL_NAME "\",\"name\":\"%s\",\"named\":%s,"
                          "\"battery\":%d,\"power\":\"%s\",\"lock\":%s}\n",
                          chipIdHex, mac, pendantSerial, serialDerived ? "derived" : "provisioned",
                          advertisedName(), pendantName[0] ? "true" : "false", lastBatteryPercent,
                          powerToken(), lockEnabled ? "true" : "false");
            continue;
        }

        if (line.equalsIgnoreCase("NAME-"))
        {
            InternalFS.begin();
            InternalFS.remove("/name.cfg");
            pendantName[0] = 0;
            applyAdvertisedName();
            Serial.printf("NAME {\"ok\":true,\"name\":\"%s\"}\n", advertisedName());
            continue;
        }
        if (line.startsWith("NAME ") || line.startsWith("name "))
        {
            String v = line.substring(5); v.trim();
            if (!validName(v))
            {
                Serial.println("NAME {\"ok\":false,\"error\":\"1-22 characters: letters, digits, space ( ) - _ . / #\"}");
                continue;
            }
            if (!fs_write_small("/name.cfg", (const uint8_t*)v.c_str(), v.length()))
            {
                Serial.println("NAME {\"ok\":false,\"error\":\"could not save\"}");
                continue;
            }
            load_name();
            applyAdvertisedName();
            Serial.printf("NAME {\"ok\":true,\"name\":\"%s\"}\n", advertisedName());
            continue;
        }

        if (line.equalsIgnoreCase("LOCK ON") || line.equalsIgnoreCase("LOCK OFF"))
        {
            bool on = line.equalsIgnoreCase("LOCK ON");
            save_lock(on);
            Serial.printf("LOCK: %s from the next boot (send REBOOT)\n", on ? "ON" : "OFF");
            continue;
        }
        if (line.equalsIgnoreCase("LOCK?"))
        {
            Serial.printf("LOCK: %s\n", lockEnabled ? "ON" : "OFF");
            continue;
        }

        if (line.startsWith("CHGOFS ") || line.startsWith("chgofs "))
        {
            int mv = line.substring(7).toInt();
            if (mv < 0 || mv > 400) { Serial.println("CHGOFS: range 0..400 mV"); continue; }
            chargeOffsetMv = mv;
            uint8_t b[2] = { (uint8_t)(mv & 0xFF), (uint8_t)(mv >> 8) };
            fs_write_small("/chgofs.cfg", b, 2);
            Serial.printf("CHGOFS: %d mV\n", mv);
            continue;
        }

        if (line.equalsIgnoreCase("UNBOND"))
        {
            clear_all_bonds("serial UNBOND");
            continue;
        }

        if (line.equalsIgnoreCase("REBOOT"))
        {
            Serial.println("REBOOT: restarting...");
            Serial.flush();
            delay(100);
            NVIC_SystemReset();
        }

        Serial.print("Unknown serial command: ");
        Serial.println(line);
    }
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
    // ADDED: the name given over USB (NAME ...), else DEFAULT_NAME.
    load_name();
    load_lock();
    load_charge_offset();
    read_chip_id();
    Bluefruit.setName(advertisedName());

    Bluefruit.Periph.setConnectCallback(connect_callback);
    Bluefruit.Periph.setDisconnectCallback(disconnect_callback);

    // ------------------------------------------------------------
    // ADDED: SECURE LINK - LESC + bonding + MITM with the printed passkey.
    // The pendant is the "display" side (passkey printed on the card); the
    // phone types it. The static passkey goes straight to the SoftDevice
    // option (Bluefruit's setPIN() would force legacy pairing).
    // ------------------------------------------------------------
    passkeyLoaded = load_passkey();
    load_serial();
    derive_serial_if_unset();
    ownerBonded = load_bonded_flag();
    Bluefruit.Security.setIOCaps(true /*display*/, false /*yes_no*/, false /*keyboard*/);
    Bluefruit.Security.setMITM(true);
    {
        ble_opt_t opt;
        memset(&opt, 0, sizeof(opt));
        opt.gap_opt.passkey.p_passkey = (uint8_t*)pendantPasskey;   // "000000" until provisioned
        uint32_t err = sd_ble_opt_set(BLE_GAP_OPT_PASSKEY, &opt);
        Serial.printf("Passkey option %s (%s).\n", err == NRF_SUCCESS ? "set" : "FAILED",
                      passkeyLoaded ? "provisioned" : "DEFAULT 000000 - run PASSKEY nnnnnn");
    }
    Bluefruit.Security.setPairCompleteCallback(pair_complete_callback);
    Bluefruit.Security.setSecuredCallback(secured_callback);
    Serial.printf("Serial %s (%s), name \"%s\", secure link %s, %s.\n", pendantSerial,
                  serialDerived ? "derived from chip" : "provisioned", advertisedName(),
                  lockEnabled ? "ON" : "OFF",
                  ownerBonded ? "owner bonded" : "no owner yet");
    // Lock OFF: AUDIO/TEXT/STATUS open to any phone, as before.
    SecureMode_t linkSec = lockEnabled ? SECMODE_ENC_WITH_MITM : SECMODE_OPEN;

    // ------------------------------------------------------------
    // CUSTOM SERVICE
    // ------------------------------------------------------------

    customService.begin();

    pAudioCharacteristic.setProperties(CHR_PROPS_NOTIFY);
    pAudioCharacteristic.setPermission(linkSec, SECMODE_NO_ACCESS);   // ADDED: encrypted + MITM when LOCK ON
    pAudioCharacteristic.setMaxLen(AUDIO_CHUNK_PAYLOAD);
    pAudioCharacteristic.begin();

    pTextCharacteristic.setProperties(CHR_PROPS_WRITE);
    pTextCharacteristic.setPermission(SECMODE_NO_ACCESS, linkSec);    // ADDED: encrypted + MITM when LOCK ON
    pTextCharacteristic.setMaxLen(64);
    pTextCharacteristic.setWriteCallback(text_write_callback);
    pTextCharacteristic.begin();

    // ADDED: STATUS characteristic
    pStatusCharacteristic.setProperties(CHR_PROPS_READ | CHR_PROPS_NOTIFY);
    pStatusCharacteristic.setPermission(linkSec, SECMODE_NO_ACCESS);
    pStatusCharacteristic.setMaxLen(40);
    pStatusCharacteristic.begin();

    // ------------------------------------------------------------
    // BATTERY SERVICE (Adafruit built-in helper — 0x180F/0x2A19)
    // ------------------------------------------------------------

    blebas.begin();
    blebas.write(getBatteryPercentage());

    // ADDED: seed power state + STATUS READ value before anyone connects.
    powerState = readPowerState();
    publishStatus();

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

   
    // ADDED: name + battery/power manufacturer data (see buildScanResponse).
    buildScanResponse();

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

            // AUDIO FIX: room for the sequence byte inside each notification.
            size_t maxAudio = (maxPayload > AUDIO_SEQ_HEADER + 1)
                              ? (maxPayload - AUDIO_SEQ_HEADER) : 1;
            uint8_t txBuf[AUDIO_CHUNK_PAYLOAD + AUDIO_SEQ_HEADER];

            while (offset < chunk.len)
            {
                if (!deviceConnected || lowPowerMode) break;

                size_t currentLen =
                    (chunk.len - offset < maxAudio)
                    ? (chunk.len - offset)
                    : maxAudio;

                txBuf[0] = audioSeq;
                memcpy(txBuf + AUDIO_SEQ_HEADER, chunk.data + offset, currentLen);
                bool sent = pAudioCharacteristic.notify(txBuf, currentLen + AUDIO_SEQ_HEADER);

                if (!sent)
                {

                    vTaskDelay(pdMS_TO_TICKS(2));
                    continue;   // same sequence number on the retry
                }

                audioSeq++;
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

// TAP FIX: STATUS for a double tap, with the gesture appended to the
// notification only (";DTAP" on wake). The AuraONE app (v4 protocol) opens a
// recording only when it hears ";DTAP"; a bare "WAKE" followed by audio is
// read as "audio nobody asked for" and the app sends SLEEP straight back -
// the pendant woke for a moment and fell asleep again. The READ value never
// carries the marker. Also records the plain state as published, so
// publishStatusIfChanged() in loop() does not send it a second time.
void publishTapStatus(const char* marker)
{
    char buf[40];
    buildStatus(buf, sizeof(buf));
    strncpy(lastPublishedStatus, buf, sizeof(lastPublishedStatus) - 1);
    pStatusCharacteristic.write(buf);   // READ value, no marker

    if (!deviceConnected) return;

    if (marker != NULL) strncat(buf, marker, sizeof(buf) - strlen(buf) - 1);
    if (pStatusCharacteristic.notifyEnabled(activeConnHandle))
    {
        pStatusCharacteristic.notify(activeConnHandle, buf);
    }
    Serial.print("STATUS -> ");
    Serial.println(buf);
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
        publishTapStatus(NULL);       // TAP FIX: "SLEEP;..." -> app closes + saves the recording
    }
    else
    {
        Serial.println("DOUBLE TAP -> WAKE");
        lowPowerMode = false;
        wakeRequested = true;
        publishTapStatus(";DTAP");    // TAP FIX: app starts a recording on ;DTAP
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

    load_touch_config();   // TAP FIX: ON unless the app saved TOUCH_OFF
    Serial.println(touchControlEnabled ? "Touch control: ENABLED (saved)" : "Touch control: DISABLED (saved TOUCH_OFF)");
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

    handleSerialProvisioning();   // ADDED: USB commands
    handleTouchControl();
    handleChargerSleep();
    updateLedBreathing();
    updateChargeLed();

    // ADDED: power state (BAT / CHG / FULL) for STATUS and the advertising
    // flags. The charger's STAT line chatters as a cell tops off, so a new
    // reading must hold for 1 s. (Charger -> sleep is still handleChargerSleep.)
    {
        static uint8_t pendingPower = powerState;
        static unsigned long pendingPowerSince = 0;
        uint8_t nowPower = readPowerState();
        if (nowPower != pendingPower)
        {
            pendingPower = nowPower;
            pendingPowerSince = currentMillis;
        }
        else if (nowPower != powerState && currentMillis - pendingPowerSince >= 1000)
        {
            powerState = nowPower;
            refreshAdvertising();
        }
    }

    // ADDED: tell the phone whenever SLEEP/WAKE, TOUCH or power state changed
    // (touch double tap, charger, app command).
    publishStatusIfChanged();

    // ADDED: owner lock - an unbonded phone that has not secured the link in time.
    if (deviceConnected && pendingAuthDeadlineMs && currentMillis > pendingAuthDeadlineMs)
    {
        pendingAuthDeadlineMs = 0;
        BLEConnection* c = Bluefruit.Connection(activeConnHandle);
        if (c != NULL && !c->secured())
        {
            Serial.println("Owner lock: unbonded phone did not pair in time - disconnecting.");
            c->disconnect();
        }
    }

    // ADDED: first STATUS after connect, once the phone could enable notifications.
    if (deviceConnected && statusOnConnectPending && (currentMillis - connectTimestamp > 1500))
    {
        statusOnConnectPending = false;
        publishStatus();
    }

    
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

        // ADDED: scanners see battery + power state without connecting.
        if (batPercent != advBattery || advertFlags() != advFlags) refreshAdvertising();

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

