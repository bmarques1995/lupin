#pragma once

#include <SDL3/SDL.h>
#include <cstdlib>
#include <cstdint>
#include <string>

#ifdef LUPIN_WIN32
#include <windows.h>
#endif

namespace Lupin
{
	class Window
	{
	public:
		Window(uint32_t width, uint32_t height, std::string_view title);
		~Window();

		void Update();
		void SetTitle(std::string_view title);

		uint32_t GetWidth() const;
		uint32_t GetHeight() const;

#ifdef LUPIN_WIN32
		HWND GetWin32Handle();
#endif

		bool IsRunning() const;
		bool WasResized() const;
		void ConsumeResized();

	private:
		static void InitSDL();
		static void ShutdownSDL();

		bool m_Running;
		bool m_Resized;
		SDL_Window* m_Window;
		std::string m_Title;
		uint32_t m_Width;
		uint32_t m_Height;
		static size_t s_WindowCount;
	};
}