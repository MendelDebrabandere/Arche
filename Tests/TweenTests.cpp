#include "Tyche/Core/Tween.h"
#include "Test.h"

using namespace tyche;
using namespace test;

TEST("Every ease starts at its start, and gets to its end")
{
	for (const Ease ease : { Ease::Linear, Ease::In, Ease::Out, Ease::InOut, Ease::Pop, Ease::Bounce })
	{
		CHECK(IsNear(GetEased(ease, 0.f), 0.f, 0.001f));
		CHECK(IsNear(GetEased(ease, 1.f), 1.f, 0.001f));
	}
	CHECK(IsNear(GetEased(Ease::Hop, 0.5f), 1.f, 0.001f));
	CHECK(IsNear(GetEased(Ease::Hop, 1.f), 0.f, 0.001f));
}

TEST("Each ease moves in its own way")
{
	CHECK(GetEased(Ease::In, 0.3f) < 0.3f);
	CHECK(GetEased(Ease::Out, 0.3f) > 0.3f);
	CHECK(GetEased(Ease::Pop, 0.7f) > 1.f);

	// It touches the ground a few times, and never goes through it
	CHECK(IsNear(GetEased(Ease::Bounce, 1.f / 2.75f), 1.f, 0.001f));
	CHECK(GetEased(Ease::Bounce, 1.5f / 2.75f) < 0.8f);
	for (float progress{}; progress <= 1.f; progress += 0.01f)
		CHECK(GetEased(Ease::Bounce, progress) < 1.001f);
}

TEST("A tween moves to its end, and can change its mind on the way")
{
	Tween tween{ 5.f };
	CHECK(tween.IsDone());
	CHECK(tween.Get() == 5.f);

	tween.GoTo(15.f, 1.f, Ease::Linear);
	tween.Update(0.5f);
	CHECK(IsNear(tween.Get(), 10.f, 0.001f));
	CHECK(IsNear(tween.Get(0.25f), 7.5f, 0.001f)); // Something that started later

	tween.GoTo(0.f, 1.f);
	CHECK(IsNear(tween.Get(), 10.f, 0.001f));
	tween.Update(2.f);
	CHECK(tween.IsDone());
	CHECK(tween.Get() == 0.f);
}

TEST("Without motion, a tween is at its end right away")
{
	Tween::SetHasMotion(false);
	Tween tween{};
	tween.GoTo(10.f, 1.f);
	Tween hop{};
	hop.Start(0.f, 10.f, 1.f, Ease::Hop);
	CHECK(tween.IsDone());
	CHECK(tween.Get(0.5f) == 10.f);
	CHECK(hop.Get() == 0.f);
	Tween::SetHasMotion(true);
}
