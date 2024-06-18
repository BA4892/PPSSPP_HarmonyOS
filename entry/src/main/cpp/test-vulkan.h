
#include "Common/GPU/Vulkan/VulkanRenderManager.h"
#include "Common/TimeUtil.h"
#include "GPU/Common/FramebufferManagerCommon.h"
#include "ppsspp/Common/GPU/Vulkan/VulkanContext.h"
#include "ppsspp/Common/GPU/Vulkan/VulkanQueueRunner.h"
#include <iostream>
#include <fstream>
#include <set>

namespace test {
#include <ace/xcomponent/native_interface_xcomponent.h>
#include <native_window/external_window.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_ohos.h>

#include <stdexcept>
#include <algorithm>
#include <vector>
#include <cstring>
#include <cstdint>
#include <limits>
#include <array>
#include <optional>






struct SwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
};

const std::vector<uint16_t> indices = {
    0, 1, 2, 2, 3, 0
};

class HelloTriangleApplication {
public:
    void run(VulkanContext &context, Draw::DrawContext &draw) {
        this->instance = context.GetInstance();
        this->surface = context.GetSurface();
        this->device = context.GetDevice();
       
        this->physicalDevice = context.GetCurrentPhysicalDevice();
        this->swapChain = context.GetSwapchain();
        this->graphicsQueue = context.GetGraphicsQueue();
        this->swapChainImageFormat = context.GetSwapchainFormat();
        renderManager = (VulkanRenderManager*) draw.GetRenderContext();
        this->context = &context;
        for (int i = 0; i < VulkanContext::MAX_INFLIGHT_FRAMES; i++) {
            frameData_[i].Init(&context, i);
        }
        sharedFrame.Init(&context, false, false);
        initVulkan();
    }
    void mainLoop() {
        drawFrame();
        vkDeviceWaitIdle(device);
    }
    OHNativeWindow *nativeWindow;

private:
    
    VulkanRenderManager* renderManager;
    VulkanContext* context;
    VkInstance instance;
    VkSurfaceKHR surface;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device;
    VkQueue graphicsQueue;
    VkSwapchainKHR swapChain;
    
    VkFormat swapChainImageFormat;
    VkCommandPool commandPool;
    FrameData frameData_[VulkanContext::MAX_INFLIGHT_FRAMES];
    

    VkRenderPass renderPass;
    VkPipeline graphicsPipeline;

    VkBuffer indexBuffer;
    VkDeviceMemory indexBufferMemory;


    uint32_t currentFrame = 0;

    void initWindow() {
    }
    void initVulkan() {
        gpdesc = new VKRGraphicsPipelineDesc();
        createRenderPass();
        createGraphicsPipeline();
        createCommandPool();
        createIndexBuffer();
    }

    void createRenderPass() {
        RPKey key{
            VKRRenderPassLoadAction::CLEAR,  VKRRenderPassLoadAction::CLEAR,      VKRRenderPassLoadAction::CLEAR,
            VKRRenderPassStoreAction::STORE, VKRRenderPassStoreAction::DONT_CARE, VKRRenderPassStoreAction::DONT_CARE,
        };
        VKRRenderPass *compatibleRenderPass = renderManager->GetQueueRunner()->GetRenderPass(key);
        renderPass = compatibleRenderPass->Get(context, RenderPassType::DEFAULT, VkSampleCountFlagBits::VK_SAMPLE_COUNT_1_BIT);
    }

