#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>

class Application {
public:
	void init();
	void run();
	void clean();

private:
	// SDL
	SDL_Window* window = nullptr;
	void window_init();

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

	// Vulkan initialization
	void vulkan_init();
	
	void instance_init();
	void surface_init();
	void physical_device_init();
	void queue_families_init();
	void logical_device_init();
	void queue_init();
	void swapchain_init();
	void swapchain_image_init();
	void image_views_init();

	void main_loop();
	void clean_up();
};