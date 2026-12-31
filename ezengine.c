#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GLFW/glfw3.h>
#include <vulkan.h>
#include "ezengine.h"

void (*EZEZrunengine)(EZstructure gameStructure);

#ifdef EZ_VULKAN_IMPLEMENTATION
#define EZvulkan gameStructure->vulkan
void EZvkrunengine(EZstructure* gameStructure, void** args) {
	EZvulkan.imageInfos = (VkDescriptorImageInfo*)args[0];
	EZvulkan.swapChainPresentMode = VK_PRESENT_MODE_FIFO_KHR;
	uint32_t graphicsIndex = 0;
	// # createAppInfo //
	VkApplicationInfo appinfo = {};
	appinfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appinfo.pApplicationName = EZvulkan.info.name;
	appinfo.applicationVersion = EZvulkan.info.appVersion;
	appinfo.pEngineName = "ClankinEngine";
	appinfo.engineVersion = EZvulkan.info.engineVersion;
	appinfo.apiVersion = VK_API_VERSION_1_4;
	appinfo.pNext = NULL;

	printf("IVK | INITAPPINFO\n");
	
	VkResult result = VK_SUCCESS;
	uint32_t vulkanExtensionCount = 0;
	bool returningResult = true;	
	// # requiredLayers //
	
	const char** requiredLayers = NULL;
	
	requiredLayers = validationLayer; // Code this validation layer later

	result = vkEnumerateInstanceLayerProperties(&vulkanExtensionCount, NULL);

	if (result != VK_SUCCESS) {
		printf("Failed to enumerated instance layers count\n");
		return;
	}
	
	VkLayerProperties* layerProperties = (VkLayerProperties*) malloc(sizeof(VkLayerProperties) * vulkanExtensionCount);

	result = vkEnumerateInstanceLayerProperties(&vulkanExtensionCount, layerProperties);

	for (uint32_t i = 0; i < RequiredValidationCount; ++i) {
		returningResult = true;
		printf("IVK | loop %d for %s\n", i, requiredLayers[i]);
		for (uint32_t j = 0; j < vulkanExtensionCount; j++) {
			if (strcmp(layerProperties[j].layerName, requiredLayers[i]) == 0) {
				returningResult = false;
				break;
			}
		}

		if (returningResult == true) {
			printf("Required Layer not supported: %s\n", requiredLayers[i]);
			return;
		}
	}


	// # requiredExtensions //
	uint32_t glfwExtensionCount = 0;
	const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
	
	const char** allExtensions = (const char**) malloc((glfwExtensionCount + 1) * sizeof(const char*));
	
	memcpy(allExtensions, glfwExtensions, glfwExtensionCount * sizeof(const char*));

	allExtensions[glfwExtensionCount] = "VK_EXT_debug_utils";

	vulkanExtensionCount = 0;
	
	result = vkEnumerateInstanceExtensionProperties(NULL, &vulkanExtensionCount, NULL);
	if (result != VK_SUCCESS) {
		printf("Unsuccessful enumerating\n");
		return;
	};
	
	if (glfwExtensionCount == 0) {
		printf("No extensions found\n");
		return;
	}

	printf("IVK | INITGLFWEXTENSIONS\n");

	VkExtensionProperties* extensionProperties = (VkExtensionProperties*) malloc(sizeof(VkExtensionProperties) * vulkanExtensionCount);
	
	printf("IVK | Made measure to make memory allocation\n");
	
	result = vkEnumerateInstanceExtensionProperties(NULL, &vulkanExtensionCount, extensionProperties);
	
	printf("IVK | Enumerated Instance Extension Properties\n");
	
	returningResult = false;
	
	if (result == VK_SUCCESS) {
		printf("%d\n", glfwExtensionCount);
		for (uint32_t i = 0; i < (glfwExtensionCount + 1); ++i) {
			printf("IVK::CHECK | BEFORE \n");
			returningResult == true;
			for (uint32_t j = 0; j < vulkanExtensionCount; j++) {
				if (strcmp(allExtensions[i], extensionProperties[j].extensionName) == 0) {
					returningResult == false;
					break;
				}
			}
			printf("IVK::CHECK | Looped %d for %s\n", i, allExtensions[i]);
			if (returningResult == true) {
				printf("Required GLFW extension not supported: %s\n", allExtensions[i]);
				return;
			}
		}
	}

	free(extensionProperties);
	
	printf("IVK | INITEXTENSIONCHECK\n");

	// # InstanceCreateInfo //
	
	VkInstanceCreateInfo createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;

	printf("IVK | created instance createInfo\n");

	createInfo.pApplicationInfo = &appinfo;
	printf("IVK | applied appInfo\n");

	createInfo.enabledLayerCount = 1;
	createInfo.ppEnabledLayerNames = validationLayer;
	createInfo.enabledExtensionCount = glfwExtensionCount + 1;
	createInfo.ppEnabledExtensionNames = allExtensions;


	printf("IVK | INSTANCE APPLYING\n");

	result = vkCreateInstance(&createInfo, NULL, &EZvulkan.instance);

	if (result != VK_SUCCESS) {
		if (result == VK_ERROR_EXTENSION_NOT_PRESENT) {
			printf("Extension is not present\n");
		}
		if (result == VK_ERROR_INCOMPATIBLE_DRIVER) {
			printf("Incompatible driver\n");
		}
		if (result == VK_ERROR_INITIALIZATION_FAILED) {
			printf("INIT FAILED\n");
		}
		if (result == VK_ERROR_UNKNOWN) {
			printf("UNKNOWN\n");
		}
		if (result == VK_ERROR_LAYER_NOT_PRESENT) {
			printf("LAYER NOT PRESENT\n");
		}
		printf("Couldn't create instance\n");
		return;
	}
		
	// Set up debugger to check for errors internally in vulkan

	printf("Vulkan init along with INITINSTANCE\n");
	
	free(allExtensions);
	free(layerProperties);

	{
		if (glfwCreateWindowSurface(EZvulkan.instance, EZvulkan.info.window, NULL, &EZvulkan.surface) != 0) {
			puts("failed to create surface");
			return;
		}
	}


	{	
		uint32_t PhysicalDeviceCount;
		VkResult result = vkEnumeratePhysicalDevices(EZvulkan.instance, &PhysicalDeviceCount, NULL);
		if (result != VK_SUCCESS) {
			puts("Cannot enumerate physical devices");
			return;
		}
		
		puts("IVK | passed enumerating");
			
		if (PhysicalDeviceCount == 0) {
			fprintf(stderr, "IVK | No devices\n");
			return;
		}

		VkPhysicalDevice* physicalDevices = (VkPhysicalDevice*) malloc(sizeof(VkPhysicalDevice) * PhysicalDeviceCount);
		
		result = vkEnumeratePhysicalDevices(EZvulkan.instance, &PhysicalDeviceCount, physicalDevices);

		if (result != VK_SUCCESS) {
			puts("Cannot put in physical devices, no devices found for Vulkan support");
			return;
		}

		for (uint32_t i = 0; i < PhysicalDeviceCount; i++) {
			if (EZisDeviceSuitable(physicalDevices[i])) { // Need the isDeviceSuitable() function
				EZvulkan.physicalDevice = physicalDevices[i];
				puts("device suitable");
				break;	
			}
		}
		free(physicalDevices);
	}

			
	{
		uint32_t queueFamilyNumProperties = 0;

		vkGetPhysicalDeviceQueueFamilyProperties(EZvulkan.physicalDevice, &queueFamilyNumProperties, NULL);

		VkQueueFamilyProperties* queueFamilyProperties = (VkQueueFamilyProperties*) malloc(sizeof(VkQueueFamilyProperties) * queueFamilyNumProperties);
		
		vkGetPhysicalDeviceQueueFamilyProperties(EZvulkan.physicalDevice, &queueFamilyNumProperties, queueFamilyProperties);		
		
		for (VkBool32 IsSurfaceSupported = false; EZvulkan.graphicsIndex < queueFamilyNumProperties; EZvulkan.graphicsIndex++) {
			vkGetPhysicalDeviceSurfaceSupportKHR(EZvulkan.physicalDevice, EZvulkan.graphicsIndex, EZvulkan.surface, &IsSurfaceSupported);
			if (((queueFamilyProperties[graphicsIndex].queueFlags & VK_QUEUE_GRAPHICS_BIT) != (VkQueueFlags)(0)) && IsSurfaceSupported) {
				break;
			}
			if (graphicsIndex == (queueFamilyNumProperties - 1)) {
				EZvulkan.graphicsIndex = ~0;
			}
		}
		
		if (EZvulkan.graphicsIndex == ~0) {
			puts("graphicsIndex == ~0");
			return;
		}

		float queuePriority = 0.5f;

		VkDeviceQueueCreateInfo deviceQueueCreateInfo = {};
		deviceQueueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		deviceQueueCreateInfo.queueFamilyIndex = EZvulkan.graphicsIndex;
		deviceQueueCreateInfo.queueCount = 1;
		deviceQueueCreateInfo.pQueuePriorities = &queuePriority;
		
		VkPhysicalDeviceExtendedDynamicStateFeaturesEXT PDextendedDynamicFeatures = {};
		PDextendedDynamicFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT;
		PDextendedDynamicFeatures.pNext = NULL;

		VkPhysicalDeviceVulkan11Features PDVulkan11Features = {};
		PDVulkan11Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
		PDVulkan11Features.pNext = &PDextendedDynamicFeatures;

		VkPhysicalDeviceVulkan13Features PDVulkan13Features = {};
		PDVulkan13Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
		PDVulkan13Features.pNext = &PDVulkan11Features;

		VkPhysicalDeviceFeatures2 PDfeatures2 = {};
		PDfeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
		PDfeatures2.pNext = &PDVulkan13Features;

		vkGetPhysicalDeviceFeatures2(EZvulkan.physicalDevice, &PDfeatures2);

		PDVulkan11Features.shaderDrawParameters = true;
		PDVulkan13Features.dynamicRendering = true;
		PDextendedDynamicFeatures.extendedDynamicState = true;
		PDfeatures2.features.samplerAnisotropy = true;	

		const char* requiredExtensions[] = {"VK_KHR_swapchain"};

		VkDeviceCreateInfo deviceCreateInfo = {};
		deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
		deviceCreateInfo.pNext = &PDfeatures2;
		deviceCreateInfo.queueCreateInfoCount = 1;
		deviceCreateInfo.pQueueCreateInfos = &deviceQueueCreateInfo;
		deviceCreateInfo.enabledExtensionCount = 1;
		deviceCreateInfo.ppEnabledExtensionNames = requiredExtensions;

		vkCreateDevice(EZvulkan.physicalDevice, &deviceCreateInfo, NULL, &EZvulkan.device);
		vkGetDeviceQueue(EZvulkan.device, EZvulkan.graphicsIndex, 0, &EZvulkan.graphicsQueue);
	
		free(queueFamilyProperties);
	}

	EZvkmakeSwapChainAndImageView(&gameStructure);

		
	{	
		VkDescriptorSetLayoutBinding bindings[] = {
			{
				.binding = 0,
				.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
				.descriptorCount = 1,
				.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
			},
			{
				.binding = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
				.descriptorCount = EZvulkan.edit.textureCount,
				.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
			}
		};
		VkDescriptorSetLayoutCreateInfo layoutInfo = {
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
			.bindingCount = 2,
			.pBindings = bindings
		};
		vkCreateDescriptorSetLayout(EZvulkan.device, &layoutInfo, NULL, &EZvulkan.descriptorSetLayout);
	}
	
	// UI pipeline bind
	{	
		/*puts("memory copied");

		VkShaderModuleCreateInfo smCreateInfo = {};
		smCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;

		smCreateInfo.codeSize =	spirv_file_size;
		smCreateInfo.pCode = spirv_file;
		
		VkShaderModule shaderModule = VK_NULL_HANDLE;
		vkCreateShaderModule(device, &smCreateInfo, NULL, &shaderModule);
		*/	// Create the SPIR-V example file
		char UIshaderCode[] = uiShaderCodeMacro;
		VkShaderModuleCreateInfo smCreateInfo = {
			.sType = VK_STRUCTURE_SHADER_MODULE_CREATE_INFO,
			.codeSize = sizeof(UIshaderCode),
			.pCode = UIshaderCode	
		};
		VkShaderModule shaderModule = VK_NULL_HANDLE;
		vkCreateShaderModule(EZvulkan.device, &smCreateInfo, &shaderModule);

		puts("created shader module");
		
		VkPipelineShaderStageCreateInfo vertShaderStageInfo = {}
		vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
		vertShaderStageInfo.module = shaderModule;
		vertShaderStageInfo.pName = "vertMain";

		VkPipelineShaderStageCreateInfo fragShaderStageInfo = {};
		fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragShaderStageInfo.module = shaderModule;
		fragShaderStageInfo.pName = "fragMain";

		VkPipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};
		VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
		
		VkPipelineDynamicStateCreateInfo dynamicState = {};
		dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamicState.dynamicStateCount = 2;
		dynamicState.pDynamicStates = dynamicStates;
		
		VkVertexInputBindingDescription bindingDescription = {.binding = 0, .stride = sizeof(EZvertex), .inputRate = VK_VERTEX_INPUT_RATE_VERTEX}; // Get the binding descriptions
		VkVertexInputAttributeDescription* attributeDescriptions = {
			{.location = 0, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(EZUIvertex, pos)},
			{.location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32A32_SFLOAT, .offset = offsetof(EZUIvertex, color)},
			{.location = 2, .binding = 0, .format = VK_FORMAT_R32G32_SFLOAT, .offset = offsetof(EZUIvertex, texCoord)},
			{.location = 3, .binding = 0, .format = VK_FORMAT_R32_UINT, .offset = offsetof(EZUIvertex, materialID)}
		}; // Get the attribute descriptions
		VkPipelineVertexInputStateCreateInfo vertexInputInfo = {};
		vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		vertexInputInfo.vertexBindingDescriptionCount = 1;
		vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
		vertexInputInfo.vertexAttributeDescriptionCount = 3; // change these probably
		vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions;	

		VkPipelineInputAssemblyStateCreateInfo inputAssembly = {};
		inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
			
		VkViewport viewport = {};
		viewport.x = 0.0f;
		viewport.y = 0.0f;
		viewport.width = EZvulkan.swapChainExtent.width;
		viewport.height = EZvulkan.swapChainExtent.height;
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		
		VkOffset2D scissorOffset2D = {};
		scissorOffset2D.x = 0;
		scissorOffset2D.y = 0;
		
		VkRect2D scissor = {scissorOffset2D, EZvulkan.swapChainExtent};
		
		VkPipelineViewportStateCreateInfo viewportState = {};
		viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportState.viewportCount = 1;
		viewportState.pViewports = &viewport;
		viewportState.scissorCount = 1;
		viewportState.pScissors = &scissor;
		
		VkPipelineRasterizationStateCreateInfo rasterizer = {};
		rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterizer.depthClampEnable = VK_FALSE;
		rasterizer.rasterizerDiscardEnable = VK_FALSE;
		rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
		rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
		rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
		rasterizer.depthBiasEnable = VK_FALSE;
		rasterizer.lineWidth = 1.0f;
		
		VkPipelineMultisampleStateCreateInfo multisampling = {};
		multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
		multisampling.sampleShadingEnable = VK_FALSE;
		
		VkPipelineColorBlendAttachmentState colorBlendAttachment = {};
		colorBlendAttachment.blendEnable = VK_TRUE;
		colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
		colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
		colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
		colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
		colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
		
		VkPipelineColorBlendStateCreateInfo colorBlending = {};
		colorBlending.logicOpEnable = VK_FALSE;
		colorBlending.logicOp = VK_LOGIC_OP_COPY;
		colorBlending.attachmentCount = 1;
		colorBlending.pAttachments = &colorBlendAttachment;
		
		VkPipelineLayoutCreateInfo pipelineLayoutInfo = {};
		pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineLayoutInfo.setLayoutCount = 1;
		pipelineLayoutInfo.pushConstantRangeCount = 0;
		pipelineLayoutInfo.pSetLayouts = &EZvulkan.descriptorSetLayout;
		
		vkCreatePipelineLayout(EZvulkan.device, &pipelineLayoutInfo, NULL, &EZvulkan.pipelineLayout);
		puts("created pipeline layout");
		
		VkPipelineDepthStencilStateCreateInfo depthStencil = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
			.depthTestEnable = VK_TRUE,
			.depthWriteEnable = VK_TRUE,
			.depthCompareOp = VK_COMPARE_OP_LESS,
			.depthBoundsTestEnable = VK_FALSE,
			.stencilTestEnable = VK_FALSE
		};

		VkPipelineRenderingCreateInfo pipelineRenderingCreateInfo = {};
		pipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
		pipelineRenderingCreateInfo.pNext = NULL;
		pipelineRenderingCreateInfo.colorAttachmentCount = 1;
		pipelineRenderingCreateInfo.pColorAttachmentFormats = &EZvulkan.swapChainSurfaceFormat.format;
		
		VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo = {};
		graphicsPipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		graphicsPipelineCreateInfo.pNext = &pipelineRenderingCreateInfo;
		graphicsPipelineCreateInfo.stageCount = 2;
		graphicsPipelineCreateInfo.pDepthStencilState = &depthStencil;
		graphicsPipelineCreateInfo.pStages = shaderStages;
		graphicsPipelineCreateInfo.pVertexInputState = &vertexInputInfo;
		graphicsPipelineCreateInfo.pInputAssemblyState = &inputAssembly;
		graphicsPipelineCreateInfo.pViewportState = &viewportState;
		graphicsPipelineCreateInfo.pRasterizationState = &rasterizer;
		graphicsPipelineCreateInfo.pMultisampleState = &multisampling;
		graphicsPipelineCreateInfo.pColorBlendState = &colorBlending;
		graphicsPipelineCreateInfo.pDynamicState = &dynamicState;
		graphicsPipelineCreateInfo.layout = EZvulkan.pipelineLayout;
		graphicsPipelineCreateInfo.renderPass = NULL;
		
		vkCreateGraphicsPipelines(EZvulkan.device, NULL, 1, &graphicsPipelineCreateInfo, NULL, &EZvulkan.graphicsPipeline);
		puts("created graphics pipelines");	
		
		vkDestroyShaderModule(EZvulkan.device, shaderModule, NULL);
	}

	{
		VkCommandPoolCreateInfo poolInfo = {};
		poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		poolInfo.queueFamilyIndex = EZvulkan.graphicsIndex;

		vkCreateCommandPool(EZvulkan.device, &poolInfo, NULL, &EZvulkan.commandPool);
	}
	
	// Vertices and Index buffer creation	
	{
		VkDeviceSize bufferSize = sizeof(EZvulkan.edit.vertices[0]) * gameStructure.edit.vertices_size;
		VkDeviceSize IndicesbufferSize = sizeof(EZvulkan.edit.indices[0]) * EZvulkan.edit.indices_size;	

		VkBuffer stagingBuffer = NULL;
		VkDeviceMemory stagingBufferMemory = NULL;

		EZcreateBuffer(bufferSize + IndicesBufferSize, 
				VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stagingBuffer, &stagingBufferMemory);
		
		void* dataVertices = NULL;
		vkMapMemory(EZvulkan.device, stagingBufferMemory, 0, bufferSize, 0, &dataVertices);
		memcpy(dataVertices, EZvulkan.edit.vertices, bufferSize);
		vkUnmapMemory(EZvulkan.device, stagingBufferMemory);

		void* dataIndices = NULL;
		vkMapMemory(EZvulkan.device, stagingBufferMemory, bufferSize, bufferSize, 0, &dataIndices);
		memcpy(dataIndices, EZvulkan.edit.indices, (size_t) bufferSize);
		vkUnmapMemory(EZvulkan.device, stagingBufferMemory);

		EZcreateBuffer(bufferSize + IndicesBufferSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, 
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &EZvulkan.attributeBuffer, &EZvulkan.attributeBufferMemory);
		// buffer creation to EZ

		EZcopyBuffer(stagingBuffer, EZvulkan.attributeBuffer, bufferSize + IndicesbufferSize);

		vkDestroyBuffer(EZvulkan.device, stagingBuffer, NULL);
		vkFreeMemory(EZvulkan.device, stagingBufferMemory, NULL);
	}

	
	/*{
		EZvulkan.uniformBuffers = (VkBuffer*) malloc(sizeof(VkBuffer) * MAX_FRAMES_IN_FLIGHT);
		EZvulkan.uniformBuffersMemory = (VkDeviceMemory*) malloc(sizeof(VkDeviceMemory) * MAX_FRAMES_IN_FLIGHT);
		EZvulkan.uniformBuffersMapped = (void**) malloc(sizeof(void*) * MAX_FRAMES_IN_FLIGHT);

		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			VkDeviceSize bufferSize = sizeof(EZperspectiveMotion);
			createBuffer(bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, 
					&EZvulkan.uniformBuffers[i], &EZvulkan.uniformBuffersMemory[i]);
			vkMapMemory(EZvulkan.device, EZvulkan.uniformBuffersMemory[i], 0, bufferSize, 0, &EZvulkan.uniformBuffersMapped[i]);
		}	
	}*/

	
	{
		VkDescriptorPoolSize poolSize[] = {
			{.type = VK_DESCRIPTOR_TYPE_SAMPLER, .descriptorCount = MAX_FRAMES_IN_FLIGHT},
			{.type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .descriptorCount = MAX_FRAMES_IN_FLIGHT}
		};
		VkDescriptorPoolCreateInfo poolInfo = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, 
			.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
			.maxSets = MAX_FRAMES_IN_FLIGHT,
			.poolSizeCount = 2,
			.pPoolSizes = poolSize
		};

		vkCreateDescriptorPool(EZvulkan.device, &poolInfo, NULL, &EZvulkan.descriptorPool);
	}


	{
		EZvulkan.descriptorSets = (VkDescriptorSet*) malloc(sizeof(VkDescriptorSetLayout) * MAX_FRAMES_IN_FLIGHT);
		VkDescriptorSetLayout* layouts = (VkDescriptorSetLayout*) malloc(sizeof(VkDescriptorSetLayout) * MAX_FRAMES_IN_FLIGHT);
		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			layouts[i] = EZvulkan.descriptorSetLayout[i];
		}
		VkDescriptorSetAllocateInfo allocInfo = {
				.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
				.descriptorPool = EZvulkan.descriptorPool,
				.descriptorSetCount = MAX_FRAMES_IN_FLIGHT,
				.pSetLayouts = layouts 
		};

		vkAllocateDescriptorSets(EZvulkan.device, &allocInfo, EZvulkan.descriptorSets);
		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			VkDescriptorImageInfo samplerInfo = {
				.sampler = EZvulkan.sampler,
				.imageView = VK_NULL_HANDLE,
				.imageLayout = VK_IMAGE_LAYOUT_UNDEFINED
			};
			VkWriteDescriptorSet descriptorWrites[] = {
				{
					.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.dstSet = EZvulkan.descriptorSets[i],
					.dstBinding = 0,
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.decriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
					.pImageInfo = &samplerInfo
				},
				{
					.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
					.dstSet = EZvulkan.descriptorSets[i],
					.dstBinding = 1,
					.dstArrayElement = 0,
					.descriptorCount = EZvulkan.edit.textureCount,
					.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
					.pImageInfo = &EZvulkan.imageInfos
				}
			};
			VkCopyDescriptorSet copyDescriptorSet = {};
			vkUpdateDescriptorSets(EZvulkan.device, 2, EZvulkan.descriptorWrites, 0, &copyDescriptorSet);
		}
	}

	{
		VkCommandBufferAllocateInfo allocInfo = {};
		allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandPool = EZvulkan.commandPool;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;
		
		EZvulkan.commandBuffers = (VkCommandBuffer*) malloc(sizeof(VkCommandBuffer) * MAX_FRAMES_IN_FLIGHT);

		vkAllocateCommandBuffers(EZvulkan.device, &allocInfo, EZvulkan.commandBuffers);
	}
	// # Create Sync Objects //
	{
		EZvulkan.presentCompleteSemaphores = (VkSemaphore*) malloc(sizeof(VkSemaphore) * MAX_FRAMES_IN_FLIGHT);
		EZvulkan.inFlightFences = (VkFence*) malloc(sizeof(VkFence) * MAX_FRAMES_IN_FLIGHT);
		EZvulkan.renderFinishedSemaphores = (VkSemaphore*) malloc(sizeof(VkSemaphore) * EZvulkan.SwapChainImagesNum);
		assert(EZvulkan.presentCompleteSemaphores != NULL && EZvulkan.renderFinishedSemaphores != NULL && EZvulkan.inFlightFences != NULL);
		VkSemaphoreCreateInfo emptySemaphoreInfo = {};
		emptySemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		for (size_t i = 0; i < EZvulkan.SwapChainImagesNum; i++) {
			vkCreateSemaphore(EZvulkan.device, &emptySemaphoreInfo, NULL, &EZvulkan.renderFinishedSemaphores[i]);
		}
		VkFenceCreateInfo fenceInfo = {};
		fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
		
		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			vkCreateSemaphore(EZvulkan.device, &emptySemaphoreInfo, NULL, &EZvulkan.presentCompleteSemaphores[i]);
			vkCreateFence(EZvulkan.device, &fenceInfo, NULL, &EZvulkan.inFlightFences[i]);
		}
	}
	
	while (!glfwWindowShouldClose(EZvulkan.info.window)) {
		glfwPollEvents();
		EZvkdrawFrame(&gameStructure);
	}

	vkDeviceWaitIdle(EZvulkan.device);
	
	vkDestroySampler(EZvulkan.device, EZvulkan.textureSampler, NULL);
	
	for (size_t i = 0; i < EZvulkan.edit.textureCount; i++) {
		vkDestroyImage(EZvulkan.device, EZvulkan.textureImage[i], NULL);
		vkDestroyImageView(EZvulkan.device, EZvulkan.textureImageView[i], NULL);
		vkFreeMemory(EZvulkan.device, EZvulkan.textureImageMemory[i], NULL);
	}
	vkDestroyBuffer(EZvulkan.device, EZvulkan.vertexBuffer, NULL);
	vkDestroyBuffer(EZvulkan.device, EZvulkan.indexBuffer, NULL); 
	vkFreeDescriptorSets(EZvulkan.device, EZvulkan.descriptorPool, MAX_FRAMES_IN_FLIGHT, EZvulkan.descriptorSets);
	vkDestroyDescriptorSetLayout(EZvulkan.device, EZvulkan.descriptorSetLayout, NULL);
	vkDestroyDescriptorPool(EZvulkan.device, EZvulkan.descriptorPool, NULL);
	EZvkcleanupSwapchain(&gameStructure);
	for (uint32_t i = 0; i < SwapChainImagesNum; i++) {
		vkDestroySemaphore(EZvulkan.device, EZvulkan.renderFinishedSemaphores[i], NULL);
	}
	puts("between loops");
	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		vkDestroySemaphore(EZvulkan.device, EZvulkan.presentCompleteSemaphores[i], NULL);
		vkDestroyFence(EZvulkan.device, EZvulkan.inFlightFences[i], NULL);
	}
	vkDestroyCommandPool(EZvulkan.device, EZvulkan.commandPool, NULL);

	vkDestroyPipeline(EZvulkan.device, EZvulkan.graphicsPipeline, NULL);
	vkDestroyPipelineLayout(EZvulkan.device, EZvulkan.pipelineLayout, NULL);
	vkDestroySurfaceKHR(EZvulkan.instance, EZvulkan.surface, NULL); 
	vkFreeMemory(EZvulkan.device, EZvulkan.vertexBufferMemory, NULL);
	vkFreeMemory(EZvulkan.device, EZvulkan.indexBufferMemory, NULL);
	vkDestroyDevice(EZvulkan.device, NULL);
	vkDestroyInstance(EZvulkan.instance, NULL);
	puts("clean 2");
	glfwDestroyWindow(EZvulkan.info.window);

	glfwTerminate();
}
// END OF VULKAN INIT MADNESS

