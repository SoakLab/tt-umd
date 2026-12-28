/*
 * SPDX-FileCopyrightText: (c) 2026 Tenstorrent Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Windows implementation of silicon_sysmem_manager.cpp, backed by the tt-wind kernel-mode driver.
//
// tt-wind allocates one physically contiguous buffer when the device starts and arms outbound iATU
// region 0 for it itself (again after every reset), so there is nothing for user mode to pin. UMD asks
// where the buffer is (QUERY_SYSMEM) and maps it into the process (MAP_SYSMEM). Every process that uses
// the device maps the same buffer, like the hugepage files of the Linux backend without an IOMMU.
//
// When the driver reports no sysmem (total_size == 0: the contiguous allocation, the iATU arming or the
// loopback check failed), this behaves like Linux with no hugepages installed: get_max_buffer_count()
// logs why and returns 0, so the chip starts without host memory channels.

#include "system_memory/silicon_sysmem_manager.hpp"

#include <fmt/format.h>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <optional>
#include <tt-logger/tt-logger.hpp>
#include <utility>

#include "system_memory/pcie_base.hpp"
#include "tt-kmd-lib/tt_kmd_lib.h"
#include "tt-kmd-lib/tt_kmd_lib_windows.h"
#include "tt-umd/pcie/pci_device.hpp"
#include "tt-umd/system_memory/host_mem_channels.hpp"
#include "tt-umd/utils/error.hpp"

namespace tt::umd {

namespace {

// The driver's buffer, or nullopt (with the reason in the log) if there is none to use.
std::optional<tt_sysmem_info_t> query_sysmem(PCIDevice& pci_device) {
    tt_sysmem_info_t info{};
    const int err = tt_windows_query_sysmem(pci_device.get_tt_device_handle(), &info);
    if (err == -ENOSYS) {
        log_warning(
            LogUMD,
            "The installed tt-wind driver does not implement the sysmem interface (QUERY_SYSMEM); update the "
            "driver to use host memory channels. Proceeding without sysmem.");
        return std::nullopt;
    }
    if (err != 0) {
        log_warning(LogUMD, "Querying sysmem failed: {}. Proceeding without sysmem.", strerror(-err));
        return std::nullopt;
    }
    if (info.total_size == 0) {
        log_warning(
            LogUMD,
            "The driver reports sysmem unavailable. This usually means the boot-time contiguous allocation or the "
            "iATU arming failed (run `ttwind-info sysmem` for the failing stage), or a device reset is in flight. "
            "Proceeding without sysmem.");
        return std::nullopt;
    }
    return info;
}

}  // namespace

SiliconSysmemManager::SiliconSysmemManager(PCIDevice* pci_device, int communication_id) :
    pci_device_(pci_device), communication_id_(communication_id) {
    UMD_ASSERT(pci_device != nullptr, error::RuntimeError, "Silicon sysmem manager needs a PCI device.");
    pcie_base_ = get_pcie_base_for_arch(pci_device_->get_arch());
}

bool SiliconSysmemManager::is_read_only_page_pinning_supported() const { return false; }

// tt-wind has no interface to pin memory of the program.
bool SiliconSysmemManager::is_user_buffer_mapping_supported() const { return false; }

std::optional<size_t> SiliconSysmemManager::get_max_buffer_count(size_t size) const {
    // Channels lie CHANNEL_STRIDE apart. A driver short of contiguous memory makes its last channel smaller;
    // allocate_channel_buffer() then returns what there is.
    if (size == 0 || size > HostMemChannels::CHANNEL_STRIDE) {
        return 0;
    }
    const std::optional<tt_sysmem_info_t> info = query_sysmem(*pci_device_);
    return info.has_value() ? info->channel_count : 0;
}

std::unique_ptr<SysmemBuffer> SiliconSysmemManager::allocate_channel_buffer(uint32_t channel, size_t size) {
    const std::optional<tt_sysmem_info_t> info = query_sysmem(*pci_device_);
    UMD_ASSERT(
        info.has_value() && channel < info->channel_count,
        error::RuntimeError,
        fmt::format("The driver has no memory for host memory channel {}.", channel));

    // UMD and its clients hard-code the NOC address of host memory per architecture. If the driver put the buffer
    // elsewhere, the two would address different memory, so fail instead of corrupting transfers.
    UMD_ASSERT(
        info->noc_address == pcie_base_,
        error::RuntimeError,
        fmt::format(
            "The driver mapped sysmem at NOC address {:#x}, but UMD expects {:#x} for this architecture. The "
            "installed tt-wind driver and this UMD build disagree; update whichever is older.",
            info->noc_address,
            pcie_base_));

    const uint64_t offset = channel * info->channel_size;
    const size_t mapped_size = std::min<uint64_t>(size, info->channel_size);
    UMD_ASSERT(
        mapped_size != 0 && mapped_size <= info->max_map_bytes,
        error::RuntimeError,
        fmt::format(
            "Host memory channel {} of {:#x} bytes cannot be mapped; the driver maps up to {:#x} bytes at once.",
            channel,
            mapped_size,
            info->max_map_bytes));
    if (mapped_size < size) {
        log_warning(
            LogUMD,
            "Host memory channel {} has {:#x} of the {:#x} bytes asked for: the driver found no larger piece of "
            "contiguous memory when the device started.",
            channel,
            mapped_size,
            size);
    }

    tt_device_t* handle = pci_device_->get_tt_device_handle();
    void* mapping = nullptr;
    const int err = tt_windows_map_sysmem(handle, offset, mapped_size, &mapping);
    UMD_ASSERT(
        err == 0,
        error::RuntimeError,
        fmt::format("Mapping {:#x} bytes of host memory channel {} failed: {}.", mapped_size, channel, strerror(-err)));

    // The driver owns the memory; the buffer only gives back this process's view of it.
    const SysmemBuffer::Deleter unmap = [handle](void* va) {
        const int unmap_err = tt_windows_unmap_bar(handle, va);
        if (unmap_err != 0) {
            log_warning(LogUMD, "Unmapping sysmem failed: {}", strerror(-unmap_err));
        }
    };

    try {
        return create_buffer(
            mapping,
            mapped_size,
            info->device_io_addr + offset,
            communication_id_,
            unmap,
            info->noc_address + offset,
            DeviceBufferAccess::READ_WRITE,
            SysmemBuffer::NocBinder{});
    } catch (...) {
        unmap(mapping);
        throw;
    }
}

// The driver's only buffer belongs to the host memory channels, and tt-wind can neither allocate more nor pin
// memory of the program, so the two general entry points stay unsupported.
std::unique_ptr<SysmemBuffer> SiliconSysmemManager::allocate_buffer(size_t /*size*/, bool /*bind_to_noc*/) {
    UMD_THROW(
        error::RuntimeError,
        "Allocating host memory for the device is not yet supported on Windows: the tt-wind driver provides only the "
        "host memory channels.");
}

std::unique_ptr<SysmemBuffer> SiliconSysmemManager::map_user_buffer(
    void* /*user_ptr*/, size_t /*size*/, bool /*bind_to_noc*/, DeviceBufferAccess /*device_access*/) {
    UMD_THROW(
        error::RuntimeError,
        "Mapping memory of the program for the device is not yet supported on Windows: the tt-wind driver cannot pin "
        "it. Check is_user_buffer_mapping_supported() first.");
}

}  // namespace tt::umd
