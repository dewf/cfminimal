#ifndef __CF_STRING_H__
#define __CF_STRING_H__

#include "CFObject.h"

namespace cf {

	// STRING CLASS ====================================
	class MutableString; typedef MutableString* MutableStringRef; // fwd decl
	class String; typedef String* StringRef;
	class String : public Object {
	protected:
		std::u16string str;
	public:
		TypeID getTypeID() const override { return kTypeIDString; }
		const char *getTypeName() const override { return "CFString"; }

		String() {}

		String(const String &other)
			:str(other.str) {}

		// createWithCString
		String(const char *cStr);
		String(const char8_t *cStr);
		inline static StringRef createWithCString(const char *cStr) {
			return new String(cStr);
		}
		inline static StringRef createWithCString(const char8_t *cStr) {
			return new String(cStr);
		}

		// createWithSubstring
		String(StringRef source, CFRange range) {
			str = source->str.substr(range.location, range.length);
		}
		inline static StringRef createWithSubstring(StringRef source, CFRange range) {
			return new String(source, range);
		}

		CFIndex getLength() const { return (CFIndex)str.length(); }

		CFRange find(StringRef toFind, CFStringCompareFlags compareOptions);

		std::u16string getUtf16String() const {
			return str;
		}

		std::string getUtf8String() const;

		virtual bool operator <(const Object &b) const override {
			const auto &other_str = static_cast<const String &>(b);
			return str.compare(other_str.str) < 0;
		}

		virtual std::string toString() const override {
			auto utf8 = getUtf8String();
			return sprintfToStdString("String@%p: {%s} [%s]", this, utf8.c_str(), Object::toString().c_str());
		}

		virtual StringRef copy() override {
			// this is immutable, so just return itself
			return (StringRef)retain();
		}

		MutableStringRef createMutableCopy(); // defined in cpp because of circular dependencies

		static StringRef makeConstantString(const char *cStr); // defined in the .cpp file because of some static variable stuff we don't expose here (annoying compiler warnings)
		static StringRef makeConstantString(const char8_t *cStr);

		RETAIN_AND_AUTORELEASE(String);
		WEAKREF_MAKE(String);
	};

} // end namespace cf

#endif // __CF_STRING_H__
