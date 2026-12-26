#include "CFString.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string_view>

#include "CFMutableString.h"

using namespace cf;

namespace {

	std::u16string utf8ToUtf16(std::string_view input) {
		std::u16string out;
		out.reserve(input.size());

		size_t i = 0;
		const size_t n = input.size();
		while (i < n) {
			const uint8_t b0 = static_cast<uint8_t>(input[i]);
			if (b0 < 0x80) {
				out.push_back(static_cast<char16_t>(b0));
				i += 1;
			}
			else if ((b0 & 0xE0) == 0xC0) {
				if (i + 1 >= n) {
					throw Exception("Invalid UTF-8: truncated 2-byte sequence");
				}
				const uint8_t b1 = static_cast<uint8_t>(input[i + 1]);
				if ((b1 & 0xC0) != 0x80) {
					throw Exception("Invalid UTF-8: bad continuation byte");
				}
				const char32_t cp = (static_cast<char32_t>(b0 & 0x1F) << 6) |
					static_cast<char32_t>(b1 & 0x3F);
				if (cp < 0x80) {
					throw Exception("Invalid UTF-8: overlong 2-byte sequence");
				}
				out.push_back(static_cast<char16_t>(cp));
				i += 2;
			}
			else if ((b0 & 0xF0) == 0xE0) {
				if (i + 2 >= n) {
					throw Exception("Invalid UTF-8: truncated 3-byte sequence");
				}
				const uint8_t b1 = static_cast<uint8_t>(input[i + 1]);
				const uint8_t b2 = static_cast<uint8_t>(input[i + 2]);
				if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80) {
					throw Exception("Invalid UTF-8: bad continuation byte");
				}
				const char32_t cp = (static_cast<char32_t>(b0 & 0x0F) << 12) |
					(static_cast<char32_t>(b1 & 0x3F) << 6) |
					static_cast<char32_t>(b2 & 0x3F);
				if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) {
					throw Exception("Invalid UTF-8: overlong or surrogate code point");
				}
				out.push_back(static_cast<char16_t>(cp));
				i += 3;
			}
			else if ((b0 & 0xF8) == 0xF0) {
				if (i + 3 >= n) {
					throw Exception("Invalid UTF-8: truncated 4-byte sequence");
				}
				const uint8_t b1 = static_cast<uint8_t>(input[i + 1]);
				const uint8_t b2 = static_cast<uint8_t>(input[i + 2]);
				const uint8_t b3 = static_cast<uint8_t>(input[i + 3]);
				if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80 || (b3 & 0xC0) != 0x80) {
					throw Exception("Invalid UTF-8: bad continuation byte");
				}
				char32_t cp = (static_cast<char32_t>(b0 & 0x07) << 18) |
					(static_cast<char32_t>(b1 & 0x3F) << 12) |
					(static_cast<char32_t>(b2 & 0x3F) << 6) |
					static_cast<char32_t>(b3 & 0x3F);
				if (cp < 0x10000 || cp > 0x10FFFF) {
					throw Exception("Invalid UTF-8: code point out of range");
				}
				cp -= 0x10000;
				out.push_back(static_cast<char16_t>(0xD800 | (cp >> 10)));
				out.push_back(static_cast<char16_t>(0xDC00 | (cp & 0x3FF)));
				i += 4;
			}
			else {
				throw Exception("Invalid UTF-8: unexpected leading byte");
			}
		}

		return out;
	}

	std::string utf16ToUtf8(std::u16string_view input) {
		std::string out;
		out.reserve(input.size());

		size_t i = 0;
		const size_t n = input.size();
		while (i < n) {
			char32_t cp = input[i++];
			if (cp >= 0xD800 && cp <= 0xDBFF) {
				if (i >= n || input[i] < 0xDC00 || input[i] > 0xDFFF) {
					throw Exception("Invalid UTF-16: unpaired high surrogate");
				}
				const char32_t low = input[i++];
				cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
			}
			else if (cp >= 0xDC00 && cp <= 0xDFFF) {
				throw Exception("Invalid UTF-16: unpaired low surrogate");
			}

			if (cp < 0x80) {
				out.push_back(static_cast<char>(cp));
			}
			else if (cp < 0x800) {
				out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
				out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
			}
			else if (cp < 0x10000) {
				out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
				out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
				out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
			}
			else {
				out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
				out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
				out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
				out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
			}
		}

		return out;
	}

} // anonymous namespace

String::String(const char *cStr) {
	if (cStr) {
		str = utf8ToUtf16(cStr);
	}
}

String::String(const char8_t *cStr)
	: String(reinterpret_cast<const char *>(cStr)) {}

std::string String::getUtf8String() const {
	return utf16ToUtf8(str);
}

StringRef String::makeConstantString(const char *cStr)
{
	static std::map<std::u16string, StringRef> constantStrings; // if this is outside the function there's no guarantee it's initialized before first use
	//
	auto key = cStr ? utf8ToUtf16(cStr) : std::u16string{};

	auto found = constantStrings.find(key);
	if (found != constantStrings.end()) {
		return found->second;
	}
	else {
		// create anew
		auto ret = new String(cStr);
		ret->isEternal = true;
		constantStrings[key] = (StringRef)ret->retain();
		return ret;
	}
}

StringRef String::makeConstantString(const char8_t *cStr)
{
	return makeConstantString(reinterpret_cast<const char *>(cStr));
}

CFRange String::find(StringRef toFind, CFStringCompareFlags compareOptions)
{
	auto supportedFlags = kCFCompareCaseInsensitive;
	if (compareOptions & ~supportedFlags) {
		throw Exception("String::find - unsupported compare option flags");
	}
	// else
	std::u16string::iterator found = str.end();
	if (compareOptions & kCFCompareCaseInsensitive) {
		auto toAsciiUpper = [](char16_t ch) -> char16_t {
			return ch < 0x80 ? static_cast<char16_t>(std::toupper(static_cast<unsigned char>(ch))) : ch;
		};
		found = std::search(
			str.begin(), str.end(),
			toFind->str.begin(), toFind->str.end(),
			[&](char16_t ch1, char16_t ch2) { return toAsciiUpper(ch1) == toAsciiUpper(ch2); }
		);
	}
	else {
		auto index = str.find(toFind->str, 0);
		if (index != std::u16string::npos) {
			return CFRangeMake((CFIndex)index, (CFIndex)toFind->str.length());
		}
	}
	if (found != str.end()) {
		return CFRangeMake((CFIndex)(found - str.begin()), (CFIndex)toFind->str.length());
	}
	// else
	return CFRangeMake(-1, 0);
}

// defined here because of circular dependencies
MutableStringRef String::createMutableCopy() {
	return MutableString::createFromString(this);
}
