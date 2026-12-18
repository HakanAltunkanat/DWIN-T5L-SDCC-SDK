# SDK Genel Fonksiyonları

Bu belge kullanıcı uygulamasında kullanılan temel fonksiyonları kısaca açıklar. Parametreler ve dönüş değerleri için ilgili `.h` dosyasındaki İngilizce yorumlara bakın.

## Başlangıç ve ana döngü

Uygulamada `#include "sdcc/dwin_sdk.h"` kullanılır.

| Fonksiyon | Görevi |
| --- | --- |
| `t5l_board_init()` | Kartın temel işlemci ve port ayarlarını yapar. Önce çağrılır. |
| `dwin_services_init()` | Seçilen SDK servislerini ve Timer2 zaman tabanını başlatır. |
| `dwin_poll()` | Zamanlayıcı, DGUS ve seçilen RTC servislerini işletir. Ana döngüde sürekli çağrılır. |

Servis bayrakları `DWIN_SERVICE_UART2`, `DWIN_SERVICE_DGUS`, `DWIN_SERVICE_RTC` ve `DWIN_SERVICE_SD2058` değerleridir. Bayraklar `|` ile birleştirilir. DGUS seçimi UART2'yi de açar. İki RTC servisi birlikte seçilmez.

## Ekran ve VP belleği

| Fonksiyon | Görevi |
| --- | --- |
| `dgus_write_vp16()` / `dgus_read_vp16()` | Bir VP adresindeki 16 bit değeri yazar / okur. |
| `dgus_write_vp_bytes()` / `dgus_read_vp_bytes()` | VP belleğine bir bayt dizisi yazar / okur. |
| `dgus_write_vp_words()` / `dgus_read_vp_words()` | Aktarım uzunluğunu 16 bit kelime sayısı olarak alır; veri tamponu bayt dizisidir. |
| `dwin_page_change()` | Ekran sayfasını değiştirir. |
| `dwin_touch_switch()` | Belirtilen sayfadaki dokunma kontrolünü açar / kapatır. |
| `dwin_vp_compare()` | İki VP bölgesinin içeriğini karşılaştırır. |

## UART ve DGUS haberleşmesi

| Fonksiyon | Görevi |
| --- | --- |
| `dwin_uart_init()` | UART2, UART3, UART4 veya UART5'i seçilen baud hızında başlatır. |
| `dwin_uart_queue()` | Gönderilecek paketi UART tamponuna ekler. |
| `dwin_uart_read()` | Alım tamponundan bir bayt alır. |
| `dwin_uart_overflow()` | Alım taşmasını bildirir ve temizler; taşma varsa tamponu boşaltır. |
| `dwin_uart_rx_event()` | Alım etkinliği olup olmadığını bildirir ve etkinlik bayrağını temizler. |
| `dwin_uart_rs485()` | UART4/5 için otomatik RS485 yön kontrolünü açar / kapatır. |
| `dwin_dgus_enable()` | Başlatılmış UART üzerinde DGUS protokolünü açar / kapatır. |
| `dgus_crc16()` | Bayt dizisinin CRC-16 değerini hesaplar. |

Aynı UART'ın alım tamponunu ham UART kodu ve DGUS parser ile birlikte tüketmeyin. Standart kullanımda DGUS işlemlerini `dwin_poll()` yürütür.

## GPIO, ADC ve PWM

| Fonksiyon | Görevi |
| --- | --- |
| `dwin_gpio_mode()` | Pinin giriş / çıkış yönünü ayarlar. |
| `dwin_gpio_read()` / `dwin_gpio_write()` | Pinin seviyesini okur / değiştirir. |
| `dwin_adc_read()` | Seçilen ADC kanalının GUI VP alanındaki değerini okur. |
| `dwin_pwm_init()` | PWM kanalını ve periyodunu ayarlar. |
| `dwin_pwm_set()` | PWM görev oranını yüzde olarak değiştirir. |

GPIO numarasının hedef kartta dışarıya çıkarılmış olması ve pinin başka bir çevrebirime ayrılmamış olması gerekir.

## Zamanlayıcı ve watchdog

