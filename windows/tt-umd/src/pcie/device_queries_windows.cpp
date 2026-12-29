// SPDX-FileCopyrightText: © 2026 Tenstorrent Inc.
//
// SPDX-License-Identifier: Apache-2.0

// Windows implementation of tt_kmd_device_queries.cpp: the device queries made before a device is opened.
// Linux reads them from sysfs; here the tt-wind driver answers.

#include <fmt/format.h>

#include <optional>
#include <string>
#include <vector>

#include "tt-umd/pcie/pci_device.hpp"
#include "tt-umd/pcie/pcie_device_info.hpp"
#include "tt-umd/tt_device/tt_device_factory.hpp"
#include "tt-umd/types/arch.hpp"
#include "tt-umd/utils/error.hpp"
#include "tt-umd/utils/kmd_versions.hpp"
#include "tt-umd/utils/semver.hpp"

namespace tt::umd {

std::vector<int> enumerate_tt_devices(IODeviceType device_type) {
    UMD_ASSERT(
        device_type == IODeviceType::PCIe,
        error::RuntimeError,
        fmt::format("Unsupported device type {} for enumerate_tt_devices.", DeviceTypeToString.at(device_type)));
    return PCIDevice::enumerate_devices();
}

tt::ARCH get_tt_device_arch(int device_number, IODeviceType device_type) {
    UMD_ASSERT(
        device_type == IODeviceType::PCIe,
        error::RuntimeError,
        fmt::format("Unsupported device type {} for get_tt_device_arch.", DeviceTypeToString.at(device_type)));
    return PCIDevice::read_device_info(std::to_string(device_number)).get_arch();
}

PcieDeviceInfo get_tt_device_pcie_info(int device_number) {
    const PciDeviceInfo device = PCIDevice::read_device_info(std::to_string(device_number));
    PcieDeviceInfo info{};
    info.domain = device.pci_domain;
    info.bus = device.pci_bus;
    info.device = device.pci_device;
    info.function = device.pci_function;
    info.subsystem_id = device.subsystem_id;
    info.numa_node = -1;  // not exposed by the driver yet
    info.physical_slot = device.physical_slot;
    info.lane_count = device.get_current_link_width();
    info.iommu_enabled = PCIDevice::detect_iommu(device);
    return info;
}

// tt-wind has its own version numbers, which say nothing about the features of tt-kmd. 0.0.0 keeps every feature
// that depends on a version of tt-kmd switched off.
SemVer get_kmd_version() { return SemVer{0, 0, 0}; }

}  // namespace tt::umd
