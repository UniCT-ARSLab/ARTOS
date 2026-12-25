/*
 * vl53l9cx.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#include "artos_config.h"

#ifdef ARTOS_USE_VL53L9CX
#include <string.h>
#include "task.h"
#include "vl53l9cx.h"
#include "vl53l9_reg.h"
#include "vl53l9_patch.h"
#include <errno.h>

#ifdef __GNUC__
// make use of '__builtin_ffsl' provided by GCC
#define __ffsl(x) (__builtin_ffsl(x))
// Alternate implementation based on '__builtin_clz'
// #define __ffsl(x) (32U - __builtin_clz(x & -x))
#elif __ICCARM__
#include "intrinsics.h"
#define __ffsl(x) (32U - __CLZ(x & -x))
#else
// Not yet tested with other compilers
#endif

#define __bf_shf(x) (__ffsl(x) - 1U)

#define _FIELD_PREP(_mask, _val) ({ ((uint32_t)(_val) << __bf_shf(_mask)) & (_mask); })
#define _FIELD_GET(_mask, _reg)  ({ (uint32_t)(((_reg) & (_mask)) >> __bf_shf(_mask)); })

#define CHECK_NULL_PTR(ptr)                    \
    do {                                       \
        if (ptr == NULL) {                     \
            return VL53L9_ERROR_INVALID_PARAM; \
        }                                      \
    } while (0)

#define CHECK_RET(ret)  \
    do {                \
        if (ret != 0) { \
            return ret; \
        }               \
    } while (0)

typedef struct {
    uint8_t _binning;
    uint8_t _width;
    uint8_t _height;
} _resolution_lut_t;



/* private global variables **************************************************/

static const uint8_t tx_channel_0_short[7] = { 1, 3, 5, 11, 9, 9, 0 };
static const uint8_t tx_channel_1_short[7] = { 2, 4, 6, 12, 10, 10, 0 };
static const uint16_t blanking_short[7] = { 296, 116, 26, 20, 18, 18, 0 };
static const uint8_t dithering_short[7] = { 31, 31, 31, 31, 31, 31, 0 };

static const uint8_t tx_channel_0_long[7] = { 1, 3, 13, 11, 0, 11, 0 };
static const uint8_t tx_channel_1_long[7] = { 2, 4, 14, 12, 0, 12, 0 };
static const uint16_t blanking_long[7] = { 296, 116, 54, 20, 0, 20, 0 };
static const uint8_t dithering_long[7] = { 31, 31, 31, 31, 31, 31, 0 };

#define USEC_PER_SEC           (1000000U)
#define FPS_TO_FRAME_PERIOD(x) ((uint32_t)((1 / (float)x) * USEC_PER_SEC))


vl53l9_profile_t g_ranging_profiles[VL53L9_NB_USECASES] = {
    {
        .id = VL53L9_USECASE_AR_RANGE,
        .sync = VL53L9_SYNC_AUTONOMOUS,
        .power = VL53L9_POWER_REGULAR,
        .context = VL53L9_CONTEXT_LONG,
        .frame_period_us = FPS_TO_FRAME_PERIOD(30),
        .binning = 2,
        .exposure_ms = 8,
    },
    {
        .id = VL53L9_USECASE_AR_PRECISION,
        .sync = VL53L9_SYNC_AUTONOMOUS,
        .power = VL53L9_POWER_ULTRA_LOW,
        .context = VL53L9_CONTEXT_SHORT,
        .frame_period_us = FPS_TO_FRAME_PERIOD(30),
        .binning = 2,
        .exposure_ms = 10,
    },
    {
        .id = VL53L9_USECASE_AF_RANGE,
        .sync = VL53L9_SYNC_AUTONOMOUS,
        .power = VL53L9_POWER_LOW,
        .context = VL53L9_CONTEXT_LONG,
        .frame_period_us = FPS_TO_FRAME_PERIOD(30),
        .binning = 4,
        .exposure_ms = 4,
    },
    {
        .id = VL53L9_USECASE_AF,
        .sync = VL53L9_SYNC_AUTONOMOUS,
        .power = VL53L9_POWER_ULTRA_LOW,
        .context = VL53L9_CONTEXT_SHORT,
        .frame_period_us = FPS_TO_FRAME_PERIOD(30),
        .binning = 4,
        .exposure_ms = 5,
    },
};


static unsigned int _get_raw_frame_resolution(uint8_t binning) {

    unsigned int ret = 0;

    switch (binning) {
    case 2:
        ret = FRAME_SIZE_BINNING_2;
        break;
    case 4:
        ret = FRAME_SIZE_BINNING_4;
        break;
    case 6:
        ret = FRAME_SIZE_BINNING_6;
        break;
    case 8:
        ret = FRAME_SIZE_BINNING_8;
        break;
    case 12:
        ret = FRAME_SIZE_BINNING_12;
        break;
    case 24:
        ret = FRAME_SIZE_BINNING_24;
        break;
    default:
        ret = 0;
        break;
    }

    return ret;
}

static size_t _get_raw_resolution(uint8_t binning) {

    size_t resolution = 0;

    static const _resolution_lut_t lut[] = { { 2, 54, 42 }, { 4, 24, 24 }, { 6, 18, 14 },
                                             { 8, 12, 10 }, { 12, 8, 8 },  { 24, 4, 4 } };

    for (uint8_t i = 0; i < (sizeof(lut) / sizeof(lut[0])); i++) {
        if (lut[i]._binning == binning) {
            resolution = (size_t)lut[i]._width * (size_t)lut[i]._height;
            break;
        }
    }
    return resolution;
}



int ARTOS::VL53L9CX::_get_raw_buffer_size(uint8_t binning, uint16_t *p_size)
{

    int ret = VL53L9_ERROR_NONE;

    if (p_size == NULL) {
        return VL53L9_ERROR_INVALID_PARAM;
    }

    switch (binning) {
    case 2:
        *p_size = RAW_BUFFER_SIZE(2);
        break;
    case 4:
        *p_size = RAW_BUFFER_SIZE(4);
        break;
    case 6:
        *p_size = RAW_BUFFER_SIZE(6);
        break;
    case 8:
        *p_size = RAW_BUFFER_SIZE(8);
        break;
    case 12:
        *p_size = RAW_BUFFER_SIZE(12);
        break;
    case 24:
        *p_size = RAW_BUFFER_SIZE(24);
        break;

    default:
        ret = VL53L9_ERROR_INVALID_PARAM;
        break;
    }

    return ret;
}

