#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <vector>

class Application {
public:
	void init() {
		window_init();
		vulkan_init();
	}
	void run() {
		main_loop();
	}
	void clean() {
		clean_up();
	}
private:
	SDL_Window* window = nullptr;
	VkInstance instance = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;

	void window_init() {
		SDL_Init(SDL_INIT_VIDEO);
		window = SDL_CreateWindow("AllOverAll", 1980, 1080, SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN);
	}

	void vulkan_init() {
		uint32_t extensionCount = 0;
    	const char* const* extensionNames = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
		
		VkApplicationInfo appInfo{};
		appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		appInfo.pApplicationName = "AllOverAll";
		appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
		appInfo.pEngineName = "AllOverAll";
		appInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
		appInfo.apiVersion = VK_API_VERSION_1_3;

		VkInstanceCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		createInfo.pApplicationInfo = &appInfo;
		createInfo.enabledExtensionCount = extensionCount;
		createInfo.ppEnabledExtensionNames = extensionNames;

		if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
			std::cerr << "Failed to create Vulkan instance\n";
			return;
		}
		
		if (!SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface)) {
			std::cerr << "Failed to create Vulkan surface: " << SDL_GetError() << '\n';
			return;
		}

		uint32_t deviceCount = 0;

		if (vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr) != VK_SUCCESS || deviceCount == 0) {
		    std::cerr << "Failed to find Vulkan-compatible GPUs\n";
		    return;
		}

		VkPhysicalDevice* devices = new VkPhysicalDevice[deviceCount];

		if (vkEnumeratePhysicalDevices(instance, &deviceCount, devices) != VK_SUCCESS) {
			std::cerr << "Failed to enumerate physical devices\n";
			delete[] devices;
			return;
		}

		for (uint32_t i = 0; i < deviceCount; i++) {
			VkPhysicalDeviceProperties properties{};
			vkGetPhysicalDeviceProperties(devices[i], &properties);
			
			if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
				physicalDevice = devices[i];
				break;
			}
		}
		
		if (physicalDevice == VK_NULL_HANDLE) {
			physicalDevice = devices[0];
		}

		delete[] devices;
		
		VkPhysicalDeviceProperties deviceProperties{};
		vkGetPhysicalDeviceProperties(physicalDevice, &deviceProperties);

		std::cout << "GPU: " << deviceProperties.deviceName << '\n';
		std::cout << "Vulkan API: "
			<< VK_VERSION_MAJOR(deviceProperties.apiVersion) << "."
			<< VK_VERSION_MINOR(deviceProperties.apiVersion) << "."
			<< VK_VERSION_PATCH(deviceProperties.apiVersion) << '\n';
	}

	void main_loop() {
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
	}

	void clean_up() {
		vkDestroySurfaceKHR(instance, surface, nullptr);
		vkDestroyInstance(instance, nullptr);
		SDL_DestroyWindow(window);
		SDL_Quit();
		return;
	}
};

int main() {
	Application application;
	application.init();
	application.run();
	application.clean();
}