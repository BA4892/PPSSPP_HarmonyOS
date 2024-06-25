
#include "Common/GPU/Vulkan/VulkanRenderManager.h"
#include "Common/GPU/thin3d.h"
#include "GPU/Common/FramebufferManagerCommon.h"
#include "GPU/Vulkan/VulkanUtil.h"
#include "ext/libchdr/deps/lzma-22.01/include/7zTypes.h"
#include "ppsspp/Common/GPU/Vulkan/VulkanContext.h"
#include "ppsspp/Common/GPU/Vulkan/VulkanQueueRunner.h"
#include <iostream>
#include <fstream>
#include <set>
#include "TestVulkanQueueRunner.h"



namespace test {
#include <ace/xcomponent/native_interface_xcomponent.h>
#include <native_window/external_window.h>
#include <vulkan/vulkan.h>
#include <stdexcept>
#include <algorithm>
#include <vector>
#include <cstring>
#include <cstdint>
#include <array>
#include <optional>

struct UniformBufferObject {
    Lin::Matrix4x4 WorldViewProj;
};
const std::vector<uint16_t> indices = {
    0, 1, 2, 2, 1, 0
};
static const char * vsCol = R"(#version 450
#extension GL_ARB_separate_shader_objects : enable
#extension GL_ARB_shading_language_420pack : enable
layout (std140, set = 0, binding = 0) uniform bufferVals {
	mat4 WorldViewProj;
	vec2 TintSaturation;
} myBufferVals;
layout (location = 0) in vec4 pos;
layout (location = 1) in vec4 inColor;
layout (location = 0) out vec4 outColor;
out gl_PerVertex { vec4 gl_Position; };
void main() {
    outColor = inColor;
	gl_Position = myBufferVals.WorldViewProj * pos;
}
)";

static const char *vsCol2 = R"(
#version 450
#extension GL_ARB_separate_shader_objects : enable
#extension GL_ARB_shading_language_420pack : enable

layout (std140, set = 0, binding = 0) uniform bufferVals {
	mat4 WorldViewProj;
	vec2 TintSaturation;
} myBufferVals;


layout(location = 0) out vec4 outColor;

vec2 positions[4] = vec2[](
    vec2(-0.5, -0.5),
    vec2(0.5, -0.5),
    vec2(0.5, 0.5),
    vec2(-0.5, 0.5)
);

vec4 colors[4] = vec4[](
    vec4(1.0, 0.0, 0.0, 1.0),
    vec4(0.0, 1.0, 0.0, 1.0),
    vec4(0.0, 0.0, 1.0, 1.0),
    vec4(1.0, 1.0, 1.0, 1.0)
);

void main() {
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
    outColor = colors[gl_VertexIndex];
}
)";
static const char * fsCol2= R"(
#version 450

layout(location = 0) in vec4 fragColor;
layout(location = 0) out vec4 outColor;

