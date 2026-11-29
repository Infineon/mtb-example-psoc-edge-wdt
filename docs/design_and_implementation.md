[Click here](../README.md) to view the README.

## Design and implementation

The design of this application is minimalistic to get started with code examples on PSOC&trade; Edge MCU devices. All PSOC&trade; Edge E84 and E846 MCU applications have a dual-CPU three-project structure to develop code for the CM33 and CM55 cores. The CM33 core has two separate projects for the secure processing environment (SPE) and non-secure processing environment (NSPE). A project folder consists of various subfolders, each denoting a specific aspect of the project. The three project folders are as follows:

**Table 1. Application projects**

Project | Description
--------|------------------------
*proj_cm33_s* | Project for CM33 secure processing environment (SPE)
*proj_cm33_ns* | Project for CM33 non-secure processing environment (NSPE)
*proj_cm55* | CM55 project

<br>

In this code example, at device reset, the secured boot process starts from the ROM boot with the secured enclave (SE) as the root of trust (RoT). From the secured enclave, the boot flow is passed on to the system CPU subsystem where the secure CM33 application starts. After all necessary secure configurations, the flow is passed on to the non-secure CM33 application. Resource initialization for this example is performed by this CM33 non-secure project. It configures the system clocks, pins, clock to peripheral connections, and other platform resources. It then enables the CM55 core using the `Cy_SysEnableCM55()` function and the CM55 core is subsequently put to DeepSleep mode.

The WDT in PSOC&trade; Edge MCU is a 22-bit timer and uses the precision internal low-speed oscillator (PILO) clock of 32 kHz. The WDT is configured using PDL APIs. These APIs configure the ignored bits and the match count for the desired period. The total timeout period of the WDT consists of three match events. To avoid a WDT reset, the firmware must clear the WDT before the third match event.

> **Notes:**

- Do not enable the interrupt and clear the WDT match event in the main loop. If interrupt is enabled, upon an interrupt, clear to avoid repeated execution of the WDT interrupt handler, which removes the actual purpose of the WDT

- The `WDT_TIME_OUT_MS` macro specifies the timeout for the reset event in milliseconds. The default value is '4000'. Change this value to get a different time out

- To simulate a malfunction, the main loop contains a blocking function (infinite `while` loop). Enabling this blocking function causes WDT match events not to be cleared. After three match events, the device resets. The firmware blinks the user LED twice when the device comes out of reset