void EZvkbeginSingleTimeCommands(VkCommandBuffer *commandBuffer, EZstructure* gameStructure) {
	VkCommandBufferAllocateInfo allocInfo = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = EZvulkan.commandPool,
		.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = 1
	};

	VkCommandBufferBeginInfo beginInfo = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT	
	};
	vkBeginCommandBuffer(*commandBuffer, &beginInfo);
}

void EZvkendSingleTimeCommands(VkCommandBuffer *commandBuffer, EZstructure* gameStructure) {
	vkEndCommandBuffer(*commandBuffer);

	VkSubmitInfo submitInfo = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = commandBuffer};
	vkQueueSubmit(EZvulkan.graphicsQueue, 1, &submitInfo, NULL);
	vkQueueWaitIdle(EZvulkan.graphicsQueue);
}

void EZvkcopyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size) {
	puts("copying buffer");
	VkCommandBufferAllocateInfo allocInfo = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = commandPool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1};
	VkCommandBuffer commandCopyBuffer = NULL;
	vkAllocateCommandBuffers(device, &allocInfo, &commandCopyBuffer);
		
	puts("finished allocation");
	
	EZvkbeginSingleTimeCommands(&commandCopyBuffer);

	puts("Begined command buffer");	

	VkBufferCopy bufferCopy = {.srcOffset = 0, .dstOffset = 0, .size = size};
	vkCmdCopyBuffer(commandCopyBuffer, srcBuffer, dstBuffer, 1, &bufferCopy);	

	EZvkendSingleTimeCommands(&commandCopyBuffer);
}

void EZcreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer* getBuffer, VkDeviceMemory* getBufferMemory) {
	VkBufferCreateInfo bufferInfo = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = size, .usage = usage, .sharingMode = VK_SHARING_MODE_EXCLUSIVE};
	VkBuffer buffer = NULL;
	vkCreateBuffer(device, &bufferInfo, NULL, &buffer);
      	VkMemoryRequirements memRequirements = {};
	vkGetBufferMemoryRequirements(device, buffer, &memRequirements);
	VkMemoryAllocateInfo memoryAllocateInfo = {
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize = memRequirements.size,
		.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties)
	};
	
	VkDeviceMemory bufferMemory = NULL;

	vkAllocateMemory(device, &memoryAllocateInfo, NULL, &bufferMemory);
	vkBindBufferMemory(device, buffer, bufferMemory, 0);

	*getBuffer = buffer;
	*getBufferMemory = bufferMemory;
}

void EZvktransition_image_layout(
		VkImage transimage,
		VkImageLayout old_layout,
		VkImageLayout new_layout,
		VkAccessFlags2 src_access_mask,
		VkAccessFlags2 dst_access_mask,
		VkPipelineStageFlags2 src_stage_mask,
		VkPipelineStageFlags2 dst_stage_mask,
		VkImageAspectFlags image_aspect_flags,
		EZstructure* gameStructure
		) {
	VkImageMemoryBarrier2 barrier = {};
	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
	barrier.srcStageMask = src_stage_mask;
	barrier.srcAccessMask = src_access_mask;
	barrier.dstStageMask = dst_stage_mask;
	barrier.dstAccessMask = dst_access_mask;
	barrier.oldLayout = old_layout;
	barrier.newLayout = new_layout;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = transimage;
	barrier.subresourceRange.aspectMask = image_aspect_flags;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = 1;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = 1;

	VkDependencyInfo dependency_info = {};
	dependency_info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
	dependency_info.imageMemoryBarrierCount = 1;
	dependency_info.pImageMemoryBarriers = &barrier;

	vkCmdPipelineBarrier2(EZvulkan.commandBuffers[EZvulkan.frameIndex], &dependency_info);
}

