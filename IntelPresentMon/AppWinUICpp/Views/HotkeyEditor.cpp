// Copyright (C) 2026 Intel Corporation
// SPDX-License-Identifier: MIT

#include "../pch.h"
#include "HotkeyEditor.h"

#include "../Core/Localization.h"
#include "../Core/UiDiagnostics.h"
#include "FormControls.h"

#include <algorithm>
#include <exception>
#include <memory>
#include <utility>
#include <vector>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Windows::Foundation;

namespace
{
    hstring H(const std::string& text)
    {
        return pmon::ui::localization::Text(text);
    }

    struct KeyOption
    {
        int Code;
        std::string Text;
    };

    struct ModifierOption
    {
        int Code;
        std::string Text;
    };

    std::vector<KeyOption> BuildKeys()
    {
        std::vector<KeyOption> keys{
            { 0, "Backspace" }, { 1, "Tab" }, { 2, "Enter" }, { 6, "Pause" }, { 7, "Caps Lock" },
            { 8, "Escape" }, { 9, "Space" }, { 10, "Page Up" }, { 11, "Page Down" }, { 12, "End" },
            { 13, "Home" }, { 14, "Left" }, { 15, "Up" }, { 16, "Right" }, { 17, "Down" },
            { 18, "Print" }, { 19, "Print Screen" }, { 20, "Insert" }, { 21, "Delete" },
        };
        for (int index = 0; index < 10; ++index)
        {
            keys.push_back({ 22 + index, std::to_string(index) });
        }
        for (int index = 0; index < 26; ++index)
        {
            keys.push_back({ 32 + index, std::string(1, (char)('A' + index)) });
        }
        for (int index = 0; index < 10; ++index)
        {
            keys.push_back({ 60 + index, "Num " + std::to_string(index) });
        }
        keys.insert(keys.end(), {
            { 70, "Num Multiply" }, { 71, "Num Add" }, { 72, "Num Subtract" }, { 73, "Num Decimal" },
            { 74, "Num Divide" },
        });
        for (int index = 0; index < 24; ++index)
        {
            keys.push_back({ 75 + index, "F" + std::to_string(index + 1) });
        }
        keys.insert(keys.end(), { { 99, "Num Lock" }, { 100, "Scroll Lock" } });
        return keys;
    }

    const std::vector<KeyOption>& Keys()
    {
        static const auto keys = BuildKeys();
        return keys;
    }

    const std::vector<ModifierOption>& Modifiers()
    {
        static const std::vector<ModifierOption> modifiers{
            { 2, "Ctrl" }, { 1, "Alt" }, { 4, "Shift" }, { 8, "Win" },
        };
        return modifiers;
    }

    const KeyOption* FindKey(int code)
    {
        const auto& keys = Keys();
        const auto found = std::find_if(keys.begin(), keys.end(), [code](const KeyOption& key) { return key.Code == code; });
        return found == keys.end() ? nullptr : &*found;
    }

    bool HasModifier(const pmon::ui::core::HotkeyCombination& combination, int code)
    {
        return std::find(combination.Modifiers.begin(), combination.Modifiers.end(), code) != combination.Modifiers.end();
    }
}

namespace pmon::ui::views::HotkeyEditor
{
    std::string Format(const std::optional<core::HotkeyBinding>& binding)
    {
        if (!binding || !binding->Combination) return to_string(pmon::ui::localization::Text("Not assigned"));
        const auto& combination = *binding->Combination;
        std::string text;
        for (const auto& modifier : Modifiers())
        {
            if (!HasModifier(combination, modifier.Code)) continue;
            if (!text.empty()) text += " + ";
            text += to_string(pmon::ui::localization::Text(modifier.Text));
        }
        if (!text.empty()) text += " + ";
        if (const auto* key = FindKey(combination.Key)) text += to_string(pmon::ui::localization::Text(key->Text));
        else text += to_string(pmon::ui::localization::Text("Key")) + " " + std::to_string(combination.Key);
        return text;
    }

