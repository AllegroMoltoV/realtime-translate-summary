#pragma once

#include <string_view>

namespace rts {

enum class Language { Japanese, English };

constexpr Language language_from_code(std::string_view code)
{
	return code == "en" ? Language::English : Language::Japanese;
}

constexpr const char *language_code(Language language)
{
	return language == Language::English ? "en" : "ja";
}

struct SummaryLimits {
	int japanese = 30;
	int english = 60;

	int for_language(Language language) const
	{
		return language == Language::English ? english : japanese;
	}

	void set(Language language, int value)
	{
		(language == Language::English ? english : japanese) = value;
	}
};

struct Languages {
	Language speech = Language::Japanese;
	Language summary = Language::Japanese;

	Language translation() const
	{
		return speech == Language::Japanese ? Language::English : Language::Japanese;
	}
};

} // namespace rts