int ARTOS::VL53L9CX::_read(uint16_t address, uint8_t *p_values, uint32_t size)
{
	uint8_t data_write[2];
	data_write[0] = (address >> 8) & 0xFF;
	data_write[1] = address & 0xFF;

	uint32_t cb[2];
	uint32_t sb[2];
	I3C_PrivateTypeDef pd[2] = { { device_address, { data_write, 2 }, { NULL, 0 }, HAL_I3C_DIRECTION_WRITE },
								 { device_address, { NULL, 0 }, { p_values, size }, HAL_I3C_DIRECTION_READ } };
	I3C_XferTypeDef ctxtb[2] = { { { &cb[0], 1 }, { &sb[0], 1 }, { data_write, 2 }, { NULL, 0 } },
								 { { &cb[1], 1 }, { &sb[1], 1 }, { NULL, 0 }, { p_values, size } } };

	if (device->read(pd, ctxtb) != HAL_OK)
		return VL53L9_ERROR_PLATFORM;
	else
		return VL53L9_ERROR_NONE;
}

int ARTOS::VL53L9CX::_read8(uint16_t address, uint8_t *p_value)
{
	uint8_t data_write[2];
	data_write[0] = (address >> 8) & 0xFF;
	data_write[1] = address & 0xFF;

	uint32_t cb[2];
	uint32_t sb[2];

	I3C_PrivateTypeDef pd[2] = { { device_address, { data_write, 2 }, { NULL, 0 }, HAL_I3C_DIRECTION_WRITE },
								 { device_address, { NULL, 0 }, { p_value, 1 }, HAL_I3C_DIRECTION_READ } };
	I3C_XferTypeDef ctxtb[2] = { { { &cb[0], 1 }, { &sb[0], 1 }, { data_write, 2 }, { NULL, 0 } },
								 { { &cb[1], 1 }, { &sb[1], 1 }, { NULL, 0 }, { p_value, 1 } } };

	if (device->read(pd, ctxtb) != HAL_OK)
		return VL53L9_ERROR_PLATFORM;
	else
		return VL53L9_ERROR_NONE;
}


int ARTOS::VL53L9CX::_read16(uint16_t address, uint16_t *p_value)
{
	uint8_t data_write[2];
	data_write[0] = (address >> 8) & 0xFF;
	data_write[1] = address & 0xFF;

	uint32_t cb[2];
	uint32_t sb[2];

	I3C_PrivateTypeDef pd[2] = {
		{ device_address, { data_write, 2 }, { NULL, 0 }, HAL_I3C_DIRECTION_WRITE },
		{ device_address, { NULL, 0 }, { (uint8_t *)p_value, 2 }, HAL_I3C_DIRECTION_READ }
	};
	I3C_XferTypeDef ctxtb[2] = { { { &cb[0], 1 }, { &sb[0], 1 }, { data_write, 2 }, { NULL, 0 } },
								 { { &cb[1], 1 }, { &sb[1], 1 }, { NULL, 0 }, { (uint8_t *)p_value, 2 } } };

	if (device->read(pd, ctxtb) != HAL_OK)
		return VL53L9_ERROR_PLATFORM;
	else
		return VL53L9_ERROR_NONE;
}


int ARTOS::VL53L9CX::_read32(uint16_t address, uint32_t *p_value)
{
	uint8_t data_write[2];
	data_write[0] = (address >> 8) & 0xFF;
	data_write[1] = address & 0xFF;

	uint32_t cb[2];
	uint32_t sb[2];

	I3C_PrivateTypeDef pd[2] = {
		{ device_address, { data_write, 2 }, { NULL, 0 }, HAL_I3C_DIRECTION_WRITE },
		{ device_address, { NULL, 0 }, { (uint8_t *)p_value, 4 }, HAL_I3C_DIRECTION_READ }
	};
	I3C_XferTypeDef ctxtb[2] = { { { &cb[0], 1 }, { &sb[0], 1 }, { data_write, 2 }, { NULL, 0 } },
								 { { &cb[1], 1 }, { &sb[1], 1 }, { NULL, 0 }, { (uint8_t *)p_value, 4 } } };

	if (device->read(pd, ctxtb) != HAL_OK)
		return VL53L9_ERROR_PLATFORM;
	else
		return VL53L9_ERROR_NONE;
}


int ARTOS::VL53L9CX::_write(uint16_t address, uint8_t *p_values, uint32_t size)
{
    uint8_t data_write[2 + size];

	data_write[0] = (address >> 8) & 0xFF;
	data_write[1] = address & 0xFF;
	memcpy(&data_write[2], p_values, size);

	uint32_t cb[1];
	uint32_t sb[1];
	I3C_PrivateTypeDef pd[1] = {
		{ device_address, { data_write, sizeof(data_write) }, { NULL, 0 }, HAL_I3C_DIRECTION_WRITE },
	};
	I3C_XferTypeDef ctxtb[1] = {
		{ { &cb[0], 1 }, { &sb[0], 1 }, { data_write, sizeof(data_write) }, { NULL, 0 } }
	};

	if (device->write(pd, ctxtb) != HAL_OK)
		return VL53L9_ERROR_PLATFORM;
	else
		return VL53L9_ERROR_NONE;
}

int ARTOS::VL53L9CX::_write8(uint16_t address, uint8_t value)
{
	uint8_t data_write[3];

	data_write[0] = (address >> 8) & 0xFF;
	data_write[1] = address & 0xFF;
	data_write[2] = value & 0xFF;

	uint32_t cb[1];
	uint32_t sb[1];
	I3C_PrivateTypeDef pd[1] = {
		{ device_address, { data_write, 3 }, { NULL, 0 }, HAL_I3C_DIRECTION_WRITE },
	};
	I3C_XferTypeDef ctxtb[1] = { { { &cb[0], 1 }, { &sb[0], 1 }, { data_write, 3 }, { NULL, 0 } } };

	if (device->write(pd, ctxtb) != HAL_OK)
		return VL53L9_ERROR_PLATFORM;
	else
		return VL53L9_ERROR_NONE;
}

