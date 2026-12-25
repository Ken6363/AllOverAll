#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <vector>

int main() {
	SDL_Init(SDL_INIT_VIDEO);
	SDL_Window* window = SDL_CreateWindow("AllOverAll", 1980, 1080, SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN);
	
	uint32_t extensionCount = 0;
    const char* const* extensionNames = SDL_Vulkan_GetInstanceExtensions(&extensionCount);

	VkApplicationInfo appInfo{};
	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.apiVersion = VK_API_VERSION_1_3;

	bool running = true;
	SDL_Event event;
	std::cout << "Hello, World!\n";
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