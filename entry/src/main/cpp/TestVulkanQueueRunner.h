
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

#include <vector>
#include <cstdint>


class TestVulkanQueueRunner {
    public:
        TestVulkanQueueRunner(VulkanContext *vulkan) : vulkan_{vulkan} {}
        VulkanContext *vulkan_;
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

                        //                     When stepping in the GE debugger, we can end up here multiple times in a
                        //                     "frame". So only acquire once.
                        if (!frameData.hasAcquired) {
                            frameData.AcquireNextImage(vulkan_);
                            //                         SetBackbuffer(framebuffers_[frameData.curSwapchainImage],
                            //                                       swapchainImages_[frameData.curSwapchainImage].image);
                        }

                        if (!frameData.hasPresentCommands) {
                            // A RENDER step rendering to the backbuffer is normally the last step that happens in a
                            // frame, unless taking a screenshot, in which case there might be a READBACK_IMAGE after
                            // it. This is why we have to switch cmd to presentCmd, in this case.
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
                        //                         throw std::runtime_error("failed to begin recording command
                        //                         buffer!");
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

        void PerformRenderPass(const VKRStep &step, VkCommandBuffer cmd, int curFrame, QueueProfileContext &profile) {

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
                            // EndCurRenderStep(). Unfortunately I don't know if we can fix it in any more sensible
                            // place than here. Maybe a middle pass. But let's try to just block and compile here for
                            // now, this doesn't happen all that much.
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

                case VKRRenderCommand::VIEWPORT: {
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
                        DisplayRect<int> rotated_rc{rc.offset.x, rc.offset.y, (int)rc.extent.width,
                                                    (int)rc.extent.height};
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
                        //                     vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                        //                     pipelineLayout, 0, 1, &set,
                        //                                             c.drawIndexed.numUboOffsets,
                        //                                             c.drawIndexed.uboOffsets);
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
};