int ARTOS::VL53L9CX::_write16(uint16_t address, uint16_t value)
{
	uint8_t data_write[4];

	data_write[0] = (address >> 8) & 0xFF;
	data_write[1] = address & 0xFF;
	data_write[2] = (value >> 0) & 0xFF;
	data_write[3] = (value >> 8) & 0xFF;

	uint32_t cb[1];
	uint32_t sb[1];
	I3C_PrivateTypeDef pd[1] = {
		{ device_address, { data_write, 4 }, { NULL, 0 }, HAL_I3C_DIRECTION_WRITE },
	};
	I3C_XferTypeDef ctxtb[1] = { { { &cb[0], 1 }, { &sb[0], 1 }, { data_write, 4 }, { NULL, 0 } } };

	if (device->write(pd, ctxtb) != HAL_OK)
		return VL53L9_ERROR_PLATFORM;
	else
		return VL53L9_ERROR_NONE;
}

int ARTOS::VL53L9CX::_write32(uint16_t address, uint32_t value)
{
	uint8_t data_write[6];

	data_write[0] = (address >> 8) & 0xFF;
	data_write[1] = address & 0xFF;
	data_write[2] = (value >> 0) & 0xFF;
	data_write[3] = (value >> 8) & 0xFF;
	data_write[4] = (value >> 16) & 0xFF;
	data_write[5] = (value >> 24) & 0xFF;

	uint32_t cb[1];
	uint32_t sb[1];
	I3C_PrivateTypeDef pd[1] = {
		{ device_address, { data_write, 6 }, { NULL, 0 }, HAL_I3C_DIRECTION_WRITE },
	};
	I3C_XferTypeDef ctxtb[1] = { { { &cb[0], 1 }, { &sb[0], 1 }, { data_write, 6 }, { NULL, 0 } } };

	if (device->write(pd, ctxtb) != HAL_OK)
		return VL53L9_ERROR_PLATFORM;
	else
		return VL53L9_ERROR_NONE;
}


int ARTOS::VL53L9CX::_write_cmd(_command_t cmd, uint32_t timeout_ms)
{
    int ret;
    uint32_t elapsed_time_ms = 0;
    _command_t current_cmd;

    ret = _write8(VL53L9_REGADDR_COMMAND, (uint8_t)cmd);
    CHECK_RET(ret);

    do {
        ret = _read8(VL53L9_REGADDR_COMMAND, (uint8_t *)&current_cmd);
        CHECK_RET(ret);
        if (current_cmd == COMMAND_NONE) { // avoid delay if not nessesary
            break;
        }
        ARTOS::Delay(1);
        //(void)vl53l9_wait_ms(p_dev, 1);
        elapsed_time_ms++;
    } while ((elapsed_time_ms < timeout_ms));

    if (elapsed_time_ms >= timeout_ms) {
        return VL53L9_ERROR_TIMEOUT;
    }

    return ret;
}

int ARTOS::VL53L9CX::_write_crop_config(_crop_config_t *p_crop)
{
    uint32_t data = 0;
    data |= _FIELD_PREP(VL53L9_REGFIELD_CROP_ENABLE, p_crop->enable);
    data |= _FIELD_PREP(VL53L9_REGFIELD_CROP_X_OFFSET, p_crop->x_offset);
    data |= _FIELD_PREP(VL53L9_REGFIELD_CROP_Y_OFFSET, p_crop->y_offset);
    data |= _FIELD_PREP(VL53L9_REGFIELD_CROP_X_SIZE, p_crop->x_size);
    data |= _FIELD_PREP(VL53L9_REGFIELD_CROP_Y_SIZE, p_crop->y_size);

    return _write32(VL53L9_REGADDR_CROP_PARAMS, data);
}

_fsm_state_t ARTOS::VL53L9CX::_get_fsm_state()
{
    _fsm_state_t state;
    (void)_read8(VL53L9_REGADDR_SYSTEM_FSM, (uint8_t *)&state);
    return state;
}

int ARTOS::VL53L9CX::_wait_for_state(_fsm_state_t state, uint32_t timeout_ms)
{
    int ret = VL53L9_ERROR_NONE;
    uint32_t elapsed_time_ms = 0;
    _fsm_state_t current_state;

    do {
        ARTOS::Delay(2);
        elapsed_time_ms+=2;
        current_state = _get_fsm_state();
    } while ((current_state != state) && (elapsed_time_ms < timeout_ms));

    if (elapsed_time_ms >= timeout_ms) {
        ret = VL53L9_ERROR_TIMEOUT;
    }

    return ret;
}


int ARTOS::VL53L9CX::_is_valid_csi_config()
{
    int ret;
    vl53l9_context_t context;
    uint8_t binning = 0;
    _dss_mode_t dss_mode = DSS_DISABLE;
    uint16_t csi_width, csi_height;
    uint32_t frame_size_expected;

    // retrieve current configuration
    ret = _read8(VL53L9_REGADDR_CONTEXT_SELECTION, (uint8_t *)&context);
    CHECK_RET(ret);
    context = (vl53l9_context_t)_FIELD_GET(VL53L9_REGFIELD_CONTEXT_SELECTION, (uint8_t)context);
    ret = _read8(VL53L9_REGADDR_STANDBY_BINNING((uint16_t)context), &binning);
    CHECK_RET(ret);
    ret = _read8(VL53L9_REGADDR_STANDBY_DSS_MODE((uint16_t)context), (uint8_t *)&dss_mode);
    CHECK_RET(ret);
    ret = _read16(VL53L9_REGADDR_CSI2_FRAME_HEIGHT, (uint16_t *)&csi_height);
    CHECK_RET(ret);
    ret = _read16(VL53L9_REGADDR_CSI2_FRAME_WIDTH, (uint16_t *)&csi_width);
    CHECK_RET(ret);

    // make sure the csi2 frame size is large enough to contain the expected data
    unsigned int resolution = _get_raw_frame_resolution(binning);
    frame_size_expected = resolution * 6U;
    if (dss_mode != DSS_DISABLE) {
        frame_size_expected += resolution / 2U;
    }

    uint32_t csi_frame_size = (uint32_t)csi_height * csi_width;
    if (csi_frame_size < frame_size_expected) {
        return VL53L9_ERROR_INVALID_STATE;
    }
    return ret;
}


