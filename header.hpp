// header.hpp
//#define ATTR(...) [[clang::annotate(#__VA_ARGS__)]]
#include <cstdint>
#define ATTR(...) __attribute__((annotate(#__VA_ARGS__)))

namespace test {
class MyClass {
public:
  int field;
  virtual void method(void) const = 0;

  static const int static_field;
  static int static_method();
  ATTR("testAttr")
  ATTR(testAttfefr, etsest)
  int do_test(void);

  MyClass(void);
  ~MyClass(void);
};
namespace test {}
namespace {
	struct testest {
		testest();
		int data;
	};

	inline testest::testest()
	{
		data = 3;
	}
	testest testest;
}
struct teststruct {};
union testunion {
	int integer;
	float floating;
	double x2;
};
enum testenum : int;
enum somethingenum : unsigned int;
enum testenum : int {
	red,
	green
};
enum somethingenum : unsigned int {
	left = 0,
	right = 1,
	up = 2,
	down = 3,
	forward = 4,
	backward = 5
};
enum {
	i,
	am,
	the,
	god = 80,
	because,
	I,
	can,
	be,
	used,
	in,
	global = 100,
	scope
};

class A {
public:
	int A;
	int B;
	float C;
	unsigned int D;
protected:
	double E;
	static const int F;
private:
	int G;
	int H;
};
class B {};
class teeststs : public virtual A, private B {};

namespace vea {
	class test {};
}
using vea::test;

template <typename T, typename V, int K>
class WTFuckingFuckTemplateClass {
	T A;
	V B;
};

template <typename T, int K>
class WTFuckingFuckTemplateClass<T, int, K> {
	T A;
	int B;
};

template <typename K>
class FUCK {
	K data;
};

template<>
class FUCK<int> {
	int data = 3;
};

template <template <typename> class Fuck, typename K>
class WTFuckingFuckFuckTemplateClass {
	Fuck<K> tesetsts;
};

template <typename T, typename V, int N, template <typename, typename, int> class KV, typename K, template<template<typename> class, typename> typename KVV>
class WTFuckingFuckFuckFcukCrazyTemplateClass {
public:
	KV<T, V, N> fuckyou;
	KVV<FUCK, K> jfjf;
};

template <typename T>
T add(T a, T b) {
	return a + b;
}

template <>
inline int add(int a, int b) {
	return a + b;
}

template <typename T, typename V, int N, template <typename, typename, int> class KV, typename K, template<template<typename> class, typename> typename KVV>
using FuCk = WTFuckingFuckFuckFcukCrazyTemplateClass<T, V, N, KV, K, KVV>;

template <typename T>
inline constexpr T pi = T(3.141592653589793238462643383279502884197169399375105820974944592307816406286);

template <typename T>
inline constexpr T exp = T(2.718281828459045235360287471352662497757247093699959574966967627724076630353);

template <typename T>
inline constexpr T phi = T(1.618033988749894848204586834365638117720309179805762862135448622705260462818);

template <>
inline constexpr char pi<char>[] = "Fuck you";

[[nodiscard]] int testte(void);

}

inline int varvar;
int teststsettaea(void);

class TestNum {
	operator bool() const;
	operator int() const;
	operator float() const;
	void foo(int poop, float pee);
	test::WTFuckingFuckFuckFcukCrazyTemplateClass<int, int, 3, test::WTFuckingFuckTemplateClass, float, test::WTFuckingFuckFuckTemplateClass> test;
};

typedef TestNum MyN;
using realNum = int;

class FriendTarget;
class FriendClass;
struct FriendStruct;

class FriendMemberOwner {
public:
    void memberFunc(const FriendTarget&);
};

class FriendTarget {
    int secret = 0;

    // 1. 전역 함수
    friend void friendGlobalFunc(const FriendTarget&);

    // 2. 클래스 내부 인라인 정의 함수
    friend int friendInlineFunc(const FriendTarget& t) { return t.secret; }

    // 3. 다른 클래스의 특정 멤버 함수
    friend void FriendMemberOwner::memberFunc(const FriendTarget&);

    // 4. friend 클래스 / 구조체
    friend class FriendClass;
    friend struct FriendStruct;
};

struct BitFieldTest1 {
	unsigned int something : 4;
	unsigned int notthing : 8;
	unsigned int foo : 7;
	unsigned int bar : 1;
	unsigned int is_fucked : 3;
	int anything : 3;
	long everything: 42;
	int smartthings: 1;
	uint64_t unthing: 53;
	uint64_t whatthing: 3;
};
