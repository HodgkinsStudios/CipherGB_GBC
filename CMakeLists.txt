# CipherGB — Created by Jacob Hodgkins
cmake_minimum_required(VERSION 3.16)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/cipher_version.h" CIPHER_VERSION_LINE REGEX "^#define CIPHER_PRODUCT_VERSION ")
string(REGEX MATCH "[0-9]+\\.[0-9]+(\\.[0-9]+)?" CIPHER_PRODUCT_VERSION "${CIPHER_VERSION_LINE}")
project(CipherGB_GBC VERSION ${CIPHER_PRODUCT_VERSION} LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(CIPHER_BUILD_FRONTEND "Build Linux X11 frontend" ON)
option(CIPHER_BUILD_TESTS "Build core implementation tests" OFF)
option(CIPHER_BUILD_DMG_TICK_TRACE "Build opt-in, diagnostic-only DMG per-T-clock PPU/IRQ tracer (no shipping core changes)" OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built")
add_library(CipherGB_Core SHARED src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp src/gb/GB.cpp)
target_include_directories(CipherGB_Core PUBLIC "${PROJECT_SOURCE_DIR}/include" PRIVATE "${PROJECT_SOURCE_DIR}/src/common")
target_compile_options(CipherGB_Core PRIVATE -Wall -Wextra -Wpedantic -fvisibility=hidden)
target_compile_definitions(CipherGB_Core PRIVATE CIPHER_CORE_BUILD=1)
set_target_properties(CipherGB_Core PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 0)
# This is a standalone diagnostic build with its own shared object. It cannot
# affect the shipping DMG or CGB core binaries, and is OFF unless requested.
if(CIPHER_BUILD_DMG_TICK_TRACE)
  add_library(CipherGB_TCycleTrace SHARED src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp src/gb/GB.cpp)
  target_include_directories(CipherGB_TCycleTrace PUBLIC "${PROJECT_SOURCE_DIR}/include" PRIVATE "${PROJECT_SOURCE_DIR}/src/common")
  target_compile_options(CipherGB_TCycleTrace PRIVATE -Wall -Wextra -Wpedantic -fvisibility=hidden)
  target_compile_definitions(CipherGB_TCycleTrace PRIVATE CIPHER_CORE_BUILD=1 CIPHER_DMG_TICK_TRACE=1)
  set_target_properties(CipherGB_TCycleTrace PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 0)
endif()
# A separate compiled core with independent C ABI and its own state, memory and
# hardware emulation. It shares CPU/APU implementation source, not binaries.
add_library(CipherGBC_Core SHARED src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp src/gbc/GBC.cpp)
target_include_directories(CipherGBC_Core PUBLIC "${PROJECT_SOURCE_DIR}/include" PRIVATE "${PROJECT_SOURCE_DIR}/src/common")
target_compile_options(CipherGBC_Core PRIVATE -Wall -Wextra -Wpedantic -fvisibility=hidden)
target_compile_definitions(CipherGBC_Core PRIVATE CIPHER_CORE_BUILD=1 CIPHER_ENABLE_CGB=1)
set_target_properties(CipherGBC_Core PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 0)
# Optimise the reusable .so independently of the frontend. Keep Debug builds
# fully debuggable; GCC/Clang Release uses -O3 and optional safe cross-TU LTO.
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  include(CheckIPOSupported)
  check_ipo_supported(RESULT CIPHER_IPO_SUPPORTED OUTPUT CIPHER_IPO_MESSAGE)
  if(CIPHER_IPO_SUPPORTED)
    set_property(TARGET CipherGB_Core PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
    set_property(TARGET CipherGBC_Core PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
  endif()
endif()

if(CIPHER_BUILD_FRONTEND)
  find_package(ZLIB REQUIRED)
  find_package(X11 REQUIRED)
  add_executable(CipherGB_GBC src/frontend/Main.cpp src/frontend/Gamepad.cpp src/frontend/FileDialog.cpp src/frontend/RomArchive.cpp src/frontend/Controls.cpp src/frontend/AudioOutput.cpp)
  target_include_directories(CipherGB_GBC PRIVATE "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/frontend")
  target_link_libraries(CipherGB_GBC PRIVATE CipherGB_Core CipherGBC_Core X11::X11 ZLIB::ZLIB ${CMAKE_DL_LIBS})
  target_compile_options(CipherGB_GBC PRIVATE -Wall -Wextra -Wpedantic)
  set_target_properties(CipherGB_GBC PROPERTIES BUILD_WITH_INSTALL_RPATH TRUE BUILD_RPATH "$ORIGIN" INSTALL_RPATH "$ORIGIN")
endif()
if(CIPHER_BUILD_TESTS)
  enable_testing()
  function(cipher_test name file label)
    add_executable(${name} ${file})
    target_link_libraries(${name} PRIVATE CipherGB_Core)
    target_include_directories(${name} PRIVATE "${PROJECT_SOURCE_DIR}/include")
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
    if(NOT "${label}" STREQUAL "")
      add_test(NAME ${label} COMMAND ${name})
    endif()
  endfunction()
  add_executable(cipher_cgb_hardware_tests tests/CgbHardwareTests.cpp)
  target_include_directories(cipher_cgb_hardware_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_hardware_tests PRIVATE CipherGBC_Core CipherGB_Core)
  set_target_properties(cipher_cgb_hardware_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_initial_hardware COMMAND cipher_cgb_hardware_tests)
  add_executable(cipher_cgb_cp14_tests tests/CgbCP14TimingTests.cpp)
  target_include_directories(cipher_cgb_cp14_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_cp14_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_cp14_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_cp14_clock_dma COMMAND cipher_cgb_cp14_tests)

  add_executable(cipher_cgb_cp15_tests tests/CgbCP15Tests.cpp)
  target_include_directories(cipher_cgb_cp15_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_cp15_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_cp15_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_cp15_timed_vram_dma_fetch COMMAND cipher_cgb_cp15_tests)
  add_executable(cipher_cgb_cp16_tests tests/CgbCP16WindowTests.cpp)
  target_include_directories(cipher_cgb_cp16_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_cp16_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_cp16_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_cp16_window_y_trigger COMMAND cipher_cgb_cp16_tests)
  add_executable(cipher_cp17_cpu_ppu_tests tests/HardwareCP17CpuPpuTests.cpp)
  target_link_libraries(cipher_cp17_cpu_ppu_tests PRIVATE CipherGB_Core CipherGBC_Core)
  target_include_directories(cipher_cp17_cpu_ppu_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  set_target_properties(cipher_cp17_cpu_ppu_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cp17_cpu_ppu_fifo COMMAND cipher_cp17_cpu_ppu_tests)
  add_executable(cipher_cgb_cp18_obj_dma_stat_tests tests/CgbCP18ObjDmaStatTests.cpp)
  target_include_directories(cipher_cgb_cp18_obj_dma_stat_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_cp18_obj_dma_stat_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_cp18_obj_dma_stat_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_cp18_obj_dma_stat COMMAND cipher_cgb_cp18_obj_dma_stat_tests)
  add_executable(cipher_cgb_cp19_cpu_clock_tests tests/CgbCP19CpuClockTests.cpp)
  target_include_directories(cipher_cgb_cp19_cpu_clock_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_cp19_cpu_clock_tests PRIVATE CipherGBC_Core CipherGB_Core)
  set_target_properties(cipher_cgb_cp19_cpu_clock_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_cp19_cpu_stop_clock COMMAND cipher_cgb_cp19_cpu_clock_tests)
  add_executable(cipher_cgb_cp20_serial_tests tests/CgbCP20LinkSerialTests.cpp)
  target_include_directories(cipher_cgb_cp20_serial_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_cp20_serial_tests PRIVATE CipherGBC_Core CipherGB_Core)
  set_target_properties(cipher_cgb_cp20_serial_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_cp20_link_serial COMMAND cipher_cgb_cp20_serial_tests)
  add_executable(cipher_cgb_cp20_pcm_rumble_tests tests/CgbCP20PcmRumbleTests.cpp)
  target_include_directories(cipher_cgb_cp20_pcm_rumble_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_cp20_pcm_rumble_tests PRIVATE CipherGBC_Core CipherGB_Core)
  set_target_properties(cipher_cgb_cp20_pcm_rumble_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_cp20_pcm_rumble COMMAND cipher_cgb_cp20_pcm_rumble_tests)
  add_executable(cipher_cgb_cp20_infrared_tests tests/CgbCP20InfraredTests.cpp)
  target_include_directories(cipher_cgb_cp20_infrared_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_cp20_infrared_tests PRIVATE CipherGBC_Core CipherGB_Core)
  set_target_properties(cipher_cgb_cp20_infrared_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_cp20_infrared COMMAND cipher_cgb_cp20_infrared_tests)
  add_executable(cipher_cgb_next_mapper_tests tests/CgbNextMapperTests.cpp)
  target_include_directories(cipher_cgb_next_mapper_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_next_mapper_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_next_mapper_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_next_mbc7_huc3 COMMAND cipher_cgb_next_mapper_tests)
  add_executable(cipher_cgb_shared_mapper_tests tests/GBNextMapperTests.cpp)
  target_compile_definitions(cipher_cgb_shared_mapper_tests PRIVATE CROSS_CGB)
  target_include_directories(cipher_cgb_shared_mapper_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_shared_mapper_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_shared_mapper_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_shared_wisdom_huc1 COMMAND cipher_cgb_shared_mapper_tests)
  add_executable(cipher_cgb_sachen_tests tests/SharedSachenMapperTests.cpp)
  target_compile_definitions(cipher_cgb_sachen_tests PRIVATE CROSS_CGB)
  target_include_directories(cipher_cgb_sachen_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_sachen_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_sachen_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_sachen_mmc1 COMMAND cipher_cgb_sachen_tests)
  add_executable(cipher_cgb_gbx_tests tests/SharedGbxTests.cpp)
  target_compile_definitions(cipher_cgb_gbx_tests PRIVATE CROSS_CGB)
  target_include_directories(cipher_cgb_gbx_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_gbx_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_gbx_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_gbx_metadata COMMAND cipher_cgb_gbx_tests)
  cipher_test(cipher_gb_gbx_tests tests/SharedGbxTests.cpp gb_gbx_metadata)
  add_executable(cipher_cgb_nt_old1_tests tests/SharedNtOld1MapperTests.cpp)
  target_compile_definitions(cipher_cgb_nt_old1_tests PRIVATE CROSS_CGB)
  target_include_directories(cipher_cgb_nt_old1_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_nt_old1_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_nt_old1_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_nt_old1 COMMAND cipher_cgb_nt_old1_tests)
  add_executable(cipher_cgb_mbc1_routing_tests tests/CgbMbc1RoutingTests.cpp)
  target_include_directories(cipher_cgb_mbc1_routing_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_mbc1_routing_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_mbc1_routing_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_mbc1_routing COMMAND cipher_cgb_mbc1_routing_tests)
  cipher_test(cipher_gb_huc3_tests tests/GBHuC3Tests.cpp gb_huc3_shared)
  add_executable(cipher_cgb_next_boot_phase_tests tests/CgbNextBootPhaseTests.cpp)
  target_include_directories(cipher_cgb_next_boot_phase_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cgb_next_boot_phase_tests PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cgb_next_boot_phase_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cgb_next_boot_phase COMMAND cipher_cgb_next_boot_phase_tests)
  # CP23: exercise CPU/interrupt boundary behavior in both cores, including
  # STOP with IME enabled and unrelated IE/IF requests.
  add_executable(cipher_cp23_cpu_interrupt_tests tests/CP23CpuInterruptTests.cpp)
  target_include_directories(cipher_cp23_cpu_interrupt_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cp23_cpu_interrupt_tests PRIVATE CipherGB_Core CipherGBC_Core)
  set_target_properties(cipher_cp23_cpu_interrupt_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cp23_cpu_irq_stop_wakeup COMMAND cipher_cp23_cpu_interrupt_tests)
  # CP23: all legal first-instruction opcode timings in the CGB post-boot state.
  add_executable(cipher_cp23_cgb_opcode_coverage tests/CP23CgbOpcodeCoverage.cpp)
  target_include_directories(cipher_cp23_cgb_opcode_coverage PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cp23_cgb_opcode_coverage PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cp23_cgb_opcode_coverage PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cp23_cgb_opcode_clock_coverage COMMAND cipher_cp23_cgb_opcode_coverage)
  cipher_test(cipher_cp17_opcode_coverage tests/CP17OpcodeCoverage.cpp cp17_all_opcodes)
  cipher_test(cipher_core_tests tests/CoreTests.cpp core_scaffold)
  cipher_test(cipher_gb_next_mapper_tests tests/GBNextMapperTests.cpp gb_next_wisdom_huc1)
  cipher_test(cipher_gb_sachen_tests tests/SharedSachenMapperTests.cpp gb_sachen_mmc1)
  cipher_test(cipher_gb_nt_old1_tests tests/SharedNtOld1MapperTests.cpp gb_nt_old1)
  cipher_test(cipher_implementation_tests tests/ImplementationTests.cpp core_implementation)
  cipher_test(cipher_dmg_regressions tests/HardwareCP03Tests.cpp dmg_regressions)
  cipher_test(cipher_cp04_hardware_tests tests/HardwareCP04Tests.cpp cp04_dmg_hardware)
  cipher_test(cipher_cp05_hardware_tests tests/HardwareCP05Tests.cpp cp05_dmg_hardware)
  cipher_test(cipher_cp06_hardware_tests tests/HardwareCP06Tests.cpp cp06_dmg_hardware)
  cipher_test(cipher_cp07_hardware_tests tests/HardwareCP07Tests.cpp cp07_dmg_hardware)
  cipher_test(cipher_cp08_hardware_tests tests/HardwareCP08Tests.cpp cp08_cpu_memory_hardware)
  cipher_test(cipher_cp09_hardware_tests tests/HardwareCP09Tests.cpp cp09_cpu_memory_hardware)
  cipher_test(cipher_cp10_hardware_tests tests/HardwareCP10Tests.cpp cp10_cpu_dma_interrupt_hardware)
  cipher_test(cipher_cp11_hardware_tests tests/HardwareCP11Tests.cpp cp11_timer_unmapped_io)
  cipher_test(cipher_headless tests/Headless.cpp "")
  add_executable(cipher_gbc_headless tests/HeadlessGbc.cpp)
  target_link_libraries(cipher_gbc_headless PRIVATE CipherGBC_Core)
  target_include_directories(cipher_gbc_headless PRIVATE "${PROJECT_SOURCE_DIR}/include")
  set_target_properties(cipher_gbc_headless PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  if(CIPHER_BUILD_FRONTEND)
    add_executable(cipher_controls_tests tests/ControlsTests.cpp src/frontend/Controls.cpp)
    target_link_libraries(cipher_controls_tests PRIVATE X11::X11)
    target_include_directories(cipher_controls_tests PRIVATE "${PROJECT_SOURCE_DIR}/src/frontend")
    set_target_properties(cipher_controls_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests")
    add_test(NAME controller_config COMMAND cipher_controls_tests)
    add_executable(cipher_virtual_gamepad_tests tests/GamepadVirtualTests.cpp src/frontend/Gamepad.cpp)
    target_include_directories(cipher_virtual_gamepad_tests PRIVATE "${PROJECT_SOURCE_DIR}/src/frontend")
    target_link_libraries(cipher_virtual_gamepad_tests PRIVATE ${CMAKE_DL_LIBS})
    add_test(NAME virtual_gamepad COMMAND cipher_virtual_gamepad_tests)
    set_tests_properties(virtual_gamepad PROPERTIES SKIP_RETURN_CODE 77)
  endif()
endif()

# CP21 independent hardware regression groups for both core libraries.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_cp21_dmg_stat tests/CP21StatDmgQuirkTests.cpp)
  target_include_directories(cipher_cp21_dmg_stat PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cp21_dmg_stat PRIVATE CipherGB_Core CipherGBC_Core)
  set_target_properties(cipher_cp21_dmg_stat PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cp21_dmg_stat_write_quirk COMMAND cipher_cp21_dmg_stat)

  add_executable(cipher_cp21_rtc tests/CP21RtcElapsedTests.cpp)
  target_include_directories(cipher_cp21_rtc PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cp21_rtc PRIVATE CipherGB_Core CipherGBC_Core)
  set_target_properties(cipher_cp21_rtc PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cp21_mbc3_rtc_wall_clock COMMAND cipher_cp21_rtc)
endif()

# CP22: oscillator settling affects CGB video bus ownership.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_cp22_speed_lcd tests/CP22SpeedSwitchLcdTests.cpp)
  target_link_libraries(cipher_cp22_speed_lcd PRIVATE CipherGBC_Core)
  target_include_directories(cipher_cp22_speed_lcd PRIVATE "${PROJECT_SOURCE_DIR}/include")
  set_target_properties(cipher_cp22_speed_lcd PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cp22_cgb_stop_lcd_bus_lock COMMAND cipher_cp22_speed_lcd)
endif()

# CP22: DMG and CGB audio sweep-negation hardware regression.
if(CIPHER_BUILD_TESTS)
 add_executable(cipher_cp22_apu_sweep tests/CP22ApuSweepTests.cpp)
 target_link_libraries(cipher_cp22_apu_sweep PRIVATE CipherGB_Core CipherGBC_Core)
 target_include_directories(cipher_cp22_apu_sweep PRIVATE "${PROJECT_SOURCE_DIR}/include")
 set_target_properties(cipher_cp22_apu_sweep PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
 add_test(NAME cp22_dmg_cgb_apu_sweep_negate COMMAND cipher_cp22_apu_sweep)
endif()

# CP22: model-specific channel-three wave-RAM arbitration.
if(CIPHER_BUILD_TESTS)
 add_executable(cipher_cp22_wave_ram tests/CP22WaveRamTests.cpp)
 target_link_libraries(cipher_cp22_wave_ram PRIVATE CipherGB_Core CipherGBC_Core)
 target_include_directories(cipher_cp22_wave_ram PRIVATE "${PROJECT_SOURCE_DIR}/include")
 set_target_properties(cipher_cp22_wave_ram PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
 add_test(NAME cp22_dmg_cgb_ch3_wave_ram_ownership COMMAND cipher_cp22_wave_ram)
endif()

# CP24: exercise ROM ZIP reading with synthetic GB/GBC cartridges (no ROM assets).
if(CIPHER_BUILD_TESTS)
  find_package(ZLIB REQUIRED)
  add_executable(cipher_cp24_zip_rom_tests tests/ZipRomArchiveTests.cpp src/frontend/RomArchive.cpp)
  target_include_directories(cipher_cp24_zip_rom_tests PRIVATE "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/frontend")
  target_link_libraries(cipher_cp24_zip_rom_tests PRIVATE CipherGB_Core CipherGBC_Core ZLIB::ZLIB)
  set_target_properties(cipher_cp24_zip_rom_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cp24_gb_gbc_zip_rom_loading COMMAND cipher_cp24_zip_rom_tests)
endif()

# GB-only PPU transfer timing: sprite tile alignment, off-left OBJ and live
# two-dot OAM scan. The CGB library remains on the CP24 implementation path.
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp25_dmg_obj_timing tests/GBSpriteFetchTimingTests.cpp cp25_dmg_obj_tile_timing)
endif()

# DMG-only staged background/window tile fetch and live palette output.
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp25_dmg_bg_fifo tests/GBBgFifoTests.cpp cp25_dmg_bg_window_fifo)
endif()

# CP26: original-DMG window Y latch and mid-frame control semantics.
# No CGB core change; this test links only the GB hardware library.
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp26_dmg_window_y tests/GBWindowTriggerTests.cpp cp26_dmg_window_y_latch)
endif()

# CP27: original Game Boy per-OBJ read phases for overlapping sprite bursts,
# plus DMG X-before-OAM priority. GBC implementation is untouched.
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp27_dmg_obj_burst tests/GBObjBurstTests.cpp cp27_dmg_obj_burst_latch)
endif()

# CP28: original-DMG OAM search operates even while LCDC.1 (OBJ display)
# is disabled, and mode-3 OBJ fetch reads tile/flags after mode-2 X/Y selection.
# Both tests link only CipherGB_Core; CGB implementation remains frozen.
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp28_dmg_oam_enable tests/GBLateObjEnableTests.cpp cp28_dmg_oam_scan_obj_enable)
  cipher_test(cipher_cp28_dmg_obj_late_attr tests/GBObjAttributeFetchTests.cpp cp28_dmg_obj_late_attributes)
  cipher_test(cipher_cp29_dmg_obj_visibility tests/GBObjFetchVisibilityTests.cpp cp29_dmg_obj_visibility)
  cipher_test(cipher_cp29_dmg_stat_lcd_off tests/GBStatLCDOffTests.cpp cp29_dmg_stat_lcd_off)
  cipher_test(cipher_cp29_dmg_lcd_startup tests/GBLCDStartupModeTests.cpp cp29_dmg_lcd_startup)
endif()

# CP30 DMG interrupt-edge regression (not run through the CGB ABI).
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp30_dmg_ei_halt tests/GBEIHALTPendingTests.cpp cp30_dmg_ei_halt_pending)
  cipher_test(cipher_cp30_dmg_dma_io tests/GBDMAInternalIOTests.cpp cp30_dmg_dma_internal_io)
  cipher_test(cipher_cp31_dmg_vblank_stat tests/GBVBlankOamStatTests.cpp cp31_dmg_vblank_oam_stat)
  cipher_test(cipher_cp31_dmg_dma_high_source tests/GBDmaHighSourceTests.cpp cp31_dmg_dma_high_source)
  cipher_test(cipher_cp31_dmg_wave_latch tests/GBWaveSampleLatchTests.cpp cp31_dmg_wave_sample_latch)
endif()

# CP32: preferences, fullscreen viewport sampling and the CGB manual
# compatibility palettes are covered separately from hardware accuracy tests.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_cp32_palette_core tests/GbcDmgPaletteTests.cpp)
  target_include_directories(cipher_cp32_palette_core PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_cp32_palette_core PRIVATE CipherGBC_Core)
  set_target_properties(cipher_cp32_palette_core PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cp32_cgb_manual_compat_palettes COMMAND cipher_cp32_palette_core)
  if(CIPHER_BUILD_FRONTEND)
    add_executable(cipher_cp32_ui_options tests/FrontendOptionsTests.cpp)
    target_include_directories(cipher_cp32_ui_options PRIVATE "${PROJECT_SOURCE_DIR}/src/frontend")
    set_target_properties(cipher_cp32_ui_options PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests")
    add_test(NAME cp32_frontend_options_viewport COMMAND cipher_cp32_ui_options)
  endif()
endif()

# CP33: DMG internal I/O read samples the final T-cycle (LY/STAT and DMA).
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp33_dmg_io_read_phase tests/GBIoReadPhaseTests.cpp cp33_dmg_io_read_phase)
endif()

# CP34: DMG mode-2 OAM bus ownership differs from the STAT mode-2 signal
# during the final four LCD dots; GBC core remains frozen.
if(CIPHER_BUILD_TESTS)
 cipher_test(cipher_cp34_dmg_oam_scan_tail tests/GBMode2TailOamBusTests.cpp cp34_dmg_mode2_oam_tail)
endif()

# CP35: DMG LCD power-on CPU-visible LY/STAT and bus acquisition boundaries.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_cp35_lcd_bus_tests tests/GBLCDEnableBusPhasesTests.cpp)
  target_include_directories(cipher_gb_cp35_lcd_bus_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_gb_cp35_lcd_bus_tests PRIVATE CipherGB_Core)
  set_target_properties(cipher_gb_cp35_lcd_bus_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME cp35_dmg_lcd_enable_bus_phases COMMAND cipher_gb_cp35_lcd_bus_tests)
endif()

# CP36: DMG BG FIFO per-dot push retry and sprite fetch arbitration over
# overlapped/spaced/reverse-order OAM layouts (synthetic, no ROM assets).
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp36_dmg_bg_obj_arbitration tests/GBSpriteBgFetchArbitrationTests.cpp cp36_dmg_bg_obj_fetch_arbitration)
endif()

# CP37: DMG serial oscillator is free-running at boot, not SC-write-relative.
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp37_dmg_serial_phase tests/GBSerialBootPhaseTests.cpp cp37_dmg_serial_boot_phase)
endif()

# CP37: DMA sourced from VRAM does not steal the CPU external ROM/WRAM bus.
if(CIPHER_BUILD_TESTS)
  cipher_test(cipher_cp37_dmg_dma_domains tests/GBDmaBusDomainsTests.cpp cp37_dmg_dma_bus_domains)
endif()

# GB-only cycle-phase regression: no external ROM is embedded.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_stat_write_early_mode2_tests tests/GBStatWriteEarlyMode2Tests.cpp)
  target_include_directories(cipher_gb_stat_write_early_mode2_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_gb_stat_write_early_mode2_tests PRIVATE CipherGB_Core)
  add_test(NAME gb_stat_write_early_mode2 COMMAND cipher_gb_stat_write_early_mode2_tests)
endif()

# DMG LCD startup's visible mode 0 must not assert HBlank STAT IRQ early.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_stat_startup_hblank_tests tests/GBStatStartupHBlankTests.cpp)
  target_include_directories(cipher_gb_stat_startup_hblank_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_gb_stat_startup_hblank_tests PRIVATE CipherGB_Core)
  add_test(NAME gb_stat_startup_hblank COMMAND cipher_gb_stat_startup_hblank_tests)
endif()

# CP003: DMG off-left window fetch and initial SCX discard timing.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_early_window_phase_tests tests/GBEarlyWindowPhaseTests.cpp)
  target_include_directories(cipher_gb_early_window_phase_tests PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_gb_early_window_phase_tests PRIVATE CipherGB_Core)
  add_test(NAME gb_early_window_phase COMMAND cipher_gb_early_window_phase_tests)
endif()

# CP004: DMG's final-dot next-scanline LYC input is not the visible LY bus.
# Link a test-local machine instance to check the sub-machine-cycle phase;
# no external ROM or public core debug API is required.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_lyc_rollover_phase_tests
    tests/GBLycComparatorRolloverTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
  target_include_directories(cipher_gb_lyc_rollover_phase_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
  add_test(NAME gb_lyc_rollover_phase COMMAND cipher_gb_lyc_rollover_phase_tests)
endif()

if(CIPHER_BUILD_TESTS)
  # GB-only line-153 timing guard; shares DMG PPU implementation with GB core.
  add_executable(cipher_gb_line153_stat_phase_tests
    tests/GBLine153StatPhaseTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
  target_include_directories(cipher_gb_line153_stat_phase_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
  target_compile_features(cipher_gb_line153_stat_phase_tests PRIVATE cxx_std_17)
  add_test(NAME gb_line153_stat_phase COMMAND cipher_gb_line153_stat_phase_tests)
endif()

if(CIPHER_BUILD_TESTS)
  # Boot-bypassed DMG PPU startup timing, distinct from LCDC restart.
  add_executable(cipher_gb_poweron_ppu_phase_tests
    tests/GBPowerOnPpuPhaseTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
  target_include_directories(cipher_gb_poweron_ppu_phase_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
  target_compile_features(cipher_gb_poweron_ppu_phase_tests PRIVATE cxx_std_17)
  add_test(NAME gb_poweron_ppu_phase COMMAND cipher_gb_poweron_ppu_phase_tests)
endif()

if(CIPHER_BUILD_TESTS)
  # CPU-visible STAT and VRAM/OAM bus phase at boot-ROM-bypassed DMG transitions.
  add_executable(cipher_gb_poweron_stat_bus_tests
    tests/GBPowerOnStatBusVisibilityTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
  target_include_directories(cipher_gb_poweron_stat_bus_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
  target_compile_features(cipher_gb_poweron_stat_bus_tests PRIVATE cxx_std_17)
  add_test(NAME gb_poweron_stat_bus_phase COMMAND cipher_gb_poweron_stat_bus_tests)
endif()

# CP009: DMG preline mode-2 STAT interrupt edge without advancing visible
# STAT mode or re-triggering at the next scanline. GB-only regression.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_oam_preline_edge_tests
    tests/GBOamStatPrelineEdgeTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
  target_include_directories(cipher_gb_oam_preline_edge_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
  target_compile_features(cipher_gb_oam_preline_edge_tests PRIVATE cxx_std_17)
  add_test(NAME gb_oam_preline_stat_edge COMMAND cipher_gb_oam_preline_edge_tests)
endif()

# Inter-suite guard: VBlank IF and OAM-selected STAT IF assert together at
# line 144, preventing false GBMicrotest-only timing gains.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_vblank_oam_stat_sync_tests
    tests/GBVBlankOamStatSynchronizationTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
  target_include_directories(cipher_gb_vblank_oam_stat_sync_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
  target_compile_features(cipher_gb_vblank_oam_stat_sync_tests PRIVATE cxx_std_17)
  add_test(NAME gb_vblank_oam_stat_synchronization COMMAND cipher_gb_vblank_oam_stat_sync_tests)
endif()


# CP011: CPU-clocked timer IF wake-up latency versus PPU IRQ priority.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_timer_halt_wake_tests
    tests/GBTimerHaltWakeTimingTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
  target_include_directories(cipher_gb_timer_halt_wake_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
  target_compile_features(cipher_gb_timer_halt_wake_tests PRIVATE cxx_std_17)
  add_test(NAME gb_timer_halt_wake_priority COMMAND cipher_gb_timer_halt_wake_tests)
endif()

# CP013: DMG first-LCD-scan LYC-only STAT write versus true first-line
# coincidence and the distinct general STAT-write quirk.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_stat_startup_lyc_write_tests
    tests/GBStatStartupLycWriteTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
  target_include_directories(cipher_gb_stat_startup_lyc_write_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
  target_compile_features(cipher_gb_stat_startup_lyc_write_tests PRIVATE cxx_std_17)
  add_test(NAME gb_stat_startup_lyc_write COMMAND cipher_gb_stat_startup_lyc_write_tests)
endif()

if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_if_read_phase_tests
    tests/GBInterruptFlagReadPhaseTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
  target_include_directories(cipher_gb_if_read_phase_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
  target_compile_features(cipher_gb_if_read_phase_tests PRIVATE cxx_std_17)
  add_test(NAME gb_if_read_sampling_phase COMMAND cipher_gb_if_read_phase_tests)
endif()

# CP015: DMG mode-2 STAT enable must not fabricate a PPU mode-entry edge.
if(CIPHER_BUILD_TESTS)
 add_executable(cipher_gb_stat_oam_select_edge
    tests/GBStatOamSelectionEdgeTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
 target_include_directories(cipher_gb_stat_oam_select_edge PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
 target_compile_features(cipher_gb_stat_oam_select_edge PRIVATE cxx_std_17)
 add_test(NAME gb_stat_oam_select_edge COMMAND cipher_gb_stat_oam_select_edge)
endif()

# CP016: independent synthetic DMG early OAM source vs HALT IRQ sample phase.
if(CIPHER_BUILD_TESTS)
 add_executable(cipher_gb_dmg_oam_halt_phase
    tests/GBDmgOamHaltPhaseTests.cpp
    src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
 target_include_directories(cipher_gb_dmg_oam_halt_phase PRIVATE
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
 target_compile_features(cipher_gb_dmg_oam_halt_phase PRIVATE cxx_std_17)
 add_test(NAME gb_dmg_oam_halt_irq_sample_phase COMMAND cipher_gb_dmg_oam_halt_phase)
endif()

# CP019: pure test-runner synthetic oracles for historical non-FF82 diagnostics.
# No ROM files are bundled or required, and the emulator hardware path is untouched.
if(CIPHER_BUILD_TESTS)
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    add_test(NAME gb_cp019_nonverdict_oracle_selftest
      COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/gb_accuracy/grade_cp019_diagnostics.py"
      --self-test)
  endif()
endif()

# CP020: transistor-observed DMG mode-2 OAM bus alias/corruption.
# Test intentionally compiles the independent DMG core sources and directly
# observes SRAM state, without any test ROM or application title conditions.
if(CIPHER_BUILD_TESTS)
 add_executable(cipher_gb_dmg_oam_bus_corruption
   tests/GBDmgOamBusCorruptionTests.cpp
   src/common/CoreState.cpp src/common/Cpu.cpp src/common/Ppu.cpp src/common/Apu.cpp)
 target_include_directories(cipher_gb_dmg_oam_bus_corruption PRIVATE
   "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/src/common")
 target_compile_features(cipher_gb_dmg_oam_bus_corruption PRIVATE cxx_std_17)
 add_test(NAME gb_dmg_oam_bus_corruption COMMAND cipher_gb_dmg_oam_bus_corruption)
endif()

# CP024: independent synthetic SM83 FF41 read at steady-state OBJ/HBlank
# boundary; also asserts adjacent timing and SCX phase without ROM fixtures.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_gb_cp024_steady_obj_hblank tests/GBPostStartupObjTailTests.cpp)
  target_include_directories(cipher_gb_cp024_steady_obj_hblank PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(cipher_gb_cp024_steady_obj_hblank PRIVATE CipherGB_Core)
  set_target_properties(cipher_gb_cp024_steady_obj_hblank PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME gb_cp024_steady_obj_hblank_stat COMMAND cipher_gb_cp024_steady_obj_hblank)
endif()

# Explicit per-launch GBX metadata for original raw/ZIP ROM input.
if(CIPHER_BUILD_TESTS AND CIPHER_BUILD_FRONTEND)
 add_executable(cipher_frontend_cartridge_options tests/FrontendCartridgeOptionsTests.cpp)
 target_include_directories(cipher_frontend_cartridge_options PRIVATE "${PROJECT_SOURCE_DIR}/src/frontend" "${PROJECT_SOURCE_DIR}/include")
 target_link_libraries(cipher_frontend_cartridge_options PRIVATE CipherGB_Core CipherGBC_Core)
 set_target_properties(cipher_frontend_cartridge_options PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
 add_test(NAME frontend_explicit_cartridge_options COMMAND cipher_frontend_cartridge_options)
endif()

# Distinguish the original and Color Game Boy ROM fetch buses during DMA.
if(CIPHER_BUILD_TESTS)
 cipher_test(cipher_gb_dma_call_bus tests/SharedDmaCallTests.cpp gb_dma_call_bus)
 add_executable(cipher_cgb_dma_call_bus tests/SharedDmaCallTests.cpp)
 target_compile_definitions(cipher_cgb_dma_call_bus PRIVATE CROSS_CGB)
 target_include_directories(cipher_cgb_dma_call_bus PRIVATE "${PROJECT_SOURCE_DIR}/include")
 target_link_libraries(cipher_cgb_dma_call_bus PRIVATE CipherGBC_Core)
 set_target_properties(cipher_cgb_dma_call_bus PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
 add_test(NAME cgb_dma_call_bus COMMAND cipher_cgb_dma_call_bus)
endif()
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_host_features_tests tests/CoreHostFeatures.cpp)
  target_link_libraries(cipher_host_features_tests PRIVATE CipherGB_Core CipherGBC_Core)
  set_target_properties(cipher_host_features_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/built/tests" BUILD_RPATH "$ORIGIN/..")
  add_test(NAME dual_core_host_features COMMAND cipher_host_features_tests)
endif()

# CP002: hardware boot-bypass PCM and actual SDL queue regression.
if(CIPHER_BUILD_TESTS)
  add_executable(cipher_audio_startup tests/AudioStartupTests.cpp)
  target_link_libraries(cipher_audio_startup PRIVATE CipherGB_Core CipherGBC_Core)
  add_test(NAME audio_boot_handoff COMMAND cipher_audio_startup)
  if(CIPHER_BUILD_FRONTEND)
    add_executable(cipher_audio_queue tests/AudioQueueTests.cpp src/frontend/AudioOutput.cpp)
    target_include_directories(cipher_audio_queue PRIVATE src/frontend)
    target_link_libraries(cipher_audio_queue PRIVATE ${CMAKE_DL_LIBS})
    add_test(NAME audio_queue_prefill COMMAND cipher_audio_queue)
    set_tests_properties(audio_queue_prefill PROPERTIES SKIP_RETURN_CODE 77)
  endif()
endif()