int ARTOS::VL53L9CX::_init_default_config()
{
    int ret;
    uint16_t context;

    // short context
    context = (uint16_t)VL53L9_CONTEXT_SHORT;
    ret = _write(VL53L9_REGADDR_STREAM_VCSEL_CH0_STEP(1U, context), (uint8_t *)tx_channel_0_short,
                       sizeof(tx_channel_0_short));
    CHECK_RET(ret);
    ret = _write(VL53L9_REGADDR_STREAM_VCSEL_CH1_STEP(1U, context), (uint8_t *)tx_channel_1_short,
                       sizeof(tx_channel_1_short));
    CHECK_RET(ret);
    ret = _write(VL53L9_REGADDR_STREAM_BLANKING_STEP(1U, context), (uint8_t *)blanking_short,
                       sizeof(blanking_short));
    CHECK_RET(ret);
    ret = _write(VL53L9_REGADDR_STREAM_MAX_DITHERING_STEP(1U, context), (uint8_t *)dithering_short,
                       sizeof(dithering_short));
    CHECK_RET(ret);

    // long context
    context = (uint16_t)VL53L9_CONTEXT_LONG;
    ret = _write(VL53L9_REGADDR_STREAM_VCSEL_CH0_STEP(1U, context), (uint8_t *)tx_channel_0_long,
                       sizeof(tx_channel_0_long));
    CHECK_RET(ret);
    ret = _write(VL53L9_REGADDR_STREAM_VCSEL_CH1_STEP(1U, context), (uint8_t *)tx_channel_1_long,
                       sizeof(tx_channel_1_long));
    CHECK_RET(ret);
    ret = _write(VL53L9_REGADDR_STREAM_BLANKING_STEP(1U, context), (uint8_t *)blanking_long,
                       sizeof(blanking_long));
    CHECK_RET(ret);
    ret = _write(VL53L9_REGADDR_STREAM_MAX_DITHERING_STEP(1U, context), (uint8_t *)dithering_long,
                       sizeof(dithering_long));
    CHECK_RET(ret);

    // common
    ret = _write8(VL53L9_REGADDR_OUTPUT_IF, VL53L9_OUTPUT_I3C);
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_FRAME_SIGNALING_MODE, VL53L9_REGFIELD_INTR_OUTPUT_MODE);
    CHECK_RET(ret);

    // dss
    ret = _write32(VL53L9_REGADDR_DSS_SHORT_OR_TREE_LIMIT, 656);
    CHECK_RET(ret);
    ret = _write32(VL53L9_REGADDR_DSS_LONG_OR_TREE_LIMIT, 656);
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_DSS_SHORT_AMB_WEIGHT, 12);
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_DSS_LONG_AMB_WEIGHT, 12);
    CHECK_RET(ret);

    // set cal_prog_offset values according to default context selection (short)
    ret = _write16(VL53L9_REGADDR_CAL_PROG_OFFSET_1TO5, (uint16_t)1);
    CHECK_RET(ret);
    ret = _write16(VL53L9_REGADDR_CAL_PROG_OFFSET_6, (uint16_t)5);
    CHECK_RET(ret);

    // custom analog block
    uint32_t data;
    ret = _read32(VL53L9_REGADDR_CAB_ALGO_SCALE, &data);
    CHECK_RET(ret);
    data &= ~VL53L9_REGFIELD_CAB_AMBIENT_ATTENUATION;
    data |= _FIELD_PREP(VL53L9_REGFIELD_CAB_AMBIENT_ATTENUATION, 4);
    ret = _write32(VL53L9_REGADDR_CAB_ALGO_SCALE, data);
    CHECK_RET(ret);

    // set cab_dist_scale according to default context selection (short)
    data = 0x01000800; // short 256 - long 2048
    return _read32(VL53L9_REGADDR_CAB_DIST_SCALE, &data);
}










int ARTOS::VL53L9CX::set_com_config(uint8_t address, uint8_t instance_id)
{
    int ret;
    uint8_t dynamic_address_active = 0;
    ret = _read8(0xd20A, &dynamic_address_active);
    CHECK_RET(ret);

    ret = _write8(0xd238, instance_id & (uint8_t)0xf);
    CHECK_RET(ret);

    ret = _write8(0xd208, address >> 1);
    CHECK_RET(ret);

    if (dynamic_address_active == (uint8_t)0) {
        ret = _write8(0xd20A, 0x1);
        CHECK_RET(ret);
    }
    return ret;
}

int ARTOS::VL53L9CX::get_com_config(uint8_t *p_address, uint8_t *p_instance_id)
{
    int ret;
    uint8_t data;
    CHECK_NULL_PTR(p_address);
    CHECK_NULL_PTR(p_instance_id);

    ret = _read8(0xd238, &data);
    CHECK_RET(ret);
    *p_instance_id = data & (uint8_t)0xf;

    ret = _read8(0xd208, &data);
    CHECK_RET(ret);
    *p_address = (uint8_t)((data & (uint8_t)0x7f) << 1);

    return ret;
}

int ARTOS::VL53L9CX::get_device_id(uint32_t *p_id)
{
    CHECK_NULL_PTR(p_id);
    return _read32(VL53L9_REGADDR_MODEL_ID, p_id);
}

int ARTOS::VL53L9CX::get_calib_data(uint8_t *p_buffer)
{
    int ret;

    CHECK_NULL_PTR(p_buffer);

    // enable fast clock mode to be able to perform burst read when the device is in standby
    ret = _write_cmd(COMMAND_SWITCH_TO_FAST_CLOCK, 5);
    CHECK_RET(ret);

    // retrieve calibration data
    ret = _read(VL53L9_REGBASE_DEBUG_SETTINGS, p_buffer, VL53L9_CALIB_DATA_SIZE);
    CHECK_RET(ret);

    // restore external clock mode
    ret = _write_cmd(COMMAND_SWITCH_TO_EXT_CLOCK, 5);
    CHECK_RET(ret);

    return ret;
}

