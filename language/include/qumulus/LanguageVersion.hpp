#pragma once

#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace qumulus
{

struct LanguageVersion
{
    unsigned major = 1;
    unsigned minor = 0;

    [[nodiscard]] std::string ToString() const;

    friend constexpr bool operator==(
        LanguageVersion left,
        LanguageVersion right) noexcept
    {
        return left.major == right.major && left.minor == right.minor;
    }
};

enum class LanguageFeature
{
    CompilationUnits,
    Imports,
    ClassTypes,
    ValueTypes,
    Enumerations,
    Contracts,
    Exceptions,
    Attributes,
    GlobalFunctions,
    InstanceMembers,
    StaticMembers,
    Generics,
    Arrays,
    OperatorOverloads,
    RuntimeBindings,
    ExternalBindings,
    UnsafeOperations,
    ControlFlow
};

struct LanguageFeatureDescriptor
{
    LanguageFeature feature;
    std::string_view name;
    LanguageVersion introducedIn;
};

inline constexpr LanguageVersion CurrentLanguageVersion{1, 0};

[[nodiscard]] const std::vector<LanguageVersion>& GetSupportedLanguageVersions();
[[nodiscard]] const std::vector<LanguageFeatureDescriptor>& GetLanguageFeatures();
[[nodiscard]] bool IsSupportedLanguageVersion(LanguageVersion version) noexcept;
[[nodiscard]] bool IsLanguageFeatureAvailable(
    LanguageFeature feature,
    LanguageVersion version) noexcept;
[[nodiscard]] bool IsLanguageFeatureAvailable(
    std::string_view featureName,
    LanguageVersion version) noexcept;
[[nodiscard]] bool TryParseLanguageVersion(
    std::string_view text,
    LanguageVersion& version) noexcept;

} // namespace qumulus
