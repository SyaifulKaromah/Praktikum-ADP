# LAPORAN PRAKTIKUM 2
## Transfer Data Digital 8-bit dengan Handshaking Empat Fase (DATA VALID – ACK)

| | |
|---|---|
| **Mata kuliah** | Praktikum Antarmuka dan Peripheral |
| **Kelompok** | XX |
| **Anggota** | 1. M. Syaiful Karomah - 09011282328111 <br> 2. Ferly Ferdiansyah - 09011282328066 <br> 3. Herdian Arya Erlangga - 09011182328099 |
| **Dosen / Asisten** | Ghita Athalina, B.Eng., M.Eng. |
| **Tanggal praktikum** | 19 Desember 2026 |
| **Platform simulasi** | Wokwi (1 Arduino Uno, tombol ACK sebagai penerima manual) |
| **Tautan proyek Wokwi** | https://wokwi.com/projects/483933420138893313 |

---

## 1. Pendahuluan

### 1.1 Latar Belakang
Dua perangkat digital yang dihubungkan oleh bus data 8-bit biasanya bekerja dengan kecepatan berbeda. Jika pengirim mengganti data sebelum penerima selesai membacanya, nilai yang diterima dapat salah atau terlewat. Karena itu diperlukan **sinyal kendali** yang menyatakan kapan data tersedia dan kapan data sudah diterima. Praktikum ini mensimulasikan pengiriman byte menggunakan mekanisme **handshaking empat fase** dengan sinyal **DATA VALID** dan **ACK (DATA ACCEPTED)**, termasuk penanganan ketika penerima tidak memberikan tanggapan (timeout).

### 1.2 Tujuan
1. Membedakan fungsi jalur data dan jalur kendali pada transfer digital.
2. Mengimplementasikan urutan DATA VALID dan ACK sesuai handshaking empat fase.
3. Menjelaskan klasifikasi simplex, half duplex, dan full duplex berdasarkan arah aliran data.
4. Membuat logika yang mencegah perubahan data sebelum konfirmasi penerimaan.
5. Menguji penundaan penerima, timeout, serta kelanjutan transfer setelah ACK.

---

## 2. Dasar Teori

### 2.1 Jalur Data dan Jalur Kendali
**Jalur data** (bus D0–D7) membawa nilai byte yang dikirim. **Jalur kendali** (DATA VALID dan ACK) tidak membawa isi data. Jalur ini hanya mengoordinasikan *kapan* data boleh dibaca dan *kapan* data boleh diganti. Tanpa jalur kendali, pengirim dan penerima harus berasumsi kecepatan yang sama, dan asumsi itu mudah gagal.

### 2.2 Handshaking Empat Fase
Handshaking empat fase (*return-to-zero*) mengembalikan kedua sinyal kendali ke keadaan awal sebelum transaksi berikutnya:

| Fase | Pelaku | Perubahan sinyal | Makna |
|:---:|---|---|---|
| 1 | Pengirim | DATA VALID: 0 → 1 | Byte sah sudah ada di bus dan stabil |
| 2 | Penerima | ACK: 0 → 1 | Penerima sudah membaca byte |
| 3 | Pengirim | DATA VALID: 1 → 0 | Pengirim mengetahui byte diterima dan menarik klaimnya |
| 4 | Penerima | ACK: 1 → 0 | Penerima siap menerima transaksi berikutnya |

Transaksi baru hanya boleh dimulai setelah fase 4 selesai.

### 2.3 Klasifikasi Arah Komunikasi
| Jenis | Arah aliran data | Contoh |
|---|---|---|
| Simplex | Satu arah permanen | Siaran radio |
| Half duplex | Dua arah, bergantian | Walkie-talkie |
| Full duplex | Dua arah, bersamaan | Telepon |

### 2.4 Timeout
Pengirim tidak boleh menunggu ACK tanpa batas. Jika penerima mati, lambat, atau kabel ACK terputus, pengirim akan menunggu selamanya (*deadlock*). Timeout membatasi waktu tunggu. Setelah batas terlewat, pengirim melaporkan kegagalan dan memulihkan sinyal.

---

## 3. Alat dan Bahan

| No | Komponen | Jumlah | Fungsi |
|:---:|---|:---:|---|
| 1 | Arduino Uno (simulasi Wokwi) | 1 | Pengirim (state machine handshaking) |
| 2 | LED hijau | 8 | Menampilkan bit data D0–D7 |
| 3 | LED merah | 1 | Indikator DATA VALID |
| 4 | Resistor 220 Ω | 9 | Pembatas arus LED |
| 5 | Tombol SEND | 1 | Memulai transaksi |
| 6 | Tombol ACK | 1 | Simulasi manual respons penerima |
| 7 | Serial Monitor (115200 baud) | – | Menampilkan status dan data |

> **Catatan penting:** tombol ACK adalah *simulasi manual penerima*, bukan modul penerima otomatis. Operator menekan dan menahan tombol ACK setelah VALID menyala, lalu melepasnya setelah VALID padam.

---

## 4. Perancangan

### 4.1 Diagram Blok

<img width="100%" alt="diagram blok" src="https://github.com/user-attachments/assets/e4b72f25-384c-43f1-93d7-6c5dce40fbee" />

**Gambar 1.** Diagram blok pengirim–penerima. Bus data dan DATA VALID mengalir dari pengirim ke penerima. ACK mengalir sebaliknya.

**Tabel 1. Daftar sinyal dan arahnya**