int ARTOS::VL53L9CX::get_hw_config(vl53l9_hw_config_t *p_config)
{
    int ret;
    uint32_t data = 0;

    CHECK_NULL_PTR(p_config);
    ret = _read8(VL53L9_REGADDR_OUTPUT_IF, (uint8_t *)&data);
    CHECK_RET(ret);
    p_config->output_interface = _FIELD_GET(VL53L9_REGFIELD_OUTPUT_IF, data);

    ret = _read8(VL53L9_REGADDR_FRAME_SIGNALING_MODE, (uint8_t *)&data);
    CHECK_RET(ret);
    p_config->signaling_mode = _FIELD_GET(VL53L9_REGFIELD_FRAME_SIGNALING_MODE, data);

    ret = _read8(VL53L9_REGADDR_INTR_OUTPUT_MODE, (uint8_t *)&data);
    CHECK_RET(ret);
    p_config->interrupt_pad_mode = _FIELD_GET(VL53L9_REGFIELD_INTR_OUTPUT_MODE, data);

    ret = _read32(VL53L9_REGADDR_CSI2_DATA_RATE, &data);
    CHECK_RET(ret);
    p_config->csi_data_rate = data;

    ret = _read8(VL53L9_REGADDR_CSI2_VIRTUAL_CHANNEL, (uint8_t *)&data);
    CHECK_RET(ret);
    p_config->csi_virtual_channel = _FIELD_GET(VL53L9_REGFIELD_CSI2_VIRTUAL_CHANNEL, data);

    ret = _read16(VL53L9_REGADDR_CSI2_ISL, (uint16_t *)&data);
    CHECK_RET(ret);
    p_config->csi_status_line_datatype = _FIELD_GET(VL53L9_REGFIELD_CSI2_ISL_DATA_TYPE, data);
    p_config->csi_status_line_force_width = _FIELD_GET(VL53L9_REGFIELD_CSI2_ISL_FORCE_WIDTH, data);

    ret = _read8(VL53L9_REGADDR_CSI2_FRAME_DATA_TYPE, (uint8_t *)&data);
    CHECK_RET(ret);
    p_config->csi_frame_datatype = _FIELD_GET(VL53L9_REGFIELD_CSI2_FRAME_DATA_TYPE, data);

    ret = _read16(VL53L9_REGADDR_CSI2_FRAME_HEIGHT, (uint16_t *)&data);
    CHECK_RET(ret);
    p_config->csi_frame_height = (uint16_t)data;

    ret = _read16(VL53L9_REGADDR_CSI2_FRAME_WIDTH, (uint16_t *)&data);
    CHECK_RET(ret);
    p_config->csi_frame_width = (uint16_t)data;

    return ret;
}


int ARTOS::VL53L9CX::set_hw_config(vl53l9_hw_config_t config)
{
    int ret;
    uint16_t status_line_cfg;

    if (_get_fsm_state() != FSM_STATE_STANDBY) {
        return VL53L9_ERROR_INVALID_STATE;
    }

    if ((config.output_interface == VL53L9_OUTPUT_CSI2) && (config.csi_frame_width < VL53L9_STATUS_SIZE)) {
        return VL53L9_ERROR_INVALID_PARAM;
    }

    ret = _write8(VL53L9_REGADDR_OUTPUT_IF, (uint8_t)config.output_interface);
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_FRAME_SIGNALING_MODE, (uint8_t)config.signaling_mode);
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_INTR_OUTPUT_MODE, (uint8_t)config.interrupt_pad_mode);
    CHECK_RET(ret);

    ret = _write32(VL53L9_REGADDR_CSI2_DATA_RATE, config.csi_data_rate);
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_CSI2_VIRTUAL_CHANNEL, config.csi_virtual_channel);
    CHECK_RET(ret);
    status_line_cfg = (((uint16_t)config.csi_status_line_datatype & 0x2fU) |
                       (((uint16_t)config.csi_status_line_force_width & 1U) << 6));
    ret = _write16(VL53L9_REGADDR_CSI2_ISL, status_line_cfg);
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_CSI2_FRAME_DATA_TYPE, config.csi_frame_datatype);
    CHECK_RET(ret);
    ret = _write16(VL53L9_REGADDR_CSI2_FRAME_HEIGHT, config.csi_frame_height);
    CHECK_RET(ret);
    ret = _write16(VL53L9_REGADDR_CSI2_FRAME_WIDTH, config.csi_frame_width);
    CHECK_RET(ret);

    return ret;
}

int ARTOS::VL53L9CX::get_power_mode(vl53l9_power_mode_t *p_mode)
{
    int ret;
    uint8_t data;

    CHECK_NULL_PTR(p_mode);
    ret = _read8(VL53L9_REGADDR_POWER_MODE, &data);
    *p_mode = (vl53l9_power_mode_t)_FIELD_GET(VL53L9_REGFIELD_POWER_MODE, data);
    return ret;
}

int ARTOS::VL53L9CX::set_power_mode(vl53l9_power_mode_t mode)
{
    if (_get_fsm_state() != FSM_STATE_STANDBY) {
        return VL53L9_ERROR_INVALID_STATE;
    }
    return _write8(VL53L9_REGADDR_POWER_MODE, (uint8_t)mode);
}

int ARTOS::VL53L9CX::get_sync_mode(vl53l9_sync_mode_t *p_mode)
{
    int ret;
    uint8_t data;

    CHECK_NULL_PTR(p_mode);
    ret = _read8(VL53L9_REGADDR_SYNCHRO, &data);
    CHECK_RET(ret);
    *p_mode = (vl53l9_sync_mode_t)_FIELD_GET(VL53L9_REGFIELD_SYNCHRO, data);
    return ret;
}

int ARTOS::VL53L9CX::set_sync_mode(vl53l9_sync_mode_t mode)
{
    if (_get_fsm_state() != FSM_STATE_STANDBY) {
        return VL53L9_ERROR_INVALID_STATE;
    }
    return _write8(VL53L9_REGADDR_SYNCHRO, (uint8_t)mode);
}

int ARTOS::VL53L9CX::get_frame_period(uint32_t *p_period_us)
{
    CHECK_NULL_PTR(p_period_us);
    return _read32(VL53L9_REGADDR_FRAME_PERIOD, p_period_us);
}

int ARTOS::VL53L9CX::set_frame_period(uint32_t period_us)
{
    if (_get_fsm_state() != FSM_STATE_STANDBY) {
        return VL53L9_ERROR_INVALID_STATE;
    }
    if ((period_us < (10U * 1000U)) || (period_us > (1U * 1000U * 1000U))) {
        return VL53L9_ERROR_INVALID_PARAM;
    }
    return _write32(VL53L9_REGADDR_FRAME_PERIOD, period_us);
}


int ARTOS::VL53L9CX::get_context(vl53l9_context_t *p_context)
{
    int ret;
    uint8_t data;

    CHECK_NULL_PTR(p_context);
    ret = _read8(VL53L9_REGADDR_CONTEXT_SELECTION, &data);
    CHECK_RET(ret);
    *p_context = (vl53l9_context_t)_FIELD_GET(VL53L9_REGFIELD_CONTEXT_SELECTION, data);
    return ret;
}

