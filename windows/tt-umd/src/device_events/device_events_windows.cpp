// SPDX-FileCopyrightText: © 2026 Tenstorrent Inc.
//
// SPDX-License-Identifier: Apache-2.0

// Windows implementation of kmd_device_event_listener.cpp and kmd_device_event_reader.cpp.
//
// Device events need tt-kmd 2.14; tt-wind does not deliver them. PCIDevice::is_device_events_supported() is
// false, so no reader is ever made. A listener covers no device and says so, and its reads keep their
// contract: they wait for the time given or for cancel(), and return nothing.

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <set>

#include "device_events/kmd_device_event_reader.hpp"
#include "tt-umd/device_events/device_event_listener.hpp"
#include "tt-umd/utils/error.hpp"

namespace tt::umd {

namespace {

class SilentDeviceEventListener final : public DeviceEventListener {
public:
    std::vector<KeyedDeviceEventBatch> read(size_t /*max_events_per_device*/) override {
        std::unique_lock lock(mutex_);
        wake_.wait(lock, [this] { return cancelled_; });
        cancelled_ = false;
        return {};
    }

    std::vector<KeyedDeviceEventBatch> read_for(
        size_t /*max_events_per_device*/, std::chrono::milliseconds timeout) override {
        // A read that does not wait leaves a cancel for the next wait.
        if (timeout.count() > 0) {
            std::unique_lock lock(mutex_);
            if (wake_.wait_for(lock, timeout, [this] { return cancelled_; })) {
                cancelled_ = false;
            }
        }
        return {};
    }

    void cancel() noexcept override {
        {
            std::lock_guard lock(mutex_);
            cancelled_ = true;
        }
        wake_.notify_all();
    }

private:
    std::mutex mutex_;
    std::condition_variable wake_;
    bool cancelled_ = false;
};

[[noreturn]] void throw_not_supported() {
    UMD_THROW(error::RuntimeError, "Device events are not yet supported on Windows.");
}

}  // namespace

std::unique_ptr<DeviceEventListener> DeviceEventListener::create(
    const std::map<DeviceEventKey, TTDevice*>& devices, std::set<DeviceEventKey>* uncovered_keys) {
    if (uncovered_keys != nullptr) {
        uncovered_keys->clear();
        for (const auto& [key, device] : devices) {
            uncovered_keys->insert(key);
        }
    }
    return std::make_unique<SilentDeviceEventListener>();
}

KmdDeviceEventReader::KmdDeviceEventReader(int /*pci_device_num*/) { throw_not_supported(); }

KmdDeviceEventReader::~KmdDeviceEventReader() noexcept = default;

DeviceEventBatch KmdDeviceEventReader::read(size_t /*max_events*/) { throw_not_supported(); }

DeviceEventBatch KmdDeviceEventReader::read_for(size_t /*max_events*/, std::chrono::milliseconds /*timeout*/) {
    throw_not_supported();
}

bool KmdDeviceEventReader::is_firmware_attached() { return false; }

void KmdDeviceEventReader::cancel() noexcept {}

}  // namespace tt::umd