| Sinyal | Pin Arduino | Arah | Aktif | Fungsi |
|---|:---:|:---:|:---:|---|
| DATA D0–D7 | D2–D9 | Pengirim → Penerima | – | Byte yang dikirim (bit 0 di D2, bit 7 di D9) |
| DATA VALID | D10 | Pengirim → Penerima | HIGH | Byte sah sudah ada di bus |
| ACK | D11 | Penerima → Pengirim | HIGH (logis) | Byte sudah dibaca |
| SEND | D12 | Operator → Pengirim | HIGH (logis) | Memulai satu transaksi |

Tombol ACK dan SEND memakai `INPUT_PULLUP` sehingga tombol ditekan terbaca LOW secara fisik. Program membalik nilainya (`!digitalRead(...)`) agar ACK dan SEND aktif HIGH secara logis.

### 4.2 Representasi Data Uji

**Tabel 2. Byte uji dalam heksadesimal dan biner**

| Byte (HEX) | Biner (b7…b0) | Bit bernilai 1 | LED data yang menyala |
|:---:|:---:|:---:|---|
| 3CH | 0011 1100 | b5, b4, b3, b2 | D7, D6, D5, D4 (pin D7–D4) |
| A5H | 1010 0101 | b7, b5, b2, b0 | pin D9, D7, D4, D2 |
| F0H | 1111 0000 | b7, b6, b5, b4 | pin D9, D8, D7, D6 |

> Bit *n* dikeluarkan pada pin D(*n*+2). Contoh: bit 0 pada D2 dan bit 7 pada D9.

### 4.3 Diagram Keadaan (State Machine)

<img width="100%" alt="diagram flow" src="https://github.com/user-attachments/assets/73179f37-9c72-4763-9a07-563f7564dda9" />

**Gambar 2.** Diagram keadaan sistem pengirim.

**Tabel 3. Ringkasan keadaan**

| State | Kondisi aktif | Aksi |
|---|---|---|
| IDLE | Menunggu SEND | Jika SEND ditekan dan ACK=0: tempatkan byte di bus, VALID=1 |
| WAIT_ACK | Menunggu ACK | Byte dan VALID dipertahankan; SEND diabaikan |
| WAIT_RELEASE | VALID sudah 0, menunggu ACK dilepas | SEND diabaikan; menunggu ACK=0 |
| COMPLETE | Siklus empat fase selesai | Laporkan byte terkirim |
| TIMEOUT | ACK tidak datang dalam 3 detik | Laporkan gagal, VALID=0, bus dibersihkan |

> Keadaan DATA_READY pada rancangan awal digabung ke WAIT_ACK karena pengiriman byte dan penaikan VALID terjadi pada satu langkah program.

**Tabel 4. Kondisi perpindahan state**

| Dari | Ke | Kondisi |
|---|---|---|
| IDLE | WAIT_ACK | SEND ditekan (setelah debounce 30 ms) dan ACK = 0 |
| WAIT_ACK | WAIT_RELEASE | ACK = 1 |
| WAIT_ACK | TIMEOUT | `millis() − tValid ≥ 3000` |
| WAIT_RELEASE | COMPLETE | ACK = 0 |
| COMPLETE | IDLE | Laporan terkirim |
| TIMEOUT | IDLE | Laporan gagal dan sinyal dipulihkan |

### 4.4 Diagram Waktu
Diagram waktu satu transfer sukses (teoretis dan hasil percobaan) disajikan pada **Bab 7.1** sebagai jawaban Analisis nomor 1 (Gambar 14 dan Gambar 15).

---

## 5. Metode dan Implementasi

### 5.1 Rangkaian di Wokwi
Rangkaian dibuat pada proyek Arduino Uno dengan koneksi sebagai berikut.

**Tabel 5. Koneksi rangkaian**

| Komponen | Terhubung ke | Keterangan |
|---|---|---|
| LED data (hijau) ×8 | D2–D9 via resistor 220 Ω ke GND | Bit 0 (D2) … bit 7 (D9) |
| LED VALID (merah) | D10 via resistor 220 Ω ke GND | Indikator DATA VALID |
| Tombol ACK | D11 dan GND | `INPUT_PULLUP`, penerima manual |
| Tombol SEND | D12 dan GND | `INPUT_PULLUP` |

<img width="1107" height="718" alt="Gambar 3. Rangkaian simulasi di Wokwi" src="https://github.com/user-attachments/assets/e2e4a4b9-6d9c-4475-9818-9526e6618d8a" />

**Gambar 3.** Rangkaian simulasi di Wokwi.

<img width="1560" height="1061" alt="image" src="https://github.com/user-attachments/assets/d34da0b0-5084-4c48-a446-e6dd5319b632" />


**Gambar 4.** Kondisi awal sistem pada state IDLE.

### 5.2 Program
Program ditulis dalam bahasa Arduino (C++) sebagai mesin keadaan. Berkas lengkap `sketch.ino` dikumpulkan terpisah dan sudah diberi komentar. Prinsip utama:

