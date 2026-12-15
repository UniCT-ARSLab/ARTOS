/*
 * vl53l9cx.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: corrado
 */

#include <string.h>
#include "task.h"
#include "vl53l9cx.h"
#include "vl53l9_reg.h"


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


/* private global variables **************************************************/

static const uint8_t tx_channel_0_short[7] = { 1, 3, 5, 11, 9, 9, 0 };
static const uint8_t tx_channel_1_short[7] = { 2, 4, 6, 12, 10, 10, 0 };
static const uint16_t blanking_short[7] = { 296, 116, 26, 20, 18, 18, 0 };
static const uint8_t dithering_short[7] = { 31, 31, 31, 31, 31, 31, 0 };

static const uint8_t tx_channel_0_long[7] = { 1, 3, 13, 11, 0, 11, 0 };
static const uint8_t tx_channel_1_long[7] = { 2, 4, 14, 12, 0, 12, 0 };
static const uint16_t blanking_long[7] = { 296, 116, 54, 20, 0, 20, 0 };
static const uint8_t dithering_long[7] = { 31, 31, 31, 31, 31, 31, 0 };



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

_fsm_state_t ARTOS::VL53L9CX::_get_fsm_state()
{
    _fsm_state_t state;
    (void)_read8(VL53L9_REGADDR_SYSTEM_FSM, (uint8_t *)&state);
    return state;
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

int ARTOS::VL53L9CX::vl53l9_get_calib_data(uint8_t *p_buffer)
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

#if 0
int ARTOS::VL53L9CX::_init()
{
    int ret;
    vl53l9_vddio_t voltage_vddio;
    vl53l9_vdda_t voltage_vdda;
    uint32_t ext_clock;

    CHECK_NULL_PTR(p_dev);
    ret = _wait_for_state(p_dev, FSM_STATE_READY_TO_BOOT, 4);
    CHECK_RET(ret);

    ret = vl53l9_get_config_ext_clock(p_dev, &ext_clock);
    CHECK_RET(ret);
    ret = vl53l9_write32(p_dev, VL53L9_REGADDR_EXT_CLOCK, ext_clock);
    CHECK_RET(ret);

    ret = vl53l9_get_config_vddio(p_dev, &voltage_vddio);
    CHECK_RET(ret);
    ret = vl53l9_write8(p_dev, VL53L9_REGADDR_VDDIO_CFG, (uint8_t)voltage_vddio);
    CHECK_RET(ret);

    ret = vl53l9_get_config_vdda(p_dev, &voltage_vdda);
    CHECK_RET(ret);
    ret = vl53l9_write8(p_dev, VL53L9_REGADDR_VDDA_CFG, (uint8_t)voltage_vdda);
    CHECK_RET(ret);

    // load firmware patch
    ret = vl53l9_write(p_dev, VL53L9_REGADDR_FWPATCH, (uint8_t *)&g_vl53l9_fw_patch[0], sizeof(g_vl53l9_fw_patch));
    CHECK_RET(ret);
    ret = vl53l9_write8(p_dev, VL53L9_REGADDR_SETTING_INSTALL_PATCH, 1);
    CHECK_RET(ret);
    ret = _write_cmd(p_dev, COMMAND_BOOT, 71);
    CHECK_RET(ret);
    ret = _wait_for_state(p_dev, FSM_STATE_STANDBY, 4);
    CHECK_RET(ret);

    // check firmware version
    uint8_t fw_patch_ver[2];
    ret = vl53l9_read(p_dev, VL53L9_REGADDR_PATCH_REVISION, fw_patch_ver, 2);
    CHECK_RET(ret);
    ret = ((fw_patch_ver[1] == VL53L9_FW_PATCH_VER_MAJOR) && (fw_patch_ver[0] == VL53L9_FW_PATCH_VER_MINOR))
              ? VL53L9_ERROR_NONE
              : VL53L9_ERROR_INTERNAL;
    CHECK_RET(ret);

    // apply default settings
    ret = _init_default_config(p_dev);
    CHECK_RET(ret);

    return ret;
}
#endif

