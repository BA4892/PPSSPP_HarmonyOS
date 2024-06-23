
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


const std::vector<uint16_t> indices = {
    0, 1, 2, 2, 3, 0
};
class TestVulkanQueueRunner {
    public:

    TestVulkanQueueRunner(VulkanContext* vulkan):vulkan_{vulkan}{
    }
    VulkanContext* vulkan_;
    VKRRenderPass *renderPass_;
    VkFramebuffer backbuffer_ = VK_NULL_HANDLE;
    
    void RunSteps(std::vector<VKRStep *> &steps, int curFrame, FrameData &frameData,
                                     FrameDataShared &frameDataShared, bool keepSteps) {

        VkCommandBuffer cmd = frameData.hasPresentCommands ? frameData.presentCmd : frameData.mainCmd;

        for (size_t i = 0; i < steps.size(); i++) {
            const VKRStep &step = *steps[i];
            switch (step.stepType) {
            case VKRStepType::RENDER:
                if (!step.render.framebuffer) {
                
                    frameData.Submit(vulkan_, FrameSubmitType::Pending, frameDataShared);

//                     When stepping in the GE debugger, we can end up here multiple times in a "frame".
//                     So only acquire once.
                    if (!frameData.hasAcquired) {
                        frameData.AcquireNextImage(vulkan_);
//                         SetBackbuffer(framebuffers_[frameData.curSwapchainImage],
//                                       swapchainImages_[frameData.curSwapchainImage].image);
                    }

                    if (!frameData.hasPresentCommands) {
                        // A RENDER step rendering to the backbuffer is normally the last step that happens in a frame,
                        // unless taking a screenshot, in which case there might be a READBACK_IMAGE after it.
                        // This is why we have to switch cmd to presentCmd, in this case.
                        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
                        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
                        vkBeginCommandBuffer(frameData.presentCmd, &begin);
                        frameData.hasPresentCommands = true;
                    }
//                     VkCommandBuffer commandBuffer = frameData.GetInitCmd(vulkan_);
//                     VkCommandBufferBeginInfo beginInfo{};
//                     beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
//                    
//                     if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
//                         throw std::runtime_error("failed to begin recording command buffer!");
//                     }
                    cmd = frameData.presentCmd;
//                     cmd = commandBuffer;
                }
                PerformRenderPass(step, cmd, curFrame, frameData.profile);
                break;
            case VKRStepType::COPY:
//                 PerformCopy(step, cmd);
                break;
            case VKRStepType::BLIT:
//                 PerformBlit(step, cmd);
                break;
            case VKRStepType::READBACK:
//                 PerformReadback(step, cmd, frameData);
                break;
            case VKRStepType::READBACK_IMAGE:
//                 PerformReadbackImage(step, cmd);
                break;
            case VKRStepType::RENDER_SKIP:
                break;
            }

//             if (profile && profile->timestampsEnabled &&
//                 profile->timestampDescriptions.size() + 1 < MAX_TIMESTAMP_QUERIES) {
//                 vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, profile->queryPool,
//                                     (uint32_t)profile->timestampDescriptions.size());
//                 profile->timestampDescriptions.push_back(StepToString(vulkan_, step));
//             }
//
//             if (emitLabels) {
//                 vkCmdEndDebugUtilsLabelEXT(cmd);
//             }
        }

        // Deleting all in one go should be easier on the instruction cache than deleting
        // them as we go - and easier to debug because we can look backwards in the frame.
        if (!keepSteps) {
            for (auto step : steps) {
                delete step;
            }
            steps.clear();
        }
    }

