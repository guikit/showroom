#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {

static constexpr keel::StringRef kDefaultSampleJson = R"json({
  "app": {
    "welcome": "Hello, {0}! Active profile: {1}",
    "items": {
      "one": "{0} telemetry channel armed",
      "few": "{0} telemetry channels armed",
      "many": "{0} telemetry channels armed",
      "other": "{0} telemetry channels armed"
    }
  },
  "toolbar|Run": "Execute Pipeline",
  "status|Run": "Running (60 Hz)"
})json";

[[nodiscard]] constexpr keel::StringRef PluralCategoryLabel(guikit::PluralCategory cat) noexcept {
    switch (cat) {
        case guikit::PluralCategory::Zero:  return "Zero";
        case guikit::PluralCategory::One:   return "One";
        case guikit::PluralCategory::Two:   return "Two";
        case guikit::PluralCategory::Few:   return "Few";
        case guikit::PluralCategory::Many:  return "Many";
        case guikit::PluralCategory::Other:
        case guikit::PluralCategory::Count:
        default:                            return "Other";
    }
}

void EnsureRuntimeJsonInitialized(ShowroomContext& ctx) {
    if (ctx.i18nJsonInitialized) {
        return;
    }
    ctx.i18nCustomJson = keel::String::from(kDefaultSampleJson);
    ctx.i18nRuntimeCatalog.Clear();
    ctx.i18nJsonValid = ctx.i18nRuntimeCatalog.LoadJson(ctx.i18nCustomJson.as_ref());
    ctx.i18nJsonInitialized = true;
}

[[nodiscard]] keel::Optional<guikit::NumberFormat> ResolveNumberFormatOverride(
    const ShowroomContext& ctx,
    const guikit::NumberFormat& base
) noexcept {
    if (ctx.i18nDecSepMode == 0u && ctx.i18nGroupSepMode == 0u) {
        return keel::kNullOpt;
    }
    guikit::NumberFormat nf = base;
    if (ctx.i18nDecSepMode == 1u) nf.decimalSeparator = '.';
    else if (ctx.i18nDecSepMode == 2u) nf.decimalSeparator = ',';

    switch (ctx.i18nGroupSepMode) {
        case 1u: nf.groupSeparator = '\0'; break;
        case 2u: nf.groupSeparator = ' ';  break;
        case 3u: nf.groupSeparator = ',';  break;
        case 4u: nf.groupSeparator = '.';  break;
        case 5u: nf.groupSeparator = '\''; break;
        default: break;
    }
    return nf;
}

[[nodiscard]] keel::Optional<guikit::DateTimeFormat> ResolveDateTimeFormatOverride(
    const ShowroomContext& ctx,
    const guikit::DateTimeFormat& base
) noexcept {
    if (ctx.i18nDateOrderMode == 0u &&
        ctx.i18nDateSepMode == 0u &&
        ctx.i18nClockMode == 0u &&
        ctx.i18nWeekStartMode == 0u) {
        return keel::kNullOpt;
    }
    guikit::DateTimeFormat dtf = base;
    if (ctx.i18nDateOrderMode == 1u) dtf.dateOrder = guikit::DateOrder::YMD;
    else if (ctx.i18nDateOrderMode == 2u) dtf.dateOrder = guikit::DateOrder::DMY;
    else if (ctx.i18nDateOrderMode == 3u) dtf.dateOrder = guikit::DateOrder::MDY;

    if (ctx.i18nDateSepMode == 1u) dtf.dateSeparator = '-';
    else if (ctx.i18nDateSepMode == 2u) dtf.dateSeparator = '.';
    else if (ctx.i18nDateSepMode == 3u) dtf.dateSeparator = '/';

    if (ctx.i18nClockMode == 1u) dtf.use24Hour = true;
    else if (ctx.i18nClockMode == 2u) dtf.use24Hour = false;

    if (ctx.i18nWeekStartMode == 1u) dtf.firstDayMonday = true;
    else if (ctx.i18nWeekStartMode == 2u) dtf.firstDayMonday = false;

    return dtf;
}

} // namespace

