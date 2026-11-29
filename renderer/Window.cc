#include "Window.hh"
#ifdef LRENDERER_PLATFORM_WINDOWS
#include <windows.h>
#else
#include <iostream>
#endif

void Lupin::Window::Sample()
{
#ifdef LRENDERER_PLATFORM_WINDOWS
	OutputDebugStringA("Sample Text\n");
#else
	std::cout << "Sample Text\n";
#endif
}
