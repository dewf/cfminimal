#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "CF/CFTypes.h"

using namespace cf;

namespace {

int g_failures = 0;

void fail(const char *expr, const char *file, int line) {
	std::cerr << "FAIL [" << file << ":" << line << "]: " << expr << "\n";
	++g_failures;
}

#define CHECK(expr) \
	do { \
		if (!(expr)) { \
			fail(#expr, __FILE__, __LINE__); \
		} \
	} while (0)

#define CHECK_THROWS(stmt) \
	do { \
		bool threw = false; \
		try { \
			stmt; \
		} catch (const cf::Exception &) { \
			threw = true; \
		} \
		if (!threw) { \
			fail("expected cf::Exception from: " #stmt, __FILE__, __LINE__); \
		} \
	} while (0)

void testRangesAndMisc() {
	CHECK(kCFNotFound == -1);
	CHECK(CFRangeZero.location == 0 && CFRangeZero.length == 0);

	const CFRange r = CFRangeMake(3, 7);
	CHECK(r.location == 3);
	CHECK(r.length == 7);
	CHECK(CFRangeEnd(r) == 10);

	cf::Exception ex("boom");
	CHECK(std::string(ex.what()) == "boom");
	CHECK(ex.reason() == "boom");
}

void testRefCountWeakRefAndAutoRelease() {
	WeakRef<String> *weak = nullptr;
	{
		auto s = String::createWithCString("ephemeral")->autoRelease();
		weak = s->newWeakRef();
		CHECK(weak->get() == s.get());

		// extra retain / release pair keeps object alive
		s->retain();
		s->release();
		CHECK(weak->get() == s.get());
	}
	// s has been released when autoRelease unique_ptr went out of scope
	CHECK(weak->get() == nullptr);
	weak->release();

	// eternal objects survive release
	auto eternal = makeEternal(String::createWithCString("forever"));
	eternal->release();
	CHECK(eternal->getUtf8String() == "forever");
}

void testBoolean() {
	auto t = Boolean::trueValue();
	auto f = Boolean::falseValue();

	CHECK(t->getTypeID() == kTypeIDBoolean);
	CHECK(std::string(t->getTypeName()) == "CFBoolean");
	CHECK(t->getValue() == true);
	CHECK(f->getValue() == false);
	CHECK(t == Boolean::trueValue());
	CHECK(f == Boolean::falseValue());
	CHECK(t != f);
	CHECK(!t->toString().empty());

	auto tCopy = t->copy();
	CHECK(tCopy == t);
	tCopy->release();

	// Object::operator< is intentionally unimplemented on Boolean
	CHECK_THROWS((void)(*t < *f));
}

void testNumber() {
	auto nInt = Number::numberWithInt(42)->autoRelease();
	auto nInt2 = Number::numberWithInt(100)->autoRelease();
	auto nLong = Number::numberWithLong(123456L)->autoRelease();
	auto nFloat = Number::numberWithFloat(3.5f)->autoRelease();
	auto nDouble = Number::numberWithDouble(6.25)->autoRelease();

	CHECK(nInt->getTypeID() == kTypeIDNumber);
	CHECK(std::string(nInt->getTypeName()) == "CFNumber");

	int iv = 0;
	CHECK(nInt->getValue(kCFNumberIntType, &iv) && iv == 42);
	double dv = 0.0;
	CHECK(!nInt->getValue(kCFNumberDoubleType, &dv));

	long lv = 0;
	CHECK(nLong->getValue(kCFNumberLongType, &lv) && lv == 123456L);

	float fv = 0.0f;
	CHECK(nFloat->getValue(kCFNumberFloatType, &fv) && std::fabs(fv - 3.5f) < 1e-6f);

	CHECK(nDouble->getValue(kCFNumberDoubleType, &dv) && std::fabs(dv - 6.25) < 1e-12);

	// fixed-width create
	float f32 = -1.25f;
	auto nF32 = Number::create(kCFNumberFloat32Type, &f32)->autoRelease();
	float f32Out = 0.0f;
	CHECK(nF32->getValue(kCFNumberFloat32Type, &f32Out) && std::fabs(f32Out - f32) < 1e-6f);

	double f64 = 9.75;
	auto nF64 = Number::create(kCFNumberFloat64Type, &f64)->autoRelease();
	double f64Out = 0.0;
	CHECK(nF64->getValue(kCFNumberFloat64Type, &f64Out) && std::fabs(f64Out - f64) < 1e-12);

	// comparisons
	CHECK(*nInt < *nInt2);
	CHECK(*nInt2 > *nInt);
	auto nIntEq = Number::numberWithInt(42)->autoRelease();
	CHECK(*nInt == *nIntEq);
	CHECK_THROWS((void)(*nInt < *nDouble));

	// copy returns self (immutable)
	auto nCopy = nInt->copy();
	CHECK(nCopy == nInt.get());
	nCopy->release();
}

void testStringAndMutableString() {
	// ASCII + Cyrillic + 3-byte symbol + 4-byte emoji (surrogate pair in UTF-16)
	const char *mixed = "A\xD0\x9B\xE2\x82\xAC\xF0\x9F\x98\x80";
	auto s1 = String::createWithCString(mixed)->autoRelease();
	CHECK(s1->getTypeID() == kTypeIDString);
	CHECK(std::string(s1->getTypeName()) == "CFString");
	CHECK(s1->getLength() == 5);
	CHECK(s1->getUtf16String() == u"A\u041B\u20AC\U0001F600");
	CHECK(s1->getUtf8String() == std::string(mixed));
	CHECK(!s1->toString().empty());

	// char8_t literal overload (C++20/23 u8"...")
	auto s2 = String::createWithCString(u8"AЛ€😀")->autoRelease();
	CHECK(*s1 == *s2);
	CHECK(s1->getUtf8String() == s2->getUtf8String());

	// constant string deduplication across char* and char8_t*
	auto c1 = String::makeConstantString(mixed);
	auto c2 = String::makeConstantString(u8"AЛ€😀");
	CHECK(c1 == c2);

	// empty & nullptr
	auto sEmpty = String::createWithCString("")->autoRelease();
	auto sNull = String::createWithCString(static_cast<const char *>(nullptr))->autoRelease();
	CHECK(sEmpty->getLength() == 0);
	CHECK(sNull->getLength() == 0);

	// substring
	auto sub = String::createWithSubstring(s1.get(), CFRangeMake(1, 2))->autoRelease();
	CHECK(sub->getUtf8String() == "\xD0\x9B\xE2\x82\xAC");

	// find (case-sensitive, case-insensitive, unsupported flag)
	auto hay = String::createWithCString(u8"Hello Л World")->autoRelease();
	auto needle = String::createWithCString("world")->autoRelease();
	CHECK(hay->find(needle.get(), 0).location == kCFNotFound);
	const CFRange found = hay->find(needle.get(), kCFCompareCaseInsensitive);
	CHECK(found.location == 8 && found.length == 5);
	CHECK_THROWS((void)hay->find(needle.get(), kCFCompareBackwards));

	// ordering
	auto a = String::createWithCString("alpha")->autoRelease();
	auto b = String::createWithCString("beta")->autoRelease();
	CHECK(*a < *b);
	CHECK(*b > *a);

	// invalid UTF-8 throws cf::Exception
	CHECK_THROWS((void)String::createWithCString("\x80"));
	CHECK_THROWS((void)String::createWithCString("\xC0\xAF"));
	CHECK_THROWS((void)String::createWithCString("\xED\xA0\x80"));
	CHECK_THROWS((void)String::createWithCString("\xF4\x90\x80\x80"));
	CHECK_THROWS((void)String::createWithCString("\xE2\x82"));

	// immutable copy returns self
	auto s1Copy = s1->copy();
	CHECK(s1Copy == s1.get());
	s1Copy->release();

	// MutableString operations
	auto ms = s1->createMutableCopy()->autoRelease();
	CHECK(ms->getTypeID() == kTypeIDMutableString);
	CHECK(std::string(ms->getTypeName()) == "CFMutableString");
	CHECK(!ms->toString().empty());

	auto repl = String::createWithCString(u8"🚀")->autoRelease();
	ms->replaceAll(String::makeConstantString(u8"😀"), repl.get());
	CHECK(ms->getUtf8String() == "A\xD0\x9B\xE2\x82\xAC\xF0\x9F\x9A\x80");

	auto prefix = String::createWithCString("XY")->autoRelease();
	ms->replaceString(CFRangeMake(0, 1), prefix.get());
	CHECK(ms->getUtf8String() == "XY\xD0\x9B\xE2\x82\xAC\xF0\x9F\x9A\x80");

	// copy() on MutableString yields an independent immutable snapshot
	auto snap = ms->copy()->autoRelease();
	CHECK(snap.get() != ms.get());
	CHECK(snap->getTypeID() == kTypeIDString);
	ms->replaceString(CFRangeMake(0, 2), a.get());
	CHECK(snap->getUtf8String() == "XY\xD0\x9B\xE2\x82\xAC\xF0\x9F\x9A\x80");
}

void testArrayAndMutableArray() {
	auto s1 = String::createWithCString("one")->autoRelease();
	auto s2 = String::createWithCString("two")->autoRelease();
	auto n3 = Number::numberWithInt(3)->autoRelease();

	ObjectRef initial[] = { s1.get(), s2.get() };
	auto arr = Array::create(initial, 2)->autoRelease();
	CHECK(arr->getTypeID() == kTypeIDArray);
	CHECK(std::string(arr->getTypeName()) == "CFArray");
	CHECK(arr->getCount() == 2);
	CHECK(arr->getValueAtIndex(0) == s1.get());
	CHECK(arr->getValueAtIndex(1) == s2.get());
	CHECK(arr->_getVector().size() == 2);
	CHECK(!arr->toString().empty());
	CHECK_THROWS((void)arr->getValueAtIndex(-1));
	CHECK_THROWS((void)arr->getValueAtIndex(2));

	auto arrCopy = arr->copy();
	CHECK(arrCopy == arr.get());
	arrCopy->release();

	auto marr = (new MutableArray())->autoRelease();
	CHECK(marr->getTypeID() == kTypeIDMutableArray);
	CHECK(std::string(marr->getTypeName()) == "CFMutableArray");
	marr->appendValue(s1.get());
	marr->appendValue(n3.get());
	marr->insertValueAtIndex(1, s2.get());
	CHECK(marr->getCount() == 3);
	CHECK(marr->getValueAtIndex(0) == s1.get());
	CHECK(marr->getValueAtIndex(1) == s2.get());
	CHECK(marr->getValueAtIndex(2) == n3.get());
	CHECK_THROWS(marr->insertValueAtIndex(99, s1.get()));

	auto immutableCopy = marr->copy()->autoRelease();
	CHECK(immutableCopy->getTypeID() == kTypeIDArray);
	CHECK(immutableCopy->getCount() == 3);

	marr->removeAllValues();
	CHECK(marr->getCount() == 0);
	CHECK(immutableCopy->getCount() == 3);
}

void testDictionaryAndMutableDictionary() {
	CHECK(Dictionary::EmptyDict != nullptr);
	CHECK(Dictionary::EmptyDict->getCount() == 0);

	auto k1 = String::createWithCString("k1")->autoRelease();
	auto k2 = String::createWithCString("k2")->autoRelease();
	auto kMissing = String::createWithCString("missing")->autoRelease();
	auto v1 = Number::numberWithInt(10)->autoRelease();
	auto v2 = Number::numberWithInt(20)->autoRelease();
	auto v3 = Number::numberWithInt(30)->autoRelease();

	ObjectRef keys[] = { k1.get(), k2.get() };
	ObjectRef vals[] = { v1.get(), v2.get() };
	auto dict = Dictionary::create(keys, vals, 2)->autoRelease();
	CHECK(dict->getTypeID() == kTypeIDDictionary);
	CHECK(std::string(dict->getTypeName()) == "CFDictionary");
	CHECK(dict->getCount() == 2);
	CHECK(dict->getValue(k1.get()) == v1.get());
	CHECK(dict->getValue(kMissing.get()) == nullptr);
	CHECK(!dict->toString().empty());

	ObjectRef outVal = nullptr;
	CHECK(dict->getValueIfPresent(k2.get(), &outVal) && outVal == v2.get());
	CHECK(!dict->getValueIfPresent(kMissing.get(), &outVal) && outVal == nullptr);

	// getKeysAndValues
	ObjectRef outKeys[2] = {};
	ObjectRef outVals[2] = {};
	dict->getKeysAndValues(outKeys, outVals);
	CHECK(outKeys[0] != nullptr && outVals[0] != nullptr);
	CHECK(outKeys[1] != nullptr && outVals[1] != nullptr);

	// applyFunction
	int countFn = 0;
	dict->applyFunction(
		[](const void *, const void *, void *ctx) {
			++(*static_cast<int *>(ctx));
		},
		&countFn
	);
	CHECK(countFn == 2);

	// applyFunctor
	int countFunctor = 0;
	dict->applyFunctor([&](ObjectRef, ObjectRef) { ++countFunctor; });
	CHECK(countFunctor == 2);

	// immutable copy returns self
	auto dictCopy = dict->copy();
	CHECK(dictCopy == dict.get());
	dictCopy->release();

	// MutableDictionary
	auto mdict = MutableDictionary::create()->autoRelease();
	CHECK(mdict->getTypeID() == kTypeIDMutableDictionary);
	CHECK(std::string(mdict->getTypeName()) == "CFMutableDictionary");
	mdict->setValue(k1.get(), v1.get());
	mdict->setValue(k1.get(), v3.get()); // overwrite existing key
	CHECK(mdict->getCount() == 1);
	CHECK(mdict->getValue(k1.get()) == v3.get());

	// mergeFrom
	mdict->mergeFrom(dict.get());
	CHECK(mdict->getCount() == 2);
	CHECK(mdict->getValue(k1.get()) == v1.get());
	CHECK(mdict->getValue(k2.get()) == v2.get());

	// copy yields independent immutable Dictionary
	auto snap = mdict->copy()->autoRelease();
	CHECK(snap->getTypeID() == kTypeIDDictionary);
	mdict->setValue(kMissing.get(), v3.get());
	CHECK(mdict->getCount() == 3);
	CHECK(snap->getCount() == 2);
}

void testAttributedStringAndMutableAttributedString() {
	auto text = String::createWithCString("Hello World")->autoRelease();
	auto fontKey = String::createWithCString("font")->autoRelease();
	auto colorKey = String::createWithCString("color")->autoRelease();
	auto boldVal = String::createWithCString("Bold")->autoRelease();
	auto redVal = String::createWithCString("Red")->autoRelease();

	ObjectRef keys[] = { fontKey.get() };
	ObjectRef vals[] = { boldVal.get() };
	auto attrs = Dictionary::create(keys, vals, 1)->autoRelease();

	auto as = AttributedString::create(text.get(), attrs.get())->autoRelease();
	CHECK(as->getTypeID() == kTypeIDAttributedString);
	CHECK(std::string(as->getTypeName()) == "CFAttributedString");
	CHECK(as->getLength() == 11);
	CHECK(as->getString()->getUtf8String() == "Hello World");
	CHECK(as->getRanges().size() == 1);
	CHECK(!as->toString().empty());

	auto asCopy = as->copy();
	CHECK(asCopy == as.get());
	asCopy->release();

	// MutableAttributedString editing, overlapping ranges, and replaceString
	auto mas = MutableAttributedString::create(as.get())->autoRelease();
	CHECK(mas->getTypeID() == kTypeIDMutableAttributedString);
	CHECK(std::string(mas->getTypeName()) == "CFMutableAttributedString");

	mas->beginEditing();
	mas->setAttribute(CFRangeMake(0, 5), colorKey.get(), redVal.get());
	mas->endEditing();

	auto ranges = mas->getRanges();
	CHECK(ranges.size() == 2);
	if (ranges.size() == 2) {
		CHECK(ranges[0].range.location == 0 && ranges[0].range.length == 5);
		CHECK(ranges[0].attrs->getValue(fontKey.get()) == boldVal.get());
		CHECK(ranges[0].attrs->getValue(colorKey.get()) == redVal.get());
		CHECK(ranges[1].range.location == 5 && ranges[1].range.length == 6);
		CHECK(ranges[1].attrs->getValue(fontKey.get()) == boldVal.get());
		CHECK(ranges[1].attrs->getValue(colorKey.get()) == nullptr);
	}

	auto replacement = String::createWithCString("CFMinimal")->autoRelease();
	mas->replaceString(CFRangeMake(6, 5), replacement.get());
	CHECK(mas->getString()->getUtf8String() == "Hello CFMinimal");
	CHECK(mas->getLength() == 15);

	auto finalImmutable = mas->copy()->autoRelease();
	CHECK(finalImmutable->getTypeID() == kTypeIDAttributedString);
	CHECK(finalImmutable->getString()->getUtf8String() == "Hello CFMinimal");
}

void testURL() {
	auto posixIn = String::createWithCString("/usr/local/bin")->autoRelease();
	auto winIn = String::createWithCString("C:\\Users\\test\\file.txt")->autoRelease();

	auto urlPosix = URL::createWithFileSystemPath(posixIn.get(), kCFURLPOSIXPathStyle, true)->autoRelease();
	auto urlWin = URL::createWithFileSystemPath(winIn.get(), kCFURLWindowsPathStyle, false)->autoRelease();

	CHECK(urlPosix->getTypeID() == kTypeIDURL);
	CHECK(std::string(urlPosix->getTypeName()) == "CFURL");
	CHECK(!urlPosix->toString().empty());

	auto posixOut = urlPosix->copyFileSystemPath(kCFURLPOSIXPathStyle)->autoRelease();
	CHECK(posixOut->getUtf8String() == "/usr/local/bin");

	auto posixAsWin = urlPosix->copyFileSystemPath(kCFURLWindowsPathStyle)->autoRelease();
	CHECK(posixAsWin->getUtf8String() == "\\usr\\local\\bin");

	auto winAsPosix = urlWin->copyFileSystemPath(kCFURLPOSIXPathStyle)->autoRelease();
	CHECK(winAsPosix->getUtf8String() == "C:/Users/test/file.txt");

	auto winRoundTrip = urlWin->copyFileSystemPath(kCFURLWindowsPathStyle)->autoRelease();
	CHECK(winRoundTrip->getUtf8String() == "C:\\Users\\test\\file.txt");

	auto urlCopy = urlPosix->copy();
	CHECK(urlCopy == urlPosix.get());
	urlCopy->release();

	CHECK(*urlPosix < *urlWin); // '/' (47) < 'C' (67)
}

} // namespace

int main() {
	Object::startLeakMonitoring();

	testRangesAndMisc();
	testRefCountWeakRefAndAutoRelease();
	testBoolean();
	testNumber();
	testStringAndMutableString();
	testArrayAndMutableArray();
	testDictionaryAndMutableDictionary();
	testAttributedStringAndMutableAttributedString();
	testURL();

	Object::endLeakMonitoring();

	if (g_failures > 0) {
		std::cerr << g_failures << " check(s) failed.\n";
		return 1;
	}
	std::cout << "All cfminimal API tests passed.\n";
	return 0;
}