void EZvkrecordCommandBuffer(uint32_t imageIndex, EZstructure* gameStructure) {
	
	VkCommandBuffer commandBuffer = EZvulkan.commandBuffers[EZvulkan.frameIndex];
	VkCommandBufferBeginInfo beginInfo = {};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

	vkBeginCommandBuffer(commandBuffer, &beginInfo);

	EZtransition_image_layout(
				EZvulkan.swapChainImages[imageIndex],
				VK_IMAGE_LAYOUT_UNDEFINED,
				VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
				VK_ACCESS_2_NONE_KHR,
				VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
				VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
				VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
				VK_IMAGE_ASPECT_COLOR_BIT,
				&gameStructure
			);
	
	VkClearColorValue clearColorVal = { .float32 = {0.0f,  0.0f, 0.0f, 1.0f} };
	VkClearValue clearColor;
	clearColor.color = clearColorVal;

	VkRenderingAttachmentInfo attachmentInfo = {};
	attachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	attachmentInfo.imageView = EZvulkan.swapChainImageViews[imageIndex];
	attachmentInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	attachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	attachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	attachmentInfo.clearValue = clearColor;	

	VkRenderingInfo renderingInfo = {.renderArea = {.offset = {0, 0}, .extent = EZvulkan.swapChainExtent}};
	renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	renderingInfo.layerCount = 1;
	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachments = &attachmentInfo;
	
	vkCmdBeginRendering(commandBuffer, &renderingInfo);
	vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, EZvulkan.graphicsPipeline);
	
	VkDeviceSize theDeviceSize[] = {0};
	vkCmdBindVertexBuffers(commandBuffer, 0, 1, &EZvulkan.attributeBuffer, theDeviceSize);
	vkCmdBindIndexBuffer(commandBuffer, EZvulkan.attributeBuffer, EZvulkan.edit.vertices_size * sizeof(EZvertex), VK_INDEX_TYPE_UINT32);

	VkViewport settingViewport = {0.0f, 0.0f, (float)(EZvulkan.swapChainExtent.width), (float)(EZvulkan.swapChainExtent.height), 0.0f, 1.0f};
	vkCmdSetViewport(commandBuffer, 0, 1, &settingViewport);
	
	VkOffset2D settingOffset2D = {0, 0};
	VkRect2D settingRect2D = {settingOffset2D, EZvulkan.swapChainExtent};
	vkCmdSetScissor(commandBuffer, 0, 1, &settingRect2D);
	
	vkCmdBindDescriptorSets(EZvulkan.commandBuffers[frameIndex], VK_PIPELINE_BIND_POINT_GRAPHICS, EZvulkan.pipelineLayout, 0, 1, &EZvulkan.descriptorSets[frameIndex], 0, NULL);

	vkCmdDrawIndexed(commandBuffer, EZvulkan.edit.indices_size, 1, 0, 0, 0);
	// vkCmdDraw(commandBuffer, VERTICES_DEF_SIZE, 1, 0, 0);

	vkCmdEndRendering(commandBuffer);

	EZtransition_image_layout(
			EZvulkan.swapChainImages[imageIndex],
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			VK_ACCESS_2_NONE_KHR,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
			VK_IMAGE_ASPECT_COLOR_BIT,
			&gameStructure
		);
	
	vkEndCommandBuffer(commandBuffer);
}

