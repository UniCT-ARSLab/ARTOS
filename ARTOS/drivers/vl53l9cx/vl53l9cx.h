/*
 * vl53l9cx.h
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#ifndef DRIVERS_VL53L9CX_VL53L9CX_H_
#define DRIVERS_VL53L9CX_VL53L9CX_H_

#include "i3c.h"
#include "gpio.h"

/**
 * @defgroup VL53L9_VERSION
 * @{
 */
#define VL53L9_CORE_MAJOR (1U)
#define VL53L9_CORE_MINOR (0U)
#define VL53L9_CORE_PATCH (0U)
/** @} */

#define VL53L9_DEFAULT_ADDRESS (0x52)

/**
 * @defgroup VL53L9_ERROR
 * @{
 */
#define VL53L9_ERROR_NONE              (0)
#define VL53L9_ERROR_PLATFORM          (-1)
#define VL53L9_ERROR_INVALID_PARAM     (-2)
#define VL53L9_ERROR_INVALID_STATE     (-3)
#define VL53L9_ERROR_INVALID_OPERATION (-4)
#define VL53L9_ERROR_TIMEOUT           (-5)
#define VL53L9_ERROR_INTERNAL          (-6)
/** @} */

// output interface protocol
#define VL53L9_OUTPUT_CSI2 (0U)
#define VL53L9_OUTPUT_I3C  (1U)

// memory page size
#define VL53L9_STATUS_SIZE     (100U)
#define VL53L9_CALIB_DATA_SIZE (2332U)

/* exported types ************************************************************/

/**
 * @enum vl53l9_vdda_t
 */
typedef enum {
    VDDA_2V8 = 0U,
    VDDA_3V3 = 1U,
} vl53l9_vdda_t;

/**
 * @enum vl53l9_vddio_t
 */
typedef enum {
    VDDIO_1V2 = 0U,
    VDDIO_1V8 = 1U,
} vl53l9_vddio_t;

/**
 * @enum vl53l9_power_mode_t
 */
typedef enum {
    VL53L9_POWER_REGULAR = 0U,
    VL53L9_POWER_LOW = 1U,
    VL53L9_POWER_ULTRA_LOW = 2U,
} vl53l9_power_mode_t;

/**
 * @enum vl53l9_sync_mode_t
 */
typedef enum {
    VL53L9_SYNC_SLAVE = 0U,
    VL53L9_SYNC_MANUAL = 1U,
    VL53L9_SYNC_AUTONOMOUS = 2U,
} vl53l9_sync_mode_t;

/**
 * @enum vl53l9_context_t
 */
typedef enum {
    VL53L9_CONTEXT_SHORT = 0U,
    VL53L9_CONTEXT_LONG = 1U,
} vl53l9_context_t;

/**
 * @struct vl53l9_hw_config_t
 */
typedef struct {
    bool output_interface;   /**< false = CSI2 - true = I3C */
    bool signaling_mode;     /**< false = in-band interrupt (I3C) - true = interrupt pad */
    bool interrupt_pad_mode; /**< false = cmos - true = open drain */
    bool csi_status_line_force_width;
    uint32_t csi_data_rate;
    uint8_t csi_virtual_channel;
    uint8_t csi_status_line_datatype;
    uint8_t csi_frame_datatype;
    uint16_t csi_frame_height;
    uint16_t csi_frame_width;
} vl53l9_hw_config_t;

typedef struct {
    uint8_t fsm;
    uint8_t command;
    uint16_t firmware;
    struct {
        uint8_t vhv_overvoltage : 1;
        uint8_t vhv_undervoltage : 1;
        uint8_t spad_supply_overload : 1;
        uint8_t hvboost_limit : 1;
        uint8_t sof_outside_blanking : 1;
        uint8_t pll_lock : 1;
        uint8_t ref_array : 1;
        uint8_t internal_fw : 1;
    } error;
    uint8_t laser_driver[5];
} vl53l9_status_t;



// raw frame size (including cropped pixels)
#define FRAME_SIZE_BINNING_2  (54U * 42U)
#define FRAME_SIZE_BINNING_4  (24U * 24U) // cropped: 24 * 20
#define FRAME_SIZE_BINNING_6  (18U * 14U)
#define FRAME_SIZE_BINNING_8  (12U * 10U)
#define FRAME_SIZE_BINNING_12 (8U * 8U) // cropped: 8 * 6
#define FRAME_SIZE_BINNING_24 (4U * 4U)
#define FRAME_SIZE(binning)   FRAME_SIZE_BINNING_##binning