| Fonksiyon | Görevi |
| --- | --- |
| `timer2_get_ms()` | 16 bit milisaniye sayacını okur; sayaç taşarak başa döner. |
| `dwin_timer_start()` / `dwin_timer_stop()` | 0..7 numaralı yazılımsal zamanlayıcıyı başlatır / durdurur. |
| `dwin_timer_expired()` | Süre dolduğunda bir kez 1 döndürür ve zamanlayıcıyı kapatır. |
| `dwin_delay_ms()` | Milisaniye cinsinden bloklayan bekleme yapar; SDK servislerini işletmez. |
| `dwin_delay_us()` | Yaklaşık yazılımsal bekleme yapar; hassas zamanlama için kalibre edilmemiştir. |
| `dwin_timer_hw_init()` / `dwin_timer_hw_stop()` | Timer0/1 donanım zamanlayıcısını başlatır / durdurur. |
| `dwin_timer_hw_ticks()` | Timer0/1 kesme sayacını okur. |
| `dwin_watchdog_enable()` / `dwin_watchdog_feed()` | Watchdog'u açar / kapatır ve besler. |

## RTC

| Fonksiyon | Görevi |
| --- | --- |
| `dwin_rtc_read()` | Seçilen RTC'den tarih ve saati okur. |
| `dwin_rtc_set()` | Seçilen RTC'nin tarih ve saatini ayarlar. |
| `dwin_rtc_sync_display()` | RTC değerlerini ekranın tarih/saat VP alanına yazar. |
| `dwin_rtc_apply_request()` | Ekrandan gelen saat ayarlama isteğini işler. |

Zaman bilgisi `rtc_time_t` yapısıyla taşınır. Yıl alanı 0..99, yani 2000..2099 aralığıdır. RTC servisi seçildiğinde periyodik işlem `dwin_poll()` tarafından yürütülür.

## Kalıcı kayıt ve donanım hesaplama

| Fonksiyon | Görevi |
| --- | --- |
| `dwin_storage_init()` | Kayıtlı VP değerlerini yükler; kayıt işareti yoksa varsayılanları kaydeder. |
| `dwin_storage_poll()` | İzlenen VP değerleri değiştiğinde Flash'a kaydeder. Uygulama çağırır. |
| `dwin_flash_transfer()` | VP belleği ile Flash arasında aktarım yapar. |
| `dwin_nor_transfer()` | VP belleği ile NOR kütüphane alanı arasında aktarım yapar. |
| `dwin_mdu_mac64()` / `dwin_mdu_div64()` | Donanımın 64 bit MAC / bölme işlemlerini kullanır. |

Kayıt yönetimi için `dwin_storage_t` kullanılır. Flash aktarımında adres/uzunluk birimleri ve hizalama şartları ilgili başlık dosyasında açıklanır.

## LED

| Fonksiyon | Görevi |
| --- | --- |
| `dwin_red_led_init()` / `dwin_green_led_init()` | P2.6 / P2.7 LED çıkışını ayarlar ve LED'i kapalı bırakır. |
| `dwin_red_led_set()` / `dwin_green_led_set()` | İlgili LED'i açar / kapatır. |
| `dwin_led_stream()` | P0.4 üzerinden ayarlanabilir darbeler üretir; kalibre edilmiş bir WS2812 sürücüsü değildir. |

## Kullanım notları

- Genel API'leri ana döngüden çağırın. SDK kesme fonksiyonlarını doğrudan çağırmayın.
- Durum döndüren birçok fonksiyonda 0 başarıdır. `dwin_uart_read()` ve `dwin_timer_expired()` gibi sorgular farklıdır; başlık yorumunu kontrol edin.
- `dwin_legacy.h`, eski fonksiyon isimlerine uyarlama sunar. Yeni uygulamalarda yukarıdaki genel API'leri tercih edin.

---

# SDK General Functions

This document briefly describes the main functions used by an application. For parameters and return values, see the English comments in the relevant `.h` file.

## Initialization and main loop

Include `#include "sdcc/dwin_sdk.h"` in your application.

| Function | Purpose |
| --- | --- |
| `t5l_board_init()` | Apply basic processor and port settings. Call this first. |
| `dwin_services_init()` | Start the selected SDK services and the Timer2 time base. |
| `dwin_poll()` | Run timer, DGUS and selected RTC services. Call continuously from the main loop. |

Service flags are `DWIN_SERVICE_UART2`, `DWIN_SERVICE_DGUS`, `DWIN_SERVICE_RTC` and `DWIN_SERVICE_SD2058`. Combine flags with `|`. Selecting DGUS also enables UART2. Do not select both RTC services together.

## Display and VP memory

| Function | Purpose |
| --- | --- |
| `dgus_write_vp16()` / `dgus_read_vp16()` | Write / read a 16-bit value at a VP address. |
| `dgus_write_vp_bytes()` / `dgus_read_vp_bytes()` | Write / read a byte array in VP memory. |
| `dgus_write_vp_words()` / `dgus_read_vp_words()` | Transfer data with the length specified in 16-bit words; the data buffer is a byte array. |
| `dwin_page_change()` | Change the display page. |
| `dwin_touch_switch()` | Enable / disable a touch control on a specified page. |
| `dwin_vp_compare()` | Compare the contents of two VP regions. |

