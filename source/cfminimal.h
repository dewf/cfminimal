#pragma once

#include <cstddef>

// Minimal Core Foundation types & helpers
using CFTypeRef = const void *;

using CFIndex = std::ptrdiff_t;
inline constexpr CFIndex kCFNotFound = -1;

struct CFRange {
	CFIndex location;
	CFIndex length;
};
inline constexpr CFRange CFRangeZero{ 0, 0 };

constexpr CFRange CFRangeMake(CFIndex location, CFIndex length) {
	return { location, length };
}

constexpr CFIndex CFRangeEnd(CFRange range) {
	return range.location + range.length;
}

enum {
	kCFCompareCaseInsensitive = 1,
	kCFCompareBackwards = 4,              /* Starting from the end of the string */
	kCFCompareAnchored = 8,               /* Only at the specified starting point */
	kCFCompareNonliteral = 16,            /* If specified, loose equivalence is performed (o-umlaut == o, umlaut) */
	kCFCompareLocalized = 32,             /* User's default locale is used for the comparisons */
	kCFCompareNumerically = 64,           /* Numeric comparison is used; that is, Foo2.txt < Foo7.txt < Foo25.txt */
	kCFCompareDiacriticInsensitive = 128, /* If specified, ignores diacritics (o-umlaut == o) */
	kCFCompareWidthInsensitive = 256,     /* If specified, ignores width differences ('a' == UFF41) */
	kCFCompareForcedOrdering = 512        /* If specified, comparisons are forced to return either kCFCompareLessThan or kCFCompareGreaterThan if the strings are equivalent but not strictly equal, for stability when sorting (e.g. "aaa" > "AAA" with kCFCompareCaseInsensitive specified) */
};
using CFStringCompareFlags = unsigned int;

enum CFNumberType {
	/* Fixed-width types */
	kCFNumberSInt8Type = 1,
	kCFNumberSInt16Type = 2,
	kCFNumberSInt32Type = 3,
	kCFNumberSInt64Type = 4,
	kCFNumberFloat32Type = 5,
	kCFNumberFloat64Type = 6, /* 64-bit IEEE 754 */
	/* Basic C types */
	kCFNumberCharType = 7,
	kCFNumberShortType = 8,
	kCFNumberIntType = 9,
	kCFNumberLongType = 10,
	kCFNumberLongLongType = 11,
	kCFNumberFloatType = 12,
	kCFNumberDoubleType = 13,
	/* Other */
	kCFNumberCFIndexType = 14,
	kCFNumberNSIntegerType = 15,
	kCFNumberCGFloatType = 16,
	kCFNumberMaxType = 16
};

enum CFURLPathStyle {
	kCFURLPOSIXPathStyle = 0,
	// type 1 is deprecated
	kCFURLWindowsPathStyle = 2
};