1. **Pembalikan logika tombol.** `INPUT_PULLUP` membuat tombol ditekan = LOW, sehingga program memakai `!digitalRead(pin)` agar ACK dan SEND aktif HIGH secara logis.
2. **Tanpa `delay()`.** Timeout dihitung dengan `millis()` supaya program tetap membaca ACK dan SEND selama menunggu.
3. **Debounce SEND 30 ms.** Satu penekanan tombol dihitung satu kali.
4. **Byte dikunci selama transaksi.** Bus data hanya ditulis di `startTransfer()`. Pada state WAIT_ACK dan WAIT_RELEASE tidak ada penulisan ke bus, sehingga byte tidak mungkin berubah.
5. **Penolakan SEND di luar IDLE.** Tekanan SEND saat WAIT_ACK atau WAIT_RELEASE diabaikan dan dilaporkan. SEND di IDLE juga ditolak jika ACK masih aktif.
6. **Kebijakan setelah timeout.** Konstanta `RETRY_ON_TIMEOUT = true` membuat byte yang gagal dikirim ulang pada SEND berikutnya, bukan dilewati.

Cuplikan inti logika:

```cpp
case WAIT_ACK:
  if (sendEvent) { /* SEND diabaikan: transaksi sedang berjalan */ }
  if (ack) {                                   // fase 2 terdeteksi
    digitalWrite(PIN_VALID, LOW);              // fase 3: VALID = 0
    state = WAIT_RELEASE;
  } else if (millis() - tValid >= ACK_TIMEOUT_MS) {
    state = TIMEOUT;                           // 3 detik tanpa ACK
  }
  break;

case WAIT_RELEASE:
  if (!ack) state = COMPLETE;                  // fase 4: ACK kembali 0
  break;
```

**Format log Serial Monitor** (115200 baud): setiap baris diawali penanda waktu `[... ms]`. Baris yang dipakai untuk analisis:

| Baris log | Arti |
|---|---|
| `SEND: kirim 0x..H (........b) \| VALID=1` | Fase 1: byte di bus, VALID naik |
| `ACK=1 diterima \| VALID=0` | Fase 2 dan 3: ACK terdeteksi, VALID turun |
| `ACK=0 (dilepas)` | Fase 4: ACK kembali 0 |
| `SENT: byte ... berhasil dikirim.` | Transaksi sukses |
| `STATE -> TIMEOUT` lalu `GAGAL: ...` | Tidak ada ACK dalam 3 detik |

### 5.3 Prosedur Pengujian
Setiap skenario dijalankan berurutan pada simulasi yang sama. Penekanan tombol ACK dilakukan dengan menekan dan menahan tombol menggunakan mouse. Waktu tunda diukur dari penanda waktu pada log Serial Monitor.

| Skenario | Langkah ringkas |
|---|---|
| 1 | Tekan SEND (byte 3CH), segera tahan ACK, lepas ACK setelah VALID padam |
| 2 | Tekan SEND (byte A5H), tunggu ±2 detik, baru tahan ACK, lepas setelah VALID padam |
| 3 | Tekan SEND (byte F0H), jangan tekan ACK lebih dari 3 detik |
| 4 | Tekan SEND lagi saat sistem berada di WAIT_ACK |
| 5 | Lepas ACK setelah VALID padam, lalu tekan SEND untuk transaksi berikutnya |

---

## 6. Hasil dan Pembahasan

> Isi hanya dengan data yang benar-benar teramati. Salin baris log yang relevan (maksimum 6–10 baris) ke blok log.

### 6.1 Skenario 1 — Data 3CH, ACK segera

**Yang diharapkan:** byte diterima, VALID dan ACK menjalani empat fase, log berakhir pada SENT.

<img width="1567" height="1058" alt="image" src="https://github.com/user-attachments/assets/72582dad-2229-4352-ba0d-378998d1948f" />

**Gambar 5.** Skenario 1: LED data 3CH dan VALID saat menunggu ACK.

> **SLOT SS 4 — Log lengkap.** Tangkapan layar Serial Monitor satu transaksi sampai `SENT` dan `STATE -> IDLE`.

<img width="1568" height="1058" alt="image" src="https://github.com/user-attachments/assets/d4087744-5abb-4fe8-bc15-c75cd2cecbf5" />


**Gambar 6.** Skenario 1: log Serial Monitor.

```
=== Handshaking 4 Fase: DATA VALID & ACK ===
Tombol ACK = simulasi manual penerima (bukan modul otomatis).
Tekan SEND untuk mengirim. Tahan ACK setelah VALID menyala,
lepas ACK setelah VALID padam.
[12 ms] STATE -> IDLE
[5731 ms] SEND: kirim 0x3CH (00111100b) | VALID=1
[5732 ms] STATE -> WAIT_ACK
[6782 ms] ACK=1 diterima | VALID=0
[6782 ms] STATE -> WAIT_RELEASE
[6784 ms] ACK=0 (dilepas)
[6786 ms] STATE -> COMPLETE
[6788 ms] SENT: byte 0x3CH (00111100b) berhasil dikirim.
[6793 ms] STATE -> IDLE
```

**Pengamatan:**
Berdasarkan log Serial Monitor, proses handshaking empat fase berjalan sesuai urutan. Pengirim mengirimkan data `3CH` dengan nilai biner `00111100` pada waktu 5731 ms dan mengaktifkan DATA VALID. Selanjutnya, ACK diterima pada 6782 ms sehingga DATA VALID kembali LOW. Setelah ACK dilepas pada 6784 ms, sistem berpindah ke COMPLETE dan menampilkan pesan SENT pada 6788 ms. Sistem kemudian kembali ke IDLE pada 6793 ms.

Byte `3CH` memiliki empat bit bernilai 1, yaitu b5, b4, b3, dan b2. Dengan demikian, LED data yang seharusnya menyala adalah D7, D6, D5, dan D4. Respons ACK tercatat sebesar **1051 ms setelah pengiriman data**.

