param([string]$AppSource='')
$ErrorActionPreference='Stop'
$sdccBin='C:\Program Files\SDCC\bin'
if(!(Test-Path -LiteralPath (Join-Path $sdccBin 'sdcc.exe'))){throw "SDCC not found: $sdccBin"}
if(!$AppSource){$AppSource=Join-Path $PSScriptRoot '..\main.c'}
$AppSource=(Resolve-Path -LiteralPath $AppSource).Path
$oldPath=$env:PATH
$env:PATH=$sdccBin+';'+$oldPath
$buildDir=Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Path $buildDir -Force | Out-Null
$units=@('t5l_startup','dgus_vp','t5l_board','t5l_timer2','t5l_uart2','dgus_crc','dgus_protocol','rtc_i2c','rtc_rx8130','rtc_sd2058','dwin_peripherals','dwin_uart','dgus_uart3','dgus_uart4','dgus_uart5','dgus_multi','dwin_storage','dwin_led','dwin_legacy','dwin_sdk')
$total=$units.Count+4
Push-Location $buildDir
try {
    Write-Host "[1/$total] Compile application"
    & sdcc -mmcs51 --model-large -I "$PSScriptRoot" -c "$AppSource" -o main.rel
    if($LASTEXITCODE -ne 0){throw 'Application compilation failed'}
    $step=1;$objects=@('main.rel')
    foreach($unit in $units){
        $step++;Write-Host "[$step/$total] Compile $unit"
        & sdcc -mmcs51 --model-large -c "..\$unit.c" -o "$unit.rel"
        if($LASTEXITCODE -ne 0){throw "Compile failed: $unit"}
        $objects+="$unit.rel"
    }
    $step++;Write-Host "[$step/$total] Assemble fixed vectors and signature"
    & sdas8051 -plosgff dwin_layout.rel '..\dwin_layout.asm'
    if($LASTEXITCODE -ne 0){throw 'Assembly failed'}
    $objects+='dwin_layout.rel'
    $step++;Write-Host "[$step/$total] Link CODE 0100..FEFF, XDATA 8000..FFFF"
    & sdcc -mmcs51 --model-large --code-loc 0x0100 --code-size 0xFE00 --xram-loc 0x8000 --xram-size 0x8000 --iram-size 0x100 -o dwin_test.ihx @objects
    if($LASTEXITCODE -ne 0){throw 'Link failed'}
    & (Join-Path $PSScriptRoot 'verify_layout.ps1') -BuildDir $buildDir
    $step++;Write-Host "[$step/$total] Convert Intel HEX to binary"
    & makebin -p dwin_test.ihx T5L51.bin
    if($LASTEXITCODE -ne 0){throw 'Binary conversion failed'}
    & (Join-Path $PSScriptRoot 'verify_layout.ps1') -BuildDir $buildDir -VerifyBin
    Write-Host 'BUILD OK: sdcc\build\dwin_test.ihx + sdcc\build\T5L51.bin'
} finally {Pop-Location;$env:PATH=$oldPath}


