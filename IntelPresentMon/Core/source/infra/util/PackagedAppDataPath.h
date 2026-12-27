// Copyright (C) 2026 Intel Corporation
// SPDX-License-Identifier: MIT
#pragma once
#include <Core/source/win/WinAPI.h>
#include <appmodel.h>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace p2c::infra::util
{
	inline std::optional<std::wstring> TryGetCurrentPackageFamilyName()
	{
		UINT32 length = 0;
		const auto probe = GetCurrentPackageFamilyName(&length, nullptr);
		if (probe != ERROR_INSUFFICIENT_BUFFER || length <= 1) {
			return std::nullopt;
		}
		std::wstring familyName((size_t)length, L'\0');
		if (GetCurrentPackageFamilyName(&length, familyName.data()) != ERROR_SUCCESS || length <= 1) {
			return std::nullopt;
		}
		familyName.resize((size_t)length - 1);
		return familyName;
	}

	inline std::filesystem::path ResolveAppDataDirectory(
		const std::filesystem::path& localAppData,
		std::wstring_view appSubdir,
		std::optional<std::wstring_view> packageFamilyName = std::nullopt)
	{
		if (packageFamilyName && !packageFamilyName->empty()) {
			return localAppData / L"Packages" / std::filesystem::path{ *packageFamilyName } / L"LocalState";
		}
		return localAppData / std::filesystem::path{ appSubdir };
	}
}
