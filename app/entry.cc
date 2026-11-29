#include <SDL3/SDL.h>
#include "Window.hh"

int main(int argc, char** argv)
{
    Lupin::Window::Sample();
    // Inicializa a SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Erro ao inicializar SDL: %s", SDL_GetError());
        return 1;
    }

    // Cria uma janela
    SDL_Window* window = SDL_CreateWindow(
        "Minha Janela SDL3",
        800,
        600,
        SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        SDL_Log("Erro ao criar janela: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    bool running = true;
    SDL_Event event;

    // Loop principal
    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        // Aqui você pode adicionar sua lógica de renderização
    }

    // Libera os recursos
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
	return 0;
}