int ARTOS::VL53L9CX::set_context(vl53l9_context_t context)
{
    int ret;

    if (_get_fsm_state() != FSM_STATE_STANDBY) {
        return VL53L9_ERROR_INVALID_STATE;
    }

    int16_t cal_prog_offset_1_5 = (context == VL53L9_CONTEXT_SHORT) ? 1 : -8;
    int16_t cal_prog_offset_6 = (context == VL53L9_CONTEXT_SHORT) ? 5 : -1;

    ret = _write16(VL53L9_REGADDR_CAL_PROG_OFFSET_1TO5, (uint16_t)cal_prog_offset_1_5);
    CHECK_RET(ret);
    ret = _write16(VL53L9_REGADDR_CAL_PROG_OFFSET_6, (uint16_t)cal_prog_offset_6);
    CHECK_RET(ret);

    uint16_t cab_short_dist_scale = (context == VL53L9_CONTEXT_SHORT) ? 256U : 683U;
    uint16_t cab_long_dist_scale = 2048U;

    uint32_t cab_dist_scale = 0U;
    cab_dist_scale |= _FIELD_PREP(VL53L9_REGFIELD_CAB_SHORT_SCALE, cab_short_dist_scale);
    cab_dist_scale |= _FIELD_PREP(VL53L9_REGFIELD_CAB_LONG_SCALE, cab_long_dist_scale);

    ret = _write32(VL53L9_REGADDR_CAB_DIST_SCALE, cab_dist_scale);
    CHECK_RET(ret);

    return _write8(VL53L9_REGADDR_CONTEXT_SELECTION, (uint8_t)context);
}

int ARTOS::VL53L9CX::get_binning(vl53l9_context_t context, uint8_t *p_binning)
{
    CHECK_NULL_PTR(p_binning);
    return _read8(VL53L9_REGADDR_STANDBY_BINNING((uint16_t)context), p_binning);
}

int ARTOS::VL53L9CX::set_binning(vl53l9_context_t context, uint8_t binning)
{
    int ret;
    _dss_mode_t dss_mode = (context == VL53L9_CONTEXT_SHORT) ? DSS_SHORT : DSS_LONG;
    _format_t format = FORMAT_WIDE;
    _crop_config_t crop = { 0 };

    if (_get_fsm_state() != FSM_STATE_STANDBY) {
        return VL53L9_ERROR_INVALID_STATE;
    }

    switch (binning) {
    case 2: // 54x42
        break;
    case 4: // 24x20
        format = FORMAT_SQUARE;
        crop.x_size = 24;
        crop.y_size = 20;
        crop.x_offset = 0;
        crop.y_offset = 2;
        crop.enable = 1;
        break;
    case 6: // 18x14
        break;
    case 8: // 12x10
        break;
    case 12: // 8x6
        format = FORMAT_SQUARE;
        crop.x_size = 8;
        crop.y_size = 6;
        crop.x_offset = 0;
        crop.y_offset = 1;
        crop.enable = 1;
        break;
    case 24: // 4x4
        format = FORMAT_SQUARE;
        break;
    default:
        return VL53L9_ERROR_INVALID_PARAM;
        break;
    }

    ret = _write8(VL53L9_REGADDR_STANDBY_BINNING((uint16_t)context), binning);
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_STANDBY_DSS_MODE((uint16_t)context), (uint8_t)dss_mode);
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_FORMAT, (uint8_t)format);
    CHECK_RET(ret);

    ret = _write_crop_config(&crop);
    return ret;
}


int ARTOS::VL53L9CX::get_exposure(vl53l9_context_t context, uint16_t *p_exposure_ms)
{
    int ret = VL53L9_ERROR_NONE;

    CHECK_NULL_PTR(p_exposure_ms);

    float expo_acc = 0.0f;
    uint32_t shots[7] = { 0 };
    const uint16_t *blanking = (context == VL53L9_CONTEXT_SHORT) ? blanking_short : blanking_long;

    // NOTE: perform a single read instead of burst (which would require to switch to fast clock mode when in standby)
    for (uint16_t i = 0U; i < 7U; i++) {
        ret = _read32(VL53L9_REGADDR_STREAM_NB_SHOT_STEP(i + 1U, (uint16_t)context), &shots[i]);
        CHECK_RET(ret);
    }

    for (uint16_t i = 0U; i < 7U; i++) {
        uint32_t num = 2U * (64U + (uint32_t)blanking[i]) * shots[i];
        float den = 1000000.0f;
        expo_acc += (float)num / den;
    }

    errno = 0; // MISRA-C 2012 Rule 22.8 requires to clear errno before errno-setting functions
    *p_exposure_ms = (uint16_t)(ceilf(expo_acc));

    return ret;
}

int ARTOS::VL53L9CX::set_exposure(vl53l9_context_t context, uint16_t exposure_ms)
{

    uint32_t shots[7] = { 0 };

    static const uint16_t short_ratios[7] = { 100, 200, 400, 615, 1231, 1231, 100 };
    static const uint16_t long_ratios[7] = { 100, 200, 308, 615, 0, 615, 100 };
    const uint16_t *ratios = (context == VL53L9_CONTEXT_SHORT) ? short_ratios : long_ratios;

    uint32_t shots_base;
    uint32_t step_shot;

    const uint16_t *blanking = (context == VL53L9_CONTEXT_SHORT) ? blanking_short : blanking_long;
    uint32_t blank_sum = 0;

    if ((exposure_ms < 1U) || (exposure_ms > 30U)) {
        return VL53L9_ERROR_INVALID_PARAM;
    }

    for (uint8_t i = 0U; i < 7U; i++) {
        blank_sum += ((64U + (uint32_t)blanking[i]) * ratios[i]);
    }

    if (blank_sum == 0U) {
        return VL53L9_ERROR_INTERNAL;
    }

    shots_base = (500000UL * exposure_ms) / blank_sum;
    for (uint8_t i = 0U; i < 7U; i++) {
        step_shot = shots_base * ratios[i];
        shots[i] = step_shot & GENMASK(23, 0);
    }

    return _write(VL53L9_REGADDR_STREAM_NB_SHOT_STEP(1U, (uint16_t)context), (uint8_t *)shots,
                        sizeof(shots));
}


int ARTOS::VL53L9CX::start()
{
    int ret;
    uint8_t output_interface;
    if (_get_fsm_state() != FSM_STATE_STANDBY) {
        return VL53L9_ERROR_INVALID_STATE;
    }

    // make sure csi settings are consistent with binning
    ret = _read8(VL53L9_REGADDR_OUTPUT_IF, &output_interface);
    CHECK_RET(ret);
    output_interface = _FIELD_GET(VL53L9_REGFIELD_OUTPUT_IF, output_interface);
    if (output_interface == VL53L9_OUTPUT_CSI2) {
        ret = _is_valid_csi_config();
        CHECK_RET(ret);
    }
    return _write_cmd(COMMAND_START_STREAM, 600); // 't was 60... maybe too low???
}