    IAsyncAction EditAsync(const XamlRoot& root, const core::HotkeyBinding& current, EditedCallback edited)
    {
        if (!root) throw hresult_invalid_argument(L"root");
        auto keySelector = ComboBox{};
        keySelector.Header(box_value(H("Key")));
        keySelector.PlaceholderText(H("Choose a key"));
        keySelector.HorizontalAlignment(HorizontalAlignment::Stretch);
        keySelector.IsTextSearchEnabled(true);
        int selectedIndex = -1;
        const auto& keys = Keys();
        for (int index = 0; index < (int)keys.size(); ++index)
        {
            keySelector.Items().Append(box_value(H(keys[(size_t)index].Text)));
            if (current.Combination && current.Combination->Key == keys[(size_t)index].Code) selectedIndex = index;
        }
        keySelector.SelectedIndex(selectedIndex);
        FormControls::Identify(keySelector, "HotkeyEditorKey", "Hotkey key");

        auto modifierPanel = StackPanel{};
        modifierPanel.Orientation(Orientation::Horizontal);
        modifierPanel.Spacing(12.0);
        std::vector<CheckBox> modifierBoxes;
        modifierBoxes.reserve(Modifiers().size());
        for (const auto& modifier : Modifiers())
        {
            auto checkBox = CheckBox{};
            checkBox.Content(box_value(H(modifier.Text)));
            checkBox.IsChecked(current.Combination && HasModifier(*current.Combination, modifier.Code));
            checkBox.MinWidth(60.0);
            FormControls::Identify(checkBox, std::string("HotkeyEditor") + modifier.Text, std::string(modifier.Text) + " modifier");
            modifierPanel.Children().Append(checkBox);
            modifierBoxes.push_back(checkBox);
        }

        auto preview = TextBlock{};
        preview.Text(to_hstring(Format(current)));
        preview.FontSize(20.0);
        preview.TextWrapping(TextWrapping::Wrap);
        FormControls::Identify(preview, "HotkeyEditorPreview", "Shortcut preview");

        auto errorBar = InfoBar{};
        errorBar.Severity(InfoBarSeverity::Error);
        errorBar.IsClosable(false);
        errorBar.IsOpen(false);
        errorBar.Title(H("Unable to save shortcut"));
        FormControls::Identify(errorBar, "HotkeyEditorError", "Shortcut error");

        auto content = StackPanel{};
        content.Spacing(16.0);
        auto instruction = TextBlock{};
        instruction.Text(H("Choose a key and optional modifiers for this shortcut."));
        instruction.TextWrapping(TextWrapping::Wrap);
        content.Children().Append(instruction);
        content.Children().Append(keySelector);
        auto modifierLabel = TextBlock{};
        modifierLabel.Text(H("Modifiers"));
        content.Children().Append(modifierLabel);
        content.Children().Append(modifierPanel);
        auto shortcutLabel = TextBlock{};
        shortcutLabel.Text(H("Shortcut"));
        content.Children().Append(shortcutLabel);
        content.Children().Append(preview);
        content.Children().Append(errorBar);

        auto dialog = ContentDialog{};
        dialog.XamlRoot(root);
        if (auto element = root.Content().try_as<FrameworkElement>()) dialog.RequestedTheme(element.ActualTheme());
        dialog.Title(box_value(H("Edit hotkey")));
        dialog.Content(content);
        dialog.PrimaryButtonText(H("Save"));
        dialog.SecondaryButtonText(H("Clear"));
        dialog.CloseButtonText(H("Cancel"));
        dialog.DefaultButton(ContentDialogButton::Primary);
        dialog.IsPrimaryButtonEnabled(selectedIndex >= 0);
        FormControls::Identify(dialog, "HotkeyEditorDialog", "Edit hotkey");

        auto keySelectorWeak = make_weak(keySelector);
        std::vector<weak_ref<CheckBox>> modifierBoxesWeak;
        modifierBoxesWeak.reserve(modifierBoxes.size());
        for (const auto& checkBox : modifierBoxes) modifierBoxesWeak.push_back(make_weak(checkBox));
        auto readSelection = [keySelectorWeak, modifierBoxesWeak, current]() -> std::optional<core::HotkeyBinding>
        {
            auto keySelector = keySelectorWeak.get();
            if (!keySelector) return std::nullopt;
            auto const index = keySelector.SelectedIndex();
            if (index < 0 || index >= (int)Keys().size()) return std::nullopt;
            core::HotkeyBinding result;
            result.Action = current.Action;
            core::HotkeyCombination combination;
            combination.Key = Keys()[(size_t)index].Code;
            for (int modifierIndex = 0; modifierIndex < (int)modifierBoxesWeak.size(); ++modifierIndex)
            {
                auto checkBox = modifierBoxesWeak[(size_t)modifierIndex].get();
                if (!checkBox) continue;
                auto const isChecked = checkBox.IsChecked();
                if (isChecked && isChecked.Value())
                {
                    combination.Modifiers.push_back(Modifiers()[(size_t)modifierIndex].Code);
                }
            }
            result.Combination = std::move(combination);
            return result;
        };
        auto dialogWeak = make_weak(dialog);
        auto previewWeak = make_weak(preview);
        auto errorBarWeak = make_weak(errorBar);
        auto busy = std::make_shared<bool>(false);
        auto updatePreview = [readSelection, dialogWeak, previewWeak, errorBarWeak, busy]
        {
            auto const selection = readSelection();
            if (auto dialog = dialogWeak.get(); dialog && !*busy) dialog.IsPrimaryButtonEnabled(selection.has_value());
            if (auto preview = previewWeak.get()) preview.Text(to_hstring(Format(selection)));
            if (auto errorBar = errorBarWeak.get()) errorBar.IsOpen(false);
        };
        keySelector.SelectionChanged([updatePreview](const IInspectable&, const SelectionChangedEventArgs&)
        {
            updatePreview();
        });
        for (const auto& checkBox : modifierBoxes)
        {
            checkBox.Checked([updatePreview](const IInspectable&, const RoutedEventArgs&) { updatePreview(); });
            checkBox.Unchecked([updatePreview](const IInspectable&, const RoutedEventArgs&) { updatePreview(); });
        }

        auto sharedEdited = std::make_shared<EditedCallback>(std::move(edited));
        auto submit = [dialogWeak, errorBarWeak, readSelection, sharedEdited, busy](
            ContentDialogButtonClickEventArgs args, std::optional<core::HotkeyBinding> candidate) -> fire_and_forget
        {
            if (*busy)
            {
                args.Cancel(true);
                co_return;
            }
            auto const deferral = args.GetDeferral();
            *busy = true;
            if (auto dialog = dialogWeak.get())
            {
                dialog.IsPrimaryButtonEnabled(false);
                dialog.IsSecondaryButtonEnabled(false);
            }
            if (auto errorBar = errorBarWeak.get()) errorBar.IsOpen(false);
            try
            {
                co_await (*sharedEdited)(std::move(candidate));
            }
            catch (const hresult_error& error)
            {
                pmon::ui::diagnostics::Exception("HotkeyEditor", error.code(), to_string(error.message()));
                args.Cancel(true);
                if (auto errorBar = errorBarWeak.get())
                {
                    errorBar.Message(error.message());
                    errorBar.IsOpen(true);
                }
            }
            catch (const std::exception& error)
            {
                pmon::ui::diagnostics::Exception("HotkeyEditor", E_FAIL, error.what());
                args.Cancel(true);
                if (auto errorBar = errorBarWeak.get())
                {
                    errorBar.Message(H(error.what()));
                    errorBar.IsOpen(true);
                }
            }
            *busy = false;
            if (auto dialog = dialogWeak.get())
            {
                dialog.IsPrimaryButtonEnabled(readSelection().has_value());
                dialog.IsSecondaryButtonEnabled(true);
            }
            deferral.Complete();
        };
        dialog.PrimaryButtonClick([submit, readSelection](const ContentDialog&, const ContentDialogButtonClickEventArgs& args)
        {
            submit(args, readSelection());
        });
        dialog.SecondaryButtonClick([submit, current](const ContentDialog&, const ContentDialogButtonClickEventArgs& args)
        {
            core::HotkeyBinding cleared;
            cleared.Action = current.Action;
            submit(args, std::move(cleared));
        });

        co_await dialog.ShowAsync();
    }
}