    VKRGraphicsPipelineDesc* gpdesc;
    void createGraphicsPipeline() {
        auto vertShaderCode = readFile("/data/storage/el2/base/haps/entry/cache/vert.spv");
        auto fragShaderCode = readFile("/data/storage/el2/base/haps/entry/cache/frag.spv");

        VkShaderModule vertShaderModule = createShaderModule(vertShaderCode);
        VkShaderModule fragShaderModule = createShaderModule(fragShaderCode);
        
       VKRGraphicsPipelineDesc &desc = *gpdesc;
        
        desc.vertexShader =  Promise<VkShaderModule>::AlreadyDone(vertShaderModule);
        desc.fragmentShader = Promise<VkShaderModule>::AlreadyDone(fragShaderModule);
        desc.vis.vertexAttributeDescriptionCount =0;
        desc.vis.vertexBindingDescriptionCount = 0;
        desc.vis.pVertexBindingDescriptions = &desc.ibd; // Optional
        desc.vis.pVertexAttributeDescriptions = desc.attrs;
        desc.views.viewportCount = 1;
        desc.views.scissorCount = 1;

        desc.blend0.colorWriteMask =  VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        desc.blend0.blendEnable = VK_FALSE;
        
        desc.cbs.logicOpEnable = VK_FALSE;
        desc.cbs.logicOp = VK_LOGIC_OP_COPY;
        desc.cbs.attachmentCount = 1;
        desc.cbs.pAttachments = &desc.blend0;
        desc.cbs.blendConstants[0] = 0.0f;
        desc.cbs.blendConstants[1] = 0.0f;
        desc.cbs.blendConstants[2] = 0.0f;
        desc.cbs.blendConstants[3] = 0.0f;
        
        desc.dss.depthTestEnable = VK_FALSE;
        std::vector<VkDynamicState> dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        desc.ds.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
        desc.ds.pDynamicStates = dynamicStates.data();

        desc.rs.depthClampEnable = VK_FALSE;
        desc.rs.rasterizerDiscardEnable = VK_FALSE;
        desc.rs.polygonMode = VK_POLYGON_MODE_FILL;
        desc.rs.lineWidth = 1.0f;
        desc.rs.cullMode = VK_CULL_MODE_BACK_BIT;
        desc.rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        desc.rs.depthBiasEnable = VK_FALSE;
        desc.topology = VkPrimitiveTopology::VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        

        BindingType bindings[1];
        bindings[0] = BindingType::UNIFORM_BUFFER_DYNAMIC_VERTEX;
        desc.pipelineLayout = renderManager->CreatePipelineLayout(bindings, 1, false, "test_layout");
       
        VKRGraphicsPipeline* gp = renderManager->CreateGraphicsPipeline(
                &desc,
                PipelineFlags::NONE,
                1 << 0,
                VkSampleCountFlagBits::VK_SAMPLE_COUNT_1_BIT,
                false,
                "test"
                );
//         double scheduleTime = time_now_d();
//         VKRGraphicsPipeline* gp = new VKRGraphicsPipeline(PipelineFlags::NONE, "test");
//         gp->desc = &desc;
//         gp->pipeline[0] = Promise<VkPipeline>::CreateEmpty();
//         gp->Create(context,
//                 renderPass,
//                 RenderPassType::DEFAULT,
//                 VkSampleCountFlagBits::VK_SAMPLE_COUNT_1_BIT,
//                 scheduleTime,1);
        graphicsPipeline = gp->pipeline[0]->BlockUntilReady();

    }