void EZvkdrawFrame(EZstructure* gameStructure) {
	
	VkResult fenceResult = vkWaitForFences(EZvulkan.device, 1, &EZvulkan.inFlightFences[EZvulkan.frameIndex], VK_TRUE, UINT64_MAX);
	if (fenceResult != VK_SUCCESS) {
		puts("failed to wait for fence!");
		exit(EXIT_FAILURE);
	}
	vkResetFences(EZvulkan.device, 1, &EZvulkan.inFlightFences[EZvulkan.frameIndex]);
	uint32_t imageIndex = 0;
	VkResult acquireResult = vkAcquireNextImageKHR(EZvulkan.device, EZvulkan.swapChain, UINT64_MAX, EZvulkan.presentCompleteSemaphores[EZvulkan.frameIndex], NULL, &imageIndex);
	
	if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR) {
		appState.framebufferResized = false;
		EZvkrecreateSwapChain(&gameStructure);
		return;	
	}
	if (acquireResult != VK_SUCCESS && acquireResult != VK_SUBOPTIMAL_KHR) {
		assert(acquireResult == VK_TIMEOUT || acquireResult == VK_NOT_READY);
		puts("failed to acquire swap chain images");
		exit(0);
	}

	vkResetFences(EZvulkan.device, 1, &EZvulkan.inFlightFences[EZvulkan.frameIndex]);
	vkResetCommandBuffer(EZvulkan.commandBuffers[EZvulkan.frameIndex], 0);

	EZvkrecordCommandBuffer(imageIndex);
	VkPipelineStageFlags waitDestinationStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	VkSubmitInfo submitInfo = {};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = &EZvulkan.presentCompleteSemaphores[EZvulkan.frameIndex];
	submitInfo.pWaitDstStageMask = &EZvulkan.waitDestinationStageMask;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &EZvulkan.commandBuffers[EZvulkan.frameIndex];
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = &EZvulkan.renderFinishedSemaphores[imageIndex];

	vkQueueSubmit(EZvulkan.graphicsQueue, 1, &submitInfo, EZvulkan.inFlightFences[EZvulkan.frameIndex]);

	VkPresentInfoKHR presentInfoKHR = {};
	presentInfoKHR.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfoKHR.waitSemaphoreCount = 1;
	presentInfoKHR.pWaitSemaphores = &EZvulkan.renderFinishedSemaphores[EZvulkan.imageIndex];
	presentInfoKHR.swapchainCount = 1;
	presentInfoKHR.pSwapchains = &EZvulkan.swapChain;
	presentInfoKHR.pImageIndices = &EZvulkan.imageIndex;
	presentInfoKHR.pResults = NULL;

	acquireResult = vkQueuePresentKHR(EZvulkan.graphicsQueue, &presentInfoKHR);
	
	if ((acquireResult == VK_SUBOPTIMAL_KHR) || (acquireResult == VK_ERROR_OUT_OF_DATE_KHR)) {
		EZvkrecreateSwapChain(&gameStructure);
	} else {
		assert(acquireResult == VK_SUCCESS);
	}

	frameIndex = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
}

void EZvkcreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer* getBuffer, VkDeviceMemory* getBufferMemory, EZstructure* gameStructure) {
	VkBufferCreateInfo bufferInfo = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = size, .usage = usage, .sharingMode = VK_SHARING_MODE_EXCLUSIVE};
	VkBuffer buffer = NULL;
	vkCreateBuffer(EZvulkan.device, &bufferInfo, NULL, &buffer);
      	VkMemoryRequirements memRequirements = {};
	vkGetBufferMemoryRequirements(EZvulkan.device, buffer, &memRequirements);
	VkMemoryAllocateInfo memoryAllocateInfo = {
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize = memRequirements.size,
		.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties)
	};
	
	VkDeviceMemory bufferMemory = NULL;

	vkAllocateMemory(EZvulkan.device, &memoryAllocateInfo, NULL, &bufferMemory);
	vkBindBufferMemory(EZvulkan.device, buffer, bufferMemory, 0);

	*getBuffer = buffer;
	*getBufferMemory = bufferMemory;
}

void EZvkrecreateSwapChain(EZstructure* gameStructure) {
	int __WIDTH = 0;
	int __HEIGHT = 0;
	glfwGetFramebufferSize(window, &__WIDTH, &__HEIGHT);
	while ((__WIDTH == 0 || __HEIGHT == 0) && !glfwWindowShouldClose(window)) {
		glfwGetFramebufferSize(window, &__WIDTH, &__HEIGHT);
		glfwWaitEvents();
	}
	if (glfwWindowShouldClose(window)) {
		return;
	}

	vkDeviceWaitIdle(EZvulkan.device);
	EZcleanupSwapChain(&gameStructure);

	makeSwapChainAndImageView(&gameStructure);
}

