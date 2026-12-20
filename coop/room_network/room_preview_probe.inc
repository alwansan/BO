    // Offline emulator only. Sample 16 scanlines with the existing frame
    // fence; no image export, extra Submit, guest writes or swapchain reads.
    void CopyPreview(Target& target, unsigned slot) {
        auto& im = target.img;
        auto& sample = CurrentFrame().preview[slot];
        constexpr uint32_t rows = 16;
        if (sample.buffer.buf || im.fmt != kBgra || im.w < 64 || im.w > 4096 ||
            im.h < rows || im.layout == VK_IMAGE_LAYOUT_UNDEFINED ||
            !CreateBuffer(sample.buffer, VkDeviceSize(im.w)*rows*4,
                          VK_BUFFER_USAGE_TRANSFER_DST_BIT, true)) {
            LOGR("BO_PREVIEW_COPY_UNAVAILABLE");
            return;
        }
        sample.front = slot != 0;
        sample.pixels = rows * im.w;
        const auto layout = im.layout;
        EndRender();
        Transition(im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy lines[rows]{};
        for (uint32_t i = 0; i < rows; ++i) {
            lines[i].bufferOffset = VkDeviceSize(i)*im.w*4;
            lines[i].imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            lines[i].imageOffset.y = int32_t((2*i+1)*im.h/(2*rows));
            lines[i].imageExtent = {im.w, 1, 1};
        }
        vkCmdCopyImageToBuffer(Cb(), im.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                               sample.buffer.buf, rows, lines);
        VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(Cb(), VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT,
                             0, 1, &barrier, 0, nullptr, 0, nullptr);
        Transition(im, layout);
    }
    void FinishPreview(PreviewSample& sample) {
        if (!sample.buffer.buf) return;
        unsigned exact = 0, reversed = 0;
        if (sample.buffer.mem.map) {
            for (unsigned i = 0; i < sample.pixels; ++i) {
                const auto* p = sample.buffer.mem.map + 4*i;
                if (p[1] != 192) continue;
                exact += p[0] == 255 && p[2] == 64;
                reversed += p[0] == 64 && p[2] == 255;
            }
            LOGR("BO_PREVIEW_%s_%s", sample.front ? "FRONT" : "DRAW",
                 exact >= 8 ? "EXACT" : reversed >= 8 ? "REVERSED" : "MISS");
        } else LOGR("BO_PREVIEW_COPY_UNAVAILABLE");
        Destroy(sample.buffer);
        sample = {};
    }