// dss size
#define DSS_SIZE_BINNING_2  (1134U)
#define DSS_SIZE_BINNING_4  (288U)
#define DSS_SIZE_BINNING_6  (126U)
#define DSS_SIZE_BINNING_8  (60U)
#define DSS_SIZE_BINNING_12 (32U)
#define DSS_SIZE_BINNING_24 (8U)
#define DSS_SIZE(binning)   DSS_SIZE_BINNING_##binning

// raw buffer size (3 frames + dss + status)
#define RAW_BUFFER_SIZE(binning) ((FRAME_SIZE(binning) * 3U * 2U) + DSS_SIZE(binning) + VL53L9_STATUS_SIZE)

/* private types *************************************************************/

typedef enum {
    FSM_STATE_NONE = 0U,
    FSM_STATE_READY_TO_BOOT = 1U,
    FSM_STATE_STANDBY = 2U,
    FSM_STATE_STREAMING = 3U,
} _fsm_state_t;

typedef enum {
    COMMAND_NONE = 0x0,
    COMMAND_BOOT = 0x1,                 // request fw patch setup
    COMMAND_START_STREAM = 0x2,         // request start streaming
    COMMAND_STOP_STREAM = 0x3,          // request stop streaming
    COMMAND_TRIGGER_NEXT_FRAME = 0x5,   // trigger next frame in manual mode
    COMMAND_ACK_FRAME_READ = 0x6,       // acknowledge frame read back through i3c
    COMMAND_SWITCH_TO_FAST_CLOCK = 0x7, // turn on the pll and switch the system clock to the fast clock
    COMMAND_SWITCH_TO_EXT_CLOCK = 0x8,  // turn off the pll and switch the system clock to the external clock
    COMMAND_OTP_CUSTOM_WRITE = 0x9,     // write OTP custom from OTP_CUSTOM mirror page
    COMMAND_DSS_LUT_MAP = 0x0A,         // map DSS LUT buffer
    COMMAND_DSS_LUT_UNMAP = 0x0B,       // remap default output buffer
    COMMAND_OTP_UNPACK = 0x12,          // apply OTP settings from UI OTP mirror page
} _command_t;

typedef enum {
    DSS_DISABLE = 0U,
    DSS_LONG = 1U,
    DSS_SHORT = 2U,
} _dss_mode_t;

typedef enum {
    FORMAT_SQUARE = 0U,
    FORMAT_WIDE = 1U,
} _format_t;

typedef struct {
    uint32_t x_size : 6;
    uint32_t y_size : 6;
    uint32_t x_offset : 6;
    uint32_t y_offset : 6;
    uint32_t enable : 1;
} _crop_config_t;


namespace ARTOS {

	class VL53L9CX {
		I3C	* device;
		t_gpio_spec clk_pin, xshut_pin, intr_pin;
		uint8_t device_address;
		int _write_cmd(_command_t cmd, uint32_t timeout_ms);
		_fsm_state_t _get_fsm_state();
		int _write(uint16_t address, uint8_t *p_values, uint32_t size);
		int _write8(uint16_t address, uint8_t value);
		int _write16(uint16_t address, uint16_t value);
		int _write32(uint16_t address, uint32_t value);
		int _read(uint16_t address, uint8_t *p_values, uint32_t size);
		int _read8(uint16_t address, uint8_t *p_value);
		int _read16(uint16_t address, uint16_t *p_value);
		int _read32(uint16_t address, uint32_t *p_value);

		int set_com_config(uint8_t address, uint8_t instance_id);
		int get_com_config(uint8_t *p_address, uint8_t *p_instance_id);
		int get_device_id(uint32_t *p_id);
		int vl53l9_get_calib_data(uint8_t *p_buffer);
		int get_hw_config(vl53l9_hw_config_t *p_config);
		int set_hw_config(vl53l9_hw_config_t config);
	public:
		VL53L9CX(I3C * dev, int _clk, int _xshut, int _intr)
			: device(dev), clk_pin(_clk), xshut_pin(_xshut), intr_pin(_intr) { };
		virtual ~VL53L9CX();
		virtual void reset();
		virtual bool get_frame();
	};

};

#endif /* DRIVERS_VL53L9CX_VL53L9CX_H_ */
