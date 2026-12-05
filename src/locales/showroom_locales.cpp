#include "../showroom_context.hpp"

#include "showroom_shell_de.hpp"
#include "showroom_shell_en.hpp"
#include "showroom_shell_fr.hpp"
#include "showroom_shell_ru.hpp"
#include "theme_studio_de.hpp"
#include "theme_studio_en.hpp"
#include "theme_studio_fr.hpp"
#include "theme_studio_ru.hpp"

namespace guikit::showroom {

static_assert(guikit::ValidateCatalogSchema(locales::kTsEn), "kTsEn contains empty or duplicate keys");
static_assert(guikit::ValidateCatalogParity(locales::kTsEn, locales::kTsRu), "kTsRu key set out of sync with kTsEn");
static_assert(guikit::ValidateCatalogParity(locales::kTsEn, locales::kTsDe), "kTsDe key set out of sync with kTsEn");
static_assert(guikit::ValidateCatalogParity(locales::kTsEn, locales::kTsFr), "kTsFr key set out of sync with kTsEn");

static_assert(guikit::ValidateCatalogSchema(locales::kShowroomEn), "kShowroomEn contains empty or duplicate keys");
static_assert(guikit::ValidateCatalogParity(locales::kShowroomEn, locales::kShowroomRu), "kShowroomRu key set out of sync with kShowroomEn");
static_assert(guikit::ValidateCatalogParity(locales::kShowroomEn, locales::kShowroomDe), "kShowroomDe key set out of sync with kShowroomEn");
static_assert(guikit::ValidateCatalogParity(locales::kShowroomEn, locales::kShowroomFr), "kShowroomFr key set out of sync with kShowroomEn");

static_assert(guikit::ValidatePluralCatalogSchema(locales::kShowroomPluralsEn), "kShowroomPluralsEn contains empty or duplicate keys");
static_assert(guikit::ValidatePluralCatalogParity(locales::kShowroomPluralsEn, locales::kShowroomPluralsRu), "kShowroomPluralsRu key set out of sync with kShowroomPluralsEn");
static_assert(guikit::ValidatePluralCatalogParity(locales::kShowroomPluralsEn, locales::kShowroomPluralsDe), "kShowroomPluralsDe key set out of sync with kShowroomPluralsEn");
static_assert(guikit::ValidatePluralCatalogParity(locales::kShowroomPluralsEn, locales::kShowroomPluralsFr), "kShowroomPluralsFr key set out of sync with kShowroomPluralsEn");

const guikit::I18nCatalog& GetThemeStudioCatalog(guikit::BuiltinLocale locale) noexcept {
    static const guikit::I18nCatalog s_en(locales::kTsEn);
    static const guikit::I18nCatalog s_ru(locales::kTsRu, {}, &s_en);
    static const guikit::I18nCatalog s_de(locales::kTsDe, {}, &s_en);
    static const guikit::I18nCatalog s_fr(locales::kTsFr, {}, &s_en);

    switch (locale) {
        case guikit::BuiltinLocale::Russian: return s_ru;
        case guikit::BuiltinLocale::German:  return s_de;
        case guikit::BuiltinLocale::French:  return s_fr;
        case guikit::BuiltinLocale::English:
        case guikit::BuiltinLocale::Count:
        default:                             return s_en;
    }
}

const guikit::I18nCatalog& GetShowroomShellCatalog(guikit::BuiltinLocale locale) noexcept {
    static const guikit::I18nCatalog s_en(locales::kShowroomEn, locales::kShowroomPluralsEn, &GetThemeStudioCatalog(guikit::BuiltinLocale::English));
    static const guikit::I18nCatalog s_ru(locales::kShowroomRu, locales::kShowroomPluralsRu, &GetThemeStudioCatalog(guikit::BuiltinLocale::Russian));
    static const guikit::I18nCatalog s_de(locales::kShowroomDe, locales::kShowroomPluralsDe, &GetThemeStudioCatalog(guikit::BuiltinLocale::German));
    static const guikit::I18nCatalog s_fr(locales::kShowroomFr, locales::kShowroomPluralsFr, &GetThemeStudioCatalog(guikit::BuiltinLocale::French));

    switch (locale) {
        case guikit::BuiltinLocale::Russian: return s_ru;
        case guikit::BuiltinLocale::German:  return s_de;
        case guikit::BuiltinLocale::French:  return s_fr;
        case guikit::BuiltinLocale::English:
        case guikit::BuiltinLocale::Count:
        default:                             return s_en;
    }
}

} // namespace guikit::showroom