void main() {
    outColor = fragColor;
}
)";
class HelloTriangleApplication {
public:
    void init(){
         CompileShaderModule(VkShaderStageFlagBits::VK_SHADER_STAGE_VERTEX_BIT, vsCol2, vs);
         CompileShaderModule(VkShaderStageFlagBits::VK_SHADER_STAGE_FRAGMENT_BIT, fsCol2, fs);
    }
    void run(VulkanContext &context, Draw::DrawContext &draw) {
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
    std::vector<uint32_t> vs;
    std::vector<uint32_t> fs;
    VulkanRenderManager* renderManager;
   
    VulkanContext* context;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device;
    VkQueue graphicsQueue;
    VkSwapchainKHR swapChain;
    
    VkFormat swapChainImageFormat;
    FrameData frameData_[VulkanContext::MAX_INFLIGHT_FRAMES];
    
    VKRRenderPass *compatibleRenderPass;
    VkRenderPass renderPass;
    VkPipeline graphicsPipeline;
    VKRGraphicsPipeline* gp;
    VkBuffer indexBuffer;
    
    VkBuffer ubo;
    void *uboPtr;

    uint32_t currentFrame = 0;

    void initWindow() {
    }
    void initVulkan() {
        gpdesc = new VKRGraphicsPipelineDesc();
        createRenderPass();
        createGraphicsPipeline();
        createIndexBuffer();
    }

    void createRenderPass() {
        RPKey key{
            VKRRenderPassLoadAction::CLEAR,  VKRRenderPassLoadAction::CLEAR,      VKRRenderPassLoadAction::CLEAR,
            VKRRenderPassStoreAction::STORE, VKRRenderPassStoreAction::DONT_CARE, VKRRenderPassStoreAction::DONT_CARE,
        };
        compatibleRenderPass = renderManager->GetQueueRunner()->GetRenderPass(key);
        renderPass = compatibleRenderPass->Get(context, RenderPassType::DEFAULT, VkSampleCountFlagBits::VK_SAMPLE_COUNT_1_BIT);
    }

    VKRGraphicsPipelineDesc* gpdesc;
    void createGraphicsPipeline() {

        VkShaderModule vertShaderModule = createShaderModule(vs);
        VkShaderModule fragShaderModule = createShaderModule(fs);
        VKRGraphicsPipelineDesc &desc = *gpdesc;
        
        desc.vertexShader = Promise<VkShaderModule>::AlreadyDone(vertShaderModule);
        desc.fragmentShader = Promise<VkShaderModule>::AlreadyDone(fragShaderModule);
        desc.vis.vertexAttributeDescriptionCount = 0;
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
        this->gp = gp;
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


    void createIndexBuffer() {
        VkDeviceSize bufferSize = sizeof(indices[0]) * indices.size();
        createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, indexBuffer);
        createUboBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, ubo);
       
    }
    void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkBuffer& buffer) {
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = usage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        VmaAllocationInfo allocInfo1{};
        VmaAllocation allocation;
        VmaAllocationCreateInfo allocCreateInfo{};
        allocCreateInfo.usage = VMA_MEMORY_USAGE_GPU_TO_CPU;
        vmaCreateBuffer(context->Allocator(), &bufferInfo, &allocCreateInfo, &buffer, &allocation, &allocInfo1);
        void *data;
        vmaMapMemory(context->Allocator(), allocation, &data);
        memcpy(data, indices.data(), indices.size() * sizeof(uint32_t));
        //vmaUnmapMemory(context->Allocator(), allocation);
    }

    void createUboBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkBuffer &buffer) {
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = usage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        VmaAllocationInfo allocInfo1{};
        VmaAllocation allocation;
        VmaAllocationCreateInfo allocCreateInfo{};
        allocCreateInfo.usage = VMA_MEMORY_USAGE_GPU_TO_CPU;
        vmaCreateBuffer(context->Allocator(), &bufferInfo, &allocCreateInfo, &buffer, &allocation, &allocInfo1);
        vmaMapMemory(context->Allocator(), allocation, &uboPtr);
//         memcpy(uboPtr, indices.data(), indices.size() * sizeof(uint32_t));
        // vmaUnmapMemory(context->Allocator(), allocation);
    }


    FrameDataShared sharedFrame;
    VKRStep *curRenderStep_ = nullptr;
    void drawFrame() {
       
        FrameData &frame =  renderManager->BeginFrame(false, false);
        
        BindFramebufferAsRenderTarget(nullptr, VKRRenderPassLoadAction::CLEAR, VKRRenderPassLoadAction::CLEAR, VKRRenderPassLoadAction::CLEAR, 0, 0, 0, "Test");
        BindPipeline(gp, PipelineFlags::NONE, gpdesc->pipelineLayout);
        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = (float)context->swapChainExtent_.width;
        viewport.height = (float)context->swapChainExtent_.height;
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        SetViewport(viewport);
        SetScissor(0,0, context->swapChainExtent_.width,context->swapChainExtent_.height);
        
        DrawIndexed(0, 0, 0, nullptr, 0, indexBuffer, 0,6, 1);
        std::vector<VKRStep *> steps;
        curRenderStep_->render.renderArea.extent = context->swapChainExtent_;
        steps.push_back(curRenderStep_);
        
        TestVulkanQueueRunner* runner = new TestVulkanQueueRunner(context);
        frame.AcquireNextImage(context);
        runner->renderPass_ = compatibleRenderPass;
        runner->backbuffer_ = renderManager->queueRunner_.framebuffers_[frame.curSwapchainImage];
        runner->RunSteps(steps, 0, frame, sharedFrame, false);
        
        frame.Submit(context, FrameSubmitType::FinishFrame, sharedFrame);
        frame.QueuePresent(context, sharedFrame);

    }

    
    void DrawIndexed(int descSetIndex, int numUboOffsets, const uint32_t *uboOffsets, VkBuffer vbuffer, int voffset,
                     VkBuffer ibuffer, int ioffset, int count, int numInstances) {
        _dbg_assert_(curRenderStep_ && curRenderStep_->stepType == VKRStepType::RENDER && curStepHasViewport_ &&
                     curStepHasScissor_);
        VkRenderData &data = curRenderStep_->commands.push_uninitialized();
        data.cmd = VKRRenderCommand::DRAW_INDEXED;
        data.drawIndexed.count = count;
        data.drawIndexed.instances = numInstances;
        data.drawIndexed.descSetIndex = descSetIndex;
        data.drawIndexed.vbuffer = vbuffer;
        data.drawIndexed.voffset = voffset;
        data.drawIndexed.ibuffer = ibuffer;
        data.drawIndexed.ioffset = ioffset;
        data.drawIndexed.numUboOffsets = numUboOffsets;
        _dbg_assert_(numUboOffsets <= ARRAY_SIZE(data.drawIndexed.uboOffsets));
        for (int i = 0; i < numUboOffsets; i++)
            data.drawIndexed.uboOffsets[i] = uboOffsets[i];
        curRenderStep_->render.numDraws++;
    }
    
    void SetScissor(int x, int y, int width, int height) {
        _dbg_assert_(curRenderStep_ && curRenderStep_->stepType == VKRStepType::RENDER);

        if (x < 0) {
            width += x; // since x is negative, this shrinks width.
            x = 0;
        }
        if (y < 0) {
            height += y;
            y = 0;
        }

//         if (x + width > curWidth_) {
//             width = curWidth_ - x;
//         }
//         if (y + height > curHeight_) {
//             height = curHeight_ - y;
//         }
//
//         // Check validity.
//         if (width < 0 || height < 0 || x >= curWidth_ || y >= curHeight_) {
//             // TODO: If any of the dimensions are now zero or negative, we should flip a flag and not do draws,
//             // probably. Instead, if we detect an invalid scissor rectangle, we just put a 1x1 rectangle in the upper
//             // left corner.
//             x = 0;
//             y = 0;
//             width = 1;
//             height = 1;
//         }

        VkRect2D rc;
        rc.offset.x = x;
        rc.offset.y = y;
        rc.extent.width = width;
        rc.extent.height = height;


        VkRenderData &data = curRenderStep_->commands.push_uninitialized();
        data.cmd = VKRRenderCommand::SCISSOR;
        data.scissor.scissor = rc;
    }


    void SetViewport(const VkViewport &vp) {
        _dbg_assert_(curRenderStep_ && curRenderStep_->stepType == VKRStepType::RENDER);
        _dbg_assert_((int)vp.width >= 0);
        _dbg_assert_((int)vp.height >= 0);
        VkRenderData &data = curRenderStep_->commands.push_uninitialized();
        data.cmd = VKRRenderCommand::VIEWPORT;
        data.viewport.vp.x = vp.x;
        data.viewport.vp.y = vp.y;
        data.viewport.vp.width = vp.width;
        data.viewport.vp.height = vp.height;
        // We can't allow values outside this range unless we use VK_EXT_depth_range_unrestricted.
        // Sometimes state mapping produces 65536/65535 which is slightly outside.
        // TODO: This should be fixed at the source.
        data.viewport.vp.minDepth = clamp_value(vp.minDepth, 0.0f, 1.0f);
        data.viewport.vp.maxDepth = clamp_value(vp.maxDepth, 0.0f, 1.0f);
    }
    bool BindPipeline(VKRGraphicsPipeline *pipeline, PipelineFlags flags, VKRPipelineLayout *pipelineLayout) {
        _dbg_assert_(curRenderStep_ && curRenderStep_->stepType == VKRStepType::RENDER && pipeline != nullptr);
        if (!curRenderStep_ || curRenderStep_->stepType != VKRStepType::RENDER) {
            return false;
        }
        VkRenderData &data = curRenderStep_->commands.push_uninitialized();
        data.cmd = VKRRenderCommand::BIND_GRAPHICS_PIPELINE;
        data.graphics_pipeline.pipeline = pipeline;
        data.graphics_pipeline.pipelineLayout = pipelineLayout;
        // This can be used to debug cases where depth/stencil rendering is used on color-only framebuffers.
        // if ((flags & PipelineFlags::USES_DEPTH_STENCIL) && curRenderStep_->render.framebuffer &&
        // !curRenderStep_->render.framebuffer->HasDepth()) {
        //     DebugBreak();
        // }
        return true;
    }
    
    void BindFramebufferAsRenderTarget(
        VKRFramebuffer *fb, 
        VKRRenderPassLoadAction color,
        VKRRenderPassLoadAction depth,
        VKRRenderPassLoadAction stencil,
        uint32_t clearColor,
        float clearDepth, 
        uint8_t clearStencil, 
        const char *tag)
    {
            VKRStep *step = new VKRStep{VKRStepType::RENDER};
            step->render.framebuffer = fb;
            step->render.colorLoad = color;
            step->render.depthLoad = depth;
            step->render.stencilLoad = stencil;
            step->render.colorStore = VKRRenderPassStoreAction::STORE;
            step->render.depthStore = VKRRenderPassStoreAction::STORE;
            step->render.stencilStore = VKRRenderPassStoreAction::STORE;
            step->render.clearColor = clearColor;
            step->render.clearDepth = clearDepth;
            step->render.clearStencil = clearStencil;
            step->render.numDraws = 0;
            step->render.numReads = 0;
            step->render.finalColorLayout = !fb ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
            step->render.finalDepthStencilLayout =
                !fb ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
            // pipelineFlags, renderArea and renderPassType get filled in when we finalize the step. Do not read from them
            // before that.
            step->tag = tag;
            curRenderStep_= step;
    }

    VkShaderModule createShaderModule(const std::vector<UInt32>& code) {
        
        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = code.size() * sizeof(uint32_t);
        createInfo.pCode = code.data();
       createInfo.flags = 0;
        VkShaderModule shaderModule;
        if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
            throw std::runtime_error("failed to create shader module!");
        }

        return shaderModule;
    }
    std::vector<uint32_t> CompileShaderModule(VkShaderStageFlagBits stage, const char *code, std::vector<uint32_t> &spirv){
        std::string errorMessage;
        if (!GLSLtoSPV(stage, code, GLSLVariant::VULKAN, spirv, &errorMessage)) {
            WARN_LOG(G3D, "Shader compile to module failed (%s): %s", "xxxxxxx", errorMessage.c_str());
        }

        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = spirv.size();
        createInfo.pCode = reinterpret_cast<const uint32_t *>(spirv.data());

        return spirv;
    }
};


};