bool EZvkisDeviceSuitable(VkPhysicalDevice physicalDevice) {
	VkPhysicalDeviceProperties deviceProperties = {};
	vkGetPhysicalDeviceProperties(physicalDevice, &deviceProperties);

	bool supportsVulkan1_3 = deviceProperties.apiVersion >= VK_API_VERSION_1_3;
	
	bool supportsGraphics = false;
	uint32_t queueFamilyNumProperties = 0;
	
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyNumProperties, NULL);

	VkQueueFamilyProperties* queueFamilyProperties = (VkQueueFamilyProperties*) malloc(sizeof(VkQueueFamilyProperties) * queueFamilyNumProperties);

	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyNumProperties, queueFamilyProperties);
	
	for (uint32_t i = 0; i < queueFamilyNumProperties; i++) {
		if (!!(queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
			supportsGraphics = true;
			break;
		}
	}
	
	if (!supportsGraphics) {
		return false;
	}

	uint32_t deviceExtensionNumProperties = 0;

	vkEnumerateDeviceExtensionProperties(physicalDevice, NULL, &deviceExtensionNumProperties, NULL);
	
	VkExtensionProperties* DeviceExtensionProperties = (VkExtensionProperties*) malloc(sizeof(VkExtensionProperties) * deviceExtensionNumProperties);

	vkEnumerateDeviceExtensionProperties(physicalDevice, NULL, &deviceExtensionNumProperties, DeviceExtensionProperties);

	bool supportsAllRequiredExtensions = false;
	
	for (uint32_t i = 0; i < deviceExtensionNumProperties; i++) {
		if (strcmp(DeviceExtensionProperties[i].extensionName, "VK_KHR_swapchain") == 0) {
			supportsAllRequiredExtensions = true;
			break;
		}
	}
	
	VkPhysicalDeviceExtendedDynamicStateFeaturesEXT extendedDynamicStateFeatures = {};
	extendedDynamicStateFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT;
	extendedDynamicStateFeatures.pNext = NULL;

	VkPhysicalDeviceVulkan13Features vulkan13FeaturesPD = {};
	vulkan13FeaturesPD.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
	vulkan13FeaturesPD.pNext = &extendedDynamicStateFeatures;

	VkPhysicalDeviceVulkan11Features vulkan11FeaturesPD = {};
	vulkan11FeaturesPD.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
	vulkan11FeaturesPD.pNext = &vulkan13FeaturesPD;

	VkPhysicalDeviceFeatures2 physicalDeviceFeatures2 = {};
	physicalDeviceFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	physicalDeviceFeatures2.pNext = &vulkan11FeaturesPD;
	
	vkGetPhysicalDeviceFeatures2(physicalDevice, &physicalDeviceFeatures2);

	bool supportsRequiredFeatures = extendedDynamicStateFeatures.extendedDynamicState && vulkan13FeaturesPD.dynamicRendering && vulkan11FeaturesPD.shaderDrawParameters 
		&& physicalDeviceFeatures2.features.samplerAnisotropy;

	printf("V1.3: %d supports graphics: %d supports all required extensions: %d supports required features %d\n", supportsVulkan1_3, supportsGraphics, supportsAllRequiredExtensions, supportsRequiredFeatures);

void EZvkcleanupSwapchain(EZstructure* gameStructure) {
	for (uint32_t i = 0; i < EZvulkan.SwapChainImagesNum; i++) {
		if (EZvulkan.swapChainImageViews[i] != VK_NULL_HANDLE) {
			vkDestroyImageView(EZvulkan.device, EZvulkan.swapChainImageViews[i], NULL);
		}
	}
	if (EZvulkan.swapChainImageViews != NULL) {
		free(EZvulkan.swapChainImageViews);
		EZvulkan.swapChainImageViews = NULL;
	}
	
	if (EZvulkan.swapChain != VK_NULL_HANDLE) {
		vkDestroySwapchainKHR(EZvulkan.device, EZvulkan.swapChain, NULL);
		EZvulkan.swapChain = NULL;
	}
}

VkFormat EZvkfindSupportedFormat(VkFormat* candidates, uint32_t candidateNum, VkImageTiling tiling, VkFormatFeatureFlags features) {
	for (unsigned i = 0; i < candidateNum; i++) {
		VkFormatProperties props;
		vkGetPhysicalDeviceFormatProperties(physicalDevice, candidates[i], &props);

		if (((tiling == VK_IMAGE_TILING_LINEAR) && ((props.linearTilingFeatures & features) == features)) ||
				((tiling == VK_IMAGE_TILING_OPTIMAL) && ((props.optimalTilingFeatures & features) == features)))
		{
			return candidates[i];
		}
	}

	puts("error failed to find supported format");
	exit(EXIT_FAILURE);
}

void EZvkmakeSwapChainAndImageView(EZstructure* gameStructure) {
	{
		VkSurfaceCapabilitiesKHR surfaceCapabilities = {};
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(EZvulkan.physicalDevice, EZvulkan.surface, &surfaceCapabilities);
		
		uint32_t availableFormatNumber = 0;
		
		vkGetPhysicalDeviceSurfaceFormatsKHR(EZvulkan.physicalDevice, EZvulkan.surface, &availableFormatNumber, NULL);

		VkSurfaceFormatKHR* availableFormats = (VkSurfaceFormatKHR*) malloc(sizeof(VkSurfaceFormatKHR) * availableFormatNumber);

		vkGetPhysicalDeviceSurfaceFormatsKHR(EZvulkan.physicalDevice, EZvulkan.surface, &availableFormatNumber, availableFormats);
		
		uint32_t availablePresentModeNum = 0;

		vkGetPhysicalDeviceSurfacePresentModesKHR(EZvulkan.physicalDevice, EZvulkan.surface, &availablePresentModeNum, NULL);

		VkPresentModeKHR* availablePresentModes = (VkPresentModeKHR*) malloc(sizeof(VkPresentModeKHR) * availablePresentModeNum);
		vkGetPhysicalDeviceSurfacePresentModesKHR(EZvulkan.physicalDevice, EZvulkan.surface, &availablePresentModeNum, availablePresentModes);

		for (uint32_t i = 0; i < availableFormatNumber; i++) {
			if (availableFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB && availableFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
				EZvulkan.swapChainSurfaceFormat = availableFormats[i];
				break;			
			}
		}
		
		for (uint32_t i = 0; i < availablePresentModeNum; i++) {
			if (availablePresentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
				EZvulkan.swapChainPresentMode = VK_PRESENT_MODE_MAILBOX_KHR;
			}
		}

		if (surfaceCapabilities.currentExtent.width != UINT32_MAX) {
			EZvulkan.swapChainExtent = surfaceCapabilities.currentExtent;
		} else {
			int __WIDTH = 0; 
			int __HEIGHT = 0;
			glfwGetFramebufferSize(EZvulkan.info.window, &__WIDTH, &__HEIGHT);
			if (__WIDTH < surfaceCapabilities.minImageExtent.width) {
				__WIDTH = surfaceCapabilities.minImageExtent.width;
			} else if (__WIDTH > surfaceCapabilities.maxImageExtent.width) {
				__WIDTH = surfaceCapabilities.maxImageExtent.width;
			}

			if (__HEIGHT < surfaceCapabilities.minImageExtent.height) {
				__HEIGHT = surfaceCapabilities.minImageExtent.height;
			} else if (__HEIGHT > surfaceCapabilities.maxImageExtent.height) {
				__HEIGHT = surfaceCapabilities.maxImageExtent.height;
			}

			EZvulkan.swapChainExtent.width = __WIDTH;
			EZvulkan.swapChainExtent.height = __HEIGHT;
		}
		
		unsigned int minImageCount = 0;
		if (3u > surfaceCapabilities.minImageCount) {
			minImageCount = 3u;
		} else {
			minImageCount = surfaceCapabilities.minImageCount;
		}

		if ((0 < surfaceCapabilities.maxImageCount) && (surfaceCapabilities.maxImageCount < minImageCount)) {
			minImageCount = surfaceCapabilities.maxImageCount;
		}
		
		VkSwapchainCreateInfoKHR swapChainCreateInfo = {};
		swapChainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		swapChainCreateInfo.surface = EZvulkan.surface;
		swapChainCreateInfo.minImageCount = minImageCount;
		swapChainCreateInfo.imageFormat = EZvulkan.swapChainSurfaceFormat.format;
		swapChainCreateInfo.imageColorSpace = EZvulkan.swapChainSurfaceFormat.colorSpace;
		swapChainCreateInfo.imageExtent = EZvulkan.swapChainExtent;
		swapChainCreateInfo.imageArrayLayers = 1;
		swapChainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		swapChainCreateInfo.preTransform = surfaceCapabilities.currentTransform;
		swapChainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		swapChainCreateInfo.presentMode = EZvulkan.swapChainPresentMode;
		swapChainCreateInfo.clipped = true;	
		swapChainCreateInfo.oldSwapchain = NULL;

		vkCreateSwapchainKHR(EZvulkan.device, &swapChainCreateInfo, NULL, &EZvulkan.swapChain);
		vkGetSwapchainImagesKHR(EZvulkan.device, EZvulkan.swapChain, &EZvulkan.SwapChainImagesNum, NULL);
		
		EZvulkan.swapChainImages = (VkImage*) malloc(sizeof(VkImage) * EZvulkan.SwapChainImagesNum);

		vkGetSwapchainImagesKHR(EZvulkan.device, EZvulkan.swapChain, &EZvulkan.SwapChainImagesNum, EZvulkan.swapChainImages);

		free(availableFormats);
		free(availablePresentModes);
	}
	// # Creating Image views //
	{
		VkImageViewCreateInfo imageViewCreateInfo = {};
		imageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		imageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		imageViewCreateInfo.format = EZvulkan.swapChainSurfaceFormat.format;
		imageViewCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		imageViewCreateInfo.subresourceRange.levelCount = 1;
		imageViewCreateInfo.subresourceRange.layerCount = 1; 
		imageViewCreateInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		imageViewCreateInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY; 
		imageViewCreateInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		imageViewCreateInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
		
		EZvulkan.swapChainImageViews = malloc(sizeof(VkImageView) * EZvulkan.SwapChainImagesNum);

		for (uint32_t i = 0; i < EZvulkan.SwapChainImagesNum; i++) {
			imageViewCreateInfo.image = EZvulkan.swapChainImages[i];

			vkCreateImageView(EZvulkan.device, &imageViewCreateInfo, NULL, &EZvulkan.swapChainImageViews[i]);	
		}
	}	

}


#endif


