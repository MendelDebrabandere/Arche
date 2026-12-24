#pragma once

namespace arche
{
	// How something gets from its start to its end
	enum class Ease
	{
		Linear,
		In, // Slowly at first
		Out, // Slowly at the end
		InOut, // Slowly at both ends
		Pop, // A little too far, and then back
		Bounce, // Falls down, and bounces a few times
		Hop // There and back again, like a jump
	};

	// Goes from 0 to 1 along with the progress. Only a hop ends at 0 again.
	float GetEased(Ease ease, float progress);

	/**
	 * A number that moves to another number in a fixed time, for anything that slides, pops or fades.
	 * Whoever has one updates it every frame, and draws with the number that it has at that moment.
	 */
	class Tween final
	{
	public:
		explicit Tween(float value = 0.f) : m_Start{ value }, m_End{ value } {}

		void Start(float start, float end, float seconds, Ease ease = Ease::Out);
		// From where it is now
		void GoTo(float end, float seconds, Ease ease = Ease::Out) { Start(Get(), end, seconds, ease); }

		void Update(float deltaTime) { m_Time += deltaTime; }

		// With a delay, it is the number of something that started this much later. A list can come in one by one that way.
		float Get(float delay = 0.f) const;
		bool IsDone() const { return !s_HasMotion || m_Time >= m_Duration; }

		// For players who don't want things to move. Then every tween is at its end right away.
		static void SetHasMotion(bool hasMotion) { s_HasMotion = hasMotion; }
		static bool HasMotion() { return s_HasMotion; }

	private:
		inline static bool s_HasMotion{ true };

		float m_Start{};
		float m_End{};
		float m_Time{};
		float m_Duration{};
		Ease m_Ease{};
	};
}