    void createCommandPool() {
        const int queueFamilyIndices =  context->GetGraphicsQueueFamilyIndex();

        VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        poolInfo.queueFamilyIndex = queueFamilyIndices;

        if (vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool) != VK_SUCCESS) {
            throw std::runtime_error("failed to create graphics command pool!");
        }
    }

    void createIndexBuffer() {
        VkDeviceSize bufferSize = sizeof(indices[0]) * indices.size();

        VkBuffer stagingBuffer;
        VkDeviceMemory stagingBufferMemory;
        createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory);

        void* data;
        vkMapMemory(device, stagingBufferMemory, 0, bufferSize, 0, &data);
            memcpy(data, indices.data(), (size_t) bufferSize);
        vkUnmapMemory(device, stagingBufferMemory);

        createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, indexBuffer, indexBufferMemory);

        copyBuffer(stagingBuffer, indexBuffer, bufferSize);

        vkDestroyBuffer(device, stagingBuffer, nullptr);
        vkFreeMemory(device, stagingBufferMemory, nullptr);
    }

    void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory) {
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = usage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateBuffer(device, &bufferInfo, nullptr, &buffer) != VK_SUCCESS) {
            throw std::runtime_error("failed to create buffer!");
        }

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(device, buffer, &memRequirements);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);

        if (vkAllocateMemory(device, &allocInfo, nullptr, &bufferMemory) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate buffer memory!");
        }

        vkBindBufferMemory(device, buffer, bufferMemory, 0);
    }

    VkCommandBuffer beginSingleTimeCommands() {
        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandPool = commandPool;
        allocInfo.commandBufferCount = 1;

        VkCommandBuffer commandBuffer;
        vkAllocateCommandBuffers(device, &allocInfo, &commandBuffer);

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

        vkBeginCommandBuffer(commandBuffer, &beginInfo);

        return commandBuffer;
    }

    void endSingleTimeCommands(VkCommandBuffer commandBuffer) {
        vkEndCommandBuffer(commandBuffer);

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffer;

        vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
        vkQueueWaitIdle(graphicsQueue);

        vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
    }

    void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size) {
        VkCommandBuffer commandBuffer = beginSingleTimeCommands();

        VkBufferCopy copyRegion{};
        copyRegion.size = size;
        vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

        endSingleTimeCommands(commandBuffer);
    }

    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) {
        VkPhysicalDeviceMemoryProperties memProperties;
        vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

        for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
            if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
                return i;
            }
        }

        throw std::runtime_error("failed to find suitable memory type!");
    }

    void recordCommandBuffer(FrameData &frame, uint32_t imageIndex) {
        VkCommandBuffer commandBuffer = frame.GetInitCmd(context);
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
            throw std::runtime_error("failed to begin recording command buffer!");
        }

        VkRenderPassBeginInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass = renderPass;
        renderPassInfo.framebuffer = renderManager->queueRunner_.framebuffers_[imageIndex];
        renderPassInfo.renderArea.offset = {0, 0};
        renderPassInfo.renderArea.extent = context->swapChainExtent_;

        VkClearValue clearColor = {{{0.0f, 0.0f, 0.0f, 1.0f}}};
        renderPassInfo.clearValueCount = 1;
        renderPassInfo.pClearValues = &clearColor;

        vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);

        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = (float) context->swapChainExtent_.width;
        viewport.height = (float) context->swapChainExtent_.height;
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

        VkRect2D scissor{};
        scissor.offset = {0, 0};
        scissor.extent = context->swapChainExtent_;
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);            

        vkCmdBindIndexBuffer(commandBuffer, indexBuffer, 0, VK_INDEX_TYPE_UINT16);

        vkCmdDrawIndexed(commandBuffer, static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

        vkCmdEndRenderPass(commandBuffer);

        if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
            throw std::runtime_error("failed to record command buffer!");
        }
    }

    FrameDataShared sharedFrame;
    void drawFrame() {

        FrameData &frame = frameData_[currentFrame];
        if (vkWaitForFences(device, 1, &frame.fence, true,UINT64_MAX) == VK_ERROR_DEVICE_LOST) {
            _assert_msg_(false, "Device lost in vkWaitForFences");
        }
        frame.AcquireNextImage(context);
        vkResetFences(device, 1, &frame.fence);
        uint32_t imageIndex = frame.curSwapchainImage;
        
        recordCommandBuffer(frame, imageIndex);
        
        frame.Submit(context, FrameSubmitType::FinishFrame, sharedFrame);
        frame.QueuePresent(context, sharedFrame);
        
        
        //renderManager->BeginFrame(false, false);
        //recordCommandBuffer(commandBuffers[currentFrame], imageIndex);
//         renderManager->Finish();
//         renderManager->Present();
        
    }

    VkShaderModule createShaderModule(const std::vector<char>& code) {
        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = code.size();
        createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

        VkShaderModule shaderModule;
        if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
            throw std::runtime_error("failed to create shader module!");
        }

        return shaderModule;
    }

    static std::vector<char> readFile(const std::string& filename) {
        std::ifstream file(filename, std::ios::ate | std::ios::binary);

        if (!file.is_open()) {
            throw std::runtime_error("failed to open file!");
        }

        size_t fileSize = (size_t) file.tellg();
        std::vector<char> buffer(fileSize);

        file.seekg(0);
        file.read(buffer.data(), fileSize);

        file.close();

        return buffer;
    }

};


};
