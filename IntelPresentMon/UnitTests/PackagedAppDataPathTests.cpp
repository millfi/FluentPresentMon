// Copyright (C) 2026 Intel Corporation
// SPDX-License-Identifier: MIT
#include <Core/source/infra/util/PackagedAppDataPath.h>
#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace PackagedAppDataPathTests
{
	TEST_CLASS(PackagedAppDataPathTests)
	{
	public:
		TEST_METHOD(UsesPackageLocalStateWhenPackaged)
		{
			const auto resolved = p2c::infra::util::ResolveAppDataDirectory(
				LR"(C:\Users\alice\AppData\Local)",
				L"FluentPresentMon",
				std::wstring_view{ L"Fluent.PresentMon_abcdef1234567" });
			Assert::AreEqual(
				std::wstring{ LR"(C:\Users\alice\AppData\Local\Packages\Fluent.PresentMon_abcdef1234567\LocalState)" },
				resolved.wstring());
		}

		TEST_METHOD(UsesLocalAppDataSubdirWhenUnpackaged)
		{
			const auto resolved = p2c::infra::util::ResolveAppDataDirectory(
				LR"(C:\Users\alice\AppData\Local)",
				L"FluentPresentMon",
				std::nullopt);
			Assert::AreEqual(
				std::wstring{ LR"(C:\Users\alice\AppData\Local\FluentPresentMon)" },
				resolved.wstring());
		}

		TEST_METHOD(UsesLocalAppDataSubdirWhenFamilyNameEmpty)
		{
			const auto resolved = p2c::infra::util::ResolveAppDataDirectory(
				LR"(C:\Users\alice\AppData\Local)",
				L"FluentPresentMon",
				std::wstring_view{});
			Assert::AreEqual(
				std::wstring{ LR"(C:\Users\alice\AppData\Local\FluentPresentMon)" },
				resolved.wstring());
		}
	};
}
