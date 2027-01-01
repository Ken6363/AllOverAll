#include "Application.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

const std::vector<Vertex> vertices = {
    {{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}},
    {{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}},
    {{0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, 1.0f}},
    {{-0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, 0.0f}},

	{{-0.5f, -0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}},
    {{0.5f, -0.5f, 0.5f}, {1.0f, 1.0f, 1.0f}},
    {{0.5f, 0.5f, 0.5f}, {1.0f, 0.0f, 0.0f}},
    {{-0.5f, 0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},
};

const std::vector<uint32_t> indices = {
	0, 2, 1,  0, 3, 2,
	4, 5, 6,  4, 6, 7,
	0, 4, 7,  0, 7, 3,
	1, 2, 6,  1, 6, 5,
	0, 1, 5,  0, 5, 4,
	3, 7, 6,  3, 6, 2
};

bool Application::init() {
	if (!window_init()) return false;
	if (!vulkan_init()) return false;
	return true;
}
void Application::run() {
	main_loop();
}
void Application::clean() {
	clean_up();
}

bool Application::window_init() {
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		std::cerr << "Failed to initialize SDL: " << SDL_GetError() << "\n";
		return false;
	}
	window = SDL_CreateWindow(
		"AllOverAll",
		1980, 1080,
		SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN
	);
	if (window == nullptr) {
		std::cerr << "Failed to create window: " << SDL_GetError() << "\n";
		return false;
	}
	std::cout << "Window created successfully\n";
	return true;
}
bool Application::vulkan_init() {
	// if (!) return false;
	if (!instance_init()) return false;
	if (!surface_init()) return false;
	if (!physical_device_init()) return false;
	if (!queue_families_init()) return false;
	if (!logical_device_init()) return false;
	if (!queue_init()) return false;
	if (!swapchain_init()) return false;
	if (!swapchain_image_init()) return false;
	if (!image_views_init()) return false;
	if (!shader_modules_init()) return false;
	if (!shader_stages_init()) return false;
	if (!descriptor_set_layout_init()) return false;
	if (!graphics_pipeline_init()) return false;
	if (!command_pool_init()) return false;
	if (!texture_image_init()) return false;
	if (!texture_image_view_init()) return false;
	if (!vertex_buffer_init()) return false;
	if (!index_buffer_init()) return false;
	if (!uniform_buffers_init()) return false;
	if (!descriptor_pool_init()) return false;
	if (!descriptor_sets_init()) return false;
	if (!command_buffers_init()) return false;
	if (!sync_objects_init()) return false;
	return true;
}
bool Application::instance_init() {
	// Info creation
	uint32_t extensionCount = 0;
    const char *const *extensionNames = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
	
	VkApplicationInfo appInfo = {
		.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
		.pApplicationName = "AllOverAll",
		.applicationVersion = VK_MAKE_VERSION(0, 1, 0),
		.pEngineName = "AllOverAll",
		.engineVersion = VK_MAKE_VERSION(0, 1, 0),
		.apiVersion = VK_API_VERSION_1_3
	};

	VkInstanceCreateInfo createInfo = {
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pApplicationInfo = &appInfo,
		.enabledExtensionCount = extensionCount,
		.ppEnabledExtensionNames = extensionNames
	};
	
	// Instance creation
	if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
		std::cerr << "Failed to create Vulkan instance\n";
		return false;
	}
	std::cout << "Instance created successfully\n";
	return true;
}
bool Application::surface_init() {
	// Surface creation
	if (!SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface)) {
		std::cerr << "Failed to create Vulkan surface: " << SDL_GetError() << "\n";
		return false;
	}
	std::cout << "Surface created successfully\n";
	return true;
}
bool Application::physical_device_init() {
	// Physical Device
	uint32_t deviceCount = 0;
	if (vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr) != VK_SUCCESS || deviceCount == 0) {
	    std::cerr << "Failed to find Vulkan-compatible GPUs\n";
	    return false;
	}

	VkPhysicalDevice* devices = new VkPhysicalDevice[deviceCount];
	if (vkEnumeratePhysicalDevices(instance, &deviceCount, devices) != VK_SUCCESS) {
		std::cerr << "Failed to enumerate physical devices\n";
		delete[] devices;
		return false;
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
	return true;
}
bool Application::queue_families_init() {
	// Queue Families
	uint32_t queueFamilyCount = 0;

	// builds array of queue familes
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
	VkQueueFamilyProperties *queueFamilies = new VkQueueFamilyProperties[queueFamilyCount];
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilies);
	
	// find graphics and presentation queue family
	for (uint32_t i = 0; i < queueFamilyCount; i++) {
		// graphics
		if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) graphicsQueueFamily = i;

		// presentation
		VkBool32 presentSupport = VK_FALSE;
		if (vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &presentSupport) != VK_SUCCESS) {
			std::cerr << "Failed to check presentation support";
			delete[] queueFamilies;
			return false;
		}
		if (presentSupport) presentQueueFamily = i;

		// check if both are found
		if (graphicsQueueFamily != UINT32_MAX && presentQueueFamily != UINT32_MAX) break;
	}
	delete[] queueFamilies;

	if (graphicsQueueFamily == UINT32_MAX || presentQueueFamily == UINT32_MAX) {
		std::cerr << "Failed to find required queue families\n";
		return false;
	}

	std::cout << "Graphics queue family: " << graphicsQueueFamily << "\n";
	std::cout << "Presentation queue family: " << presentQueueFamily << "\n";
	return true;
}
bool Application::logical_device_init() {
	// check device features
	VkPhysicalDeviceVulkan13Features supportedFeatures13 = {
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES
	};
	VkPhysicalDeviceFeatures2 supportedFeatures = {
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
		.pNext = &supportedFeatures13
	};
	vkGetPhysicalDeviceFeatures2(physicalDevice, &supportedFeatures);
	if (supportedFeatures13.dynamicRendering != VK_TRUE) {
		std::cerr << "Dynamic rendering is not supported\n";
		return false;
	}
	if (supportedFeatures13.synchronization2 != VK_TRUE) {
		std::cerr << "Synchronization2 is not supported\n";
		return false;
	}

	VkPhysicalDeviceVulkan13Features enabledFeatures13 = {
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
		.synchronization2 = VK_TRUE,
		.dynamicRendering = VK_TRUE
	};

	// check device extensions
	uint32_t extensionCount = 0;
	vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);
	VkExtensionProperties* availableExtensions = new VkExtensionProperties[extensionCount];
	if (vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, availableExtensions) != VK_SUCCESS) {
	    std::cerr << "Failed to enumerate device extensions\n";
	    delete[] availableExtensions;
	    return false;
	}

	// check swapchain support
	bool swapchainSupported = false;
	for (uint32_t i = 0; i < extensionCount; i++)
		if (strcmp(availableExtensions[i].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) {
			swapchainSupported = true;
			break;
		}
	delete[] availableExtensions;

	if (!swapchainSupported) {
		std::cerr << "GPU does not support the swapchain extension\n";
		return false;
	}
	// create device
	// create queue info
	float queuePriority = 1.0f;
	VkDeviceQueueCreateInfo queueCreateInfos[2]{};
	queueCreateInfos[0] = {
		.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
		.queueFamilyIndex = graphicsQueueFamily,
		.queueCount = 1,
		.pQueuePriorities = &queuePriority
	};

	uint32_t queueCreateInfoCount = 1;
	if (graphicsQueueFamily != presentQueueFamily) {
		queueCreateInfos[1] = {
			.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
			.queueFamilyIndex = presentQueueFamily,
			.queueCount = 1,
			.pQueuePriorities = &queuePriority
		};
		queueCreateInfoCount = 2;
	}

	// device info
	VkPhysicalDeviceFeatures deviceFeatures = {};
	const char* deviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
	
	VkDeviceCreateInfo deviceCreateInfo = {
		.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.pNext = &enabledFeatures13,
		.queueCreateInfoCount = queueCreateInfoCount,
		.pQueueCreateInfos = queueCreateInfos,
		.enabledExtensionCount = 1,
		.ppEnabledExtensionNames = deviceExtensions,
		.pEnabledFeatures = &deviceFeatures
	};

	if (vkCreateDevice(physicalDevice, &deviceCreateInfo, nullptr, &device) != VK_SUCCESS) {
		std::cerr << "Failed to create logical device\n";
		return false;
	}
	std::cout << "Logical device created successfully\n";
	return true;
}
bool Application::queue_init() {
	vkGetDeviceQueue(device, graphicsQueueFamily, 0, &graphicsQueue);
    vkGetDeviceQueue(device, presentQueueFamily, 0, &presentQueue);
    std::cout << "Graphics and presentation queues retrieved\n";
	return true;
}
bool Application::swapchain_init() {
	// surface capabilities
	VkSurfaceCapabilitiesKHR surfaceCapabilities{};
	if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities) != VK_SUCCESS) {
		std::cerr << "Failed to get surface capabilities\n";
		return false;
	}
	// surface formats
	uint32_t formatCount = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
	VkSurfaceFormatKHR* surfaceFormats = new VkSurfaceFormatKHR[formatCount];
	if (vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, surfaceFormats) != VK_SUCCESS) {
		std::cerr << "Failed to get surface formats\n";
		delete[] surfaceFormats;
		return false;
	}
	// presentation modes
	uint32_t modeCount = 0;
	vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &modeCount, nullptr);
	VkPresentModeKHR* presentModes = new VkPresentModeKHR[modeCount];
	if (vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &modeCount, presentModes) != VK_SUCCESS) {
		std::cerr << "Failed to get presentation modes\n";
		delete[] surfaceFormats;
		delete[] presentModes;
		return false;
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
	} else {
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
	VkSwapchainCreateInfoKHR swapchainCreateInfo = {
		.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
		.surface = surface,
		.minImageCount = imageCount,
		.imageFormat = surfaceFormat.format,
		.imageColorSpace = surfaceFormat.colorSpace,
		.imageExtent = swapchainExtent,
		.imageArrayLayers = 1,
		.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
		.preTransform = surfaceCapabilities.currentTransform,
		.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		.presentMode = presentMode,
		.clipped = VK_TRUE,
		.oldSwapchain = VK_NULL_HANDLE
	};
	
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
		return false;
	}
	std::cout << "Swapchain created successfully\n";

	// clean up
	delete[] surfaceFormats;
	delete[] presentModes;
	return true;
}
bool Application::swapchain_image_init() {
	// get swapchain image count
	if (vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, nullptr) != VK_SUCCESS) {
		std::cerr << "Failed to get Swapchain image count\n";
		return false;
	}
	swapchainImages = new VkImage[swapchainImageCount];
	// get swapchain images
	if (vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, swapchainImages) != VK_SUCCESS) {
		std::cerr << "Failed to get Swapchain images\n";
		return false;
	}
	std::cout << "Swapchain images: " << swapchainImageCount << "\n";
	return true;
}
bool Application::image_views_init() {
	// create swapchain image views
	swapchainImageViews = new VkImageView[swapchainImageCount]{};
	for (uint32_t i = 0; i < swapchainImageCount; i++) {
		if (!create_image_view(swapchainImageViews[i], swapchainImages[i], surfaceFormat.format)) {
			std::cerr << "Failed to create Swapchain image view\n";
			return false;
		}
	}
	std::cout << "Swapchain Image Views: " << swapchainImageCount << "\n";
	return true;
}
bool Application::shader_modules_init() {
	// get base path
	const char* basePath = SDL_GetBasePath();
	if (basePath == nullptr) {
		std::cerr << "Failed to get executable path\n";
		return false;
	}
	// create shader modules
	if(!shader_module_create((std::filesystem::path(basePath)/"shaders"/"slang.spv").string().c_str(), shaderModule)) return false;
	std::cout << "Shader modules created successfully\n";
	return true;
}


