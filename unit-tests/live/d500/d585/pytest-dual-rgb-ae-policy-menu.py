# License: Apache 2.0. See LICENSE file in root directory.
# Copyright(c) 2026 RealSense, Inc. All Rights Reserved.

"""Read-only enumeration check for USB and MIPI on the no-Auto firmware contract."""

import pytest
import pyrealsense2 as rs

pytestmark = [pytest.mark.device_each("Dual RGB")]


def test_ae_policy_menu_has_no_auto(test_device):
    dev, _ = test_device
    version = tuple(int(part) for part in dev.get_info(rs.camera_info.firmware_version).split("."))
    if version < (7, 62, 0, 19074):
        pytest.skip("Older firmware can legitimately publish Auto=0")

    sensor = dev.first_depth_sensor()
    option = rs.option.depth_auto_exposure_mode
    assert sensor.supports(option)
    limits = sensor.get_option_range(option)
    full_passive = sensor.supports(rs.option.passive_depth_mode) and sensor.get_option(rs.option.passive_depth_mode) == 2
    assert (limits.min, limits.max, limits.step) == (1, 2 if full_passive else 3, 1)

    # Enumerate exactly as Viewer does: numeric range plus per-value descriptions.
    values = range(int(limits.min), int(limits.max) + 1, int(limits.step))
    labels = {value: sensor.get_option_value_description(option, value) for value in values}
    expected = {1: "Depth Priority", 2: "Color Priority"}
    if not full_passive:
        expected[3] = "Hybrid"
    assert labels == expected
