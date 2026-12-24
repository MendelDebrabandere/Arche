#pragma once
#include <random>
#include <vector>
#include <glm/vec2.hpp>

#include "Arche/Rendering/Color.h"
#include "Arche/Scene/Component.h"

namespace arche
{
	struct ParticleStyle
	{
		float Rate{ 10.f }; // New particles per second. With 0, they only come from a burst.
		float Life{ 1.f }; // In seconds. Each particle lives up to a third shorter or longer.
		glm::vec2 Area{}; // They start anywhere in a box of this size, with the object in its middle

		glm::vec2 Velocity{ 0.f, -20.f };
		glm::vec2 Spread{}; // How much the velocity of each one differs, to both sides
		glm::vec2 Acceleration{}; // Such as gravity or wind

		// They change from the first to the second during their life
		float StartSize{ 1.f };
		float EndSize{ 1.f };
		Color StartColor{ 255, 255, 255, 255 };
		Color EndColor{ 255, 255, 255, 0 };
		std::vector<Color> Colors{}; // Optional, such as for confetti. Each one gets one of these, and only changes its alpha.

		float Sway{}; // How many pixels they float from side to side, such as a leaf

		bool IsGlowing{}; // Stays bright in the dark, such as a spark
	};

	/**
	 * Many small squares, for steam, sparks or dust. They stay behind in the world when the object moves on.
	 * The particles are an object pool: one that is gone makes room for the next one, so nothing is allocated all the time.
	 */
	class ParticleComponent final : public Component
	{
	public:
		void Update() override;
		void Render() const override;
		void RenderOwnLight() const override;
		void DescribeProperties(PropertyList& properties) override;

		void SetStyle(const ParticleStyle& style) { m_Style = style; }

		// While it is stopped nothing new appears, but what is already there lives on
		void SetPlaying(bool isPlaying) { m_IsPlaying = isPlaying; }

		// Adds this many at once
		void Burst(int count);

		int GetCount() const { return static_cast<int>(m_Particles.size()); }

	private:
		struct Particle
		{
			glm::vec2 Position{};
			glm::vec2 Velocity{};
			float Age{};
			float Life{};
			int Look{}; // A random number, for its color and where its sway begins
		};

		void AddParticle();
		void Render(bool isLight) const;
		Color GetColor(const Particle& particle) const;
		float GetRandom(float furthest);

		ParticleStyle m_Style{};
		std::vector<Particle> m_Particles{};
		bool m_IsPlaying{ true };
		float m_NewParticles{}; // Counts up to the next one
		std::minstd_rand m_Random{ std::random_device{}() };
	};
}