**Status:** LULUS

### 6.2 Skenario 2 — Data A5H, ACK terlambat ±2 detik

**Yang diharapkan:** byte dan VALID tidak berubah selama menunggu; transaksi tetap sukses karena ACK datang sebelum 3 detik.

> **SLOT SS 5 — Awal menunggu.** LED data menunjukkan A5H dan VALID menyala, ACK belum ditekan (waktu simulasi dekat 0 detik setelah SEND).

<img width="1401" height="942" alt="image" src="https://github.com/user-attachments/assets/a51bfcd9-49df-4d2b-8f59-73a72e5e5cef" />


**Gambar 7.** Skenario 2: awal menunggu ACK.

> **SLOT SS 6 — Saat menunggu (±2 detik).** Tangkapan layar setelah kira-kira 2 detik, ACK masih belum ditekan. LED data dan VALID harus tampil sama dengan SS 5.

<img width="1410" height="943" alt="image" src="https://github.com/user-attachments/assets/cfd3f05e-baff-492f-8d08-2e66bddb53d1" />


**Gambar 8.** Skenario 2: kondisi LED tidak berubah setelah ±2 detik menunggu.

> **SLOT SS 7 — Log lengkap.**

<img width="1407" height="943" alt="image" src="https://github.com/user-attachments/assets/e15aad5d-42de-4bf8-a81d-eeecbf4b64c1" />


**Gambar 9.** Skenario 2: log Serial Monitor.

```
[9964 ms] SEND: kirim 0xA5H (10100101b) | VALID=1
[9965 ms] STATE -> WAIT_ACK
[11683 ms] ACK=1 diterima | VALID=0
[11683 ms] STATE -> WAIT_RELEASE
[11684 ms] ACK=0 (dilepas)
[11686 ms] STATE -> COMPLETE
[11688 ms] SENT: byte 0xA5H (10100101b) berhasil dikirim.
[11695 ms] STATE -> IDLE
```

**Pengamatan:** 
Berdasarkan log, data `A5H` dengan biner `10100101` dikirim pada 9964 ms. ACK diterima pada 11683 ms, sehingga waktu respons penerima adalah 1719 ms atau sekitar 1,72 detik. Selama menunggu ACK, program mempertahankan transaksi dalam kondisi WAIT_ACK. Setelah ACK diterima, DATA VALID diturunkan dan sistem menunggu ACK dilepas pada 11684 ms.

Transaksi berhasil diselesaikan dengan pesan SENT pada 11688 ms dan kembali ke IDLE pada 11695 ms. Berdasarkan mekanisme program, byte tidak ditulis ulang selama WAIT_ACK sehingga nilai data tetap dipertahankan. Namun, kestabilan LED secara visual tetap dibuktikan melalui Gambar 7 dan Gambar 8.

**Status:** LULUS

### 6.3 Skenario 3 — Data F0H, tanpa ACK lebih dari 3 detik

**Yang diharapkan:** muncul TIMEOUT, transaksi tidak diklaim sukses, VALID turun, bus dibersihkan, sistem kembali ke IDLE.

> **SLOT SS 8 — Saat WAIT_ACK.** LED data F0H dan VALID menyala, ACK tidak ditekan.

<img width="1397" height="942" alt="image" src="https://github.com/user-attachments/assets/a1518c53-3ee3-4595-aa1f-a51d6f72ca54" />


**Gambar 10.** Skenario 3: menunggu ACK yang tidak kunjung datang.

> **SLOT SS 9 — Log TIMEOUT.** Tangkapan layar Serial Monitor yang menampilkan `STATE -> TIMEOUT`, pesan `GAGAL`, dan kembali ke IDLE. Pastikan **tidak ada** baris `SENT` untuk transaksi ini.

<img width="1397" height="942" alt="image" src="https://github.com/user-attachments/assets/67ffa3d8-57b9-458a-9e1b-88b214f8b806" />


**Gambar 11.** Skenario 3: log TIMEOUT.

```
[14498 ms] SEND: kirim 0xF0H (11110000b) | VALID=1
[14499 ms] STATE -> WAIT_ACK
[17498 ms] STATE -> TIMEOUT
[17498 ms] GAGAL: tidak ada ACK dalam 3 detik untuk byte 0xF0H (11110000b). Transaksi TIDAK dianggap berhasil.
[17504 ms] STATE -> IDLE
```

**Pengamatan:** 
Data `F0H` dengan nilai biner `11110000` dikirim pada 14498 ms dan sistem memasuki WAIT_ACK pada 14499 ms. Karena tombol ACK tidak ditekan, pengirim terus menunggu hingga batas waktu tercapai.

Pada 17498 ms, sistem berpindah ke TIMEOUT dan menampilkan pesan bahwa transaksi tidak dianggap berhasil. Selisih waktu antara pengiriman data dan TIMEOUT adalah **3000 ms**, sesuai dengan konfigurasi batas waktu program. Setelah itu, sistem kembali ke IDLE pada 17504 ms.

Tidak terdapat pesan SENT pada transaksi tersebut. Hal ini menunjukkan bahwa sistem mampu mendeteksi kegagalan penerimaan dan tidak menyatakan data berhasil dikirim ketika ACK tidak diterima. Pengosongan bus dan kondisi LED setelah timeout perlu didukung oleh bukti visual.

