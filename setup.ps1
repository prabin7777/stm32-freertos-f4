<#
.SYNOPSIS
  Downloads FreeRTOS-Kernel and STM32F4 CMSIS headers into the project tree.
  Run once before the first build: .\setup.ps1
#>

$ErrorActionPreference = "Stop"

# ---- FreeRTOS Kernel -------------------------------------------------------
Write-Host "`n[1/2] Cloning FreeRTOS-Kernel..." -ForegroundColor Cyan

if (Test-Path "FreeRTOS\.git") {
    Write-Host "  Already present, skipping." -ForegroundColor Gray
} else {
    git clone --depth 1 `
        https://github.com/FreeRTOS/FreeRTOS-Kernel.git `
        FreeRTOS
    Write-Host "  Done." -ForegroundColor Green
}

# ---- CMSIS headers (from STM32CubeF4) --------------------------------------
Write-Host "`n[2/2] Downloading CMSIS headers from STM32CubeF4..." -ForegroundColor Cyan

$base = "https://raw.githubusercontent.com/STMicroelectronics/STM32CubeF4/master"

$files = @{
    # ARM CMSIS core
    "CMSIS/Include/core_cm4.h"             = "$base/Drivers/CMSIS/Include/core_cm4.h"
    "CMSIS/Include/cmsis_gcc.h"            = "$base/Drivers/CMSIS/Include/cmsis_gcc.h"
    "CMSIS/Include/cmsis_version.h"        = "$base/Drivers/CMSIS/Include/cmsis_version.h"
    "CMSIS/Include/cmsis_compiler.h"       = "$base/Drivers/CMSIS/Include/cmsis_compiler.h"
    "CMSIS/Include/mpu_armv7.h"            = "$base/Drivers/CMSIS/Include/mpu_armv7.h"

    # STM32F4 device headers
    "CMSIS/Device/ST/STM32F4xx/Include/stm32f4xx.h"         = "$base/Drivers/CMSIS/Device/ST/STM32F4xx/Include/stm32f4xx.h"
    "CMSIS/Device/ST/STM32F4xx/Include/stm32f401xe.h"        = "$base/Drivers/CMSIS/Device/ST/STM32F4xx/Include/stm32f401xe.h"
    "CMSIS/Device/ST/STM32F4xx/Include/system_stm32f4xx.h"   = "$base/Drivers/CMSIS/Device/ST/STM32F4xx/Include/system_stm32f4xx.h"
}

foreach ($dest in $files.Keys) {
    $url = $files[$dest]
    if (Test-Path $dest) {
        Write-Host "  [skip] $dest" -ForegroundColor Gray
        continue
    }
    $dir = Split-Path $dest -Parent
    if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
    Write-Host "  Downloading $dest ..."
    try {
        Invoke-WebRequest -Uri $url -OutFile $dest -UseBasicParsing
    } catch {
        Write-Host "  [WARN] Failed: $url" -ForegroundColor Yellow
        Write-Host "         $_" -ForegroundColor Yellow
    }
}

Write-Host "`nSetup complete. Run 'make' to build." -ForegroundColor Green
Write-Host ""
Write-Host "Quick-start:" -ForegroundColor White
Write-Host "  make                   # build"
Write-Host "  make flash             # flash via OpenOCD"
Write-Host "  openocd -f openocd.cfg # start GDB server (keep running)"
Write-Host "  arm-none-eabi-gdb -q --interpreter=mi2 build/freertos-f4.elf"
Write-Host "    (gdb) source .gdbinit"
Write-Host "    (gdb) info threads     # list FreeRTOS tasks"
Write-Host "    (gdb) thread 2         # switch to Blinky task"
Write-Host "    (gdb) p uxTaskGetStackHighWaterMark(xBlinkyTaskHandle)"