void RenderLocalizationInspector(guikit::Context& ui, ShowroomContext& ctx) {
    EnsureRuntimeJsonInitialized(ctx);

    static constexpr keel::StaticArray<keel::StringRef, 4> kLocaleNames = {{
        "English (en-US)",
        "Русский (ru-RU)",
        "Deutsch (de-DE)",
        "Français (fr-FR)"
    }};

    keel::usize locIdx = ctx.shellLocaleIdx;
    if (auto el = guikit::Element(ui, {
        .label = ui.TrOr("i18n.insp.active_locale", "Active UI Locale"),
        .description = ui.TrOr("i18n.insp.active_locale_desc", "Switches shell & stage language, plurals, and regional formats")
    })) {
        if (guikit::Select(ui, locIdx, kLocaleNames).changed) {
            ctx.pendingShellLocaleIdx = locIdx;
        }
    }

    if (auto osRow = guikit::Row(ui, {.gap = 6.0f, .align = guikit::Alignment::Center})) {
        if (guikit::Button(ui, {
            .text = ui.TrOr("i18n.insp.detect_os", "Detect OS Locale"),
            .icon = guikit::Icon::Search(),
            .width = guikit::SizeMode::Stretch,
            .variant = guikit::UiVariant::Secondary
        }).clicked) {
            if (const auto tag = guikit::QueryOsLocaleTag(); tag.has_value()) {
                ctx.i18nDetectedOsTag = *tag;
                const guikit::Locale matched = guikit::Locale::FromTag(tag->as_ref());
                if (matched.tag.as_ref() == "ru-RU") ctx.pendingShellLocaleIdx = 1u;
                else if (matched.tag.as_ref() == "de-DE") ctx.pendingShellLocaleIdx = 2u;
                else if (matched.tag.as_ref() == "fr-FR") ctx.pendingShellLocaleIdx = 3u;
                else ctx.pendingShellLocaleIdx = 0u;
            } else {
                ctx.i18nDetectedOsTag = "n/a";
            }
        }
        if (!ctx.i18nDetectedOsTag.empty()) {
            guikit::Tag(ui, ctx.i18nDetectedOsTag.as_ref(), {.variant = guikit::UiVariant::Info});
        }
    }

    guikit::Separator(ui);

    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.plural_count", "Plural Item Count (n)")})) {
        guikit::Slider(ui, ctx.i18nItemCount, 0, 100, {.step = 1.0, .showValue = true});
    }

    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.arg_file", "Argument {0} (File)")})) {
        guikit::InputField(ui, ctx.i18nFileName);
    }

    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.arg_folder", "Argument {1} (Folder)")})) {
        guikit::InputField(ui, ctx.i18nFolderName);
    }

    guikit::Separator(ui);

    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.sample_number", "Sample Number")})) {
        guikit::SpinBox(ui, ctx.i18nSampleAmount, {
            .min = -1000000.0,
            .max = 1000000.0,
            .step = 12.5
        });
    }

    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.fraction_digits", "Fraction Digits")})) {
        guikit::Slider(ui, ctx.i18nDecimals, 0, 4, {.step = 1.0, .showValue = true});
    }

    const keel::StaticArray<keel::StringRef, 3> decSepNames = {{
        ui.TrOr("i18n.opt.auto", "Auto"),
        ui.TrOr("i18n.opt.dot", "Dot '.'"),
        ui.TrOr("i18n.opt.comma", "Comma ','")
    }};
    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.dec_sep", "Decimal Separator")})) {
        guikit::Segmented(ui, ctx.i18nDecSepMode, decSepNames);
    }

    const keel::StaticArray<keel::StringRef, 6> groupSepNames = {{
        ui.TrOr("i18n.opt.grp_auto",  "Locale Default"),
        ui.TrOr("i18n.opt.grp_none",  "None"),
        ui.TrOr("i18n.opt.grp_space", "Space ' ' (12 345)"),
        ui.TrOr("i18n.opt.grp_comma", "Comma ',' (12,345)"),
        ui.TrOr("i18n.opt.grp_dot",   "Dot '.' (12.345)"),
        ui.TrOr("i18n.opt.grp_apos",  "Apostrophe ''' (12'345)")
    }};
    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.group_sep", "Thousands Grouping")})) {
        guikit::Select(ui, ctx.i18nGroupSepMode, groupSepNames);
    }

    guikit::Separator(ui);

    const keel::StaticArray<keel::StringRef, 3> dateModes = {{
        ui.TrOr("i18n.opt.mode_date",     "Date"),
        ui.TrOr("i18n.opt.mode_datetime", "Date & Time"),
        ui.TrOr("i18n.opt.mode_time",     "Time")
    }};
    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.dp_mode", "DatePicker Mode")})) {
        guikit::Select(ui, ctx.i18nDateModeIdx, dateModes);
    }

    const keel::StaticArray<keel::StringRef, 4> dateOrders = {{
        ui.TrOr("i18n.opt.auto", "Auto"), "YMD", "DMY", "MDY"
    }};
    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.date_order", "Date Order")})) {
        guikit::Segmented(ui, ctx.i18nDateOrderMode, dateOrders);
    }

    const keel::StaticArray<keel::StringRef, 4> dateSeps = {{
        ui.TrOr("i18n.opt.auto", "Auto"), "'-'", "'.'", "'/'"
    }};
    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.date_sep", "Date Separator")})) {
        guikit::Segmented(ui, ctx.i18nDateSepMode, dateSeps);
    }

    const keel::StaticArray<keel::StringRef, 3> clockModes = {{
        ui.TrOr("i18n.opt.auto", "Auto"), "24h", "12h"
    }};
    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.clock_fmt", "Clock Format")})) {
        guikit::Segmented(ui, ctx.i18nClockMode, clockModes);
    }

    const keel::StaticArray<keel::StringRef, 3> weekModes = {{
        ui.TrOr("i18n.opt.auto", "Auto"),
        ui.TrOr("i18n.opt.mon", "Mon"),
        ui.TrOr("i18n.opt.sun", "Sun")
    }};
    if (auto el = guikit::Element(ui, {.label = ui.TrOr("i18n.insp.first_weekday", "First Weekday")})) {
        guikit::Segmented(ui, ctx.i18nWeekStartMode, weekModes);
    }

    if (auto el = guikit::Element(ui, {
        .label = ui.TrOr("i18n.insp.show_seconds", "Show Seconds"),
        .layout = guikit::ElementLayout::Trailing,
        .disabled = (ctx.i18nDateModeIdx == 0u)
    })) {
        guikit::Switch(ui, ctx.i18nShowSeconds);
    }
}

