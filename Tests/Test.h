#pragma once
#include <functional>
#include <source_location>
#include <string>
#include <glm/vec2.hpp>

#include "Tyche/Rendering/Color.h"

/**
 * A small test framework, so that the tests need nothing but the engine.
 *
 * TEST("A glide arrives on time") { CHECK(IsNear(position, { 10.f, 0.f })); }
 */
namespace test
{
	struct Registration
	{
		Registration(const char* name, void (*pFunction)());
	};

	// A failed check is reported, and then the test goes on
	void Check(bool isTrue, const char* expression, const std::source_location& location = std::source_location::current());

	// Checks that this throws an error, with this text somewhere in its message
	void CheckThrows(const std::function<void()>& function, const std::string& text, const std::source_location& location = std::source_location::current());

	bool IsNear(float left, float right, float tolerance = 0.01f);
	bool IsNear(const glm::vec2& left, const glm::vec2& right, float tolerance = 0.01f);

	// These files are in the data folder of the tests, which is thrown away afterwards
	void WriteText(const std::string& file, const std::string& text);
	void WriteImage(const std::string& file, const glm::ivec2& size, const std::function<tyche::Color(int x, int y)>& getColor);

	// What the renderer has drawn so far
	tyche::Color GetPixel(int x, int y);
	bool IsColor(const tyche::Color& left, const tyche::Color& right);
}

#define TEST_JOIN_DIRECTLY(left, right) left##right
#define TEST_JOIN(left, right) TEST_JOIN_DIRECTLY(left, right)
#define TEST(name) \
	static void TEST_JOIN(Test, __LINE__)(); \
	static const test::Registration TEST_JOIN(g_Registration, __LINE__){ name, &TEST_JOIN(Test, __LINE__) }; \
	static void TEST_JOIN(Test, __LINE__)()

#define CHECK(expression) test::Check(static_cast<bool>(expression), #expression)
#define CHECK_THROWS(expression, text) test::CheckThrows([&] { expression; }, text)
