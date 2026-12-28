// SPDX-FileCopyrightText: © 2026 Tenstorrent Inc.
//
// SPDX-License-Identifier: Apache-2.0

// Windows shadow of tt-umd/api/tt-umd/simulation/simulator_paths.hpp. windows/include comes BEFORE tt-umd/api
// on the include path, so "tt-umd/simulation/simulator_paths.hpp" resolves here on Windows. Two of its inline
// functions return a std::filesystem::path as a std::string, which only converts implicitly where
// path::value_type is char (POSIX). The only change from upstream is the explicit .string() in those returns.
//
// windows/cmake/umd_windows_targets.cmake records a hash of the upstream header this copy was
// synced against and fails the configure when upstream changes it.

#pragma once

#include <filesystem>
#include <string>

namespace tt::umd {

// Simulator artifacts such as the descriptor files live beside the simulator: next to a TTSim .so, or inside an RTL
// simulator directory.
inline std::filesystem::path get_simulator_artifacts_dir(const std::filesystem::path& simulator_path) {
    return (simulator_path.extension() == ".so") ? simulator_path.parent_path() : simulator_path;
}

// Where the simulator's SoC descriptor lives; the file is not required to exist.
inline std::string get_simulator_soc_descriptor_path(const std::filesystem::path& simulator_path) {
    return (get_simulator_artifacts_dir(simulator_path) / "soc_descriptor.yaml").string();
}

// Where an optional cluster descriptor beside the simulator, describing a (possibly multichip) topology, would live;
// the file is not required to exist.
inline std::string get_simulator_cluster_descriptor_path(const std::filesystem::path& simulator_path) {
    return (get_simulator_artifacts_dir(simulator_path) / "cluster_descriptor.yaml").string();
}

}  // namespace tt::umd
