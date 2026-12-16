// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "KernariumRuntime.h"
#include "block/android_boot.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace kernarium::androidroot {

/* Whether an Android launch asks for the root boot (runtime API 46): the
 * release's Magisk-patched ramdisk in place of its own. The ramdisk is the
 * release's file and nothing a request names, so a request carries one word. */

/* What a request states before the word was added to it. */
inline constexpr std::size_t bootSizeBeforeRoot =
    offsetof(kernarium_runtime_boot, android_root);

/* The mode `boot` asks for: root when its struct_size covers the word and the
 * word is not zero. An older caller, whose request ends before the word, and
 * one that states zero get the release's own ramdisk. */
[[nodiscard]] inline uml::android::RootMode rootMode(
    const kernarium_runtime_boot& boot) noexcept
{
    return boot.struct_size >= bootSizeBeforeRoot + sizeof(boot.android_root) &&
                   boot.android_root != 0U
               ? uml::android::RootMode::on
               : uml::android::RootMode::off;
}

/* Whether an Android launch asks for the safe start (runtime API 47): the
 * run's first boot carries the one-shot argument that Android's safe mode and
 * Magisk's module switch follow (uml::android::safeModeArgument says which
 * boots carry it). A request carries one word for the whole run. */

/* What a request states before the word was added to it. */
inline constexpr std::size_t bootSizeBeforeSafeMode =
    offsetof(kernarium_runtime_boot, android_safe_mode);

/* Whether `boot` asks for the safe start: its struct_size covers the word and
 * the word is not zero. An older caller, whose request ends before the word,
 * and one that states zero ask for nothing. */
[[nodiscard]] inline bool safeMode(const kernarium_runtime_boot& boot) noexcept
{
    return boot.struct_size >=
               bootSizeBeforeSafeMode + sizeof(boot.android_safe_mode) &&
           boot.android_safe_mode != 0U;
}

/* A KernelSU automation framework has a single kernel. Restrict it to
 * the dedicated test disk and the release's unmodified normal ramdisk.
 * Resolve the existing parent directories even on the first start, before
 * the disk itself exists. */
[[nodiscard]] inline bool acceptsKernelSuBoot(
    const kernarium_runtime_boot& boot, const std::filesystem::path& library,
    const std::filesystem::path& disk)
{
    if (boot.android_boot_mode !=
            static_cast<std::uint32_t>(uml::android::BootMode::normal) ||
        rootMode(boot) != uml::android::RootMode::off || safeMode(boot) ||
        !library.is_absolute() || !disk.is_absolute())
        return false;
    const auto expected = std::filesystem::weakly_canonical(library) /
                          "TestGuests" / "kernelsu" / "data.img";
    return std::filesystem::weakly_canonical(disk) == expected;
}

} // namespace kernarium::androidroot