**Status:** LULUS

### Video Pengujian Skenario 1-3: 
https://github.com/user-attachments/assets/519dfd88-5b31-4b9c-9b7e-4ff4fd422b52


### 6.4 Skenario 4 — SEND ditekan saat WAIT_ACK

**Yang diharapkan:** tidak ada penimpaan byte yang sedang dikirim; muncul pesan SEND diabaikan.

> **SLOT SS 10 — Log SEND diabaikan.** Tangkapan layar yang menampilkan pesan `SEND diabaikan: transaksi sedang berjalan (WAIT_ACK)` dan LED data yang tetap sama.

<img width="1402" height="952" alt="image" src="https://github.com/user-attachments/assets/b6faabe8-d3fd-40b4-8125-6383aba5c8e9" />

```
[45777 ms] SEND: kirim 0xF0H (11110000b) | VALID=1
[45778 ms] STATE -> WAIT_ACK
[47344 ms] SEND diabaikan: transaksi sedang berjalan (WAIT_ACK).
```

**Pengamatan:** 
Pada 45777 ms, pengirim mengirimkan data `F0H` dengan nilai biner `11110000` dan memasuki WAIT_ACK pada 45778 ms. Ketika tombol SEND ditekan kembali pada 47344 ms, sistem menampilkan pesan `SEND diabaikan: transaksi sedang berjalan (WAIT_ACK)`.

Hal ini menunjukkan bahwa sistem menolak permintaan pengiriman baru ketika transaksi sebelumnya belum selesai. Data yang sedang dikirim tetap dipertahankan dan tidak dilakukan pengiriman byte baru. Dengan demikian, mekanisme penguncian transaksi mencegah penimpaan data selama proses menunggu ACK.


**Status:** LULUS

#### Video Pengujian Skenario 4: 
https://github.com/user-attachments/assets/da1a538c-3ac9-4973-b869-fc182ca81013

### 6.5 Skenario 5 — ACK kembali tidak aktif, transaksi berikutnya

**Yang diharapkan:** setelah ACK dilepas (fase 4), sistem kembali ke IDLE dan boleh memulai transaksi berikutnya.

> **SLOT SS 11 — Transaksi berikutnya.** Log yang menunjukkan `ACK=0 (dilepas)` → `COMPLETE` → `IDLE`, lalu SEND baru yang memulai byte berikutnya.

<img width="1402" height="948" alt="image" src="https://github.com/user-attachments/assets/9f6751f9-b24e-4b24-806e-b7f35b33d966" />


**Gambar 13.** Skenario 5: transaksi baru dimulai setelah siklus sebelumnya berakhir.

```
[24020 ms] STATE -> IDLE
[64347 ms] SEND: kirim 0xF0H (11110000b) | VALID=1
[64348 ms] STATE -> WAIT_ACK
[65649 ms] ACK=1 diterima | VALID=0
[65649 ms] STATE -> WAIT_RELEASE
[65748 ms] ACK=0 (dilepas)
[65748 ms] STATE -> COMPLETE
[65748 ms] SENT: byte 0xF0H (11110000b) berhasil dikirim.
[65753 ms] STATE -> IDLE
[69597 ms] SEND: kirim 0x3CH (00111100b) | VALID=1
[69598 ms] STATE -> WAIT_ACK
```

**Pengamatan:** 
Pada transaksi pertama, data `F0H` dikirim pada 64347 ms dan ACK diterima pada 65649 ms. Setelah ACK dilepas pada 65748 ms, sistem menyelesaikan transaksi dengan status SENT pada waktu yang sama dan kembali ke IDLE pada 65753 ms.

Selanjutnya, pada 69597 ms, pengirim berhasil memulai transaksi baru dengan data `3CH` dan memasuki WAIT_ACK pada 69598 ms. Hal ini membuktikan bahwa sistem dapat menerima transaksi berikutnya setelah siklus handshaking sebelumnya selesai.

Urutan tersebut menunjukkan bahwa pelepasan ACK merupakan tahap penting sebelum pengirim dapat memulai transaksi baru. Byte yang dikirim pada transaksi berikutnya adalah `3CH` (`00111100`).

**Status:** LULUS

#### Video Pengujian Skenario 5: 
https://github.com/user-attachments/assets/3852a18d-7d23-4c95-8bbe-91a141c08e20


### 6.6 Rekap Hasil Pengujian

**Tabel 6. Rekap pengujian**

| No. | Kondisi pengujian       | Perilaku yang diharapkan                     | Hasil / bukti                                                   | Status |
| --- | ----------------------- | -------------------------------------------- | --------------------------------------------------------------- | ------ |
| 1   | Data 3CH; ACK segera    | Byte diterima dan empat fase berjalan        | ACK diterima 1051 ms setelah SEND; transaksi SENT               | LULUS  |
| 2   | Data A5H; ACK terlambat | Byte dan VALID dipertahankan selama menunggu | ACK diterima setelah 1719 ms; transaksi SENT                    | LULUS  |
| 3   | Data F0H; tanpa ACK     | TIMEOUT dan kembali IDLE                     | TIMEOUT tepat 3000 ms; transaksi tidak dianggap berhasil        | LULUS  |
| 4   | SEND saat WAIT_ACK      | Byte tidak tertimpa                          | SEND diabaikan pada 47344 ms ketika WAIT_ACK                    | LULUS  |
| 5   | ACK kembali tidak aktif | Transaksi berikutnya dapat dimulai           | F0H selesai, IDLE, kemudian 3CH berhasil memulai transaksi baru | LULUS  |

