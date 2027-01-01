// Copyright (C) 2026 Intel Corporation
// SPDX-License-Identifier: MIT
#include <Core/source/kernel/ChildProcessPromotionPolicy.h>
#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace p2c::kern;

namespace OverlayContainerTests
{
    TEST_CLASS(ChildProcessPromotionPolicyTests)
    {
    public:
        TEST_METHOD(RejectsPromotionWhenDisabledByAutotargeting)
        {
            const ChildWindowCandidate largeVisible{
                .hasOwner = false,
                .isVisible = true,
                .area = 1920 * 1080,
            };
            Assert::IsFalse(ShouldPromoteChildProcess(false, 33188, 33188, 44000, largeVisible));
        }

        TEST_METHOD(RejectsHiddenOwnedAndSmallChildWindows)
        {
            Assert::IsFalse(ShouldPromoteChildProcess(true, 33188, 33188, 44000, {
                .hasOwner = false,
                .isVisible = false,
                .area = 1920 * 1080,
            }));
            Assert::IsFalse(ShouldPromoteChildProcess(true, 33188, 33188, 44000, {
                .hasOwner = true,
                .isVisible = true,
                .area = 1920 * 1080,
            }));
            Assert::IsFalse(ShouldPromoteChildProcess(true, 33188, 33188, 44000, {
                .hasOwner = false,
                .isVisible = true,
                .area = kMinChildPromotionWindowArea - 1,
            }));
        }

        TEST_METHOD(PromotesEligibleVisibleUnownedLargeChildWindow)
        {
            Assert::IsTrue(ShouldPromoteChildProcess(true, 33188, 33188, 44000, {
                .hasOwner = false,
                .isVisible = true,
                .area = kMinChildPromotionWindowArea,
            }));
        }

        TEST_METHOD(RejectsPromotionWhenAlreadyOnChildOrCandidateIsRoot)
        {
            const ChildWindowCandidate largeVisible{
                .hasOwner = false,
                .isVisible = true,
                .area = 1920 * 1080,
            };
            Assert::IsFalse(ShouldPromoteChildProcess(true, 33188, 44000, 44001, largeVisible));
            Assert::IsFalse(ShouldPromoteChildProcess(true, 33188, 33188, 33188, largeVisible));
        }

        TEST_METHOD(EligibleChildMainWindowRequiresVisibleUnownedPositiveArea)
        {
            Assert::IsFalse(IsEligibleChildMainWindow({ .hasOwner = false, .isVisible = false, .area = 100 }));
            Assert::IsFalse(IsEligibleChildMainWindow({ .hasOwner = true, .isVisible = true, .area = 100 }));
            Assert::IsFalse(IsEligibleChildMainWindow({ .hasOwner = false, .isVisible = true, .area = 0 }));
            Assert::IsTrue(IsEligibleChildMainWindow({ .hasOwner = false, .isVisible = true, .area = 1 }));
        }
    };
}