    VKRRenderPass *PerformBindFramebufferAsRenderTarget(const VKRStep &step, VkCommandBuffer cmd) {
        VKRRenderPass *renderPass;
        int numClearVals = 0;
        VkClearValue clearVal[4]{};
        VkFramebuffer framebuf;
        int w;
        int h;

        bool hasDepth = RenderPassTypeHasDepth(step.render.renderPassType);

        VkSampleCountFlagBits sampleCount;

        // Can be used to separate the final*Layout barrier from the rest for debugging in renderdoc.
        // recordBarrier_.Flush(cmd);
        {
            RPKey key{
                VKRRenderPassLoadAction::CLEAR,      VKRRenderPassLoadAction::CLEAR,
                VKRRenderPassLoadAction::CLEAR,      VKRRenderPassStoreAction::STORE,
                VKRRenderPassStoreAction::DONT_CARE, VKRRenderPassStoreAction::DONT_CARE,
            };
            renderPass = renderPass;

//             if (IsVREnabled()) {
// //                 framebuf = (VkFramebuffer)BindVRFramebuffer();
//             } else {
//                 framebuf = backbuffer_;
//             }
            framebuf = backbuffer_;
            // Raw, rotated backbuffer size.
            w = vulkan_->GetBackbufferWidth();
            h = vulkan_->GetBackbufferHeight();

            Uint8x4ToFloat4(clearVal[0].color.float32, step.render.clearColor);
            numClearVals =
                hasDepth ? 2 : 1; // We might do depth-less backbuffer in the future, though doubtful of the value.
            clearVal[1].depthStencil.depth = 0.0f;
            clearVal[1].depthStencil.stencil = 0;
            sampleCount = VK_SAMPLE_COUNT_1_BIT;
        }

        VkRenderPassBeginInfo rp_begin = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        rp_begin.renderPass = renderPass_->Get(vulkan_, step.render.renderPassType, sampleCount);
        rp_begin.framebuffer = framebuf;

        VkRect2D rc = step.render.renderArea;
        if (!step.render.framebuffer) {
            // Rendering to backbuffer, must rotate, just like scissors.
            DisplayRect<int> rotated_rc{rc.offset.x, rc.offset.y, (int)rc.extent.width, (int)rc.extent.height};
            RotateRectToDisplay(rotated_rc, vulkan_->GetBackbufferWidth(), vulkan_->GetBackbufferHeight());

            rc.offset.x = rotated_rc.x;
            rc.offset.y = rotated_rc.y;
            rc.extent.width = rotated_rc.w;
            rc.extent.height = rotated_rc.h;
        }

//         recordBarrier_.Flush(cmd);

        rp_begin.renderArea = rc;
        rp_begin.clearValueCount = numClearVals;
        rp_begin.pClearValues = numClearVals ? clearVal : nullptr;
        vkCmdBeginRenderPass(cmd, &rp_begin, VK_SUBPASS_CONTENTS_INLINE);

        return renderPass;
    }
    
