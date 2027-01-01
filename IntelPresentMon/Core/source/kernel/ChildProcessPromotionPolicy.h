// Copyright (C) 2026 Intel Corporation
// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

namespace p2c::kern
{
    inline constexpr int kMinChildPromotionWindowArea = 640 * 480;

    struct ChildWindowCandidate
    {
        bool hasOwner = false;
        bool isVisible = false;
        int area = 0;
    };

    inline bool IsEligibleChildMainWindow(const ChildWindowCandidate& window) noexcept
    {
        return !window.hasOwner && window.isVisible && window.area > 0;
    }

    inline bool ShouldPromoteChildProcess(
        bool allowChildProcessPromotion,
        uint32_t rootPid,
        uint32_t curPid,
        uint32_t candidatePid,
        const ChildWindowCandidate& window) noexcept
    {
        return allowChildProcessPromotion &&
            curPid == rootPid &&
            candidatePid != rootPid &&
            IsEligibleChildMainWindow(window) &&
            window.area >= kMinChildPromotionWindowArea;
    }
}