bool Application::shader_stages_init() {
	// create shader stages
	shaderStages[0] = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		.stage = VK_SHADER_STAGE_VERTEX_BIT,
		.module = shaderModule,
		.pName = "vertMain"
	};
	shaderStages[1] = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
		.module = shaderModule,
		.pName = "fragMain"
	};
	std::cout << "Shader stages created successfully\n";
	return true;
}
bool Application::descriptor_set_layout_init() {
	VkDescriptorSetLayoutBinding uboLayoutBinding = {
		.binding = 0,
		.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
		.descriptorCount = 1,
		.stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
		.pImmutableSamplers = nullptr
	};
	VkDescriptorSetLayoutCreateInfo layoutInfo = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.bindingCount = 1,
		.pBindings = &uboLayoutBinding
	};
	if (vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &descriptorSetLayout) != VK_SUCCESS) {
		std::cerr << "Failed to create descriptor set layout\n";
		return false;
	}
	return true;
}

bool Application::graphics_pipeline_init() {
	// dynamic state
	VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
	VkPipelineDynamicStateCreateInfo dynamicState = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = static_cast<uint32_t>(sizeof(dynamicStates) / sizeof(dynamicStates[0])),
		.pDynamicStates = dynamicStates
	};

	// vertex input
	auto bindingDescription = Vertex::get_binding_description();
	auto attributeDescriptions = Vertex::get_attribute_descriptions();

	VkPipelineVertexInputStateCreateInfo vertexInputInfo = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = 1,
		.pVertexBindingDescriptions = &bindingDescription,
		.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
		.pVertexAttributeDescriptions = attributeDescriptions.data()
	};

	// input assembly
	VkPipelineInputAssemblyStateCreateInfo inputAssembly = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
		.primitiveRestartEnable = VK_FALSE
	};

	// viewport state
	VkPipelineViewportStateCreateInfo viewportState = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.scissorCount = 1
	};

	// rasterizer
	VkPipelineRasterizationStateCreateInfo rasterizer = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.depthClampEnable = VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_BACK_BIT,
		.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
		.depthBiasEnable = VK_FALSE,
		.lineWidth = 1.0f
	};

	// multisampling state
	VkPipelineMultisampleStateCreateInfo multisampling = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
		.sampleShadingEnable = VK_FALSE
	};

	// color blend

	// color blend attachments
	VkPipelineColorBlendAttachmentState colorBlendAttachment = {
		.blendEnable = VK_FALSE,
		.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
	};

	// color blend state
	VkPipelineColorBlendStateCreateInfo colorBlending = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.logicOpEnable = VK_FALSE,
		.logicOp = VK_LOGIC_OP_COPY,
		.attachmentCount = 1,
		.pAttachments = &colorBlendAttachment
	};

	// pipeline layout
	VkPipelineLayoutCreateInfo pipelineLayoutInfo = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = 1,
		.pSetLayouts = &descriptorSetLayout,
		.pushConstantRangeCount = 0
	};
	if (vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS) {
		std::cerr << "Failed to create pipeline layout\n";
		return false;
	}
	std::cout << "Pipeline layout created successfully\n";
	
	// pipeline
	VkPipelineRenderingCreateInfo pipelineRenderingCreateInfo = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &surfaceFormat.format
	};
	VkGraphicsPipelineCreateInfo pipelineInfo = {
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &pipelineRenderingCreateInfo,
		.stageCount = 2,
		.pStages = shaderStages,
		.pVertexInputState = &vertexInputInfo,
		.pInputAssemblyState = &inputAssembly,
		.pViewportState = &viewportState,
		.pRasterizationState = &rasterizer,
		.pMultisampleState = &multisampling,
		.pColorBlendState = &colorBlending,
		.pDynamicState = &dynamicState,
		.layout = pipelineLayout,
		.renderPass = VK_NULL_HANDLE,
		.basePipelineHandle = VK_NULL_HANDLE,
		.basePipelineIndex = -1
	};
	if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &graphicsPipeline) != VK_SUCCESS) {
		std::cerr << "Failed to create graphics pipeline\n";
		return false;
	}
	std::cout << "Graphics pipeline created successfully\n";
	return true;
}
bool Application::command_pool_init() {
	// command pool
	VkCommandPoolCreateInfo poolInfo = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
		.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
		.queueFamilyIndex = graphicsQueueFamily
	};
	if (vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool) != VK_SUCCESS) {
		std::cerr << "Failed to create command pool\n";
		return false;
	}
	std::cout << "Command pool created successfully\n";
	return true;
}
bool Application::texture_image_init() {
	// load texture image
	int texWidth, texHeight, texChannels;
	stbi_uc *pixels = stbi_load("assets/textures/Placeholder.jpg", &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
	VkDeviceSize imageSize = texWidth * texHeight * 4;
	if (!pixels) {
		std::cerr << "Failed to load texture image\n";
		return false;
	}

	// staging buffer
	VkBuffer stagingBuffer = VK_NULL_HANDLE;
	VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
	if (!create_buffer(stagingBuffer, stagingBufferMemory, imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
		std::cerr << "Failed to create staging buffer\n";
		stbi_image_free(pixels);
		return false;
	}

	void* stagingData = nullptr;
	if (vkMapMemory(device, stagingBufferMemory, 0, imageSize, 0, &stagingData) != VK_SUCCESS) {
		std::cerr << "Failed to map staging buffer memory\n";
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		stbi_image_free(pixels);
		return false;
	}
	memcpy(stagingData, pixels, imageSize);
	vkUnmapMemory(device, stagingBufferMemory);
	stbi_image_free(pixels);

	if (!create_image(textureImage, textureImageMemory, texWidth, texHeight, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
		std::cerr << "Failed to create texture image\n";
		return false;
	}

	VkCommandBuffer commandCopyBuffer = VK_NULL_HANDLE;
	if (!begin_single_command(commandCopyBuffer)) {
		std::cerr << "Failed to begin copy buffer to texture image command buffer";
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		return false;
	}
	transition_image_layout(commandCopyBuffer, textureImage, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
	copy_buffer_to_image(commandCopyBuffer, stagingBuffer, textureImage, texWidth, texHeight);
	transition_image_layout(commandCopyBuffer, textureImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_ACCESS_2_SHADER_READ_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
	if (!end_single_command(commandCopyBuffer)) {
		std::cerr << "Failed to end copy buffer to texture image command buffer\n";
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		return false;
	}
	vkDestroyBuffer(device, stagingBuffer, nullptr);
	vkFreeMemory(device, stagingBufferMemory, nullptr);

	std::cout << "Texture image loaded successfully\n";
	return true;
}
bool Application::texture_image_view_init() {
	if (!create_image_view(textureImageView, textureImage, surfaceFormat.format)) {
		std::cout << "Failed to create texture image view\n";
		return false;
	}
	return true;
}
bool Application::vertex_buffer_init() {
	VkDeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();

	// temporary staging buffer
	VkBuffer stagingBuffer = VK_NULL_HANDLE;
	VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
	if (!create_buffer(stagingBuffer, stagingBufferMemory, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
		std::cerr << "Failed to create staging buffer\n";
		return false;
	}
	// write data into staging buffer memory
	void* stagingData = nullptr;
	if (vkMapMemory(device, stagingBufferMemory, 0, bufferSize, 0, &stagingData) != VK_SUCCESS) {
		std::cerr << "Failed to map staging buffer memory\n";
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		return false;
	}
	memcpy(stagingData, vertices.data(), static_cast<size_t>(bufferSize));
	vkUnmapMemory(device, stagingBufferMemory);

	// vertex buffer
	if (!create_buffer(vertexBuffer, vertexBufferMemory, bufferSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
		std::cerr << "Failed to create vertex buffer\n";
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		return false;
	}

	if (!copy_buffer(stagingBuffer, vertexBuffer, bufferSize)) {
		std::cerr << "Failed to copy vertex buffer\n";
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		return false;
	}
	vkDestroyBuffer(device, stagingBuffer, nullptr);
	vkFreeMemory(device, stagingBufferMemory, nullptr);

	std::cout << "Vertex buffer created successfully\n";
	return true;
}
bool Application::index_buffer_init() {
	VkDeviceSize bufferSize = sizeof(indices[0]) * indices.size();

	// temporary staging buffer
	VkBuffer stagingBuffer = VK_NULL_HANDLE;
	VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
	if (!create_buffer(stagingBuffer, stagingBufferMemory, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
		std::cerr << "Failed to create staging buffer\n";
		return false;
	}

	// write data into staging buffer memory
	void* stagingData = nullptr;
	if (vkMapMemory(device, stagingBufferMemory, 0, bufferSize, 0, &stagingData) != VK_SUCCESS) {
		std::cerr << "Failed to map staging buffer memory\n";
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		return false;
	}
	memcpy(stagingData, indices.data(), static_cast<size_t>(bufferSize));
	vkUnmapMemory(device, stagingBufferMemory);

	// index buffer
	if (!create_buffer(indexBuffer, indexBufferMemory, bufferSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
		std::cerr << "Failed to create index buffer\n";
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		return false;
	}
	if (!copy_buffer(stagingBuffer, indexBuffer, bufferSize)) {
		std::cerr << "Failed to copy index buffer\n";
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingBufferMemory, nullptr);
		return false;
	}
	vkDestroyBuffer(device, stagingBuffer, nullptr);
	vkFreeMemory(device, stagingBufferMemory, nullptr);

	std::cout << "Index buffer created successfully\n";
	return true;
}
bool Application::uniform_buffers_init() {
	uniformBuffers.resize(MAX_FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
	uniformBuffersMemory.resize(MAX_FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
	uniformBuffersMapped.resize(MAX_FRAMES_IN_FLIGHT, nullptr);
	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		VkDeviceSize bufferSize = sizeof(UniformBufferObject);
		if (!create_buffer(uniformBuffers[i], uniformBuffersMemory[i], bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
			std::cerr << "Failed to create uniform buffers\n";
			return false;
		}
		if (vkMapMemory(device, uniformBuffersMemory[i], 0, bufferSize, 0, &uniformBuffersMapped[i]) != VK_SUCCESS) {
			std::cerr << "Failed to map uniform buffers memory\n";
			return false;
		}
	}
	std::cout << "Uniform buffers created successfully\n";
	return true;
}
bool Application::descriptor_pool_init() {
	VkDescriptorPoolSize poolSize = {
		.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
		.descriptorCount = MAX_FRAMES_IN_FLIGHT
	};
	VkDescriptorPoolCreateInfo poolInfo = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
		.maxSets = MAX_FRAMES_IN_FLIGHT,
		.poolSizeCount = 1,
		.pPoolSizes = &poolSize
	};
	if (vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS) {
		std::cerr << "Failed to create descriptor pool";
		return false;
	}
	std::cout << "Descriptor pool created successfully\n";
	return true;
}
bool Application::descriptor_sets_init() {
	std::vector<VkDescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, descriptorSetLayout);
	VkDescriptorSetAllocateInfo allocInfo = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = descriptorPool,
		.descriptorSetCount = MAX_FRAMES_IN_FLIGHT,
		.pSetLayouts = layouts.data()
	};
	descriptorSets.resize(MAX_FRAMES_IN_FLIGHT);
	if (vkAllocateDescriptorSets(device, &allocInfo, descriptorSets.data()) != VK_SUCCESS) {
		std::cerr << "Failed to allocate descriptor sets\n";
		return false;
	}
	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		VkDescriptorBufferInfo bufferInfo = {
			.buffer = uniformBuffers[i],
			.offset = 0,
			.range = sizeof(UniformBufferObject)
		};
		VkWriteDescriptorSet descriptorWrite = {
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = descriptorSets[i],
			.dstBinding = 0,
			.dstArrayElement = 0,
			.descriptorCount = 1,
			.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			.pBufferInfo = &bufferInfo
		};
		vkUpdateDescriptorSets(device, 1, &descriptorWrite, 0, nullptr);
	}
	
	std::cout << "Descriptor sets created successfully\n";
	return true;
}
bool Application::command_buffers_init(){
	// command buffer
	commandBuffers.resize(MAX_FRAMES_IN_FLIGHT);
	VkCommandBufferAllocateInfo allocInfo = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = commandPool,
		.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = MAX_FRAMES_IN_FLIGHT
	};
	if (vkAllocateCommandBuffers(device, &allocInfo, commandBuffers.data()) != VK_SUCCESS) {
		std::cerr << "Failed to allocate command buffers\n";
		return false;
	}
	std::cout << "Command buffers allocated successfully\n";
	return true;
}

bool Application::sync_objects_init() {
	renderFinishedSemaphores.resize(swapchainImageCount);
	presentCompleteSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
	inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

	// info setup
	VkSemaphoreCreateInfo semaphoreInfo = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
	VkFenceCreateInfo fenceInfo = {
			.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
			.flags = VK_FENCE_CREATE_SIGNALED_BIT
		};

	// create per swapchain image
	for (uint32_t i = 0; i < swapchainImageCount; i++) {
		if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &renderFinishedSemaphores[i]) != VK_SUCCESS) {
			std::cerr << "Failed to create render finished smaphore\n";
			return false;
		}
	}
	// create per frames in flight
	for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &presentCompleteSemaphores[i]) != VK_SUCCESS) {
			std::cerr << "Failed to create present complete semaphore\n";
			return false;
		}
		if (vkCreateFence(device, &fenceInfo, nullptr, &inFlightFences[i]) != VK_SUCCESS) {
			std::cerr << "Failed to create in-flight fence\n";
			return false;
		}
	}

	std::cout << "Synchronization objects created successfully\n";
	return true;
}

