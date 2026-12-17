/*
 * vl53l9cx.h
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#ifndef DRIVERS_VL53L9CX_VL53L9CX_H_
#define DRIVERS_VL53L9CX_VL53L9CX_H_

#include "artos_config.h"

#ifdef ARTOS_USE_VL53L9CX

#include "i3c.h"
#include "gpio.h"
#include "timer.h"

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


typedef enum {
    VL53L9_USECASE_AR_RANGE = 0U,
    VL53L9_USECASE_AR_PRECISION,
    VL53L9_USECASE_AF_RANGE,
    VL53L9_USECASE_AF,
    VL53L9_NB_USECASES,
} vl53l9_usecase_t;

typedef struct {
    uint32_t frame_counter;
    uint16_t temperature;
    uint16_t reserved_ldd[15];

    uint16_t ref_amplitude_ch1_long;
    uint16_t ref_distance_ch1_long;
    uint16_t ref_amplitude_ch2_long;
    uint16_t ref_distance_ch2_long;
    uint16_t ref_amplitude_ch1_short;
    uint16_t ref_distance_ch1_short;
    uint16_t ref_amplitude_ch2_short;
    uint16_t ref_distance_ch2_short;

    uint16_t frame_width;
    uint16_t frame_height;

    // static settings
    uint8_t sync_mode : 2;
    uint8_t power_mode : 2;
    uint8_t format : 2;
    uint8_t acquisition_mode : 2;

    uint8_t ambient_attenuation;

    // dynamic settings
    uint16_t reserved_dyn : 4;
    uint16_t dss_mode : 2;
    uint16_t binning : 5;
    uint16_t context : 1;
    uint16_t nb_step : 4;

    uint16_t error_code;
    uint8_t error_status;

    uint8_t reserved_ldd_error[5];
    uint32_t frame_period;

    uint32_t crop_x_size : 6;
    uint32_t crop_y_size : 6;
    uint32_t crop_x_offset : 6;
    uint32_t crop_y_offset : 6;
    uint32_t crop_enable : 1;

    uint8_t nb_shot_step1_lsb;
    uint8_t nb_shot_step1_mid;
    uint8_t nb_shot_step1_msb;

    uint8_t nb_shot_step4_5_lsb;
    uint8_t nb_shot_step4_5_mid;
    uint8_t nb_shot_step4_5_msb;

    uint8_t nb_shot_step6_lsb;
    uint8_t nb_shot_step6_mid;
    uint8_t nb_shot_step6_msb;

    uint8_t nb_shot_step7_lsb;
    uint8_t nb_shot_step7_mid;
    uint8_t nb_shot_step7_msb;

    uint32_t sest_reserved[3];

} vl53l9_meta_t;

typedef struct {
    uint16_t value : 15;
    uint16_t flag : 1;
} vl53l9_distance_t;

typedef struct {
    vl53l9_distance_t *p_distance;
    uint16_t *p_amplitude;
    uint16_t *p_ambient;
    uint8_t *p_dss_lut;
    vl53l9_meta_t *p_metadata;
} vl53l9_frame_t;

typedef struct {
    uint8_t id;
    vl53l9_sync_mode_t sync;
    vl53l9_power_mode_t power;
    vl53l9_context_t context;
    uint32_t frame_period_us;
    uint8_t binning;
    uint16_t exposure_ms;
} vl53l9_profile_t;

namespace ARTOS {

	class VL53L9CX {
		I3C	* device;
		Timer * timer;
		int timer_channel;
		t_gpio_spec clk_pin, xshut_pin, intr_pin;
		uint8_t device_address;
	    vl53l9_vdda_t vdda;
	    vl53l9_vddio_t vddio;
	    uint32_t ext_clock;
	    uint8_t instance_id;
	    vl53l9_profile_t * profile;
	    uint16_t buffer_size;
	    uint8_t * frame_buffer;

		int _write_cmd(_command_t cmd, uint32_t timeout_ms);
		_fsm_state_t _get_fsm_state();
		int _wait_for_state(_fsm_state_t state, uint32_t timeout_ms);
		int _write(uint16_t address, uint8_t *p_values, uint32_t size);
		int _write8(uint16_t address, uint8_t value);
		int _write16(uint16_t address, uint16_t value);
		int _write32(uint16_t address, uint32_t value);
		int _read(uint16_t address, uint8_t *p_values, uint32_t size);
		int _read8(uint16_t address, uint8_t *p_value);
		int _read16(uint16_t address, uint16_t *p_value);
		int _read32(uint16_t address, uint32_t *p_value);
		int _write_crop_config(_crop_config_t *p_crop);
		int _is_valid_csi_config();

		int _get_raw_buffer_size(uint8_t binning, uint16_t *p_size);
		int _init_default_config();

		int _parse_frame(uint8_t *buffer, size_t buffer_size, vl53l9_frame_t *p_frame);

		virtual int sensor_init();
	public:
		int set_com_config(uint8_t address, uint8_t instance_id);
		int get_com_config(uint8_t *p_address, uint8_t *p_instance_id);
		int get_device_id(uint32_t *p_id);
		int get_calib_data(uint8_t *p_buffer);
		int get_hw_config(vl53l9_hw_config_t *p_config);
		int set_hw_config(vl53l9_hw_config_t config);
		int get_power_mode(vl53l9_power_mode_t *p_mode);
		int set_power_mode(vl53l9_power_mode_t mode);
		int get_sync_mode(vl53l9_sync_mode_t *p_mode);
		int set_sync_mode(vl53l9_sync_mode_t mode);
		int get_frame_period(uint32_t *p_period_us);
		int set_frame_period(uint32_t period_us);
		int get_context(vl53l9_context_t *p_context);
		int set_context(vl53l9_context_t context);
		int get_binning(vl53l9_context_t context, uint8_t *p_binning);
		int set_binning(vl53l9_context_t context, uint8_t binning);
		int get_exposure(vl53l9_context_t context, uint16_t *p_exposure_ms);
		int set_exposure(vl53l9_context_t context, uint16_t exposure_ms);
		int get_status(vl53l9_status_t *status);
		int set_profile(vl53l9_profile_t *p_profile);

		VL53L9CX(I3C * dev, int _clk, int _xshut, int _intr, Timer * tim = NULL, int tim_ch = -1)
			: device(dev),
			  timer(tim),
			  timer_channel(tim_ch),
			  clk_pin(_clk),
			  xshut_pin(_xshut),
			  intr_pin(_intr),
		      device_address(VL53L9_DEFAULT_ADDRESS),
		      vdda(VDDA_2V8),
		      vddio(VDDIO_1V8),
		      ext_clock(12.0e6)
			  { };
		virtual ~VL53L9CX() {};
		virtual void power_reset();
		virtual void power_enable(bool e);
		virtual int init(int profile_id);
		virtual int sample(vl53l9_frame_t * frame);
		virtual int start();
		virtual int stop();
		virtual int get_frame(uint8_t *p_buffer, uint16_t size);
		virtual int poll_frame(uint8_t *p_is_ready);
		virtual int trigger_frame();
	};

};
#endif

#endif /* DRIVERS_VL53L9CX_VL53L9CX_H_ */
