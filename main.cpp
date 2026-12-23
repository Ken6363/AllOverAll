#include <iostream>
#include <SDL3/SDL.h>

int main() {
	SDL_Window* window = SDL_CreateWindow("AllOverAll", 1980, 1080, SDL_WINDOW_RESIZABLE);\
	bool running = true;
	SDL_Event event;
	while (running) {
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT) {
				running = false;
			}
		}
	}
	std::cout << "Goodbye, World!\n";
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}