/*
  ADP Praktikum 2 - Handshaking Empat Fase (DATA VALID & ACK)
  Platform : Wokwi, 1x Arduino Uno
  Peran    : Arduino = PENGIRIM. Tombol ACK = simulasi manual PENERIMA
             (bukan modul penerima otomatis).

  Pin:
    D2..D9  -> Bus DATA D0..D7 (bit 0 di D2, bit 7 di D9)  [OUTPUT]
    D10     -> DATA VALID (aktif HIGH)                      [OUTPUT]
    D11     -> ACK / DATA ACCEPTED (tombol, INPUT_PULLUP)   [INPUT]
    D12     -> Tombol SEND (INPUT_PULLUP)                   [INPUT]

  Tombol memakai INPUT_PULLUP: tombol ditekan = pin LOW.
  Nilai dibalik di program supaya ACK dan SEND aktif HIGH secara logis.

  Empat fase handshaking:
    1. Pengirim: byte di bus, VALID = 1
    2. Penerima: baca byte, ACK = 1   (tombol ACK ditekan & ditahan)
    3. Pengirim: lihat ACK = 1, VALID = 0
    4. Penerima: lihat VALID = 0, ACK = 0 (tombol ACK dilepas)
*/

// ====== Definisi pin ======
const uint8_t PIN_DATA0 = 2;   // D2..D9 = D0..D7
const uint8_t PIN_VALID = 10;
const uint8_t PIN_ACK   = 11;
const uint8_t PIN_SEND  = 12;

// ====== Parameter ======
const uint8_t TEST_DATA[] = {0x3C, 0xA5, 0xF0};   // data uji
const uint8_t N_DATA = sizeof(TEST_DATA) / sizeof(TEST_DATA[0]);
const unsigned long ACK_TIMEOUT_MS = 3000;        // batas tunggu ACK = 3 detik
const unsigned long DEBOUNCE_MS    = 30;          // debounce tombol SEND
// true  : byte yang gagal (timeout) dikirim ulang pada SEND berikutnya
// false : setelah timeout langsung lanjut ke byte berikutnya
const bool RETRY_ON_TIMEOUT = true;

// ====== State machine ======
enum State { IDLE, WAIT_ACK, WAIT_RELEASE, COMPLETE, TIMEOUT };
State state = IDLE;

uint8_t dataIndex = 0;          // indeks byte uji berikutnya
uint8_t currentByte = 0;        // byte yang sedang dikirim
unsigned long tValid = 0;       // waktu VALID dinaikkan

// ====== Variabel debounce SEND ======
bool sendRawLast = false;
bool sendStable = false;
unsigned long sendChangeT = 0;

// ---------- Fungsi bantu ----------
bool readAck() {                // aktif HIGH secara logis
  return !digitalRead(PIN_ACK);
}

// True satu kali saat SEND baru ditekan (sudah di-debounce)
bool sendPressedEvent() {
  bool raw = !digitalRead(PIN_SEND);
  if (raw != sendRawLast) {
    sendRawLast = raw;
    sendChangeT = millis();
  }
  if ((millis() - sendChangeT) >= DEBOUNCE_MS && raw != sendStable) {
    sendStable = raw;
    if (sendStable) return true;
  }
  return false;
}

void writeBus(uint8_t b) {
  for (uint8_t i = 0; i < 8; i++) {
    digitalWrite(PIN_DATA0 + i, (b >> i) & 1);
  }
}

void printByte(uint8_t b) {
  Serial.print(F("0x"));
  if (b < 0x10) Serial.print('0');
  Serial.print(b, HEX);
  Serial.print(F("H ("));
  for (int8_t i = 7; i >= 0; i--) Serial.print((b >> i) & 1);
  Serial.print(F("b)"));
}

void logPrefix() {
  Serial.print('[');
  Serial.print(millis());
  Serial.print(F(" ms] "));
}

void logState(const __FlashStringHelper *name) {
  logPrefix();
  Serial.print(F("STATE -> "));
  Serial.println(name);
}

