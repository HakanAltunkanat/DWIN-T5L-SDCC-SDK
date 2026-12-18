# SDCC-based C SDK for DWIN T5L controllers

**Geliştirici:** Hakan Altunkanat  
**Sürüm:** 0.2.0-dev (geliştirme sürümü)

## Kurulum ve Derleme

Bu rehber Windows üzerinde SDK'yı GitHub'dan indirmeyi, gerekli araçları kurmayı ve firmware derlemeyi açıklar. English version follows the Turkish instructions.

## 1. SDK'yı GitHub'dan indirin

1. SDK'nın GitHub depo sayfasını açın.
2. **Code > Download ZIP** seçeneğine tıklayın.
3. İndirilen ZIP dosyasını istediğiniz klasöre çıkartın. ZIP'in içinden doğrudan derleme yapmayın.
4. `main.c` dosyası ve `sdcc` klasörünün birlikte bulunduğu klasörü açın. Bu klasör proje köküdür.

GitHub'dan ZIP indirmek için Git kurmanız gerekmez.

**SDK proje klasörü ile SDCC kurulum klasörü farklıdır:**

| Klasör | Konumu |
| --- | --- |
| SDK projesi | İndirilenler, Masaüstü veya tercih ettiğiniz başka bir klasör olabilir. Projeyi `C:\Program Files\SDCC` içine koymanız gerekmez. |
| SDCC derleyicisi | Mevcut derleme betiği derleyiciyi `C:\Program Files\SDCC\bin` altında arar. Aşağıdaki kurulum yolu yalnızca derleyici içindir. |

## 2. SDCC'yi kurun

Bu SDK, **SDCC 4.6.0** ile derlenmiştir.

1. [SDCC 4.6.0 Windows 64-bit indirme sayfasını](https://sourceforge.net/projects/sdcc/files/sdcc-win64/4.6.0/) açın.
2. `sdcc-4.6.0-x64-setup.exe` dosyasını indirin ve kurulumu çalıştırın.
3. Derleyici, assembler, başlık ve kütüphane bileşenlerini içeren standart kurulumu tamamlayın.
4. **SDCC derleyicisinin kurulum klasörünü** `C:\Program Files\SDCC` olarak seçin. Bu yol SDK projesinin konumunu sınırlamaz. SDCC'yi farklı yere kurarsanız `sdcc\build.ps1` içindeki `$sdccBin` değerini kendi kurulumunuzun `bin` klasörüne göre düzenleyin.

PowerShell'de kurulumu kontrol edin:

```powershell
& 'C:\Program Files\SDCC\bin\sdcc.exe' --version
```

Çıktıda `4.6.0` sürümünü görmelisiniz. SDK'yı derlemek için Keil, Python, Git veya Make kurulumu gerekmez. Windows PowerShell yeterlidir. VS Code kullanmak isteğe bağlıdır.

## 3. Proje klasöründe terminal açın

SDK'yı çıkarttığınız proje kökünde PowerShell açın; bu klasör İndirilenler altında da olabilir. VS Code kullanıyorsanız **File > Open Folder** ile proje kökünü açın, ardından **Terminal > New Terminal** seçin ve PowerShell terminali kullanın.

Doğru klasörde olduğunuzu kontrol edin:

```powershell
Get-Item .\main.c, .\sdcc\build.ps1
```

Her iki dosya da listelenmelidir. Kendi uygulamanızı proje kökündeki `main.c` dosyasına yazıp kaydedebilirsiniz.

## 4. Derleyin

Proje kökünde şu komutu çalıştırın:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\sdcc\build.ps1
```

Bu komut PowerShell betik iznini yalnızca başlattığı süreç için ayarlar; sistemin kalıcı yürütme politikasını değiştirmez. PATH'i elle düzenlemeniz gerekmez; betik SDCC araçlarının yolunu derleme sırasında ayarlar.

İşlem başarıyla tamamlandığında aşağıdaki mesaj görünür:

```text
BUILD OK: sdcc\build\dwin_test.ihx + sdcc\build\T5L51.bin
```

Ekrana yüklenecek firmware dosyası:

```text
sdcc\build\T5L51.bin
```

`build` klasörü otomatik oluşturulur. `main.c` veya SDK kaynaklarını değiştirdikten sonra aynı komutu tekrar çalıştırın; çıktı dosyaları yenilenir.

---

# SDCC-based C SDK for DWIN T5L controllers

**Author:** Hakan Altunkanat  
**Version:** 0.2.0-dev (development version)

## Setup and Build

This guide explains how to download the SDK from GitHub, install the required tools, and build firmware on Windows.

## 1. Download the SDK from GitHub

1. Open the SDK's GitHub repository page.
2. Select **Code > Download ZIP**.
3. Extract the downloaded ZIP into a folder of your choice. Do not build directly inside the ZIP archive.
4. Open the folder containing both `main.c` and the `sdcc` directory. This folder is the project root.

Git is not required to download a ZIP from GitHub.

**The SDK project folder and the SDCC installation folder are different:**

| Folder | Location |
| --- | --- |
| SDK project | Can be in Downloads, on the Desktop, or in another folder of your choice. You do not need to place the project inside `C:\Program Files\SDCC`. |
| SDCC compiler | The current build script looks for compiler tools in `C:\Program Files\SDCC\bin`. The installation path below applies only to the compiler. |

## 2. Install SDCC

This SDK has been built with **SDCC 4.6.0**.

1. Open the [SDCC 4.6.0 Windows 64-bit download page](https://sourceforge.net/projects/sdcc/files/sdcc-win64/4.6.0/).
2. Download `sdcc-4.6.0-x64-setup.exe` and run the installer.
3. Complete the standard installation, including the compiler, assembler, headers, and libraries.
4. Set the **SDCC compiler installation folder** to `C:\Program Files\SDCC`. This does not restrict the location of the SDK project. If you install SDCC elsewhere, update `$sdccBin` in `sdcc\build.ps1` to point to your installation's `bin` folder.

Verify the installation in PowerShell:

```powershell
& 'C:\Program Files\SDCC\bin\sdcc.exe' --version
```

The output should report version `4.6.0`. Building this SDK does not require Keil, Python, Git, or Make. Windows PowerShell is sufficient. VS Code is optional.

## 3. Open a terminal in the project folder

Open PowerShell in the extracted SDK project root; this folder can be inside Downloads. If using VS Code, open the project root with **File > Open Folder**, then select **Terminal > New Terminal** and use a PowerShell terminal.

Check that you are in the correct folder:

```powershell
Get-Item .\main.c, .\sdcc\build.ps1
```

Both files should be listed. Write your application in `main.c` in the project root and save it.

## 4. Build

Run this command from the project root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\sdcc\build.ps1
```

This command sets the script execution policy only for the process it starts; it does not change the system's persistent execution policy. You do not need to edit PATH manually: the script sets the SDCC tools path for the duration of the build.

A successful build ends with:

```text
BUILD OK: sdcc\build\dwin_test.ihx + sdcc\build\T5L51.bin
```

The firmware file to load onto the display is:

```text
sdcc\build\T5L51.bin
```

The `build` folder is created automatically. Run the same command again after changing `main.c` or SDK sources; the output files will be regenerated.
