#include "Application.h"

void Application::init() {
	window_init();
	vulkan_init();
}
void Application::run() {
	main_loop();
}
void Application::clean() {
	clean_up();
}

void Application::window_init() {
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		std::cerr << "Failed to initialize SDL: " << SDL_GetError() << "\n";
		return;
	}
	window = SDL_CreateWindow(
		"AllOverAll",
		1980, 1080,
		SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN
	);
	if (window == nullptr) {
		std::cerr << "Failed to create window: " << SDL_GetError() << "\n";
	}
	return;
}
void Application::vulkan_init() {
	// Info creation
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
	
	// Instance creation
	if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
		std::cerr << "Failed to create Vulkan instance\n";
		return;
	}
	
	// Surface creation
	if (!SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface)) {
		std::cerr << "Failed to create Vulkan surface: " << SDL_GetError() << '\n';
		return;
	}

	// Physical Device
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
	
	// selects the first discrete gpu
	// add a better method of selecting gpu later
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
	
	// Queue Families
	uint32_t graphicsQueueFamily = UINT32_MAX;
	uint32_t presentQueueFamily = UINT32_MAX;
	uint32_t queueFamilyCount = 0;

	// builds array of queue familes
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
	VkQueueFamilyProperties* queueFamilies = new VkQueueFamilyProperties[queueFamilyCount];
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilies);
	
	// find graphics and presentation queue family
	for (uint32_t i = 0; i < queueFamilyCount; i++) {
		if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
			graphicsQueueFamily = i;
		}

		VkBool32 presentSupport = VK_FALSE;
		if (vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, graphicsQueueFamily, surface, &presentSupport) != VK_SUCCESS) {
			std::cerr << "Failed to check presentation support";
			delete[] queueFamilies;
			return;
		}
		if (presentSupport) {
			presentQueueFamily = i;
		}
		if (graphicsQueueFamily != UINT32_MAX && presentQueueFamily != UINT32_MAX) {
			break;
		}
	}
}
void Application::main_loop() {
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
void Application::clean_up() {
	vkDestroySurfaceKHR(instance, surface, nullptr);
	vkDestroyInstance(instance, nullptr);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return;
}