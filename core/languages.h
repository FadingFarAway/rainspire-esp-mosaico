#pragma once
#include <cstdint>

namespace spire {
enum class Language : uint8_t { Chinese, English, Japanese };
inline constexpr const char* languageNames[]={"简体中文","English","日本語"};
inline constexpr int languageCount=sizeof(languageNames)/sizeof(*languageNames);

// Fixed captions use the recording index. Other strings use the Chinese
// source text so game data, inventory and quest logic need no second copy.
const char* caption(int id);
const char* tr(const char* source);
}