    void PerformRenderPass(const VKRStep &step, VkCommandBuffer cmd, int curFrame,
                                              QueueProfileContext &profile) {

        PerformBindFramebufferAsRenderTarget(step, cmd);
        int curWidth = step.render.framebuffer ? step.render.framebuffer->width : vulkan_->GetBackbufferWidth();
        int curHeight = step.render.framebuffer ? step.render.framebuffer->height : vulkan_->GetBackbufferHeight();

        VKRFramebuffer *fb = step.render.framebuffer;

        VKRGraphicsPipeline *lastGraphicsPipeline = nullptr;
        VKRComputePipeline *lastComputePipeline = nullptr;

        const auto &commands = step.commands;

        // We can do a little bit of state tracking here to eliminate some calls into the driver.
        // The stencil ones are very commonly mostly redundant so let's eliminate them where possible.
        // Might also want to consider scissor and viewport.
        VkPipeline lastPipeline = VK_NULL_HANDLE;
        FastVec<PendingDescSet> *descSets = nullptr;
        VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;

        bool pipelineOK = false;

        int lastStencilWriteMask = -1;
        int lastStencilCompareMask = -1;
        int lastStencilReference = -1;

        const RenderPassType rpType = step.render.renderPassType;

        for (size_t i = 0; i < commands.size(); i++) {
            const VkRenderData &c = commands[i];
#ifdef _DEBUG
            if (profile.enabled) {
                if ((size_t)step.stepType < ARRAY_SIZE(profile.commandCounts)) {
                    profile.commandCounts[(size_t)c.cmd]++;
                }
            }
#endif
            switch (c.cmd) {
            case VKRRenderCommand::REMOVED:
                break;

            case VKRRenderCommand::BIND_GRAPHICS_PIPELINE: {
                VKRGraphicsPipeline *graphicsPipeline = c.graphics_pipeline.pipeline;
                if (graphicsPipeline != lastGraphicsPipeline) {
                    VkSampleCountFlagBits fbSampleCount = fb ? fb->sampleCount : VK_SAMPLE_COUNT_1_BIT;

                    if (RenderPassTypeHasMultisample(rpType) && fbSampleCount != graphicsPipeline->SampleCount()) {
                        // should have been invalidated.
                        _assert_msg_(graphicsPipeline->SampleCount() == VK_SAMPLE_COUNT_FLAG_BITS_MAX_ENUM,
                                     "expected %d sample count, got %d", fbSampleCount,
                                     graphicsPipeline->SampleCount());
                    }

                    if (!graphicsPipeline->pipeline[(size_t)rpType]) {
                        // NOTE: If render steps got merged, it can happen that, as they ended during recording,
                        // they didn't know their final render pass type so they created the wrong pipelines in
                        // EndCurRenderStep(). Unfortunately I don't know if we can fix it in any more sensible place
                        // than here. Maybe a middle pass. But let's try to just block and compile here for now, this
                        // doesn't happen all that much.
                        graphicsPipeline->pipeline[(size_t)rpType] = Promise<VkPipeline>::CreateEmpty();
                        graphicsPipeline->Create(vulkan_, renderPass_->Get(vulkan_, rpType, fbSampleCount), rpType,
                                                 fbSampleCount, time_now_d(), -1);
                    }

                    VkPipeline pipeline = graphicsPipeline->pipeline[0]->BlockUntilReady();
                    if (pipeline != VK_NULL_HANDLE) {
                        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
                        descSets = &c.graphics_pipeline.pipelineLayout->frameData[curFrame].descSets_;
                        pipelineLayout = c.graphics_pipeline.pipelineLayout->pipelineLayout;
                        _dbg_assert_(pipelineLayout != VK_NULL_HANDLE);
                        lastGraphicsPipeline = graphicsPipeline;
                        pipelineOK = true;
                    } else {
                        pipelineOK = false;
                    }

                    // Reset dynamic state so it gets refreshed with the new pipeline.
                    lastStencilWriteMask = -1;
                    lastStencilCompareMask = -1;
                    lastStencilReference = -1;
                }
                break;
            }

            case VKRRenderCommand::VIEWPORT:{
                if (fb != nullptr) {
                    vkCmdSetViewport(cmd, 0, 1, &c.viewport.vp);
                } else {
                    const VkViewport &vp = c.viewport.vp;
                    DisplayRect<float> rc{vp.x, vp.y, vp.width, vp.height};
                    RotateRectToDisplay(rc, (float)vulkan_->GetBackbufferWidth(),
                                        (float)vulkan_->GetBackbufferHeight());
                    VkViewport final_vp;
                    final_vp.x = rc.x;
                    final_vp.y = rc.y;
                    final_vp.width = rc.w;
                    final_vp.height = rc.h;
                    final_vp.maxDepth = vp.maxDepth;
                    final_vp.minDepth = vp.minDepth;
                    vkCmdSetViewport(cmd, 0, 1, &final_vp);
                }
                break;
            }
            case VKRRenderCommand::SCISSOR: {
                if (fb != nullptr) {
                    vkCmdSetScissor(cmd, 0, 1, &c.scissor.scissor);
                } else {
                    // Rendering to backbuffer. Might need to rotate.
                    const VkRect2D &rc = c.scissor.scissor;
                    DisplayRect<int> rotated_rc{rc.offset.x, rc.offset.y, (int)rc.extent.width, (int)rc.extent.height};
                    RotateRectToDisplay(rotated_rc, vulkan_->GetBackbufferWidth(), vulkan_->GetBackbufferHeight());
                    _dbg_assert_(rotated_rc.x >= 0);
                    _dbg_assert_(rotated_rc.y >= 0);
                    VkRect2D finalRect =
                        VkRect2D{{rotated_rc.x, rotated_rc.y}, {(uint32_t)rotated_rc.w, (uint32_t)rotated_rc.h}};
                    vkCmdSetScissor(cmd, 0, 1, &finalRect);
                }
                break;
            }

            case VKRRenderCommand::BLEND: {
                float bc[4];
                Uint8x4ToFloat4(bc, c.blendColor.color);
                vkCmdSetBlendConstants(cmd, bc);
                break;
            }

            case VKRRenderCommand::PUSH_CONSTANTS:
                if (pipelineOK) {
                    vkCmdPushConstants(cmd, pipelineLayout, c.push.stages, c.push.offset, c.push.size, c.push.data);
                }
                break;

            case VKRRenderCommand::STENCIL:
                if (lastStencilWriteMask != c.stencil.stencilWriteMask) {
                    lastStencilWriteMask = (int)c.stencil.stencilWriteMask;
                    vkCmdSetStencilWriteMask(cmd, VK_STENCIL_FRONT_AND_BACK, c.stencil.stencilWriteMask);
                }
                if (lastStencilCompareMask != c.stencil.stencilCompareMask) {
                    lastStencilCompareMask = c.stencil.stencilCompareMask;
                    vkCmdSetStencilCompareMask(cmd, VK_STENCIL_FRONT_AND_BACK, c.stencil.stencilCompareMask);
                }
                if (lastStencilReference != c.stencil.stencilRef) {
                    lastStencilReference = c.stencil.stencilRef;
                    vkCmdSetStencilReference(cmd, VK_STENCIL_FRONT_AND_BACK, c.stencil.stencilRef);
                }
                break;

            case VKRRenderCommand::DRAW_INDEXED:
                if (pipelineOK) {
//                     VkDescriptorSet set = (*descSets)[c.drawIndexed.descSetIndex].set;
//                     _dbg_assert_(set != VK_NULL_HANDLE);
//                     vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &set,
//                                             c.drawIndexed.numUboOffsets, c.drawIndexed.uboOffsets);
                    vkCmdBindIndexBuffer(cmd, c.drawIndexed.ibuffer, c.drawIndexed.ioffset, VK_INDEX_TYPE_UINT16);
                    VkDeviceSize voffset = c.drawIndexed.voffset;
                    vkCmdBindVertexBuffers(cmd, 0, 1, &c.drawIndexed.vbuffer, &voffset);
                    vkCmdDrawIndexed(cmd, c.drawIndexed.count, c.drawIndexed.instances, 0, 0, 0);
                }
                break;

            case VKRRenderCommand::DRAW:
                if (pipelineOK) {
                    VkDescriptorSet set = (*descSets)[c.drawIndexed.descSetIndex].set;
                    _dbg_assert_(set != VK_NULL_HANDLE);
                    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &set,
                                            c.draw.numUboOffsets, c.draw.uboOffsets);
                    if (c.draw.vbuffer) {
                        vkCmdBindVertexBuffers(cmd, 0, 1, &c.draw.vbuffer, &c.draw.voffset);
                    }
                    vkCmdDraw(cmd, c.draw.count, 1, c.draw.offset, 0);
                }
                break;

            case VKRRenderCommand::CLEAR: {
                // If we get here, we failed to merge a clear into a render pass load op. This is bad for perf.
                int numAttachments = 0;
                VkClearRect rc{};
                rc.baseArrayLayer = 0;
                rc.layerCount = 1; // In multiview mode, 1 means to replicate to all the active layers.
                rc.rect.extent.width = (uint32_t)curWidth;
                rc.rect.extent.height = (uint32_t)curHeight;
                VkClearAttachment attachments[2]{};
                if (c.clear.clearMask & VK_IMAGE_ASPECT_COLOR_BIT) {
                    VkClearAttachment &attachment = attachments[numAttachments++];
                    attachment.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                    attachment.colorAttachment = 0;
                    Uint8x4ToFloat4(attachment.clearValue.color.float32, c.clear.clearColor);
                }
                if (c.clear.clearMask & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) {
                    VkClearAttachment &attachment = attachments[numAttachments++];
                    attachment.aspectMask = 0;
                    if (c.clear.clearMask & VK_IMAGE_ASPECT_DEPTH_BIT) {
                        attachment.clearValue.depthStencil.depth = c.clear.clearZ;
                        attachment.aspectMask |= VK_IMAGE_ASPECT_DEPTH_BIT;
                    }
                    if (c.clear.clearMask & VK_IMAGE_ASPECT_STENCIL_BIT) {
                        attachment.clearValue.depthStencil.stencil = (uint32_t)c.clear.clearStencil;
                        attachment.aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
                    }
                }
                if (numAttachments) {
                    vkCmdClearAttachments(cmd, numAttachments, attachments, 1, &rc);
                }
                break;
            }

            case VKRRenderCommand::DEBUG_ANNOTATION:
                if (vulkan_->Extensions().EXT_debug_utils) {
                    VkDebugUtilsLabelEXT labelInfo{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT};
                    labelInfo.pLabelName = c.debugAnnotation.annotation;
                    vkCmdInsertDebugUtilsLabelEXT(cmd, &labelInfo);
                }
                break;

            default:
                ERROR_LOG(G3D, "Unimpl queue command");
                break;
            }
        }

