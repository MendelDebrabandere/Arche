#pragma once
#include <string>
#include <glm/vec2.hpp>

struct SDL_Texture;
namespace tyche
{
	/**
	 * Simple RAII wrapper for an SDL_Texture
	 */
	class Texture2D final
	{
	public:
		SDL_Texture* GetSDLTexture() const;
		explicit Texture2D(SDL_Texture* texture, const std::string& file = {});
		~Texture2D();

		// Shows this one from now on, and takes ownership of it
		void Replace(SDL_Texture* texture);

		glm::vec2 GetSize() const;
		// Empty when it doesn't come from a file
		const std::string& GetFile() const { return m_File; }

		Texture2D(const Texture2D &) = delete;
		Texture2D(Texture2D &&) = delete;
		Texture2D & operator= (const Texture2D &) = delete;
		Texture2D & operator= (const Texture2D &&) = delete;
	private:
		SDL_Texture* m_texture;
		std::string m_File{};
	};
}