### 6.7 Pengukuran Waktu dan Diagram Waktu Hasil Percobaan

Penanda waktu diambil dari log Serial Monitor (satuan ms, resolusi `millis()`).

Perhitungan dilakukan berdasarkan timestamp aktual pada log.

Rumus:

\\[ t\_{\text{respons}}=t\_{\text{ACK}\uparrow}-t\_{\text{SEND}} \\]

\\[ t\_{\text{ACK ditahan}}=t\_{\text{ACK}\downarrow}-t\_{\text{ACK}\uparrow} \\]

**Tabel 7. Waktu hasil pengukuran**

| Skenario | t SEND  | t ACK↑   | t ACK↓   | Respons penerima | ACK ditahan |
| -------- | ------- | -------- | -------- | ---------------- | ----------- |
| 1 (3CH)  | 5731 ms | 6782 ms  | 6784 ms  | 1051 ms          | 2 ms        |
| 2 (A5H)  | 9964 ms | 11683 ms | 11684 ms | 1719 ms          | 1 ms        |

PENGUKURAN TIMEOUT SKENARIO 3

| Skenario | t SEND   | t TIMEOUT | Selisih |
| -------- | -------- | --------- | ------- |
| 3 (F0H)  | 14498 ms | 17498 ms  | 3000 ms |

> **Catatan:** Waktu ACK ditahan pada tabel merupakan selisih timestamp antara ACK diterima dan ACK dilepas. Angka tersebut tidak menunjukkan keseluruhan durasi penekanan tombol secara fisik dengan presisi tinggi, karena pencatatan menggunakan `millis()`.

Diagram waktu hasil percobaan (Gambar 15) disajikan pada **Bab 7.1**, dibuat dari nilai pada Tabel 7.

### 6.8 Pembahasan Umum
Berdasarkan lima skenario pengujian, sistem handshaking empat fase berhasil menjalankan mekanisme komunikasi sesuai rancangan. Pada Skenario 1 dan 2, pengiriman data berhasil diselesaikan setelah penerima memberikan ACK. Pada Skenario 3, sistem mampu mendeteksi tidak adanya respons dalam waktu 3000 ms dan berpindah ke TIMEOUT tanpa menyatakan transaksi berhasil. Skenario 4 menunjukkan bahwa permintaan SEND ketika transaksi masih berlangsung dapat diabaikan sehingga byte yang sedang dikirim tidak tertimpa. Sementara itu, Skenario 5 membuktikan bahwa transaksi baru dapat dimulai setelah ACK dilepas dan sistem kembali ke IDLE.

Hasil pengukuran menunjukkan waktu respons ACK sebesar 1051 ms pada Skenario 1 dan 1719 ms pada Skenario 2. Perbedaan ini terjadi karena respons penerima dilakukan secara manual menggunakan tombol, sehingga waktunya bergantung pada operator. Salah satu hal yang perlu diperhatikan adalah ketepatan urutan penekanan dan pelepasan tombol ACK. Jika ACK dilepas sebelum DATA VALID turun, tahapan handshaking dapat tidak berjalan sesuai prosedur yang diharapkan. Secara keseluruhan, simulasi membuktikan bahwa mekanisme handshaking dapat mengoordinasikan pengiriman data meskipun pengirim dan penerima memiliki waktu respons berbeda.

---

## 7. Analisis

Berikut jawaban atas lima pertanyaan analisis pada lembar tugas.

### 7.1 Diagram waktu satu transfer sukses

> **Pertanyaan 1.** Gambarkan diagram waktu untuk satu transfer sukses; tunjukkan empat perubahan sinyal VALID dan ACK.

Terdapat **dua diagram**: Diagram 1 menunjukkan bentuk ideal (teoretis) dan Diagram 2 menunjukkan hasil percobaan.

**Diagram 1 — Teoretis (Gambar 14)**

```
FASE   :        (1)         (2)         (3)         (4)
DATA   : XXXX|<----- BYTE STABIL (3CH) ----->|XXXXXXXXXXXXXXX
VALID  : ________/-----------------------\___________________
ACK    : ____________________/-----------------------\_______
```
**Gambar 14.** Diagram waktu teoretis satu transfer sukses. `X` = data tidak sah/boleh berubah, `_` = LOW, `-` = HIGH. Byte stabil sejak sebelum VALID naik sampai setelah VALID turun.

**Diagram 2 — Hasil percobaan (Gambar 15)**

> **SLOT SS 12 — Diagram waktu hasil percobaan.** Gambar diagram waktu (DATA, DATA VALID, ACK) dari **satu transaksi sukses** berdasarkan Tabel 7 (boleh digambar tangan, di aplikasi gambar, atau dibuat dari tabel). Beri nomor 1–4 pada empat perubahan sinyal dan tuliskan nilai waktunya (ms).


```
Waktu (ms)  5731                  6782    6784
              |                     |       |
FASE          1                     2,3     4

DATA        XXX|====== 3CH ========|XXXXXXXXX
VALID       ___|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_________
ACK         _______________________|‾‾‾‾‾‾‾|___
```
**Gambar 15.** Diagram waktu hasil percobaan untuk satu transaksi sukses (Skenario [ISI: 1 atau 2]).

**Empat perubahan sinyal:**

