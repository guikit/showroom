#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {

struct KeymapStudioState {
    keel::usize categoryIdx = 0; // 0 = All
    keel::SmallString<64> searchQuery{};
    bool modifiedOnly = false;
    bool conflictsOnly = false;
    guikit::KeyAction recordingAction = guikit::KeyAction::None;
    keel::u8 recordingSlot = 0; // 0 = Primary, 1 = Secondary
    keel::FixedString<192> lastStatus{"Ready — click any shortcut pill to record a new chord, or test live MenuBar accelerators"};
    guikit::UiVariant statusVariant = guikit::UiVariant::Secondary;
    guikit::Keymap lastSnapshot = guikit::Keymap::Default();
    bool snapshotValid = false;
};

KeymapStudioState s_km;

inline constexpr keel::StaticArray<keel::StringRef, 11> kCategoryLabels = {{
    "All Categories",
    "Shell",
    "Clipboard",
    "History",
    "Navigation",
    "Selection",
    "Editing",
    "Editor",
    "Search",
    "Zoom",
    "Debugger"
}};

[[nodiscard]] constexpr char LowerAsciiLocal(char c) noexcept {
    return (c >= 'A' && c <= 'Z') ? keel::as<char>(c + ('a' - 'A')) : c;
}

[[nodiscard]] bool ContainsIgnoreCase(keel::StringRef haystack, keel::StringRef needle) noexcept {
    if (needle.empty()) return true;
    if (needle.size() > haystack.size()) return false;
    const keel::usize limit = haystack.size() - needle.size();
    for (keel::usize i = 0; i <= limit; ++i) {
        bool match = true;
        for (keel::usize j = 0; j < needle.size(); ++j) {
            if (LowerAsciiLocal(haystack[i + j]) != LowerAsciiLocal(needle[j])) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

void SyncDiffPreview(const guikit::Keymap& km) {
    if (!s_km.snapshotValid || s_km.lastSnapshot != km) {
        s_km.lastSnapshot = km;
        s_km.snapshotValid = true;
    }
}

void CountKeymapStats(
    const guikit::Keymap& km,
    keel::usize& outModified,
    keel::usize& outConflicts
) noexcept {
    const guikit::Keymap def = guikit::Keymap::Default();
    outModified = 0;
    outConflicts = 0;
    for (keel::usize i = 1; i < guikit::Keymap::kActionCount; ++i) {
        const auto act = keel::from_underlying<guikit::KeyAction>(keel::as<keel::u8>(i));
        const guikit::KeyBinding cur = km.GetBinding(act);
        if (cur != def.GetBinding(act)) {
            ++outModified;
        }
        if (cur.primary.IsValid() && km.FindConflict(cur.primary, act) != guikit::KeyAction::None) {
            ++outConflicts;
        } else if (cur.secondary.IsValid() && km.FindConflict(cur.secondary, act) != guikit::KeyAction::None) {
            ++outConflicts;
        }
    }
}

void ProcessKeymapRecorder(guikit::Context& ui) {
    if (s_km.recordingAction == guikit::KeyAction::None) {
        return;
    }
    ui.RequestKeyCapture();
    ui.ProcessPendingKeys([&](guikit::Key key, guikit::KeyModifiers mods) -> bool {
        if (key == guikit::Key::Escape && !mods.Any()) {
            s_km.recordingAction = guikit::KeyAction::None;
            s_km.lastStatus = "Cancelled shortcut recording";
            s_km.statusVariant = guikit::UiVariant::Secondary;
            ui.InvalidateAll();
            return true;
        }
        if (key != guikit::Key::None) {
            const guikit::KeyAction targetAct = s_km.recordingAction;
            guikit::KeyBinding cur = ui.GetKeymap().GetBinding(targetAct);
            const guikit::KeyChord newChord(key, mods);
            if (s_km.recordingSlot == 0) {
                cur.primary = newChord;
            } else {
                cur.secondary = newChord;
            }
            ui.GetKeymap().SetBinding(targetAct, cur);
            s_km.recordingAction = guikit::KeyAction::None;
            const auto formatted = newChord.Format();
            s_km.lastStatus = keel::format_fixed<192>(
                "Bound {} ({}) -> {}",
                guikit::KeyActionLabel(targetAct),
                s_km.recordingSlot == 0 ? "Primary" : "Secondary",
                formatted.as_ref()
            );
            s_km.statusVariant = guikit::UiVariant::Success;
            SyncDiffPreview(ui.GetKeymap());
            ui.InvalidateAll();
            return true;
        }
        return false;
    });
}

} // namespace

void RenderKeymapInspector(guikit::Context& ui, ShowroomContext& /*ctx*/) {
    ProcessKeymapRecorder(ui);
    SyncDiffPreview(ui.GetKeymap());

    if (auto el = guikit::Element(ui, {.label = "Filter Category"})) {
        guikit::Select(ui, s_km.categoryIdx, kCategoryLabels);
    }
    if (auto el = guikit::Element(ui, {.label = "Search Action / Key"})) {
        guikit::InputField(ui, s_km.searchQuery, {
            .placeholder = "e.g. Save, Palette, F5...",
            .prefix = guikit::Icon::Search(),
            .clearable = true
        });
    }
    if (auto el = guikit::Element(ui, {.label = "Modified Only", .layout = guikit::ElementLayout::Leading})) {
        guikit::Switch(ui, s_km.modifiedOnly);
    }
    if (auto el = guikit::Element(ui, {.label = "Conflicts Only", .layout = guikit::ElementLayout::Leading})) {
        guikit::Switch(ui, s_km.conflictsOnly);
    }
}

void RenderKeymapStage(guikit::Context& ui, ShowroomContext& /*ctx*/) {
    ProcessKeymapRecorder(ui);

    const guikit::Keymap& km = ui.GetKeymap();
    const guikit::Keymap defKm = guikit::Keymap::Default();
    SyncDiffPreview(km);

    keel::usize modCount = 0;
    keel::usize conflictCount = 0;
    CountKeymapStats(km, modCount, conflictCount);

    if (auto root = guikit::Column(ui, {
        .width = guikit::SizeMode::Stretch,
        .height = guikit::SizeMode::Stretch,
        .shell = true
    })) {
        // 1. Live MenuBar proving closed-menu accelerators + dynamic badge updates
        if (auto mb = guikit::MenuBar(ui, {.style = guikit::MenuBarStyle::Header, .size = guikit::UiSize::Sm})) {
            if (auto file = mb.Menu("File")) {
                if (file.Item("New Document", {.action = guikit::KeyAction::New, .icon = guikit::Icon::Plus()})) {
                    s_km.lastStatus = "Accelerator / Menu triggered: File -> New Document";
                    s_km.statusVariant = guikit::UiVariant::Primary;
                }
                if (file.Item("Open...", {.action = guikit::KeyAction::Open, .icon = guikit::Icon::Folder()})) {
                    s_km.lastStatus = "Accelerator / Menu triggered: File -> Open...";
                    s_km.statusVariant = guikit::UiVariant::Info;
                }
                if (file.Item("Save", {.action = guikit::KeyAction::Save, .icon = guikit::Icon::Save()})) {
                    s_km.lastStatus = "Accelerator / Menu triggered: File -> Save";
                    s_km.statusVariant = guikit::UiVariant::Success;
                }
                if (file.Item("Save As...", {.action = guikit::KeyAction::SaveAs})) {
                    s_km.lastStatus = "Accelerator / Menu triggered: File -> Save As...";
                    s_km.statusVariant = guikit::UiVariant::Success;
                }
                file.Separator();
                if (file.Item("Export Keymap JSON", {.chord = guikit::KeyChord::Primary(guikit::Key::E), .icon = guikit::Icon::Copy()})) {
                    const keel::String diff = ui.GetKeymap().ToJsonDiff(true);
                    ui.SetClipboardText(diff.as_ref());
                    s_km.lastStatus = "Exported Keymap JSON diff to clipboard";
                    s_km.statusVariant = guikit::UiVariant::Success;
                }
                if (file.Item("Import Keymap JSON from Clipboard", {.icon = guikit::Icon::Folder()})) {
                    const keel::String clip = ui.GetClipboardText();
                    auto parsed = guikit::Keymap::FromJsonWithError(clip.as_ref());
                    if (parsed.is_ok()) {
                        ui.SetKeymap(*parsed);
                        s_km.recordingAction = guikit::KeyAction::None;
                        s_km.lastStatus = "Imported cascading Keymap JSON from clipboard";
                        s_km.statusVariant = guikit::UiVariant::Success;
                        SyncDiffPreview(ui.GetKeymap());
                    } else {
                        const auto& e = parsed.error();
                        s_km.lastStatus = keel::format_fixed<192>(
                            "JSON parse error at {}:{}: {}",
                            e.line,
                            e.column,
                            keel::json::error_message(e.code)
                        );
                        s_km.statusVariant = guikit::UiVariant::Danger;
                    }
                }
            }
            if (auto edit = mb.Menu("Edit")) {
                if (edit.Item("Undo", {.action = guikit::KeyAction::Undo, .icon = guikit::Icon::ArrowLeft()})) {
                    s_km.lastStatus = "Accelerator / Menu triggered: Edit -> Undo";
                    s_km.statusVariant = guikit::UiVariant::Info;
                }
                if (edit.Item("Redo", {.action = guikit::KeyAction::Redo, .icon = guikit::Icon::ArrowRight()})) {
                    s_km.lastStatus = "Accelerator / Menu triggered: Edit -> Redo";
                    s_km.statusVariant = guikit::UiVariant::Info;
                }
                edit.Separator();
                if (edit.Item("Find...", {.action = guikit::KeyAction::Find, .icon = guikit::Icon::Search()})) {
                    s_km.lastStatus = "Accelerator / Menu triggered: Edit -> Find...";
                    s_km.statusVariant = guikit::UiVariant::Primary;
                }
                edit.Separator();
                if (edit.Item("Reset All Shortcuts to Default", {.icon = guikit::Icon::Refresh(), .disabled = (modCount == 0)})) {
                    ui.SetKeymap(guikit::Keymap::Default());
                    s_km.recordingAction = guikit::KeyAction::None;
                    s_km.lastStatus = "Restored standard desktop Keymap::Default()";
                    s_km.statusVariant = guikit::UiVariant::Secondary;
                    SyncDiffPreview(ui.GetKeymap());
                }
            }
            mb.Spacer();
            guikit::Tag(ui, ui.Format("{} modified", modCount), {
                .size = guikit::UiSize::Xs,
                .variant = modCount > 0 ? guikit::UiVariant::Primary : guikit::UiVariant::Secondary
            });
            if (conflictCount > 0) {
                mb.Gap(6.0f);
                guikit::Tag(ui, ui.Format("{} conflicts", conflictCount), {
                    .size = guikit::UiSize::Xs,
                    .variant = guikit::UiVariant::Warning
                });
            }
            mb.Gap(8.0f);
        }

        // 2. Status Banner
        if (auto banner = guikit::Box(ui, {
            .padding = guikit::Padding::Symmetric(14.0f, 8.0f),
            .width = guikit::SizeMode::Stretch,
            .surface = guikit::SurfaceRole::Sunken
        })) {
            if (auto row = guikit::Row(ui, {.gap = 10.0f, .align = guikit::Alignment::Center, .width = guikit::SizeMode::Stretch})) {
                if (s_km.recordingAction != guikit::KeyAction::None) {
                    guikit::Tag(ui, "RECORDING — PRESS ANY KEY CHORD (ESC TO CANCEL)", {
                        .size = guikit::UiSize::Sm,
                        .variant = guikit::UiVariant::Warning
                    });
                    guikit::Text(ui, ui.Format("Target: {}", guikit::KeyActionLabel(s_km.recordingAction)), {
                        .role = guikit::TextRole::LabelMedium
                    });
                } else {
                    guikit::Text(ui, s_km.lastStatus.as_ref(), {
                        .role = guikit::TextRole::BodySmall,
                        .variant = s_km.statusVariant
                    });
                }
            }
        }

        guikit::Separator(ui);

        // 3. Scrollable Semantic Action Binding Table
        if (auto scroll = guikit::ScrollArea(ui, {
            .gap = 6.0f,
            .padding = guikit::Padding::All(14.0f),
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch
        })) {
            const keel::StringRef wantedCat = (s_km.categoryIdx > 0 && s_km.categoryIdx < kCategoryLabels.size())
                ? kCategoryLabels[s_km.categoryIdx]
                : keel::StringRef{};
            const keel::StringRef query = s_km.searchQuery.as_ref();
            keel::usize shownRows = 0;

            for (keel::usize i = 1; i < guikit::Keymap::kActionCount; ++i) {
                const auto act = keel::from_underlying<guikit::KeyAction>(keel::as<keel::u8>(i));
                const keel::StringRef cat = guikit::KeyActionCategory(act);
                if (!wantedCat.empty() && cat != wantedCat) {
                    continue;
                }

                const guikit::KeyBinding cur = ui.GetKeymap().GetBinding(act);
                const guikit::KeyBinding def = defKm.GetBinding(act);
                const bool isMod = (cur != def);
                const guikit::KeyAction conflictPrimary = cur.primary.IsValid()
                    ? ui.GetKeymap().FindConflict(cur.primary, act)
                    : guikit::KeyAction::None;
                const guikit::KeyAction conflictSecondary = cur.secondary.IsValid()
                    ? ui.GetKeymap().FindConflict(cur.secondary, act)
                    : guikit::KeyAction::None;
                const guikit::KeyAction conflictAct = (conflictPrimary != guikit::KeyAction::None)
                    ? conflictPrimary
                    : conflictSecondary;

                if (s_km.modifiedOnly && !isMod) continue;
                if (s_km.conflictsOnly && conflictAct == guikit::KeyAction::None) continue;

                const keel::StringRef label = guikit::KeyActionLabel(act);
                const keel::StringRef idName = guikit::KeyActionName(act);
                const auto primStr = cur.primary.Format();
                const auto secStr = cur.secondary.Format();

                if (!query.empty() &&
                    !ContainsIgnoreCase(label, query) &&
                    !ContainsIgnoreCase(idName, query) &&
                    !ContainsIgnoreCase(cat, query) &&
                    !ContainsIgnoreCase(primStr.as_ref(), query) &&
                    !ContainsIgnoreCase(secStr.as_ref(), query)) {
                    continue;
                }

                ++shownRows;
                auto rowScope = ui.IdScope(i);
                if (auto card = guikit::Card(ui, {
                    .padding = guikit::Padding::Symmetric(12.0f, 8.0f),
                    .width = guikit::SizeMode::Stretch,
                    .surface = isMod ? guikit::SurfaceRole::Raised : guikit::SurfaceRole::Flat
                })) {
                    if (auto r = guikit::Row(ui, {
                        .gap = 10.0f,
                        .align = guikit::Alignment::Center,
                        .width = guikit::SizeMode::Stretch
                    })) {
                        guikit::Tag(ui, cat, {
                            .size = guikit::UiSize::Xs,
                            .variant = guikit::UiVariant::Secondary
                        });

                        if (auto titleCol = guikit::Column(ui, {.gap = 1.0f, .width = guikit::SizeMode::Stretch})) {
                            guikit::Text(ui, label, {.role = guikit::TextRole::LabelMedium});
                            guikit::Text(ui, ui.Format("KeyAction::{}", idName), {
                                .role = guikit::TextRole::CodeSmall,
                                .variant = guikit::UiVariant::Muted
                            });
                        }

                        if (conflictAct != guikit::KeyAction::None) {
                            guikit::Tag(ui, ui.Format("Conflict: {}", guikit::KeyActionName(conflictAct)), {
                                .size = guikit::UiSize::Xs,
                                .variant = guikit::UiVariant::Warning
                            });
                        }

                        const bool recPrim = (s_km.recordingAction == act && s_km.recordingSlot == 0);
                        const keel::StringRef primBtnLabel = recPrim
                            ? keel::StringRef("Press keys...")
                            : (primStr.empty() ? keel::StringRef("Unbound") : primStr.as_ref());
                        if (guikit::Button(ui, {
                            .text = primBtnLabel,
                            .tooltip = "Click to record Primary shortcut chord",
                            .size = guikit::UiSize::Xs,
                            .minWidth = 112.0f,
                            .style = primStr.empty() && !recPrim ? guikit::ButtonStyle::Ghost : guikit::ButtonStyle::Default,
                            .variant = recPrim ? guikit::UiVariant::Warning : (isMod ? guikit::UiVariant::Primary : guikit::UiVariant::Default)
                        }).clicked) {
                            s_km.recordingAction = act;
                            s_km.recordingSlot = 0;
                            ui.ClearFocus();
                            ui.RequestKeyCapture();
                        }

                        const bool recSec = (s_km.recordingAction == act && s_km.recordingSlot == 1);
                        const keel::StringRef secBtnLabel = recSec
                            ? keel::StringRef("Press keys...")
                            : (secStr.empty() ? keel::StringRef("+ Alt Chord") : secStr.as_ref());
                        if (guikit::Button(ui, {
                            .text = secBtnLabel,
                            .tooltip = "Click to record Secondary shortcut chord",
                            .size = guikit::UiSize::Xs,
                            .minWidth = 98.0f,
                            .style = secStr.empty() && !recSec ? guikit::ButtonStyle::Ghost : guikit::ButtonStyle::Default,
                            .variant = recSec ? guikit::UiVariant::Warning : guikit::UiVariant::Secondary
                        }).clicked) {
                            s_km.recordingAction = act;
                            s_km.recordingSlot = 1;
                            ui.ClearFocus();
                            ui.RequestKeyCapture();
                        }

                        if (guikit::Button(ui, {
                            .icon = guikit::Icon::Close(),
                            .square = true,
                            .tooltip = "Unbind all chords for this action",
                            .disabled = (!cur.primary.IsValid() && !cur.secondary.IsValid() && !cur.tertiary.IsValid()),
                            .size = guikit::UiSize::Xs,
                            .style = guikit::ButtonStyle::Ghost
                        }).clicked) {
                            ui.GetKeymap().Unbind(act);
                            if (s_km.recordingAction == act) s_km.recordingAction = guikit::KeyAction::None;
                            s_km.lastStatus = keel::format_fixed<192>("Unbound KeyAction::{}", idName);
                            s_km.statusVariant = guikit::UiVariant::Secondary;
                            SyncDiffPreview(ui.GetKeymap());
                            ui.InvalidateAll();
                        }

                        if (guikit::Button(ui, {
                            .icon = guikit::Icon::Refresh(),
                            .square = true,
                            .tooltip = "Reset this action to Keymap::Default()",
                            .disabled = !isMod,
                            .size = guikit::UiSize::Xs,
                            .style = guikit::ButtonStyle::Ghost,
                            .variant = guikit::UiVariant::Primary
                        }).clicked) {
                            ui.GetKeymap().ResetAction(act);
                            if (s_km.recordingAction == act) s_km.recordingAction = guikit::KeyAction::None;
                            s_km.lastStatus = keel::format_fixed<192>("Reset KeyAction::{} to default", idName);
                            s_km.statusVariant = guikit::UiVariant::Info;
                            SyncDiffPreview(ui.GetKeymap());
                            ui.InvalidateAll();
                        }
                    }
                }
            }

            if (shownRows == 0) {
                guikit::Text(ui, "No semantic actions match the active filter.", {
                    .role = guikit::TextRole::BodyMedium,
                    .variant = guikit::UiVariant::Muted
                });
            }
        }
    }
}

keel::String GenerateKeymapCode(const ShowroomContext& /*ctx*/) {
    const keel::String diff = s_km.snapshotValid
        ? s_km.lastSnapshot.ToJsonDiff(true)
        : keel::String::from("{}");
    return keel::format(
        "// 1. Programmatic semantic binding & closed-menu accelerators:\n"
        "ui.BindAction(guikit::KeyAction::CommandPalette,\n"
        "              guikit::KeyChord::Primary(guikit::Key::K),\n"
        "              guikit::KeyChord::Primary(guikit::Key::P, /*shift=*/true));\n\n"
        "if (auto mb = guikit::MenuBar(ui)) {{\n"
        "    if (auto file = mb.Menu(\"File\")) {{\n"
        "        // Fires both on menu click AND when Ctrl+S / Cmd+S is pressed while closed!\n"
        "        if (file.Item(\"Save\", {{.action = guikit::KeyAction::Save}})) {{\n"
        "            SaveDocument();\n"
        "        }}\n"
        "    }}\n"
        "}}\n\n"
        "// 2. Cascading JSON / JSONC persistence (minimal diff):\n"
        "/*\n"
        "{}\n"
        "*/\n"
        "if (auto km = guikit::Keymap::LoadJsonFile(\"keymap.json\"); km.is_ok()) {{\n"
        "    ui.SetKeymap(*km);\n"
        "}}",
        diff
    );
}

} // namespace guikit::showroom
