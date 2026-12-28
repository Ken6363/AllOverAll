#include <iostream>
#include <cstring>
#include <algorithm>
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
		return;
	}
	std::cout << "Window created successfully\n";
}
void Application::vulkan_init() {
	instance_init();
	surface_init();
	physical_device_init();
	queue_families_init();
	logical_device_init();
	queue_init();
	swapchain_init();
	swapchain_image_init();
	image_views_init();
}
void Application::instance_init() {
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
	std::cout << "Instance created successfully\n";
}
void Application::surface_init() {
	// Surface creation
	if (!SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface)) {
		std::cerr << "Failed to create Vulkan surface: " << SDL_GetError() << "\n";
		return;
	}
	std::cout << "Surface created successfully\n";
}
void Application::physical_device_init() {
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
	
	// get properties
	VkPhysicalDeviceProperties deviceProperties{};
	vkGetPhysicalDeviceProperties(physicalDevice, &deviceProperties);

	std::cout << "GPU: " << deviceProperties.deviceName << "\n";
	std::cout << "Vulkan API: "
		<< VK_VERSION_MAJOR(deviceProperties.apiVersion) << "."
		<< VK_VERSION_MINOR(deviceProperties.apiVersion) << "."
		<< VK_VERSION_PATCH(deviceProperties.apiVersion) << "\n";
}
void Application::queue_families_init() {
	// Queue Families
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
		if (vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &presentSupport) != VK_SUCCESS) {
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
	delete[] queueFamilies;

	if (graphicsQueueFamily == UINT32_MAX || presentQueueFamily == UINT32_MAX) {
		std::cerr << "Failed to find required queue families\n";
		return;
	}

	std::cout << "Graphics queue family: " << graphicsQueueFamily << "\n";
	std::cout << "Presentation queue family: " << presentQueueFamily << "\n";
}
void Application::logical_device_init() {
	// check device extensions
	uint32_t extensionCount = 0;
	vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);
	VkExtensionProperties* availableExtensions = new VkExtensionProperties[extensionCount];
	if (vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, availableExtensions) != VK_SUCCESS) {
	    std::cerr << "Failed to enumerate device extensions\n";
	    delete[] availableExtensions;
	    return;
	}

	// check swapchain support
	bool swapchainSupported = false;
	for (uint32_t i = 0; i < extensionCount; i++) {
		if (strcmp(availableExtensions[i].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) {
			swapchainSupported = true;
			break;
		}  
	}
	delete[] availableExtensions;

	if (!swapchainSupported) {
		std::cerr << "GPU does not support the swapchain extension\n";
		return;
	}
	// create device
	// create queue info
	float queuePriority = 1.0f;
	VkDeviceQueueCreateInfo queueCreateInfos[2]{};
	queueCreateInfos[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	queueCreateInfos[0].queueFamilyIndex = graphicsQueueFamily;
	queueCreateInfos[0].queueCount = 1;
	queueCreateInfos[0].pQueuePriorities = &queuePriority;

	uint32_t queueCreateInfoCount = 1;
	if (graphicsQueueFamily != presentQueueFamily) {
		queueCreateInfos[1].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfos[1].queueFamilyIndex = presentQueueFamily;
		queueCreateInfos[1].queueCount = 1;
		queueCreateInfos[1].pQueuePriorities = &queuePriority;
		queueCreateInfoCount = 2;
	}

	// device info
	VkPhysicalDeviceFeatures deviceFeatures{};
	const char* deviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

	VkDeviceCreateInfo deviceCreateInfo{};
	deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	deviceCreateInfo.queueCreateInfoCount = queueCreateInfoCount;
	deviceCreateInfo.pQueueCreateInfos = queueCreateInfos;
	deviceCreateInfo.pEnabledFeatures = &deviceFeatures;
	deviceCreateInfo.enabledExtensionCount = 1;
	deviceCreateInfo.ppEnabledExtensionNames = deviceExtensions;

	if (vkCreateDevice(physicalDevice, &deviceCreateInfo, nullptr, &device) != VK_SUCCESS) {
		std::cerr << "Failed to create logical device\n";
		return;
	}
	std::cout << "Logical device created successfully\n";
}
void Application::queue_init() {
	vkGetDeviceQueue(device, graphicsQueueFamily, 0, &graphicsQueue);
    vkGetDeviceQueue(device, presentQueueFamily, 0, &presentQueue);
    std::cout << "Graphics and presentation queues retrieved\n";
}
void Application::swapchain_init() {
	// surface capabilities
	VkSurfaceCapabilitiesKHR surfaceCapabilities{};
	if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities) != VK_SUCCESS) {
		std::cerr << "Failed to get surface capabilities\n";
		return;
	}
	// surface formats
	uint32_t formatCount = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
	VkSurfaceFormatKHR* surfaceFormats = new VkSurfaceFormatKHR[formatCount];
	if (vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, surfaceFormats) != VK_SUCCESS) {
		std::cerr << "Failed to get surface formats\n";
		delete[] surfaceFormats;
		return;
	}
	// presentation modes
	uint32_t modeCount = 0;
	vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &modeCount, nullptr);
	VkPresentModeKHR* presentModes = new VkPresentModeKHR[modeCount];
	if (vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &modeCount, presentModes) != VK_SUCCESS) {
		std::cerr << "Failed to get presentation modes\n";
		delete[] surfaceFormats;
		delete[] presentModes;
		return;
	}

	// setting surface format, presentation mode, swapchain extent
	// surface format
	surfaceFormat = surfaceFormats[0];
	for (uint32_t i = 0; i < formatCount; i++) {
		if (surfaceFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB && surfaceFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
			surfaceFormat = surfaceFormats[i];
			break;
		}
	}
	// presentation mode, Mailbox if possible
	for (uint32_t i = 0; i < modeCount; i++) {
		if (presentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
			presentMode = VK_PRESENT_MODE_MAILBOX_KHR;
			break;
		}
	}
	// swapchain extent
	if (surfaceCapabilities.currentExtent.width != UINT32_MAX) {
		swapchainExtent = surfaceCapabilities.currentExtent; // required extent
	}
	else {
		int width, height;
		SDL_GetWindowSizeInPixels(window, &width, &height);
		swapchainExtent.width = std::clamp(static_cast<uint32_t>(width), surfaceCapabilities.minImageExtent.width, surfaceCapabilities.maxImageExtent.width);
		swapchainExtent.height = std::clamp(static_cast<uint32_t>(height), surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height);
	}

	std::cout << "Surface format: " << surfaceFormat.format << "\n";
	std::cout << "Presentation mode: " << presentMode << "\n";
	std::cout << "Swapchain extent: " << swapchainExtent.width << " x " << swapchainExtent.height << "\n";
	
	// swapchain setup

	// image count
	uint32_t imageCount = surfaceCapabilities.minImageCount + 1;
	if (surfaceCapabilities.maxImageCount > 0 &&
		imageCount > surfaceCapabilities.maxImageCount) {
		imageCount = surfaceCapabilities.maxImageCount;
	}
	// queue family indices
	uint32_t queueFamiliesIndices[] = {graphicsQueueFamily, presentQueueFamily};

	// swapchain info
	VkSwapchainCreateInfoKHR swapchainCreateInfo{};
	swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	swapchainCreateInfo.surface = surface;
	swapchainCreateInfo.minImageCount = imageCount;
	swapchainCreateInfo.imageFormat = surfaceFormat.format;
	swapchainCreateInfo.imageColorSpace = surfaceFormat.colorSpace;
	swapchainCreateInfo.imageExtent = swapchainExtent;
	swapchainCreateInfo.imageArrayLayers = 1;
	swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	swapchainCreateInfo.preTransform = surfaceCapabilities.currentTransform;
	swapchainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	swapchainCreateInfo.presentMode = presentMode;
	swapchainCreateInfo.clipped = VK_TRUE;
	swapchainCreateInfo.oldSwapchain = VK_NULL_HANDLE;

	// check if graphics and present uses the same queue family
	if (graphicsQueueFamily != presentQueueFamily) {
		swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
		swapchainCreateInfo.queueFamilyIndexCount = 2;
		swapchainCreateInfo.pQueueFamilyIndices = queueFamiliesIndices;
	} else swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateSwapchainKHR(device, &swapchainCreateInfo, nullptr, &swapchain) != VK_SUCCESS) {
		std::cerr << "Failed to create Swapchain\n";
		delete[] surfaceFormats;
		delete[] presentModes;
		return;
	}
	std::cout << "Swapchain created successfully\n";

	// clean up
	delete[] surfaceFormats;
	delete[] presentModes;
}
void Application::swapchain_image_init() {
	// get swapchain image count
	if (vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, nullptr) != VK_SUCCESS) {
		std::cerr << "Failed to get Swapchain image count\n";
		return;
	}
	swapchainImages = new VkImage[swapchainImageCount];
	// get swapchain images
	if (vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, swapchainImages) != VK_SUCCESS) {
		std::cerr << "Failed to get Swapchain images\n";
		delete[] swapchainImages;
		swapchainImages = nullptr;
		swapchainImageCount = 0;
		return;
	}
	std::cout << "Swapchain images: " << swapchainImageCount << "\n";
}
void Application::image_views_init() {
	swapchainImageViews = new VkImageView[swapchainImageCount]{};
	for (uint32_t i = 0; i < swapchainImageCount; i++) {
		VkImageViewCreateInfo imageViewCreateInfo{};
		imageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		imageViewCreateInfo.image = swapchainImages[i];
		imageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		imageViewCreateInfo.format = surfaceFormat.format;
		imageViewCreateInfo.components = {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY};
		imageViewCreateInfo.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1};
		if (vkCreateImageView(device, &imageViewCreateInfo, nullptr, &swapchainImageViews[i])) {
			std::cerr << "Failed to create Swapchain image view\n";
			for (uint32_t j = 0; j < i; j++) vkDestroyImageView(device, swapchainImageViews[j], nullptr);
			delete[] swapchainImageViews;
			swapchainImageViews = nullptr;
			return;
		}
	}
	std::cout << "Swapchain Image Views: " << swapchainImageCount << "\n";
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
	if (swapchainImageViews != nullptr) {
		for (uint32_t i = 0; i < swapchainImageCount; i++) if (swapchainImageViews[i] != VK_NULL_HANDLE) vkDestroyImageView(device, swapchainImageViews[i], nullptr);
		delete[] swapchainImageViews;
	}
	if (swapchainImages != nullptr) delete[] swapchainImages;
	if (swapchain != VK_NULL_HANDLE) vkDestroySwapchainKHR(device, swapchain, nullptr);
	if (device != VK_NULL_HANDLE) vkDestroyDevice(device, nullptr);
	if (surface != VK_NULL_HANDLE) vkDestroySurfaceKHR(instance, surface, nullptr);
	if (instance != VK_NULL_HANDLE) vkDestroyInstance(instance, nullptr);

	SDL_DestroyWindow(window);
	SDL_Quit();
	return;
}