| No. | Perubahan sinyal         | Pelaku   | Makna                                       | Waktu   |
| --- | ------------------------ | -------- | ------------------------------------------- | ------- |
| 1   | DATA VALID naik (0 → 1)  | Pengirim | Byte sudah tersedia dan stabil              | 5731 ms |
| 2   | ACK naik (0 → 1)         | Penerima | Byte sudah dibaca                           | 6782 ms |
| 3   | DATA VALID turun (1 → 0) | Pengirim | Pengirim mengetahui byte diterima           | 6782 ms |
| 4   | ACK turun (1 → 0)        | Penerima | Penerima siap menerima transaksi berikutnya | 6784 ms |

**Perbandingan:** 
Diagram hasil percobaan sesuai dengan prinsip handshaking empat fase secara teoretis. Perbedaannya terdapat pada waktu respons penerima yang bergantung pada operator karena tombol ACK ditekan secara manual. Pada percobaan, ACK naik pada 6782 ms atau 1051 ms setelah DATA VALID naik. DATA VALID turun pada timestamp yang sama dengan ACK naik karena kedua perubahan diproses dalam satu iterasi program. Selanjutnya, ACK turun pada 6784 ms sehingga seluruh tahapan handshaking berhasil diselesaikan.

### 7.2 Mengapa byte tidak boleh berubah selama VALID aktif

> **Pertanyaan 2.** Jelaskan mengapa byte data tidak boleh berubah selama VALID aktif.

DATA VALID adalah janji pengirim bahwa nilai di bus sah dan stabil. Penerima bekerja pada kecepatannya sendiri dan membaca bus pada saat yang tidak diketahui pengirim. Jika byte berubah selama VALID aktif:
- penerima dapat membaca nilai yang salah, misalnya sebagian bit masih bernilai lama dan sebagian sudah bernilai baru, karena bit-bit pada bus tidak berubah tepat bersamaan;
- penerima tidak dapat membedakan data lama dan data baru karena VALID tetap tinggi;
- data yang diterima menjadi korup tanpa ada tanda kesalahan.

Pada program, bus hanya ditulis di `startTransfer()`, sehingga selama WAIT_ACK dan WAIT_RELEASE byte dijamin tetap. Hal ini dibuktikan pada Skenario 2 dan Skenario 4: [ISI: kaitkan dengan pengamatan LED].

Hal tersebut terlihat pada Skenario 2 ketika data A5H tetap berada dalam WAIT_ACK selama 1719 ms sebelum ACK diterima. Pada Skenario 4, ketika SEND ditekan kembali selama WAIT_ACK, program mengabaikan permintaan tersebut. Kedua kondisi menunjukkan bahwa program mempertahankan transaksi yang sedang berlangsung dan mencegah penimpaan byte.

### 7.3 Klasifikasi arah aliran bus DATA

> **Pertanyaan 3.** Klasifikasikan arah aliran bus DATA; apakah pengembalian ACK otomatis membuat jalur DATA menjadi full duplex? Jelaskan.

Bus DATA mengalir **satu arah permanen**: dari pengirim ke penerima. Jadi bus DATA berjenis **simplex**. Pengembalian ACK secara otomatis **tidak** menjadikan jalur DATA full duplex, karena:
- ACK adalah sinyal **kendali** satu bit pada jalur terpisah, bukan data yang dibawa bus D0–D7;
- full duplex mensyaratkan data nyata mengalir dua arah **secara bersamaan**, sedangkan pada percobaan ini penerima tidak pernah mengirim data apa pun ke pengirim lewat bus data;
- pertukaran sinyal VALID dan ACK juga bergantian menurut urutan empat fase, bukan bersamaan.

Dengan demikian sistem ini lebih tepat disebut **transfer data satu arah dengan umpan balik kendali**: data simplex, kendali dua arah.

### 7.4 Penyebab timeout dan tindakan pengirim

> **Pertanyaan 4.** Apa penyebab timeout, dan apa yang harus dilakukan pengirim setelah timeout?

**Penyebab timeout:** penerima mati atau tidak merespons, penerima terlalu lambat melebihi batas 3 detik, jalur ACK terputus atau tersangkut LOW, atau penerima tidak membaca byte. Pada percobaan ini penyebabnya adalah tombol ACK sengaja tidak ditekan ([ISI: sesuaikan dengan Skenario 3]).

**Tindakan pengirim setelah timeout:**
1. melaporkan kegagalan dan tidak mengklaim byte terkirim;
2. menurunkan VALID agar penerima tidak membaca byte yang sudah usang di kemudian hari;
3. memulihkan bus ke keadaan aman (00H);
4. kembali ke IDLE supaya sistem tidak macet;
5. opsional: mencoba mengirim ulang byte yang sama. Pada program, `RETRY_ON_TIMEOUT = true` membuat byte yang gagal dikirim ulang pada SEND berikutnya.

Pada percobaan Skenario 3, timeout terjadi karena tombol ACK sengaja tidak ditekan oleh operator. Akibatnya, pengirim tidak menerima konfirmasi dari penerima hingga batas waktu 3000 ms tercapai.

### 7.5 Handshaking dibandingkan mengirim terus-menerus tanpa konfirmasi

> **Pertanyaan 5.** Bandingkan konsekuensi penggunaan handshaking dengan mengirim byte terus-menerus tanpa menunggu konfirmasi.