        _dbg_assert_(recordBarrier_.empty());
        vkCmdEndRenderPass(cmd);
    }
};
class HelloTriangleApplication {
public:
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
//         vmaUnmapMemory(context->Allocator(), allocation);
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

    FrameDataShared sharedFrame;
    VKRStep *curRenderStep_ = nullptr;
    void drawFrame() {
       
        FrameData &frame =  renderManager->BeginFrame(false, false);
//         FrameData &frame = frameData_[currentFrame];
//         if (vkWaitForFences(device, 1, &frame.fence, true, UINT64_MAX) == VK_ERROR_DEVICE_LOST) {
//             _assert_msg_(false, "Device lost in vkWaitForFences");
//         }
//
//         vkResetFences(device, 1, &frame.fence);
        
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


    void Finish() {
//         EndCurRenderStep();

        // Let's do just a bit of cleanup on render commands now.
        // TODO: Should look into removing this.
//         for (auto &step : steps_) {
//             if (step->stepType == VKRStepType::RENDER) {
//                 CleanupRenderCommands(&step->commands);
//             }
//         }

        int curFrame = context->GetCurFrame();
        FrameData &frameData = frameData_[curFrame];

//         if (!postInitBarrier_.empty()) {
//             VkCommandBuffer buffer = frameData.GetInitCmd(vulkan_);
//             postInitBarrier_.Flush(buffer);
//         }

//         VLOG("PUSH: Frame[%d]", curFrame);
        VKRRenderThreadTask *task = new VKRRenderThreadTask(VKRRunType::SUBMIT);
        task->frame = curFrame;
       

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
    const char *tag){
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
