#ifndef BQ79600_BRIDGE_H
#define BQ79600_BRIDGE_H

#include <stdint.h>
#include "bench_config.h"
#include "Voltage/bq79600_reader.h"
#include "stm32f4xx_hal.h"

typedef enum {
    BQ79600_BRINGUP_OK = 0,
    BQ79600_BRINGUP_INVALID_ARGUMENT,
    BQ79600_BRINGUP_TIMER_UNAVAILABLE,
    BQ79600_BRINGUP_RDY_TIMEOUT,
    BQ79600_BRINGUP_SPI_ERROR,
    BQ79600_BRINGUP_RESPONSE_FORMAT,
    BQ79600_BRINGUP_RESPONSE_CRC,
    BQ79600_BRINGUP_ADDRESS_MISMATCH,
    BQ79600_BRINGUP_DEVICE_CONFIG_MISMATCH
} bq79600_bringup_status_t;

typedef enum {
    BQ79600_STEP_NONE = 0,
    BQ79600_STEP_GPIO_WAKE,
    BQ79600_STEP_STACK_WAKE,
    BQ79600_STEP_WRITE_DLL_SYNC,
    BQ79600_STEP_ENABLE_AUTO_ADDRESS,
    BQ79600_STEP_ASSIGN_ADDRESSES,
    BQ79600_STEP_CONFIGURE_STACK,
    BQ79600_STEP_CONFIGURE_TOP,
    BQ79600_STEP_READ_DLL_SYNC,
    BQ79600_STEP_VERIFY_ADDRESSES,
    BQ79600_STEP_VERIFY_BRIDGE,
    BQ79600_STEP_CONFIGURE_MEASUREMENT,
    BQ79600_STEP_VERIFY_MEASUREMENT,
    BQ79600_STEP_DISABLE_COMM_TIMEOUT /* DEBUG builds only */
} bq79600_bringup_step_t;

typedef struct {
    bq79600_bringup_status_t status;
    bq79600_bringup_step_t failed_step;
    uint8_t configured_stack_devices;
    uint8_t verified_stack_devices;
    uint8_t bridge_device_config;
    uint8_t bridge_response_valid;
} bq79600_bringup_result_t;

/* BQ79600 fault and communication-debug registers (datasheet SLUSDS1A 7.5),
 * read from the bridge itself after a failed bring-up. Responses from the
 * stack arrive on COMH while CONTROL1 [DIR_SEL] = 0. */
typedef struct {
    bq79600_bringup_status_t read_status; /* OK when every read succeeded */
    uint8_t device_config;     /* 0x2001: expected 0x14 */
    uint8_t fault_summary;     /* 0x2100: FAULT_COMM/REG/SYS/PWR summary */
    uint8_t fault_sys;         /* 0x2102 */
    uint8_t fault_pwr;         /* 0x2103 */
    uint8_t fault_comm1;       /* 0x2104 */
    uint8_t fault_comm2;       /* 0x2105: SPI/COML/COMH frame and bit faults */
    uint8_t debug_comm_stat;   /* 0x2300: reset value 0x13 */
    uint8_t debug_spi_phy;     /* 0x2301 */
    uint8_t debug_spi_frame;   /* 0x2302 */
    uint8_t debug_comh_phy;    /* 0x2304 */
    uint8_t debug_comh_frame;  /* 0x2305 */
    uint8_t debug_coml_phy;    /* 0x2306 */
    uint8_t debug_coml_frame;  /* 0x2307 */
    /* Single-device read of DIR0_ADDR from stack device 1, sent after the
     * register reads above. TI forbids broadcast reads through the bridge,
     * so this asks the one device the stack read could not reach. */
    bq79600_bringup_status_t probe_status;
    uint8_t probe_address;     /* DIR0_ADDR value, valid when probe is OK */
    uint8_t probe_frame[7];    /* raw response bytes, for a bad frame */
} bq79600_comm_diag_t;

/* Wake, auto-address and verify the existing BQ79600/BQ79616 chain. */
bq79600_bringup_status_t bq79600_stack_bringup(SPI_HandleTypeDef *spi,
    uint8_t stack_devices, bq79600_bringup_result_t *result);
/* Start continuous cell conversions and allow the filter to settle. */
bq79600_bringup_status_t bq79600_configure_measurements(SPI_HandleTypeDef *spi,
    uint8_t stack_devices, uint8_t cells_per_device,
    bq79600_bringup_result_t *result);
/* Blocking, timeout-bounded read; validates CRC, address and frame length. */
bq79600_bringup_status_t bq79600_read_cell_voltages(SPI_HandleTypeDef *spi,
    int32_t cell_mv[BENCH_CELL_COUNT],
    bq79600_reader_error_t *last_error);
bq79600_bringup_status_t bq79600_read_comm_diagnostics(
    SPI_HandleTypeDef *spi, bq79600_comm_diag_t *diag);
#endif