void RenderLocalizationStage(guikit::Context& ui, ShowroomContext& ctx) {
    EnsureRuntimeJsonInitialized(ctx);

    const guikit::Locale& baseLoc = ui.GetLocale();
    const auto nfOverride = ResolveNumberFormatOverride(ctx, baseLoc.number);
    const auto dtfOverride = ResolveDateTimeFormatOverride(ctx, baseLoc.dateTime);

    auto fmtZone = ui.Zone({
        .numberFormat = nfOverride,
        .dateTimeFormat = dtfOverride
    });
    keel::unused(fmtZone);

    if (auto root = guikit::Column(ui, {
        .gap = 12.0f,
        .padding = guikit::Padding::All(16.0f),
        .width = guikit::SizeMode::Stretch,
        .height = guikit::SizeMode::Stretch
    })) {
        // Top Locale Quick-Switch Strip + Metadata Badges
        if (auto topBar = guikit::Wrap(ui, {
            .gap = 8.0f,
            .align = guikit::Alignment::Center,
            .width = guikit::SizeMode::Stretch
        })) {
            static constexpr keel::StaticArray<keel::StringRef, 4> kLangSegs = {{
                "EN  English",
                "RU  Русский",
                "DE  Deutsch",
                "FR  Français"
            }};
            keel::usize segIdx = ctx.shellLocaleIdx;
            if (guikit::Segmented(ui, segIdx, kLangSegs, {.equalWidth = false, .width = guikit::SizeMode::Fit}).changed) {
                ctx.pendingShellLocaleIdx = segIdx;
            }

            guikit::Spacer(ui);

            const guikit::Locale& curLoc = ui.GetLocale();
            guikit::Tag(ui, curLoc.tag.as_ref(), {.variant = guikit::UiVariant::Primary});
            const keel::StringRef decBadge = ui.TrOr("i18n.badge.dec", "Dec '{}'", curLoc.number.decimalSeparator);
            guikit::Tag(ui, decBadge, {.variant = guikit::UiVariant::Info});
            guikit::Tag(
                ui,
                curLoc.dateTime.use24Hour ? "24h" : "12h AM/PM",
                {.variant = guikit::UiVariant::Secondary}
            );
            guikit::Tag(
                ui,
                curLoc.dateTime.firstDayMonday
                    ? ui.TrOr("i18n.badge.mon_first", "Mon First")
                    : ui.TrOr("i18n.badge.sun_first", "Sun First"),
                {.variant = guikit::UiVariant::Secondary}
            );
        }

        const keel::StaticArray<guikit::TabItem, 4> stageTabs = {{
            {.text = ui.TrOr("i18n.tab.catalogs", "Catalogs & Plurals")},
            {.text = ui.TrOr("i18n.tab.regional", "Regional Formats & Widgets")},
            {.text = ui.TrOr("i18n.tab.zones",    "Multi-Locale Zones")},
            {.text = ui.TrOr("i18n.tab.json",     "Live JSON Hot-Reload")}
        }};
        guikit::TabBar(ui, ctx.i18nActiveTab, stageTabs);

        if (auto scroll = guikit::ScrollArea(ui, {
            .gap = 12.0f,
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch
        })) {
            if (ctx.i18nActiveTab == 0u) {
                // 1. Positional {0} / {1} Reordering
                if (auto card = guikit::Card(ui, {
                    .gap = 10.0f,
                    .padding = guikit::Padding::All(14.0f),
                    .width = guikit::SizeMode::Stretch
                })) {
                    guikit::Heading(ui, {
                        .label = ui.TrOr("i18n.positional.heading", "Positional Argument Reordering ({0}, {1})"),
                        .description = ui.TrOr("i18n.positional.desc", ""),
                        .level = guikit::HeadingLevel::H5
                    });

                    if (auto inRow = guikit::Row(ui, {.gap = 10.0f, .width = guikit::SizeMode::Stretch})) {
                        if (auto e0 = guikit::Element(ui, {.label = "{0}", .width = guikit::SizeMode::Stretch})) {
                            guikit::InputField(ui, ctx.i18nFileName);
                        }
                        if (auto e1 = guikit::Element(ui, {.label = "{1}", .width = guikit::SizeMode::Stretch})) {
                            guikit::InputField(ui, ctx.i18nFolderName);
                        }
                    }

                    if (auto outBox = guikit::Box(ui, {
                        .padding = guikit::Padding::Symmetric(12.0f, 10.0f),
                        .width = guikit::SizeMode::Stretch,
                        .surface = guikit::SurfaceRole::Sunken
                    })) {
                        guikit::Text(
                            ui,
                            ui.Tr("i18n.copy_summary", ctx.i18nFileName.as_ref(), ctx.i18nFolderName.as_ref()),
                            {.role = guikit::TextRole::TitleMedium, .variant = guikit::UiVariant::Primary}
                        );
                    }
                }

                // 2. CLDR Cardinal Plurals
                if (auto card = guikit::Card(ui, {
                    .gap = 10.0f,
                    .padding = guikit::Padding::All(14.0f),
                    .width = guikit::SizeMode::Stretch
                })) {
                    const guikit::Locale& loc = ui.GetLocale();
                    const guikit::PluralCategory activeCat = loc.pluralRule
                        ? loc.pluralRule(ctx.i18nItemCount)
                        : guikit::PluralRules::English(ctx.i18nItemCount);

                    guikit::Heading(ui, {
                        .label = ui.TrOr("i18n.plural.heading", "CLDR Cardinal Plural Rules (ui.TrPlural)"),
                        .description = ui.TrOr("i18n.plural.desc", ""),
                        .badge = {PluralCategoryLabel(activeCat), guikit::StateColor::Success()},
                        .level = guikit::HeadingLevel::H5
                    });

                    if (auto ctrlRow = guikit::Row(ui, {.gap = 8.0f, .align = guikit::Alignment::Center, .width = guikit::SizeMode::Stretch})) {
                        guikit::Slider(ui, ctx.i18nItemCount, 0, 100, {
                            .step = 1.0,
                            .showValue = true,
                            .width = guikit::SizeMode::Stretch
                        });
                        static constexpr keel::StaticArray<keel::i32, 7> kSampleCounts = {{0, 1, 2, 4, 5, 11, 21}};
                        for (const keel::i32 c : kSampleCounts) {
                            auto scope = ui.IdScope(keel::as<keel::u64>(c + 100));
                            if (guikit::Button(ui, {
                                .text = ui.Format("{}", c),
                                .variant = (ctx.i18nItemCount == c) ? guikit::UiVariant::Primary : guikit::UiVariant::Secondary
                            }).clicked) {
                                ctx.i18nItemCount = c;
                            }
                        }
                    }

                    if (auto outBox = guikit::Box(ui, {
                        .gap = 4.0f,
                        .padding = guikit::Padding::Symmetric(12.0f, 10.0f),
                        .width = guikit::SizeMode::Stretch,
                        .surface = guikit::SurfaceRole::Sunken
                    })) {
                        guikit::Text(
                            ui,
                            ui.TrPlural("i18n.files_selected", ctx.i18nItemCount, ctx.i18nItemCount, ctx.i18nFolderName.as_ref()),
                            {.role = guikit::TextRole::TitleMedium}
                        );
                        guikit::Text(
                            ui,
                            ui.TrPlural("i18n.unread_alerts", ctx.i18nItemCount),
                            {.role = guikit::TextRole::BodyMedium, .variant = guikit::UiVariant::Secondary}
                        );
                    }
                }

                // 3. Context Disambiguation (ui.TrCtx)
                if (auto card = guikit::Card(ui, {
                    .gap = 10.0f,
                    .padding = guikit::Padding::All(14.0f),
                    .width = guikit::SizeMode::Stretch
                })) {
                    guikit::Heading(ui, {
                        .label = ui.TrOr("i18n.ctx.heading", "Context Disambiguation (ui.TrCtx)"),
                        .description = ui.TrOr("i18n.ctx.desc", ""),
                        .level = guikit::HeadingLevel::H5
                    });

                    if (auto row = guikit::Wrap(ui, {.gap = 12.0f, .align = guikit::Alignment::Center, .width = guikit::SizeMode::Stretch})) {
                        guikit::Text(ui, ui.TrOr("i18n.ctx.menu_action", "Menu:"), {.variant = guikit::UiVariant::Secondary});
                        keel::discard(guikit::Button(ui, {
                            .text = ui.TrCtx("menu", "Open"),
                            .icon = guikit::Icon::Folder(),
                            .variant = guikit::UiVariant::Primary
                        }));

                        guikit::Text(ui, ui.TrOr("i18n.ctx.port_state", "Status:"), {.variant = guikit::UiVariant::Secondary});
                        guikit::Tag(ui, ui.TrCtx("status", "Open"), {.variant = guikit::UiVariant::Success});

                        guikit::Text(ui, ui.TrOr("i18n.ctx.ui_verb", "Verb:"), {.variant = guikit::UiVariant::Secondary});
                        keel::discard(guikit::Button(ui, {
                            .text = ui.TrCtx("action", "Pin"),
                            .variant = guikit::UiVariant::Secondary
                        }));

                        guikit::Text(ui, ui.TrOr("i18n.ctx.gpio_noun", "Hardware:"), {.variant = guikit::UiVariant::Secondary});
                        guikit::Tag(ui, ui.TrCtx("hardware", "Pin"), {.variant = guikit::UiVariant::Info});
                    }
                }
            } else if (ctx.i18nActiveTab == 1u) {
                // Regional Numbers, SpinBox, Slider & Readout
                if (auto card = guikit::Card(ui, {
                    .gap = 12.0f,
                    .padding = guikit::Padding::All(14.0f),
                    .width = guikit::SizeMode::Stretch
                })) {
                    guikit::Heading(ui, {
                        .label = ui.TrOr("i18n.reg.numbers_heading", "Regional Number Formatting & SpinBox Input"),
                        .description = ui.TrOr("i18n.reg.numbers_desc", ""),
                        .level = guikit::HeadingLevel::H5
                    });

                    const keel::StaticArray<keel::StringRef, 3> decPills = {{
                        ui.TrOr("i18n.opt.auto", "Auto"),
                        ui.TrOr("i18n.opt.dot", "Dot '.'"),
                        ui.TrOr("i18n.opt.comma", "Comma ','")
                    }};
                    const keel::StaticArray<keel::StringRef, 6> grpPills = {{
                        ui.TrOr("i18n.opt.auto", "Auto"),
                        ui.TrOr("i18n.opt.none", "None"),
                        "' '",
                        "','",
                        "'.'",
                        "'''"
                    }};
                    if (auto fmtRow = guikit::Wrap(ui, {.gap = 12.0f, .align = guikit::Alignment::Center, .width = guikit::SizeMode::Stretch})) {
                        if (auto eDec = guikit::Element(ui, {
                            .label = ui.TrOr("i18n.insp.dec_sep", "Decimal Separator"),
                            .width = guikit::SizeMode::Fit
                        })) {
                            guikit::Segmented(ui, ctx.i18nDecSepMode, decPills, {.equalWidth = false, .width = guikit::SizeMode::Fit});
                        }
                        if (auto eGrp = guikit::Element(ui, {
                            .label = ui.TrOr("i18n.insp.group_sep", "Thousands Grouping"),
                            .width = guikit::SizeMode::Fit
                        })) {
                            guikit::Segmented(ui, ctx.i18nGroupSepMode, grpPills, {.equalWidth = false, .width = guikit::SizeMode::Fit});
                        }
                    }

                    if (auto row = guikit::Wrap(ui, {.gap = 12.0f, .align = guikit::Alignment::Center, .width = guikit::SizeMode::Stretch})) {
                        guikit::SpinBox(ui, ctx.i18nSampleAmount, {
                            .min = -1000000.0,
                            .max = 1000000.0,
                            .step = 12.5,
                            .width = 220.0f
                        });

                        static constexpr keel::StaticArray<guikit::ReadoutUnit, 2> kEnergyUnits = {{
                            {.label = "kWh", .factor = 1.0},
                            {.label = "MWh", .factor = 0.001}
                        }};
                        guikit::Readout(
                            ui,
                            ui.TrOr("i18n.reg.telemetry_title", "ENERGY TELEMETRY"),
                            ctx.i18nSampleAmount,
                            ctx.i18nReadoutUnitIdx,
                            ctx.i18nDecimals,
                            kEnergyUnits,
                            {.showPlusSign = true}
                        );

                        guikit::Tag(
                            ui,
                            ui.Format("{} kWh", ui.FormatNumber(ctx.i18nSampleAmount, ctx.i18nDecimals)),
                            {.size = guikit::UiSize::Lg, .variant = guikit::UiVariant::Primary}
                        );
                    }

                    guikit::Slider(ui, ctx.i18nSampleAmount, -50000.0, 50000.0, {
                        .valueFormat = "{:.2f} kWh",
                        .step = 12.5,
                        .width = guikit::SizeMode::Stretch
                    });
                }

                // Regional DatePicker
                if (auto card = guikit::Card(ui, {
                    .gap = 12.0f,
                    .padding = guikit::Padding::All(14.0f),
                    .width = guikit::SizeMode::Stretch
                })) {
                    guikit::Heading(ui, {
                        .label = ui.TrOr("i18n.reg.dates_heading", "Regional Calendar & Clock (DatePicker)"),
                        .description = ui.TrOr("i18n.reg.dates_desc", ""),
                        .level = guikit::HeadingLevel::H5
                    });

                    const keel::StaticArray<keel::StringRef, 4> orderPills = {{ui.TrOr("i18n.opt.auto", "Auto"), "YMD", "DMY", "MDY"}};
                    const keel::StaticArray<keel::StringRef, 4> sepPills   = {{ui.TrOr("i18n.opt.auto", "Auto"), "'-'", "'.'", "'/'"}};
                    const keel::StaticArray<keel::StringRef, 3> clkPills   = {{ui.TrOr("i18n.opt.auto", "Auto"), "24h", "12h"}};
                    const keel::StaticArray<keel::StringRef, 3> wkPills    = {{
                        ui.TrOr("i18n.opt.auto", "Auto"),
                        ui.TrOr("i18n.opt.mon", "Mon"),
                        ui.TrOr("i18n.opt.sun", "Sun")
                    }};

                    if (auto dtfRow = guikit::Wrap(ui, {.gap = 12.0f, .align = guikit::Alignment::Center, .width = guikit::SizeMode::Stretch})) {
                        if (auto eOrd = guikit::Element(ui, {
                            .label = ui.TrOr("i18n.insp.date_order", "Date Order"),
                            .width = guikit::SizeMode::Fit
                        })) {
                            guikit::Segmented(ui, ctx.i18nDateOrderMode, orderPills, {.equalWidth = false, .width = guikit::SizeMode::Fit});
                        }
                        if (auto eSep = guikit::Element(ui, {
                            .label = ui.TrOr("i18n.insp.date_sep", "Date Separator"),
                            .width = guikit::SizeMode::Fit
                        })) {
                            guikit::Segmented(ui, ctx.i18nDateSepMode, sepPills, {.equalWidth = false, .width = guikit::SizeMode::Fit});
                        }
                        if (auto eClk = guikit::Element(ui, {
                            .label = ui.TrOr("i18n.insp.clock_fmt", "Clock Format"),
                            .width = guikit::SizeMode::Fit
                        })) {
                            guikit::Segmented(ui, ctx.i18nClockMode, clkPills, {.equalWidth = false, .width = guikit::SizeMode::Fit});
                        }
                        if (auto eWk = guikit::Element(ui, {
                            .label = ui.TrOr("i18n.insp.first_weekday", "First Weekday"),
                            .width = guikit::SizeMode::Fit
                        })) {
                            guikit::Segmented(ui, ctx.i18nWeekStartMode, wkPills, {.equalWidth = false, .width = guikit::SizeMode::Fit});
                        }
                    }

                    const auto dpMode = (ctx.i18nDateModeIdx == 0u)
                        ? guikit::DatePickerMode::Date
                        : ((ctx.i18nDateModeIdx == 2u) ? guikit::DatePickerMode::Time : guikit::DatePickerMode::DateTime);

                    if (auto row = guikit::Wrap(ui, {.gap = 12.0f, .align = guikit::Alignment::Center, .width = guikit::SizeMode::Stretch})) {
                        guikit::DatePicker(ui, ctx.i18nSampleDate, {
                            .mode = dpMode,
                            .showSeconds = ctx.i18nShowSeconds,
                            .width = 260.0f
                        });
                        guikit::Tag(
                            ui,
                            ui.FormatDateTime(ctx.i18nSampleDate, ctx.i18nShowSeconds),
                            {.size = guikit::UiSize::Lg, .variant = guikit::UiVariant::Info}
                        );
                    }
                }

                // Built-in UiStrings Widgets
                if (auto card = guikit::Card(ui, {
                    .gap = 10.0f,
                    .padding = guikit::Padding::All(14.0f),
                    .width = guikit::SizeMode::Stretch
                })) {
                    guikit::Heading(ui, {
                        .label = ui.TrOr("i18n.reg.strings_heading", "Built-in Widget UiStrings"),
                        .level = guikit::HeadingLevel::H5
                    });

                    static constexpr keel::StaticArray<keel::StringRef, 4> kSampleItems = {{
                        "Vulkan Compute",
                        "OpenGL ES 3.0",
                        "WebGL 2.0",
                        "ThorVG Vector"
                    }};
                    if (auto row = guikit::Row(ui, {.gap = 12.0f, .align = guikit::Alignment::Center, .width = guikit::SizeMode::Stretch})) {
                        guikit::Select(ui, ctx.i18nSelectIdx, kSampleItems, {
                            .searchable = true,
                            .clearable = true,
                            .width = 220.0f
                        });
                        guikit::TagInput(ui, ctx.i18nTags, {.width = guikit::SizeMode::Stretch});
                    }
                    guikit::Pagination(ui, ctx.i18nPage, 8u, {.showPageInfo = true});
                }
            } else if (ctx.i18nActiveTab == 2u) {
                // Multi-Locale Scoped Zones Matrix
                guikit::Heading(ui, {
                    .label = ui.TrOr("i18n.zone.heading", "Scoped Subtree Locales (ui.Zone({.locale = ...}))"),
                    .description = ui.TrOr("i18n.zone.desc", ""),
                    .level = guikit::HeadingLevel::H5
                });

                static constexpr keel::StaticArray<guikit::BuiltinLocale, 4> kAllLocales = {{
                    guikit::BuiltinLocale::English,
                    guikit::BuiltinLocale::Russian,
                    guikit::BuiltinLocale::German,
                    guikit::BuiltinLocale::French
                }};

                for (keel::usize rowIdx = 0u; rowIdx < 2u; ++rowIdx) {
                    if (auto mRow = guikit::Row(ui, {.gap = 12.0f, .width = guikit::SizeMode::Stretch})) {
                        for (keel::usize colIdx = 0u; colIdx < 2u; ++colIdx) {
                            const keel::usize idx = rowIdx * 2u + colIdx;
                            auto cardIdScope = ui.IdScope(keel::as<keel::u64>(idx + 500u));
                            const guikit::BuiltinLocale bLoc = kAllLocales[idx];
                            const guikit::Locale subLocale = guikit::Locale::FromBuiltin(bLoc, &GetShowroomShellCatalog(bLoc));

                            if (auto subZone = ui.Zone({.locale = subLocale})) {
                                if (auto zCard = guikit::Card(ui, {
                                    .gap = 10.0f,
                                    .padding = guikit::Padding::All(14.0f),
                                    .width = guikit::SizeMode::Stretch
                                })) {
                                    guikit::Heading(ui, {
                                        .label = subLocale.displayName.as_ref(),
                                        .badge = {subLocale.tag.as_ref(), guikit::StateColor::Primary()},
                                        .level = guikit::HeadingLevel::H6,
                                        .separator = guikit::HeadingSeparator::Bottom
                                    });

                                    guikit::Text(
                                        ui,
                                        ui.TrPlural("i18n.files_selected", ctx.i18nItemCount, ctx.i18nItemCount, ctx.i18nFolderName.as_ref()),
                                        {.role = guikit::TextRole::BodyMedium}
                                    );

                                    if (auto subRow = guikit::Row(ui, {.gap = 8.0f, .align = guikit::Alignment::Center, .width = guikit::SizeMode::Stretch})) {
                                        guikit::DatePicker(ui, ctx.i18nSampleDate, {
                                            .mode = guikit::DatePickerMode::Date,
                                            .width = guikit::SizeMode::Stretch
                                        });
                                        guikit::Tag(
                                            ui,
                                            ui.FormatNumber(ctx.i18nSampleAmount, ctx.i18nDecimals),
                                            {.variant = guikit::UiVariant::Info}
                                        );
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                // Live UTF-8 JSON Catalog Hot-Reload
                if (auto card = guikit::Card(ui, {
                    .gap = 10.0f,
                    .padding = guikit::Padding::All(14.0f),
                    .width = guikit::SizeMode::Stretch
                })) {
                    guikit::Heading(ui, {
                        .label = ui.TrOr("i18n.json.heading", "Runtime UTF-8 JSON Catalog Hot-Reload"),
                        .description = ui.TrOr("i18n.json.desc", ""),
                        .badge = {
                            ctx.i18nJsonValid
                                ? ui.TrOr("i18n.json.valid", "JSON Valid")
                                : ui.TrOr("i18n.json.invalid", "JSON Syntax Error"),
                            ctx.i18nJsonValid ? guikit::StateColor::Success() : guikit::StateColor::Danger()
                        },
                        .level = guikit::HeadingLevel::H5
                    });

                    guikit::TextArea(ui, ctx.i18nCustomJson, {
                        .autoHeight = false,
                        .showLineNumbers = true,
                        .monospace = true,
                        .syntax = guikit::SyntaxConfig::Json(),
                        .height = 210.0f
                    });

                    if (auto btnRow = guikit::Row(ui, {.gap = 8.0f, .align = guikit::Alignment::Center})) {
                        if (guikit::Button(ui, {
                            .text = ui.TrOr("i18n.json.apply", "Apply JSON"),
                            .icon = guikit::Icon::Check(),
                            .variant = guikit::UiVariant::Primary
                        }).clicked) {
                            guikit::I18nCatalog nextCat{};
                            if (nextCat.LoadJson(ctx.i18nCustomJson.as_ref())) {
                                ctx.i18nRuntimeCatalog = keel::move(nextCat);
                                ctx.i18nJsonValid = true;
                            } else {
                                ctx.i18nJsonValid = false;
                            }
                        }
                        if (guikit::Button(ui, {
                            .text = ui.TrOr("i18n.json.reset", "Reset Default JSON"),
                            .icon = guikit::Icon::Refresh(),
                            .variant = guikit::UiVariant::Secondary
                        }).clicked) {
                            ctx.i18nCustomJson = keel::String::from(kDefaultSampleJson);
                            ctx.i18nRuntimeCatalog.Clear();
                            ctx.i18nJsonValid = ctx.i18nRuntimeCatalog.LoadJson(ctx.i18nCustomJson.as_ref());
                        }
                    }

                    guikit::Locale runtimeLoc = ui.GetLocale();
                    runtimeLoc.catalog = &ctx.i18nRuntimeCatalog;
                    if (auto jsonZone = ui.Zone({.locale = runtimeLoc})) {
                        if (auto outBox = guikit::Box(ui, {
                            .gap = 8.0f,
                            .padding = guikit::Padding::All(12.0f),
                            .width = guikit::SizeMode::Stretch,
                            .surface = guikit::SurfaceRole::Sunken
                        })) {
                            guikit::Text(
                                ui,
                                ui.Tr("app.welcome", "Operator", runtimeLoc.tag.as_ref()),
                                {.role = guikit::TextRole::TitleMedium}
                            );
                            guikit::Text(
                                ui,
                                ui.TrPlural("app.items", ctx.i18nItemCount, ctx.i18nItemCount),
                                {.role = guikit::TextRole::BodyMedium, .variant = guikit::UiVariant::Primary}
                            );
                            if (auto cRow = guikit::Row(ui, {.gap = 8.0f, .align = guikit::Alignment::Center})) {
                                keel::discard(guikit::Button(ui, {
                                    .text = ui.TrCtx("toolbar", "Run"),
                                    .icon = guikit::Icon::Play(),
                                    .variant = guikit::UiVariant::Primary
                                }));
                                guikit::Tag(ui, ui.TrCtx("status", "Run"), {.variant = guikit::UiVariant::Success});
                            }
                        }
                    }
                }
            }
        }
    }
}

keel::String GenerateLocalizationCode(const ShowroomContext& ctx) {
    static constexpr keel::StaticArray<keel::StringRef, 4> kBuilderFn = {{
        "English",
        "Russian",
        "German",
        "French"
    }};
    const keel::StringRef fnName = kBuilderFn[ctx.shellLocaleIdx < 4u ? ctx.shellLocaleIdx : 0u];

    return keel::format(
R"(#include "guikit/guikit.hpp"

// 1. Load a UTF-8 JSON catalog (or bind a zero-allocation constexpr TranslationEntry[] slice)
guikit::I18nCatalog appCatalog;
appCatalog.LoadJson(jsonBytes);

// 2. Apply root Locale (UiStrings + NumberFormat + DateTimeFormat + CLDR PluralRuleFn + catalog)
win.SetLocale(guikit::Locale::{}(&appCatalog));

// 3. Inside OnRender(guikit::Context& ui):
guikit::Text(ui, ui.Tr("i18n.copy_summary", "{}", "{}"));
guikit::Text(ui, ui.TrPlural("i18n.files_selected", {}, {}, "{}"));

// Context-disambiguated homonyms ("menu|Open" vs "status|Open")
if (guikit::Button(ui, {{.text = ui.TrCtx("menu", "Open")}}).clicked) {{ /* ... */ }}
guikit::Tag(ui, ui.TrCtx("status", "Open"), {{.variant = guikit::UiVariant::Success}});

// Regional DatePicker & SpinBox (accepts both '.' and ',' decimal input)
guikit::SpinBox(ui, amount, {{.step = 12.5}});
guikit::DatePicker(ui, date, {{.mode = guikit::DatePickerMode::DateTime}});
guikit::Text(ui, ui.FormatNumber(amount, {}));

// Scoped subtree locale or orthogonal format overrides (renders side-by-side in the same frame)
if (auto engZone = ui.Zone({{.numberFormat = guikit::NumberFormat{{.decimalSeparator = '.', .groupSeparator = ' '}}}})) {{
    guikit::SpinBox(ui, amount, {{.step = 12.5}});
}}
if (auto subZone = ui.Zone(guikit::Locale::German(&appCatalog))) {{
    guikit::DatePicker(ui, date);
}}
)",
        fnName,
        ctx.i18nFileName.as_ref(),
        ctx.i18nFolderName.as_ref(),
        ctx.i18nItemCount,
        ctx.i18nItemCount,
        ctx.i18nFolderName.as_ref(),
        ctx.i18nDecimals
    );
}

} // namespace guikit::showroom