| Aspek | Dengan handshaking | Tanpa konfirmasi |
|---|---|---|
| Keandalan | Setiap byte terkonfirmasi diterima | Byte bisa hilang atau terlewat jika penerima lambat |
| Kecepatan berbeda | Laju otomatis menyesuaikan perangkat paling lambat | Penerima lambat kehilangan data, penerima cepat membaca data yang sama berulang |
| Deteksi kegagalan | Ada (timeout) | Tidak ada, pengirim tidak tahu data hilang |
| Kecepatan transfer | Lebih rendah (ada penantian) | Lebih tinggi pada kondisi ideal |
| Kompleksitas | Perlu jalur kendali tambahan dan logika state | Sederhana |

Handshaking mengorbankan sebagian kecepatan dan menambah jalur kendali, tetapi menjamin tidak ada byte yang tertimpa atau terlewat serta memberi kemampuan mendeteksi kegagalan.

### 7.6 Keterbatasan
- Tombol ACK adalah penerima manual, sehingga bukan pengujian dua perangkat sungguhan.
- Program belum memiliki batas waktu untuk fase pelepasan ACK. Jika ACK ditahan selamanya, sistem tetap berada di WAIT_RELEASE. [ISI: tambahkan hanya jika diuji]

---

## 8. Simpulan
1. Jalur data D0–D7 berfungsi membawa informasi berupa byte, sedangkan DATA VALID dan ACK berfungsi sebagai sinyal kendali untuk mengatur proses pengiriman dan penerimaan data.
2. Mekanisme handshaking empat fase berhasil diimplementasikan. Hal ini dibuktikan pada Skenario 1 dan 5 melalui urutan DATA VALID naik, ACK naik, DATA VALID turun, dan ACK turun.
3. Sistem mampu mempertahankan byte selama transaksi berlangsung. Hal ini dibuktikan melalui Skenario 2 dan 4, ketika pengiriman data tidak ditimpa oleh permintaan baru.
4. Mekanisme timeout berhasil bekerja dengan batas waktu 3000 ms. Pada Skenario 3, transaksi dinyatakan gagal dan sistem kembali ke IDLE tanpa menghasilkan pesan SENT.
5. Jalur DATA termasuk komunikasi simplex karena hanya mengalir dari pengirim menuju penerima. ACK merupakan umpan balik kendali dan tidak menjadikan jalur DATA full duplex.
6. Dari lima skenario pengujian yang dilakukan, seluruhnya dinyatakan LULUS berdasarkan hasil pengujian dan log Serial Monitor.

---

## Lampiran

### Lampiran A — Tautan dan Berkas
- Tautan proyek Wokwi: https://wokwi.com/projects/483933420138893313
- Source code berkomentar: [`sketch.ino`](https://github.com/SyaifulKaromah/Praktikum-ADP/blob/main/ADP-Modul%202/sketch.ino)
- Diagram Rangkaian JSON: [`diagram.json`](https://github.com/SyaifulKaromah/Praktikum-ADP/blob/main/ADP-Modul%202/diagram.json)
- Laporan PDF: `ADP_P2_Kelompok[isi].pdf`

### Lampiran B — Struktur Folder Pengumpulan
```
ADP_P2_Kelompok[isi]/
├── tautan_wokwi.txt        (berisi link proyek Wokwi)
├── sketch.ino              (source code berkomentar)
└── ADP_P2_Kelompok[isi].pdf (laporan 4–6 halaman)
```

### Lampiran C — Daftar Gambar yang Harus Dilampirkan (folder `gambar/`)

| Slot | Nama berkas | Isi tangkapan layar | Dipakai di |
|:---:|---|---|---|
| SS 1 | `01_rangkaian.png` | Rangkaian Wokwi lengkap | Gambar 3 |
| SS 2 | `02_idle_awal.png` | Kondisi awal IDLE + Serial Monitor | Gambar 4 |
| SS 3 | `03_t1_wait_ack.png` | 3CH di LED, VALID menyala | Gambar 5 |
| SS 4 | `04_t1_log.png` | Log Skenario 1 sampai SENT | Gambar 6 |
| SS 5 | `05_t2_awal.png` | A5H di LED saat awal menunggu | Gambar 7 |
| SS 6 | `06_t2_menunggu.png` | A5H di LED setelah ±2 detik | Gambar 8 |
| SS 7 | `07_t2_log.png` | Log Skenario 2 | Gambar 9 |
| SS 8 | `08_t3_wait_ack.png` | F0H di LED saat menunggu | Gambar 10 |
| SS 9 | `09_t3_timeout_log.png` | Log TIMEOUT | Gambar 11 |
| SS 10 | `10_t4_send_diabaikan.png` | Pesan SEND diabaikan | Gambar 12 |
| SS 11 | `11_t5_transaksi_berikutnya.png` | Transaksi berikutnya setelah ACK lepas | Gambar 13 |
| SS 12 | `12_diagram_waktu_hasil.png` | Diagram waktu hasil satu transaksi sukses | Gambar 15 (Bab 7.1) |

### Lampiran D — Anggaran Halaman (target 4–6 halaman)

| Bagian | Perkiraan halaman |
|---|:---:|
| Judul, pendahuluan, tujuan, dasar teori ringkas | 0,75 |
| Alat dan bahan, perancangan (Gambar 1–2, Tabel 1–4) | 1,25 |
| Metode dan rangkaian (Gambar 3–4, cuplikan kode) | 1 |
| Hasil (Gambar 5–13, Tabel 6–7) | 1–1,5 |
| Analisis (Gambar 14–15) dan simpulan | 1,5 |
