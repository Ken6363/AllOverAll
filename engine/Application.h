#include <iostream>
#include <cstring>
#include <algorithm>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <vector>
#include <array>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Vertex {
	glm::vec3 pos;
	glm::vec3 color;
	static VkVertexInputBindingDescription get_binding_description() {
		return {.binding = 0, .stride = sizeof(Vertex), .inputRate = VK_VERTEX_INPUT_RATE_VERTEX};
	}
	static std::array<VkVertexInputAttributeDescription, 2> get_attribute_descriptions() {
		return {{{.location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(Vertex, pos)},
			{.location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = offsetof(Vertex, color)}}};
	}
};

struct UniformBufferObject {
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 proj;
};

constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

class Application {
public:
	bool init();
	void run();
	void clean();

private:
	// SDL
	SDL_Window* window = nullptr;
	bool window_init();

	bool running = false;

	// Vulkan
	VkInstance instance = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;

	VkQueue graphicsQueue = VK_NULL_HANDLE;
	VkQueue presentQueue = VK_NULL_HANDLE;

	VkDevice device = VK_NULL_HANDLE;

	uint32_t graphicsQueueFamily = UINT32_MAX;
	uint32_t presentQueueFamily = UINT32_MAX;
	
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;

	VkSurfaceFormatKHR surfaceFormat{};
	VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
	VkExtent2D swapchainExtent{};

	VkImage* swapchainImages = nullptr;
	uint32_t swapchainImageCount = 0;

	VkImageView* swapchainImageViews = nullptr;

	VkShaderModule shaderModule = VK_NULL_HANDLE;
	VkPipelineShaderStageCreateInfo shaderStages[2]{};

	VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
	VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
	VkPipeline graphicsPipeline = VK_NULL_HANDLE;

	uint32_t frameIndex = 0;

	VkCommandPool commandPool = VK_NULL_HANDLE;

	VkImage textureImage = VK_NULL_HANDLE;
	VkDeviceMemory textureImageMemory = VK_NULL_HANDLE;
	VkImageView textureImageView = VK_NULL_HANDLE;

	VkBuffer vertexBuffer = VK_NULL_HANDLE;
	VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;

	VkBuffer indexBuffer = VK_NULL_HANDLE;
	VkDeviceMemory indexBufferMemory = VK_NULL_HANDLE;

	std::vector<VkBuffer> uniformBuffers;
	std::vector<VkDeviceMemory> uniformBuffersMemory;
	std::vector<void *> uniformBuffersMapped;

	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	std::vector<VkDescriptorSet> descriptorSets;

	std::vector<VkCommandBuffer> commandBuffers;

	std::vector<VkSemaphore> presentCompleteSemaphores;
	std::vector<VkSemaphore> renderFinishedSemaphores;
	std::vector<VkFence> inFlightFences;

	// Vulkan initialization
	bool vulkan_init();
	
	bool instance_init();
	bool surface_init();
	bool physical_device_init();
	bool queue_families_init();
	bool logical_device_init();
	bool queue_init();
	bool swapchain_init();
	bool swapchain_image_init();
	bool image_views_init();
	bool shader_modules_init();
	bool shader_stages_init();
	bool descriptor_set_layout_init();
	bool graphics_pipeline_init();
	bool command_pool_init();
	bool texture_image_init();
	bool texture_image_view_init();
	bool vertex_buffer_init();
	bool index_buffer_init();
	bool uniform_buffers_init();
	bool descriptor_pool_init();
	bool descriptor_sets_init();
	bool command_buffers_init();
	bool sync_objects_init();

	// main loop
	void main_loop();

	bool draw_frame();
	bool command_buffer_record(uint32_t imageIndex);

	// clean up
	void clean_up();

	// abstracted funtions
	bool shader_module_create(const char *filepath, VkShaderModule &shaderModule);
	uint32_t find_memory_type(uint32_t typeFilter, VkMemoryPropertyFlags properties);
	bool recreate_swapchain();
	void cleanup_swapchain();
	void transition_image_layout(
		VkCommandBuffer commandBuffer, VkImage image,
		VkImageLayout oldLayout, VkImageLayout newLayout,
		VkAccessFlags2 srcAccessMask, VkAccessFlags2 dstAccessMask,
		VkPipelineStageFlags2 srcStageMask, VkPipelineStageFlags2 dstStageMask,
		VkImageAspectFlags aspectMask
	);
	bool create_buffer(
		VkBuffer &buffer, VkDeviceMemory &bufferMemory, VkDeviceSize size,
		VkBufferUsageFlags usage, VkMemoryPropertyFlags properties
	);
	bool copy_buffer(VkBuffer &srcBuffer, VkBuffer &dstBuffer, VkDeviceSize size);
	void update_uniform_buffer(uint32_t currentImage);
	bool create_image(
		VkImage &image, VkDeviceMemory &imageMemory,
		uint32_t width, uint32_t height,
		VkFormat format, VkImageTiling tiling,
		VkImageUsageFlags usage, VkMemoryPropertyFlags properties
	);
	bool begin_single_command(VkCommandBuffer &commandBuffer);
	bool end_single_command(VkCommandBuffer &commandBuffer);
	void copy_buffer_to_image(VkCommandBuffer &commandBuffer, VkBuffer &buffer, VkImage &image, uint32_t width, uint32_t height);
	bool create_image_view(VkImageView &imageView, VkImage &image, VkFormat format);
};