// ---------- Aksi tiap state ----------
void startTransfer() {
  currentByte = TEST_DATA[dataIndex];
  writeBus(currentByte);                 // 1) tempatkan byte di bus
  digitalWrite(PIN_VALID, HIGH);         //    lalu VALID = 1
  tValid = millis();

  logPrefix();
  Serial.print(F("SEND: kirim "));
  printByte(currentByte);
  Serial.println(F(" | VALID=1"));
  state = WAIT_ACK;
  logState(F("WAIT_ACK"));
}

void setup() {
  Serial.begin(115200);

  for (uint8_t i = 0; i < 8; i++) pinMode(PIN_DATA0 + i, OUTPUT);
  pinMode(PIN_VALID, OUTPUT);
  pinMode(PIN_ACK, INPUT_PULLUP);
  pinMode(PIN_SEND, INPUT_PULLUP);

  writeBus(0x00);
  digitalWrite(PIN_VALID, LOW);

  Serial.println(F("=== Handshaking 4 Fase: DATA VALID & ACK ==="));
  Serial.println(F("Tombol ACK = simulasi manual penerima (bukan modul otomatis)."));
  Serial.println(F("Tekan SEND untuk mengirim. Tahan ACK setelah VALID menyala,"));
  Serial.println(F("lepas ACK setelah VALID padam."));
  logState(F("IDLE"));
}

void loop() {
  bool sendEvent = sendPressedEvent();
  bool ack = readAck();

  switch (state) {

    case IDLE:
      if (sendEvent) {
        if (ack) {
          // ACK masih tertahan dari transaksi sebelumnya -> belum aman memulai
          logPrefix();
          Serial.println(F("SEND ditolak: ACK masih aktif. Lepas tombol ACK dulu."));
        } else {
          startTransfer();
        }
      }
      break;

    case WAIT_ACK:
      // Byte di bus & VALID dipertahankan; tidak ada penulisan ke bus di sini
      if (sendEvent) {
        logPrefix();
        Serial.println(F("SEND diabaikan: transaksi sedang berjalan (WAIT_ACK)."));
      }
      if (ack) {
        digitalWrite(PIN_VALID, LOW);    // 3) VALID = 0 setelah ACK = 1
        logPrefix();
        Serial.println(F("ACK=1 diterima | VALID=0"));
        state = WAIT_RELEASE;
        logState(F("WAIT_RELEASE"));
      } else if (millis() - tValid >= ACK_TIMEOUT_MS) {
        state = TIMEOUT;
        logState(F("TIMEOUT"));
      }
      break;

    case WAIT_RELEASE:
      if (sendEvent) {
        logPrefix();
        Serial.println(F("SEND diabaikan: menunggu ACK dilepas (WAIT_RELEASE)."));
      }
      if (!ack) {                        // 4) ACK kembali 0 -> siklus selesai
        logPrefix();
        Serial.println(F("ACK=0 (dilepas)"));
        state = COMPLETE;
        logState(F("COMPLETE"));
      }
      break;

    case COMPLETE:
      logPrefix();
      Serial.print(F("SENT: byte "));
      printByte(currentByte);
      Serial.println(F(" berhasil dikirim."));
      dataIndex = (dataIndex + 1) % N_DATA;
      state = IDLE;
      logState(F("IDLE"));
      break;

    case TIMEOUT:
      logPrefix();
      Serial.print(F("GAGAL: tidak ada ACK dalam 3 detik untuk byte "));
      printByte(currentByte);
      Serial.println(F(". Transaksi TIDAK dianggap berhasil."));
      digitalWrite(PIN_VALID, LOW);      // pulihkan sinyal
      writeBus(0x00);                    // bus dibersihkan
      if (!RETRY_ON_TIMEOUT) dataIndex = (dataIndex + 1) % N_DATA;
      state = IDLE;
      logState(F("IDLE"));
      break;
  }
}