void Application::main_loop() {
	running = true;
	SDL_Event event;
	std::cout << "Hello, World!\n";
	while (running) {
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT) running = false;
		}
		if (!draw_frame()) break;
	}
	std::cout << "Goodbye, World!\n";
}
bool Application::draw_frame() {
	// wait for fence
	if (vkWaitForFences(device, 1, &inFlightFences[frameIndex], VK_TRUE, UINT64_MAX) != VK_SUCCESS) {
		std::cerr << "Failed to wait for in-flight fence\n";
		return false;
	}

	// get image
	uint32_t imageIndex = 0;
	VkResult result = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, presentCompleteSemaphores[frameIndex], VK_NULL_HANDLE, &imageIndex);
	bool suboptimal = (result == VK_SUBOPTIMAL_KHR);
	if (result == VK_ERROR_OUT_OF_DATE_KHR) {
		return recreate_swapchain();
	}
	if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
		std::cerr << "Failed to acquire swapchain image: " << result << "\n";
		return false;
	}

	if (vkResetFences(device, 1, &inFlightFences[frameIndex]) != VK_SUCCESS) {
		std::cerr << "Failed to reset in-flight fence\n";
		return false;
	}

	// reset command buffer
	if (vkResetCommandBuffer(commandBuffers[frameIndex], 0) != VK_SUCCESS) {
		std::cerr << "Failed to reset command buffer\n";
		return false;
	}

	// record command buffer
	if (!command_buffer_record(imageIndex)) {
		std::cerr << "Failed to command buffer recording\n";
		return false;
	}

	// update uniform buffer
	update_uniform_buffer(frameIndex);

	// submit command buffer
	VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	VkSubmitInfo submitInfo = {
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &presentCompleteSemaphores[frameIndex],
		.pWaitDstStageMask = &waitStage,
		.commandBufferCount = 1,
		.pCommandBuffers = &commandBuffers[frameIndex],
		.signalSemaphoreCount = 1,
		.pSignalSemaphores = &renderFinishedSemaphores[imageIndex]
	};
	
	if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, inFlightFences[frameIndex]) != VK_SUCCESS) {
		std::cerr << "Failed to submit command buffer\n";
		return false;
	}

	// present image
	VkPresentInfoKHR presentInfo = {
		.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &renderFinishedSemaphores[imageIndex],
		.swapchainCount = 1,
		.pSwapchains = &swapchain,
		.pImageIndices = &imageIndex
	};

	result = vkQueuePresentKHR(presentQueue, &presentInfo);
	suboptimal = (suboptimal || (result == VK_SUBOPTIMAL_KHR));
	if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
		if (!recreate_swapchain()) return false;
	}else if (result != VK_SUCCESS) {
		std::cerr << "Failed to present swapchain image: " << result << "\n";
		return false;
	}
	if (suboptimal) {
		return recreate_swapchain();
	}
	frameIndex = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
	return true;
}
bool Application::command_buffer_record(uint32_t imageIndex) {
	VkCommandBuffer commandBuffer = commandBuffers[frameIndex];
	VkCommandBufferBeginInfo beginInfo = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO
	};
	if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
		std::cerr << "Failed to begin command buffer recording\n";
		return false;
	}

	// image layout transition to vk::ImageLayout::eColorAttachmentOptimal
	transition_image_layout(commandBuffer, swapchainImages[imageIndex],
		VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		0, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_IMAGE_ASPECT_COLOR_BIT
	);
	
	// rendering info setup

	// rendering attachment info
	VkClearValue clearColor = {.color = {0.0f, 0.0f, 0.0f, 1.0f}};
	VkRenderingAttachmentInfo attachmentInfo = {
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = swapchainImageViews[imageIndex],
		.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.clearValue = clearColor
	};
	// rendering info
	VkRenderingInfo renderingInfo = {
		.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea = {.offset = {0, 0}, .extent = swapchainExtent},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &attachmentInfo
	};

	// BEGIN RENDERING
	vkCmdBeginRendering(commandBuffer, &renderingInfo);

	// bind pipeline
	vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);

	// bind descriptor sets
	vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSets[frameIndex], 0, nullptr);

	// bind buffer
	VkDeviceSize offsets[] = {0};
	vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vertexBuffer, offsets);
	vkCmdBindIndexBuffer(commandBuffer, indexBuffer, 0, VK_INDEX_TYPE_UINT32);

	// set viewport
	VkViewport viewport = {
		.x = 0.0f, .y = static_cast<float>(swapchainExtent.height),
		.width = static_cast<float>(swapchainExtent.width),
		.height = -static_cast<float>(swapchainExtent.height),
		.minDepth = 0.0f,
		.maxDepth = 1.0f
	};
	vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

	// set scissor
	VkRect2D scissor{
		.offset = {0, 0},
		.extent = swapchainExtent
	};
	vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
	
	// draw
	vkCmdDrawIndexed(commandBuffer, static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

	// END RENDERING
	vkCmdEndRendering(commandBuffer);

	// image layout transition to presentation layout
	transition_image_layout(commandBuffer, swapchainImages[imageIndex],
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
		VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, 0,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
		VK_IMAGE_ASPECT_COLOR_BIT
	);

	if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
		std::cerr << "Failed to end command buffer recording\n";
		return false;
	}
	return true;
}
void Application::transition_image_layout(
	VkCommandBuffer commandBuffer, VkImage image,
	VkImageLayout oldLayout, VkImageLayout newLayout,
	VkAccessFlags2 srcAccessMask, VkAccessFlags2 dstAccessMask,
	VkPipelineStageFlags2 srcStageMask, VkPipelineStageFlags2 dstStageMask,
	VkImageAspectFlags aspectMask
) {
	VkImageMemoryBarrier2 barrier = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.srcStageMask = srcStageMask,
		.srcAccessMask = srcAccessMask,
		.dstStageMask = dstStageMask,
		.dstAccessMask = dstAccessMask,
		.oldLayout = oldLayout,
		.newLayout = newLayout,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = image,
		.subresourceRange = {.aspectMask = aspectMask, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1}
	};
	VkDependencyInfo dependencyInfo = {
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.imageMemoryBarrierCount = 1,
		.pImageMemoryBarriers = &barrier
	};
	vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
}

