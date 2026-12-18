param(
    [string]$BuildDir = (Join-Path $PSScriptRoot 'build'),
    [switch]$VerifyBin
)
$ErrorActionPreference = 'Stop'

# Validate Intel HEX checksum and detect overlapping emitted bytes.
$memory = @{}
$upper = 0
$eof = $false
foreach ($line in Get-Content -LiteralPath (Join-Path $BuildDir 'dwin_test.ihx')) {
    if ($eof) { throw 'Data after HEX EOF' }
    if ($line -notmatch '^:([0-9A-Fa-f]{2})+$') { throw 'Invalid HEX record' }
    $bytes = @()
    for ($i = 1; $i -lt $line.Length; $i += 2) {
        $bytes += [Convert]::ToInt32($line.Substring($i, 2), 16)
    }
    $count = $bytes[0]
    if ($bytes.Count -ne $count + 5) { throw 'HEX length mismatch' }
    if ((($bytes | Measure-Object -Sum).Sum % 256) -ne 0) { throw 'HEX checksum mismatch' }
    $address = ($bytes[1] -shl 8) + $bytes[2]
    switch ($bytes[3]) {
        0 {
            for ($j = 0; $j -lt $count; $j++) {
                $absolute = $upper + $address + $j
                if ($absolute -gt 0xFEFF) { throw 'Code exceeds chosen 0xFEFF limit' }
                if ($memory.ContainsKey($absolute)) { throw ('Overlapping HEX byte at 0x{0:X4}' -f $absolute) }
                $memory[$absolute] = $bytes[4 + $j]
            }
        }
        1 { $eof = $true }
        2 { $upper = (($bytes[4] -shl 8) + $bytes[5]) -shl 4 }
        4 { $upper = (($bytes[4] -shl 8) + $bytes[5]) -shl 16 }
        default { throw 'Unexpected HEX record type' }
    }
}
if (!$eof) { throw 'Missing HEX EOF' }

$signature = @(0xFF,0xFF,0x44,0x57,0x49,0x4E,0x54,0x35)
for ($i = 0; $i -lt $signature.Count; $i++) {
    if ($memory[0xF8 + $i] -ne $signature[$i]) { throw 'DWIN signature mismatch' }
}
$vectors = @(0x03,0x0B,0x13,0x1B,0x23,0x2B,0x4B,0x53,0x5B,0x63,0x6B,0x83)
$activeVectors=@{0x0B='_timer0_isr';0x1B='_timer1_isr';0x23='_uart2_isr';0x2B='_timer2_isr';0x53='_uart4_tx_isr';0x5B='_uart4_rx_isr';0x63='_uart5_tx_isr';0x6B='_uart5_rx_isr';0x83='_uart3_isr'}
$allowedLow = @(0,1,2) + $vectors + @(0xF8..0xFF)
foreach($v in $activeVectors.Keys){$allowedLow+=@(($v+1),($v+2))}
foreach ($address in $memory.Keys) {
    if ($address -lt 0x100 -and $address -notin $allowedLow) { throw 'Unexpected code in reserved low region' }
}
foreach ($address in $vectors) {
    if ($activeVectors.ContainsKey($address)) { continue }
    if ($memory[$address] -ne 0x32) { throw 'Missing RETI interrupt placeholder' }
}

$mapText = Get-Content -LiteralPath (Join-Path $BuildDir 'dwin_test.map') -Raw
<#
.SYNOPSIS
Resolve a named code symbol from the generated SDCC map.
.PARAMETER Name
Exact linker symbol name, including any leading underscores.
.OUTPUTS
Integer code address. Throws if the symbol is missing.
#>
function Get-CodeSymbol([string]$Name) {
    $pattern = '(?m)^\s*C:\s+([0-9A-Fa-f]{8})\s+' + [regex]::Escape($Name) + '\s'
    $match = [regex]::Match($mapText, $pattern)
    if (!$match.Success) { throw "Missing code symbol: $Name" }
    return [Convert]::ToInt32($match.Groups[1].Value, 16)
}
$runtime = Get-CodeSymbol '__sdcc_gsinit_startup'
foreach($v in $activeVectors.Keys){
    $target=Get-CodeSymbol $activeVectors[$v]
    if($memory[$v] -ne 2 -or (($memory[$v+1] -shl 8)+$memory[$v+2]) -ne $target){throw "Invalid SDK interrupt vector: $v"}
}
Write-Host 'CHECK OK: all 9 SDK interrupt vectors target real ISRs; unused EX0/EX1/CAN remain RETI'
$hook = Get-CodeSymbol '___sdcc_external_startup'
$main = Get-CodeSymbol '_main'
$program = Get-CodeSymbol '__sdcc_program_startup'
$timerIsr = Get-CodeSymbol '_timer2_isr'
$uartIsr = Get-CodeSymbol '_uart2_isr'
if ($memory[0x23] -ne 0x02 -or (($memory[0x24] -shl 8) + $memory[0x25]) -ne $uartIsr) { throw 'UART2 vector does not jump to ISR' }
if ($memory[0x2B] -ne 0x02 -or (($memory[0x2C] -shl 8) + $memory[0x2D]) -ne $timerIsr) { throw 'Timer2 vector does not jump to ISR' }
foreach ($address in @($runtime,$hook,$main,$program)) {
    if ($address -lt 0x100) { throw 'Program symbol below 0x0100' }
}
if ($memory[0] -ne 0x02 -or (($memory[1] -shl 8) + $memory[2]) -ne $runtime) { throw 'Reset does not jump to runtime' }
# Installed SDCC 4.6 runtime: MOV SP,#value, then LCALL early hook.
if ($memory[$runtime] -ne 0x75 -or $memory[$runtime+1] -ne 0x81) { throw 'Unexpected runtime stack initialization' }
if ($memory[$runtime+3] -ne 0x12 -or (($memory[$runtime+4] -shl 8) + $memory[$runtime+5]) -ne $hook) { throw 'Runtime does not call our hardware hook first' }
if ($memory[$program] -ne 0x12 -or (($memory[$program+1] -shl 8) + $memory[$program+2]) -ne $main) { throw 'Program startup does not call main' }

# Build integrity checks require only generated SDK outputs.
foreach ($area in @('XSEG','XISEG')) {
    $start = Get-CodeSymbol ('s_' + $area)
    $size = Get-CodeSymbol ('l_' + $area)
    if ($size -gt 0 -and ($start -lt 0x8000 -or $start + $size -gt 0x10000)) { throw "XDATA out of range: $area" }
}
Write-Host ('CHECK OK: reset -> runtime 0x{0:X4} -> hardware hook 0x{1:X4}; main 0x{2:X4}' -f $runtime,$hook,$main)
Write-Host 'CHECK OK: signature at 0x00F8, no overlap, code within chosen range'
if ($VerifyBin) {
    $binary = [System.IO.File]::ReadAllBytes((Join-Path $BuildDir 'T5L51.bin'))
    $lastAddress = ($memory.Keys | Measure-Object -Maximum).Maximum
    if ($binary.Length -ne $lastAddress + 1) { throw 'Binary length differs from HEX address range' }
    for ($address = 0; $address -lt $binary.Length; $address++) {
        # SDCC makebin pads unoccupied addresses with 0xFF.
        $expected = 0xFF
        if ($memory.ContainsKey($address)) { $expected = $memory[$address] }
        if ($binary[$address] -ne $expected) { throw ('BIN/HEX mismatch at 0x{0:X4}' -f $address) }
    }
    Write-Host ('CHECK OK: BIN matches HEX at every address; gaps filled with FF; size {0} bytes' -f $binary.Length)
}