## UART and DGUS communication

| Function | Purpose |
| --- | --- |
| `dwin_uart_init()` | Initialize UART2, UART3, UART4 or UART5 at the selected baud rate. |
| `dwin_uart_queue()` | Add a complete packet to the UART transmit buffer. |
| `dwin_uart_read()` | Read one byte from the receive buffer. |
| `dwin_uart_overflow()` | Report and clear receive overflow; discard buffered data when overflow has occurred. |
| `dwin_uart_rx_event()` | Report receive activity and clear its activity flag. |
| `dwin_uart_rs485()` | Enable / disable automatic RS485 direction control for UART4/5. |
| `dwin_dgus_enable()` | Enable / disable DGUS on an initialized UART. |
| `dgus_crc16()` | Calculate the CRC-16 of a byte array. |

Do not consume the same UART receive buffer through both raw UART code and the DGUS parser. In normal use, `dwin_poll()` handles DGUS processing.

## GPIO, ADC and PWM

| Function | Purpose |
| --- | --- |
| `dwin_gpio_mode()` | Set a pin as input / output. |
| `dwin_gpio_read()` / `dwin_gpio_write()` | Read / change a pin's logic level. |
| `dwin_adc_read()` | Read the selected ADC channel's value from the GUI VP area. |
| `dwin_pwm_init()` | Configure a PWM channel and its period. |
| `dwin_pwm_set()` | Change the PWM duty cycle as a percentage. |

The GPIO pin must be accessible on the target board and must not be assigned to another peripheral.

## Timers and watchdog

| Function | Purpose |
| --- | --- |
| `timer2_get_ms()` | Read the 16-bit millisecond counter; the counter wraps around. |
| `dwin_timer_start()` / `dwin_timer_stop()` | Start / stop software timer 0..7. |
| `dwin_timer_expired()` | Return 1 once when the timer expires, then disable it. |
| `dwin_delay_ms()` | Perform a blocking millisecond delay without servicing SDK tasks. |
| `dwin_delay_us()` | Perform an approximate software delay; not calibrated for precise timing. |
| `dwin_timer_hw_init()` / `dwin_timer_hw_stop()` | Start / stop hardware Timer0/1. |
| `dwin_timer_hw_ticks()` | Read the Timer0/1 interrupt counter. |
| `dwin_watchdog_enable()` / `dwin_watchdog_feed()` | Enable / disable the watchdog and feed it, respectively. |

## RTC

| Function | Purpose |
| --- | --- |
| `dwin_rtc_read()` | Read the date and time from the selected RTC. |
| `dwin_rtc_set()` | Set the selected RTC's date and time. |
| `dwin_rtc_sync_display()` | Copy RTC values into the display's date/time VP area. |
| `dwin_rtc_apply_request()` | Process a time-setting request from the display. |

Time is stored in an `rtc_time_t` structure. The year field is 0..99, representing 2000..2099. When an RTC service is selected, `dwin_poll()` handles periodic processing.

## Persistent storage and hardware arithmetic

| Function | Purpose |
| --- | --- |
| `dwin_storage_init()` | Load stored VP values; save defaults if the initialization marker is absent. |
| `dwin_storage_poll()` | Save tracked VP values to Flash when they change. Called by the application. |
| `dwin_flash_transfer()` | Transfer data between VP memory and Flash. |
| `dwin_nor_transfer()` | Transfer data between VP memory and the NOR library area. |
| `dwin_mdu_mac64()` / `dwin_mdu_div64()` | Use the hardware's 64-bit MAC / division operations. |

Use `dwin_storage_t` for storage management. Flash address/length units and alignment requirements are described in the relevant header.

## LEDs

| Function | Purpose |
| --- | --- |
| `dwin_red_led_init()` / `dwin_green_led_init()` | Configure the P2.6 / P2.7 LED output and leave it off. |
| `dwin_red_led_set()` / `dwin_green_led_set()` | Turn the corresponding LED on / off. |
| `dwin_led_stream()` | Generate adjustable pulses on P0.4; this is not a calibrated WS2812 driver. |

## Usage notes

- Call general APIs from the main loop. Do not call SDK interrupt handlers directly.
- Many status-returning functions use 0 for success. Queries such as `dwin_uart_read()` and `dwin_timer_expired()` differ; check the header comment.
- `dwin_legacy.h` provides adapters for older function names. Prefer the general APIs above for new applications.