void Application::clean_up() {
	if (device != VK_NULL_HANDLE) vkDeviceWaitIdle(device);

	cleanup_swapchain();
	if (shaderModule != VK_NULL_HANDLE) vkDestroyShaderModule(device, shaderModule, nullptr);
	if (graphicsPipeline != VK_NULL_HANDLE) vkDestroyPipeline(device, graphicsPipeline, nullptr);
	if (pipelineLayout != VK_NULL_HANDLE) vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
	if (commandPool != VK_NULL_HANDLE) vkDestroyCommandPool(device, commandPool, nullptr);
	for (VkFence inFlightFence : inFlightFences) if (inFlightFence != VK_NULL_HANDLE) vkDestroyFence(device, inFlightFence, nullptr);
	for (VkSemaphore renderFinishedSemaphore : renderFinishedSemaphores) if (renderFinishedSemaphore != VK_NULL_HANDLE) vkDestroySemaphore(device, renderFinishedSemaphore, nullptr);
	for (VkSemaphore presentCompleteSemaphore : presentCompleteSemaphores) if (presentCompleteSemaphore != VK_NULL_HANDLE) vkDestroySemaphore(device, presentCompleteSemaphore, nullptr);
	if (descriptorPool != VK_NULL_HANDLE) vkDestroyDescriptorPool(device, descriptorPool, nullptr);
	if (vertexBuffer != VK_NULL_HANDLE) vkDestroyBuffer(device, vertexBuffer, nullptr);
	if (vertexBufferMemory != VK_NULL_HANDLE) vkFreeMemory(device, vertexBufferMemory, nullptr);
	if (indexBuffer != VK_NULL_HANDLE) vkDestroyBuffer(device, indexBuffer, nullptr);
	if (indexBufferMemory != VK_NULL_HANDLE) vkFreeMemory(device, indexBufferMemory, nullptr);
	for (size_t i = 0; i < uniformBuffers.size(); i++) {
		if (uniformBuffersMapped[i] != nullptr) vkUnmapMemory(device, uniformBuffersMemory[i]);
		if (uniformBuffers[i] != VK_NULL_HANDLE) vkDestroyBuffer(device, uniformBuffers[i], nullptr);
		if (uniformBuffersMemory[i] != VK_NULL_HANDLE) vkFreeMemory(device, uniformBuffersMemory[i], nullptr);
	}
	if (device != VK_NULL_HANDLE) vkDestroyDevice(device, nullptr);
	if (surface != VK_NULL_HANDLE) vkDestroySurfaceKHR(instance, surface, nullptr);
	if (instance != VK_NULL_HANDLE) vkDestroyInstance(instance, nullptr);

	if (window != nullptr) SDL_DestroyWindow(window);
	SDL_Quit();
	return;
}

