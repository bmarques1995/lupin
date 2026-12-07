#include "Window.hh"

size_t Lupin::Window::s_WindowCount = 0;

Lupin::Window::Window(uint32_t width, uint32_t height, std::string_view title) :
	m_Width(width),
	m_Height(height),
	m_Title(title.data()),
	m_Running(true),
	m_Resized(false)
{
	if(s_WindowCount == 0)
		InitSDL();
	m_Window = SDL_CreateWindow(
		m_Title.c_str(),
		m_Width,
		m_Height,
		SDL_WINDOW_RESIZABLE
	);

	if (!m_Window) {
		SDL_Quit();
		return;
	}
	s_WindowCount++;
}

Lupin::Window::~Window()
{
	SDL_DestroyWindow(m_Window);
	s_WindowCount--;
	if(s_WindowCount == 0)
		ShutdownSDL();
}

void Lupin::Window::Update()
{
	SDL_Event event;
	while (SDL_PollEvent(&event)) {

		switch (event.type)
		{
		case SDL_EVENT_WINDOW_RESIZED:
			/*
			DestroyRTV(&m_RenderTargetView);
			m_SwapChain->ResizeBuffers(0, event.window.data1, event.window.data2, DXGI_FORMAT_R8G8B8A8_UNORM, 0);
			CreateRTV(m_Device.Get(), m_SwapChain.Get(), m_RenderTargetView.GetAddressOf());
			viewport.Width = (FLOAT)event.window.data1;
			viewport.Height = (FLOAT)event.window.data2;*/
			m_Resized = true;
			m_Width = event.window.data1;
			m_Height = event.window.data2;
			break;
		case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
			/* fallthrough */
		case SDL_EVENT_QUIT:
			m_Running = false;
			break;
		case SDL_EVENT_KEY_DOWN:
			if (event.key.key == SDLK_ESCAPE)
			{
				m_Running = false;
			}
			break;
		default:
			break;
		}
	}
}

void Lupin::Window::SetTitle(std::string_view title)
{
	m_Title = title;
	SDL_SetWindowTitle(m_Window, m_Title.c_str());
}

uint32_t Lupin::Window::GetWidth() const
{
	return m_Width;
}

uint32_t Lupin::Window::GetHeight() const
{
	return m_Height;
}

#ifdef LUPIN_WIN32

HWND Lupin::Window::GetWin32Handle()
{
	SDL_PropertiesID props = SDL_GetWindowProperties(m_Window);
	HWND hwnd = (HWND)SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
	return hwnd;
}

#endif

bool Lupin::Window::IsRunning() const
{
	return m_Running;
}

bool Lupin::Window::WasResized() const
{
	return m_Resized;
}

void Lupin::Window::ConsumeResized()
{
	m_Resized = false;
}

void Lupin::Window::InitSDL()
{
	SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD);
}

void Lupin::Window::ShutdownSDL()
{
	SDL_Quit();
}
