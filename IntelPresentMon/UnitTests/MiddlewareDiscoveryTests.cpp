// Copyright (C) 2026 Intel Corporation
// SPDX-License-Identifier: MIT
#include <CommonUtilities/reg/Registry.h>
#include <PresentMonAPI2Loader/MiddlewareDiscovery.h>
#include <CppUnitTest.h>
#include <filesystem>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace LoaderTests
{
	namespace
	{
		struct MissingReadOnlyReg : public pmon::util::reg::RegistryBase<MissingReadOnlyReg, HKEY_CURRENT_USER>
		{
			Value<std::string> sample{ this, "sample" };
			static constexpr const wchar_t* keyPath_ = LR"(Software\FluentPresentMon\UnitTestNonExistentReadOnlyKey)";
		};
	}

	TEST_CLASS(MiddlewareDiscoveryTests)
	{
	public:
		TEST_METHOD(ResolvesQuotedMsixServiceImagePath)
		{
			const auto resolved = pmon::loader::ResolveMiddlewarePathFromServiceImagePath(
				LR"("C:\Program Files\WindowsApps\Fluent.PresentMon_2.6.0.5_x64__abc123\PresentMonService.exe")");
			Assert::IsTrue(resolved.has_value());
			Assert::AreEqual(
				std::wstring(LR"(C:\Program Files\WindowsApps\Fluent.PresentMon_2.6.0.5_x64__abc123\PresentMonAPI2.dll)"),
				resolved->wstring());
		}

		TEST_METHOD(ResolvesQuotedServiceImagePathWithArgumentsAndPadding)
		{
			const auto resolved = pmon::loader::ResolveMiddlewarePathFromServiceImagePath(
				LR"(  "C:\Program Files\Fluent PresentMon\PresentMonService.exe" --log-level info  )");
			Assert::IsTrue(resolved.has_value());
			Assert::AreEqual(
				std::wstring(LR"(C:\Program Files\Fluent PresentMon\PresentMonAPI2.dll)"),
				resolved->wstring());
		}

		TEST_METHOD(ResolvesUnquotedServiceImagePathWithSpacesAndArguments)
		{
			const auto resolved = pmon::loader::ResolveMiddlewarePathFromServiceImagePath(
				LR"(C:\Program Files\Fluent PresentMon\PresentMonService.exe --log-level debug)");
			Assert::IsTrue(resolved.has_value());
			Assert::AreEqual(
				std::wstring(LR"(C:\Program Files\Fluent PresentMon\PresentMonAPI2.dll)"),
				resolved->wstring());
		}

		TEST_METHOD(ResolvesUnquotedSimpleServiceImagePath)
		{
			const auto resolved = pmon::loader::ResolveMiddlewarePathFromServiceImagePath(
				LR"(D:\PresentMon\PresentMonService.exe)");
			Assert::IsTrue(resolved.has_value());
			Assert::AreEqual(
				std::wstring(LR"(D:\PresentMon\PresentMonAPI2.dll)"),
				resolved->wstring());
		}

		TEST_METHOD(ExpandsEnvironmentVariablesInServiceImagePath)
		{
			const auto resolved = pmon::loader::ResolveMiddlewarePathFromServiceImagePath(
				LR"("%SystemRoot%\PresentMon\PresentMonService.exe")");
			Assert::IsTrue(resolved.has_value());
			Assert::IsTrue(resolved->wstring().find(L'%') == std::wstring::npos);
			Assert::AreEqual(std::wstring(L"PresentMonAPI2.dll"), resolved->filename().wstring());
			Assert::AreEqual(std::wstring(L"PresentMon"), resolved->parent_path().filename().wstring());
		}

		TEST_METHOD(RejectsEmptyOrMalformedServiceImagePaths)
		{
			Assert::IsFalse(pmon::loader::ResolveMiddlewarePathFromServiceImagePath(L"").has_value());
			Assert::IsFalse(pmon::loader::ResolveMiddlewarePathFromServiceImagePath(L"   ").has_value());
			Assert::IsFalse(pmon::loader::ResolveMiddlewarePathFromServiceImagePath(L"\"C:\\MissingClose\\PresentMonService.exe").has_value());
			Assert::IsFalse(pmon::loader::ResolveMiddlewarePathFromServiceImagePath(L"PresentMonService.exe").has_value());
		}

		TEST_METHOD(ReadOnlyRegistryDoesNotCreateMissingKey)
		{
			// Ensure clean precondition before testing read-only behavior
			RegDeleteKeyW(HKEY_CURRENT_USER, MissingReadOnlyReg::keyPath_);

			MissingReadOnlyReg::SetReadonly(true);
			const auto& reg = MissingReadOnlyReg::Get();
			Assert::IsFalse(reg.IsValid());
			Assert::IsFalse(reg.sample.Exists());
			Assert::IsFalse(reg.sample.AsOptional().has_value());

			HKEY hKey = nullptr;
			const auto openResult = RegOpenKeyExW(
				HKEY_CURRENT_USER, MissingReadOnlyReg::keyPath_, 0, KEY_READ, &hKey);
			if (hKey) {
				RegCloseKey(hKey);
			}
			Assert::AreEqual((LONG)ERROR_FILE_NOT_FOUND, openResult);
		}
	};
}