// abstracted funtions
uint32_t Application::find_memory_type(uint32_t typeFilter, VkMemoryPropertyFlags properties) {
	VkPhysicalDeviceMemoryProperties memProperties{};
	vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);
	for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
		if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
			return i;
		}
	}
	std::cerr << "Failed to find suitable memory type\n";
	return UINT32_MAX;
}
bool Application::shader_module_create(const char *filepath, VkShaderModule &shaderModule) {
	// read shader, get code
	std::ifstream file(filepath, std::ios::ate | std::ios::binary);
	std::string shaderName= std::filesystem::path(filepath).filename().string();
	if (!file.is_open()) {
		std::cerr << "Failed to open shader file: " << shaderName << "\n";
		return false;
	}
	size_t fileSize = static_cast<size_t>(file.tellg());
	if (fileSize == 0 || fileSize % sizeof(uint32_t) != 0) {
		std::cerr << "Invalid file size: " << shaderName << "\n";
		return false;
	}
	std::vector<char> shaderCode(fileSize);
	file.seekg(0, std::ios::beg);
	file.read(shaderCode.data(), static_cast<std::streamsize>(fileSize));
	file.close();
	// create shader module
	VkShaderModuleCreateInfo ShaderModuleCreateInfo{};
	ShaderModuleCreateInfo = {
		.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
		.codeSize = shaderCode.size(),
		.pCode = reinterpret_cast<const uint32_t*>(shaderCode.data())
	};
	if (vkCreateShaderModule(device, &ShaderModuleCreateInfo, nullptr, &shaderModule) != VK_SUCCESS) {
		std::cerr << "Failed to create shader module: " << shaderName << "\n";
		return false;
	}
	std::cout << "Shader module created: " << shaderName << "\n"; 
	return true;
}
void Application::cleanup_swapchain() {
	if (swapchainImageViews != nullptr) {
		for (uint32_t i = 0; i < swapchainImageCount; i++)
			if (swapchainImageViews[i] != VK_NULL_HANDLE) vkDestroyImageView(device, swapchainImageViews[i], nullptr);
		delete[] swapchainImageViews;
		swapchainImageViews = nullptr;
	}
	if (swapchainImages != nullptr) {
		delete[] swapchainImages;
		swapchainImages = nullptr;
		swapchainImageCount = 0;
	}
	if (swapchain != VK_NULL_HANDLE) {
		vkDestroySwapchainKHR(device, swapchain, nullptr);
		swapchain = VK_NULL_HANDLE;
	}
}
bool Application::recreate_swapchain() {
	int width = 0, height = 0;
	SDL_GetWindowSizeInPixels(window, &width, &height);
	while ((width == 0 || height == 0) && running) {
		SDL_WaitEvent(nullptr);
		SDL_GetWindowSizeInPixels(window, &width, &height);
	}

	if (vkDeviceWaitIdle(device) != VK_SUCCESS) {
		std::cerr << "Failed to wait for device idle\n";
		return false;
	}
	
	// recreate swapchain and render finished semaphores
	for (VkSemaphore semaphore : renderFinishedSemaphores) vkDestroySemaphore(device, semaphore, nullptr);
	renderFinishedSemaphores.clear();
	cleanup_swapchain();
	if (!swapchain_init()) return false;
	if (!swapchain_image_init()) return false;
	if (!image_views_init()) return false;
	renderFinishedSemaphores.resize(swapchainImageCount);
	VkSemaphoreCreateInfo semaphoreInfo = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
	for (uint32_t i = 0; i < swapchainImageCount; i++) {
		if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &renderFinishedSemaphores[i]) != VK_SUCCESS) {
			std::cerr << "Failed to create render finished smaphore\n";
			return false;
		}
	}
	return true;
}
bool Application::create_buffer(
	VkBuffer &buffer, VkDeviceMemory &bufferMemory, VkDeviceSize size,
	VkBufferUsageFlags usage, VkMemoryPropertyFlags properties
) {
	// create buffer
	VkBufferCreateInfo bufferInfo = {
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.size = size,
		.usage = usage,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE
	};
	if (vkCreateBuffer(device, &bufferInfo, nullptr, &buffer) != VK_SUCCESS) {
		std::cerr << "Failed to create buffer\n";
		return false;
	}

	// memory requirements
	VkMemoryRequirements memRequirements{};
	vkGetBufferMemoryRequirements(device, buffer, &memRequirements);

	// gets suitable memory type
	uint32_t memoryTypeIndex = find_memory_type(memRequirements.memoryTypeBits, properties);
	if (memoryTypeIndex == UINT32_MAX) {
		std::cerr << "Failed to find suitable buffer memory type\n";
		return false;
	}

	// allocate memory
	VkMemoryAllocateInfo allocInfo = {
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize  = memRequirements.size,
		.memoryTypeIndex = memoryTypeIndex
	};
	if (vkAllocateMemory(device, &allocInfo, nullptr, &bufferMemory) != VK_SUCCESS) {
		std::cerr << "Failed to allocate buffer memory\n";
		return false;
	}

	// bind memory to buffer
	if (vkBindBufferMemory(device, buffer, bufferMemory, 0) != VK_SUCCESS) {
		std::cerr << "Failed to bind buffer memory\n";
		return false;
	}

	return true;
}
bool Application::copy_buffer(VkBuffer &srcBuffer, VkBuffer &dstBuffer, VkDeviceSize size) {
	// begin command buffer
	VkCommandBuffer commandCopyBuffer = VK_NULL_HANDLE;
	if (!begin_single_command(commandCopyBuffer)) {
		std::cerr << "Failed to start command copy buffer\n";
		return false;
	}

	// copy buffer
	VkBufferCopy copyRegion = {.srcOffset = 0, .dstOffset = 0, .size = size};
	vkCmdCopyBuffer(commandCopyBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

	// end command buffer
	if (!end_single_command(commandCopyBuffer)) {
		std::cerr << "Failed to end command copy buffer\n";
		return false;
	}
	return true;
}
void Application::update_uniform_buffer(uint32_t currentImage) {
	static auto startTime = std::chrono::steady_clock::now();
	auto currentTime = std::chrono::steady_clock::now();
	float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();
	UniformBufferObject ubo{};
	ubo.model = glm::rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
	ubo.view = lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
	ubo.proj = glm::perspective(glm::radians(45.0f), static_cast<float>(swapchainExtent.width) / static_cast<float>(swapchainExtent.height), 0.1f, 10.0f);
	memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}
bool Application::create_image(
	VkImage &image, VkDeviceMemory &imageMemory,
	uint32_t width, uint32_t height,
	VkFormat format, VkImageTiling tiling,
	VkImageUsageFlags usage, VkMemoryPropertyFlags properties
) {
	// create image
	VkImageCreateInfo imageInfo = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.imageType = VK_IMAGE_TYPE_2D,
		.format = format,
		.extent = {width, height, 1},
		.mipLevels = 1,
		.arrayLayers = 1,
		.samples = VK_SAMPLE_COUNT_1_BIT,
		.tiling = tiling,
		.usage = usage,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE
	};
	if (vkCreateImage(device, &imageInfo, nullptr, &image) != VK_SUCCESS) return false;

	// memory requirements
	VkMemoryRequirements memRequirements{};
	vkGetImageMemoryRequirements(device, image, &memRequirements);

	// gets suitable memory type
	uint32_t memoryTypeIndex = find_memory_type(memRequirements.memoryTypeBits, properties);
	if (memoryTypeIndex == UINT32_MAX) {
		std::cerr << "Failed to find suitable imge memory type\n";
		return false;
	}

	// allocate memory
	VkMemoryAllocateInfo allocInfo = {
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize  = memRequirements.size,
		.memoryTypeIndex = memoryTypeIndex
	};
	if (vkAllocateMemory(device, &allocInfo, nullptr, &imageMemory) != VK_SUCCESS) {
		std::cerr << "Failed to allocate image memory";
		return false;
	}
	if (vkBindImageMemory(device, image, imageMemory, 0) != VK_SUCCESS) {
		std::cerr << "Failed to bind image memory";
		return false;
	}

	return true;
}
bool Application::begin_single_command(VkCommandBuffer &commandBuffer) {
	// allocate command buffer
	VkCommandBufferAllocateInfo allocInfo = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = commandPool,
		.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = 1
	};
	if (vkAllocateCommandBuffers(device, &allocInfo, &commandBuffer) != VK_SUCCESS) {
		std::cout << "Failed to allocate command buffer\n";
		return false;
	}
	// begin command buffer
	VkCommandBufferBeginInfo beginInfo = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
	};
	if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
		std::cerr << "Failed to begin command buffer recording\n";
		vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
		return false;
	}
	return true;
}
bool Application::end_single_command(VkCommandBuffer &commandBuffer) {
	// end command buffer
	if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
		std::cerr << "Failed to end command buffer recording\n";
		vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
		return false;
	}

	// submit command buffer
	VkSubmitInfo submitInfo = {
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
		.commandBufferCount = 1,
		.pCommandBuffers = &commandBuffer
	};
	if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS) {
		std::cerr << "Failed to submit buffer command\n";
		vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
		return false;
	}
	if (vkQueueWaitIdle(graphicsQueue) != VK_SUCCESS) {
		std::cerr << "Failed to wait for graphics queue\n";
		vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
		return false;
	}

	vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
	return true;
}
void Application::copy_buffer_to_image(VkCommandBuffer &commandBuffer, VkBuffer &buffer, VkImage &image, uint32_t width, uint32_t height) {
	VkBufferImageCopy region = {
		.bufferOffset = 0,
		.bufferRowLength = 0,
		.bufferImageHeight = 0,
		.imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .mipLevel = 0, .baseArrayLayer = 0, .layerCount = 1},
		.imageOffset = {0, 0, 0},
		.imageExtent = {width, height, 1}
	};
	vkCmdCopyBufferToImage(commandBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
}
bool Application::create_image_view(VkImageView &imageView, VkImage &image, VkFormat format) {
	VkImageViewCreateInfo createInfo = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = image,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = format,
		.components = {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY},
		.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1}
	};
	if (vkCreateImageView(device, &createInfo, nullptr, &imageView) != VK_SUCCESS) return false;
	return true;
}