int ARTOS::VL53L9CX::stop()
{
    if (_get_fsm_state() != FSM_STATE_STREAMING) {
        return VL53L9_ERROR_INVALID_STATE;
    }
    return _write_cmd(COMMAND_STOP_STREAM, 14);
}

int ARTOS::VL53L9CX::trigger_frame()
{
    int ret;
    vl53l9_sync_mode_t sync_mode;

    if (_get_fsm_state() != FSM_STATE_STREAMING) {
        return VL53L9_ERROR_INVALID_STATE;
    }
    ret = _read8(VL53L9_REGADDR_SYNCHRO, (uint8_t *)&sync_mode);
    CHECK_RET(ret);
    if (sync_mode != VL53L9_SYNC_MANUAL) {
        return VL53L9_ERROR_INVALID_OPERATION;
    }
    return _write_cmd(COMMAND_TRIGGER_NEXT_FRAME, 30);
}

int ARTOS::VL53L9CX::poll_frame(uint8_t *p_is_ready)
{
    int ret;
    uint8_t data;

    CHECK_NULL_PTR(p_is_ready);
    ret = _read8(VL53L9_REGADDR_FRAME_READY, &data);
    CHECK_RET(ret);
    *p_is_ready = _FIELD_GET(VL53L9_REGFIELD_FRAME_READY, (uint32_t)data);
    return ret;
}

int ARTOS::VL53L9CX::get_frame(uint8_t *p_buffer, uint16_t size)
{
    int ret;
    uint8_t data;

    // if provided size is 0, acknowledge the frame without reading it
    if (size == 0U) {
        return _write_cmd(COMMAND_ACK_FRAME_READ, 30);
    }

    CHECK_NULL_PTR(p_buffer);

    // return error if the frame is not ready
    ret = _read8(VL53L9_REGADDR_FRAME_READY, &data);
    CHECK_RET(ret);
    data = _FIELD_GET(VL53L9_REGFIELD_FRAME_READY, (uint32_t)data);
    if (data != 1U) {
        return VL53L9_ERROR_INVALID_STATE;
    }

    // retrieve current context and binning
    vl53l9_context_t context;
    ret = _read8(VL53L9_REGADDR_CONTEXT_SELECTION, (uint8_t *)&context);
    CHECK_RET(ret);
    context = (vl53l9_context_t)_FIELD_GET(VL53L9_REGFIELD_CONTEXT_SELECTION, (uint8_t)context);
    uint8_t binning;
    ret = _read8(VL53L9_REGADDR_STANDBY_BINNING((uint16_t)context), &binning);
    CHECK_RET(ret);

    // return error if the requsted size doesn't match the configuration
    uint16_t expected_size;
    ret = _get_raw_buffer_size(binning, &expected_size);
    CHECK_RET(ret);

    if (size != expected_size) {
        return VL53L9_ERROR_INVALID_PARAM;
    }

    uint16_t resolution = (uint16_t)_get_raw_frame_resolution(binning);
    if (resolution == 0U) {
        return VL53L9_ERROR_INTERNAL;
    }

    uint32_t block_size = (uint32_t)resolution * 2U;
    uint16_t dss_block_size = (uint16_t)(resolution / 2U);
    uint32_t offset = 0U;

    // read depth, amplitude and ambient
    ret = _read(VL53L9_REGADDR_FB_DEPTH, &p_buffer[offset], 3U * block_size);
    CHECK_RET(ret);
    offset = 3U * block_size;

    // read dss indexes for lut (1 entry per binned pixel, 2 indexes per byte)
    // NOTE: in current implementation, the dss is always enabled so no check needed
    ret = _write_cmd(COMMAND_DSS_LUT_MAP, 5);
    CHECK_RET(ret);
    ret = _read(VL53L9_REGADDR_FB_DEPTH, &p_buffer[offset], dss_block_size);
    CHECK_RET(ret);
    ret = _write_cmd(COMMAND_DSS_LUT_UNMAP, 5);
    CHECK_RET(ret);
    offset += dss_block_size;

    // read status line
    ret = _read(VL53L9_REGBASE_SENSOR_STATUS, &p_buffer[offset], VL53L9_STATUS_SIZE);
    CHECK_RET(ret);

    // clear the frame_ready flag and release the interrupt pin
    return _write_cmd(COMMAND_ACK_FRAME_READ, 30);
}


int ARTOS::VL53L9CX::get_status(vl53l9_status_t *status)
{
    int ret;

    CHECK_NULL_PTR(status);

    ret = _read8(VL53L9_REGADDR_SYSTEM_FSM, (uint8_t *)&status->fsm);
    CHECK_RET(ret);
    ret = _read8(VL53L9_REGADDR_COMMAND_ERROR, (uint8_t *)&status->command);
    CHECK_RET(ret);
    ret = _read16(VL53L9_REGADDR_ERROR_CODE, (uint16_t *)&status->firmware);
    CHECK_RET(ret);
    ret = _read8(VL53L9_REGADDR_ERROR_STATUS, (uint8_t *)&status->error);
    CHECK_RET(ret);
    for (uint16_t i = 0U; i < 5U; i++) {
        ret = _read8(VL53L9_REGADDR_LDD_STATUS(i), (uint8_t *)status->laser_driver);
        CHECK_RET(ret);
    }

    return ret;
}


int ARTOS::VL53L9CX::set_profile(vl53l9_profile_t *p_profile)
{
    int ret;

    if (p_profile == NULL) {
        return -1;
    }

    ret = set_sync_mode(p_profile->sync);
    if (ret) {
        return ret;
    }

    ret = set_power_mode(p_profile->power);
    if (ret) {
        return ret;
    }

    ret = set_frame_period(p_profile->frame_period_us);
    if (ret) {
        return ret;
    }

    ret = set_context(p_profile->context);
    if (ret) {
        return ret;
    }

    ret = set_binning(p_profile->context, p_profile->binning);
    if (ret) {
        return ret;
    }

    ret = set_exposure(p_profile->context, p_profile->exposure_ms);
    if (ret) {
        return ret;
    }

    return 0;
}

