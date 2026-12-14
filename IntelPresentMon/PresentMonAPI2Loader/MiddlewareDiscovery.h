// Copyright (C) 2026 Intel Corporation
// SPDX-License-Identifier: MIT
#pragma once
#include <IntelPresentMon/CommonUtilities/win/WinAPI.h>
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace pmon::loader
{
	inline std::wstring ExpandEnvironmentVariables(std::wstring_view text)
	{
		if (text.find(L'%') == std::wstring_view::npos) {
			return std::wstring{ text };
		}
		const std::wstring input{ text };
		const DWORD required = ExpandEnvironmentStringsW(input.c_str(), nullptr, 0);
		if (required == 0) {
			return input;
		}
		std::wstring expanded(required, L'\0');
		const DWORD written = ExpandEnvironmentStringsW(input.c_str(), expanded.data(), required);
		if (written == 0 || written > required) {
			return input;
		}
		if (!expanded.empty() && expanded.back() == L'\0') {
			expanded.pop_back();
		}
		return expanded;
	}

	inline std::optional<std::filesystem::path> ResolveMiddlewarePathFromServiceImagePath(std::wstring_view rawImagePath)
	{
		size_t start = 0;
		while (start < rawImagePath.size() && std::iswspace(rawImagePath[start])) {
			++start;
		}
		if (start >= rawImagePath.size()) {
			return std::nullopt;
		}
		const auto trimmed = rawImagePath.substr(start);

		std::wstring_view exeToken;
		if (trimmed.front() == L'"') {
			const size_t closing = trimmed.find(L'"', 1);
			if (closing == std::wstring_view::npos || closing <= 1) {
				return std::nullopt;
			}
			exeToken = trimmed.substr(1, closing - 1);
		}
		else {
			// Match an unquoted executable path ending with .exe (including paths with spaces)
			std::wstring lowered(trimmed.size(), L'\0');
			std::transform(trimmed.begin(), trimmed.end(), lowered.begin(), [](wchar_t ch) {
				return (wchar_t)std::towlower(ch);
			});
			size_t searchPos = 0;
			while (true) {
				const size_t exePos = lowered.find(L".exe", searchPos);
				if (exePos == std::wstring::npos) {
					break;
				}
				const size_t endPos = exePos + 4;
				if (endPos == trimmed.size() || std::iswspace(trimmed[endPos])) {
					exeToken = trimmed.substr(0, endPos);
					break;
				}
				searchPos = endPos;
			}
			if (exeToken.empty()) {
				size_t endPos = 0;
				while (endPos < trimmed.size() && !std::iswspace(trimmed[endPos])) {
					++endPos;
				}
				exeToken = trimmed.substr(0, endPos);
			}
		}

		if (exeToken.empty()) {
			return std::nullopt;
		}
		const std::filesystem::path exePath{ ExpandEnvironmentVariables(exeToken) };
		const auto parent = exePath.parent_path();
		if (parent.empty()) {
			return std::nullopt;
		}
		return parent / L"PresentMonAPI2.dll";
	}

	inline std::optional<std::filesystem::path> DiscoverMiddlewarePathFromServiceRegistry(const wchar_t* serviceRegistryPath)
	{
		if (!serviceRegistryPath || !*serviceRegistryPath) {
			return std::nullopt;
		}
		DWORD sizeBytes = 0;
		const auto queryStatus = RegGetValueW(
			HKEY_LOCAL_MACHINE,
			serviceRegistryPath,
			L"ImagePath",
			RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND,
			nullptr,
			nullptr,
			&sizeBytes);
		if (queryStatus != ERROR_SUCCESS || sizeBytes < sizeof(wchar_t)) {
			return std::nullopt;
		}

		std::wstring rawValue(sizeBytes / sizeof(wchar_t), L'\0');
		DWORD readBytes = sizeBytes;
		const auto readStatus = RegGetValueW(
			HKEY_LOCAL_MACHINE,
			serviceRegistryPath,
			L"ImagePath",
			RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND,
			nullptr,
			rawValue.data(),
			&readBytes);
		if (readStatus != ERROR_SUCCESS) {
			return std::nullopt;
		}
		while (!rawValue.empty() && rawValue.back() == L'\0') {
			rawValue.pop_back();
		}
		return ResolveMiddlewarePathFromServiceImagePath(rawValue);
	}

	inline std::optional<std::filesystem::path> DiscoverAdjacentMiddlewarePath()
	{
		std::wstring modulePath(32768, L'\0');
		const DWORD length = GetModuleFileNameW(nullptr, modulePath.data(), (DWORD)modulePath.size());
		if (length == 0 || length >= modulePath.size()) {
			return std::nullopt;
		}
		modulePath.resize(length);
		const auto candidate = std::filesystem::path{ modulePath }.parent_path() / L"PresentMonAPI2.dll";
		std::error_code ec;
		if (std::filesystem::is_regular_file(candidate, ec) && !ec) {
			return candidate;
		}
		return std::nullopt;
	}
}
