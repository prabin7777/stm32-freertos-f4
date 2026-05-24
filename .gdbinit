# GDB init for FreeRTOS STM32F4 Nucleo
# Usage (GDB-MI): arm-none-eabi-gdb -q --interpreter=mi2 build/freertos-f4.elf
# Usage (plain):  arm-none-eabi-gdb -q -x .gdbinit build/freertos-f4.elf

set pagination off
set print pretty on
set mem inaccessible-by-default off

# Connect to OpenOCD GDB server (start OpenOCD first: openocd -f openocd.cfg)
target extended-remote :3333

# Reset and halt before loading
monitor reset halt

# Load firmware
load

# Reset to entry point
monitor reset init

# ---- Useful RTOS inspection commands -----------------------------------
# After 'continue', break with Ctrl-C then:
#
#   info threads              → list all FreeRTOS tasks with state
#   thread <N>                → switch to task context
#   bt                        → backtrace of current task
#   info locals               → locals in current task frame
#
#   p xBlinkyTaskHandle       → blinky TCB pointer
#   p xUartTaskHandle         → uart   TCB pointer
#   p *xBlinkyTaskHandle      → full TCB contents
#
#   p uxTaskGetStackHighWaterMark(xBlinkyTaskHandle)  → min free stack words
#   p uxTaskGetStackHighWaterMark(xUartTaskHandle)
#
#   monitor rtos info         → OpenOCD RTOS details
#
# ---- Helper breakpoints ------------------------------------------------
# Break on stack overflow hook:
#   b vApplicationStackOverflowHook
#
# Break on malloc failure hook:
#   b vApplicationMallocFailedHook
# ------------------------------------------------------------------------

continue