int ARTOS::VL53L9CX::_parse_frame(uint8_t *buffer, size_t buffer_size, vl53l9_frame_t *p_frame)
{

    if ((buffer == NULL) || (p_frame == NULL)) {
        return -1;
    }

    p_frame->p_metadata = (vl53l9_meta_t *)&buffer[buffer_size - sizeof(vl53l9_meta_t)];

    size_t resolution = _get_raw_resolution((uint8_t)p_frame->p_metadata->binning);

    size_t dss_size = resolution / 2u;
    if (buffer_size < ((resolution * 3u * 2u) + dss_size)) {
        return -1;
    }

    // set pointers to the right location in the raw data buffer
    size_t offset = 0;
    p_frame->p_distance = (vl53l9_distance_t *)&buffer[offset];
    offset += (uint16_t)(resolution * 2u);

    p_frame->p_amplitude = (uint16_t *)&buffer[offset];
    offset += (uint16_t)(resolution * 2u);

    p_frame->p_ambient = (uint16_t *)&buffer[offset];
    offset += (uint16_t)(resolution * 2u);

    p_frame->p_dss_lut = &buffer[offset]; // NOTE: no check since dss is always enabled

    return 0;
}

void ARTOS::VL53L9CX::power_reset()
{
	ARTOS::gpio_write(xshut_pin, 0);
	ARTOS::Delay(50);
	ARTOS::gpio_write(xshut_pin, 1);
	ARTOS::Delay(50);
}

void ARTOS::VL53L9CX::power_enable(bool e)
{
	if (e)
		ARTOS::gpio_write(xshut_pin, 1);
	else
		ARTOS::gpio_write(xshut_pin, 0);
	ARTOS::Delay(50);
}


int ARTOS::VL53L9CX::sensor_init()
{
    int ret;

    ret = _wait_for_state(FSM_STATE_READY_TO_BOOT, 4);
    CHECK_RET(ret);

    ret = _write32(VL53L9_REGADDR_EXT_CLOCK, ext_clock);
    CHECK_RET(ret);

    ret = _write8(VL53L9_REGADDR_VDDIO_CFG, (uint8_t)vddio);
    CHECK_RET(ret);

    ret = _write8(VL53L9_REGADDR_VDDA_CFG, (uint8_t)vdda);
    CHECK_RET(ret);

    // load firmware patch
    ret = _write(VL53L9_REGADDR_FWPATCH, (uint8_t *)&g_vl53l9_fw_patch[0], sizeof(g_vl53l9_fw_patch));
    CHECK_RET(ret);
    ret = _write8(VL53L9_REGADDR_SETTING_INSTALL_PATCH, 1);
    CHECK_RET(ret);
    ret = _write_cmd(COMMAND_BOOT, 71);
    CHECK_RET(ret);
    ret = _wait_for_state(FSM_STATE_STANDBY, 4);
    CHECK_RET(ret);

    // check firmware version
    uint8_t fw_patch_ver[2];
    ret = _read(VL53L9_REGADDR_PATCH_REVISION, fw_patch_ver, 2);
    CHECK_RET(ret);
    ret = ((fw_patch_ver[1] == VL53L9_FW_PATCH_VER_MAJOR) && (fw_patch_ver[0] == VL53L9_FW_PATCH_VER_MINOR))
              ? VL53L9_ERROR_NONE
              : VL53L9_ERROR_INTERNAL;
    CHECK_RET(ret);

    // apply default settings
    ret = _init_default_config();
    CHECK_RET(ret);

    return ret;
}

int ARTOS::VL53L9CX::init(int profile_id)
{
	ARTOS::gpio_config(xshut_pin);
	ARTOS::gpio_config(intr_pin);

	if (timer != NULL) {
		uint32_t clk = timer->clock_hz();
		timer->init_pwm(clk, clk / 12e6); // init for PWM 12MHz
		// PSC = 0 (div 1)
		// ARR = 19 (i.e. 20)
		timer->config_pwm_channel(timer_channel,clk_pin);
		timer->set_duty_percentage(timer_channel, 50); // 50%
	}

	//ARTOS::gpio_config(clk_pin);
    //p_dev = &device[DEVICE_ID];

    /* select the profile configuration to be applied */
    //p_profile = &g_ranging_profiles[VL53L9_USECASE_AR_RANGE];
    profile = &g_ranging_profiles[profile_id];

    _get_raw_buffer_size(profile->binning, &buffer_size);
	//printf("VL53L9 App: buffer size required: %d bytes\n", buffer_size);

    /* Allocate the memory for the buffer */
//	if (tx_byte_allocate(TxMainBytePool, (VOID **) &p_buffer, buffer_size, TX_NO_WAIT) != TX_SUCCESS)
//	{
//		printf("VL53L9 App: cannot create memory  buffer (%d bytes)\n", buffer_size);
//		while (1) ;
//		return;
//	}

    frame_buffer = (uint8_t *)malloc(buffer_size);

    power_reset();
	device->assign_dynamic_address(device_address);

    int ret = sensor_init();
    if (ret) {
        //handle_error("vl53l9_init");
        return ret;
    }

    set_profile(profile);

    ret = set_sync_mode(VL53L9_SYNC_MANUAL);
    if (ret) {
        //handle_error("vl53l9_init");
        return ret;
    }
    ret = start();
	return ret;
}


int ARTOS::VL53L9CX::sample(vl53l9_frame_t * frame)
{

	int ret = trigger_frame();
	if (ret) {
		return ret;
	}

	while(ARTOS::gpio_read(intr_pin) != 0) { };
//	ret = platform_wait_for_event(PLATFORM_GPIO_IT_EVT, 1000);
//	if (ret) {
//		handle_error("platform_wait_for_event");
//		return NULL;
//	}
//
//	platform_acknowledge_event(PLATFORM_GPIO_IT_EVT);

	ret = get_frame(frame_buffer, buffer_size);
	if (ret) {
		return ret;
	}
	ret = _parse_frame(frame_buffer, buffer_size, frame);
	if (ret) {
		return ret;
	}

#if 0
	/* measure frame rate */
	stop_time = platform_profiler_get_timestamp();
	int frame_rate = (1.0f / (float)(platform_profiler_convert_to_us(stop_time - start_time))) * 1000000;
	start_time = stop_time;
	printf("Simple Ranging: Frame n. %lu, rate %d, H %u, W %u\n",
			frame.p_metadata->frame_counter, (unsigned int)frame_rate,
			frame.p_metadata->frame_height,frame.p_metadata->frame_width);

#endif
	return ret;
}
#endif

