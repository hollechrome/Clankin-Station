#include <stdio.h>
#include <stdbool.h>
#include <stdarg.h>

#ifndef EZ_HEADER_LIBRARY
#define EZ_HEADER_LIBRARY

#define EZinit(windowName, width, height, appVersion, ...) \
	EZ_DEFINE_ENGINE(); \
	EZcreateGameStruct(&gameStructure, windowName, width, height, appVersion, __VA_ARGS__)

#ifdef EZ_VULKAN_IMPLEMENTATION
#include <vulkan.h>
#endif

#define EZrun() \
	EZEZrunengine(gameStructure);

#define EZ_DEFINE_ENGINE() EZstructure gameStructure 

typedef float float3[3];
typedef float float2[2];
typedef float float4[4];
typedef float4 matrix4x4[4];
typedef float3 matrix3x3[3];
typedef float2 matrix2x2[2];

typedef struct {
	float2 pos;
	float4 color;
	float2 texCoord;
	uint32_t materialID;
} EZvertex;

typedef struct {
	
} EZ

typedef struct {
	const char* name;
	const uint32_t appVersion;
	const uint32_t engineVersion;
	uint32_t WIDTH;
	uint32_t HEIGHT;
	glfwWindow* window;
} EZinfoStruct;

typedef struct {
	uint32_t vertices_size;
	uint32_t indices_size;
	uint32_t textureCount;
	uint32_t materialCount;
	uint32_t* indices;
	EZvertex* vertices;
} EZeditables;

#ifdef EZ_VULKAN_IMPLEMENTATION

typedef struct {
	uint32_t SwapChainImagesNum;
	uint32_t graphicsIndex;
	uint32_t frameIndex;
	EZinfoStruct info;
	EZeditables edit;
	VkInstance instance;
	VkSurface surface;
	VkPhysicalDevice physicalDevice;
	VkDevice device;
	VkExtent2D swapChainExtent;
	// IMAGES
	VkImage* swapChainImages;
	VkImage* textureImages;
	// IMAGEVIEWS
	VkImageView* swapChainImageViews;
	VkImageView* textureImageViews;
	VkSampler textureSampler;
	VkSwapchainKHR swapChain;
	VkSurfaceFormatKHR swapChainSurfaceFormat;
	VkPresentModeKHR swapChainPresentMode;
	VkDescriptorSetLayout descriptorSetLayout;
	VkPipelineLayout pipelineLayout;
	VkPipeline graphicsPipeline;
	VkCommandPool commandPool;
	VkQueue graphicsQueue;
	// BUFFERS
	VkBuffer attributeBuffer;
	// DEVICE MEMORY
	VkDeviceMemory vertexBufferMemory;
	VkDeviceMemory indexBufferMemory;
	VkDeviceMemory* textureImageMemory;
	VkDescriptorPool descriptorPool;
	VkDescriptorSet* descriptorSets;
	VkDescriptorImageInfo* imageInfos;
	VkCommandBuffer* commandBuffers;
	// SEMAPHORES
	VkSemaphores* presentCompleteSemaphores;
	VkSemaphores* renderFinishedSemaphores;
	VkFence* inFlightFences;
} EZvkStructure;

#endif

typedef union {
	void* blank;
#ifdef EZ_VULKAN_IMPLEMENTATION
	EZvkStructure vulkan;
#endif			
} EZstructure;

typedef enum {
	EZ_API_NONE = 0x00,
	EZ_API_VULKAN13 = 0x01
} EZ_apis;

void EZcreateGameStructure(EZstructure* gameStructure, const char* windowName, size_t width, size_t height, size_t appVersion, ...);

#ifdef EZ_VULKAN_IMPLEMENTATION
void EZvkrunengine(EZstructure* gameStructure, void** args);
void EZvktransition_image_layout(
		VkImage transImage,
		VKImageLayout old_layout,
		VkImageLayout new_layout,
		VkAccessFlags2 src_access_mask,
		VkAccessFlags2 dst_access_mask,
		VkPipelineStageFlags2 src_stage_mask,
		VkPipelineStageFlags2 dst_stage_mask,
		VkImageAspectFlags image_aspect_flags,
		EZstructure* gameStructure
		);
void EZvkrecordCommandBuffer(uint32_t imageIndex, EZstructure* gameStructure);
void EZvkdrawFrame(EZstructure* gameStructure);
void EZvkcreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer* getBuffer, VkDeviceMemory* getBufferMemory, EZstructure* gameStructure);
bool EZvkisDeviceSuitable(VkPhysicalDevice physicalDevice);
void EZvkcleanupSwapchain(EZstructure* gameStructure);
VkFormat EZvkfindSupportedFormat(VkFormat* candidates, uint32_t candidateNum, VkImageTiling tiling, VkFormatFeatureFlags features);
void EZvkmakeSwapChainAndImageView(EZstructure* gameStructure);

#endif
#endif
