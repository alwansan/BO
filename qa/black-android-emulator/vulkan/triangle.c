/* Synthetic Vulkan draw and exact RGBA8 readback; no game code or assets. */
#include <vulkan/vulkan.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "shader_words.h"

enum { W=32, H=32, BYTES=W*H*4 };
static uint32_t memory_type(VkPhysicalDevice physical, uint32_t bits,
                            VkMemoryPropertyFlags want, VkMemoryPropertyFlags *flags) {
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(physical,&mp);
    for (uint32_t i=0;i<mp.memoryTypeCount;i++) {
        if ((bits&(1u<<i)) && (mp.memoryTypes[i].propertyFlags&want)==want) {
            if (flags) *flags=mp.memoryTypes[i].propertyFlags;
            return i;
        }
    }
    return UINT32_MAX;
}
static int matches(const uint8_t *p, const uint8_t *target) {
    for (int j=0;j<4;j++) {
        if (abs((int)p[j]-(int)target[j])>(j==1?1:0)) return 0;
    }
    return 1;
}

int main(int argc,char **argv) {
    if (argc!=2 || (strcmp(argv[1],"host") && strcmp(argv[1],"guest"))) return 2;
    const int host=!strcmp(argv[1],"host");
    const float rgba[4]={host?1.0f:0.0f,0.25f,host?0.0f:1.0f,1.0f};
    const uint8_t target[4]={host?255:0,64,host?0:255,255};
    const uint8_t black[4]={0,0,0,255};
    VkInstance instance=VK_NULL_HANDLE;
    VkPhysicalDevice physical=VK_NULL_HANDLE,*devices=NULL;
    VkDevice device=VK_NULL_HANDLE;
    VkQueue queue=VK_NULL_HANDLE;
    VkImage image=VK_NULL_HANDLE;
    VkImageView view=VK_NULL_HANDLE;
    VkDeviceMemory image_mem=VK_NULL_HANDLE, buffer_mem=VK_NULL_HANDLE;
    VkBuffer buffer=VK_NULL_HANDLE;
    VkRenderPass pass=VK_NULL_HANDLE;
    VkFramebuffer fb=VK_NULL_HANDLE;
    VkShaderModule vs=VK_NULL_HANDLE,fs=VK_NULL_HANDLE;
    VkPipelineLayout layout=VK_NULL_HANDLE;
    VkPipeline pipeline=VK_NULL_HANDLE;
    VkCommandPool pool=VK_NULL_HANDLE;
    VkCommandBuffer cmd=VK_NULL_HANDLE;
    VkFence fence=VK_NULL_HANDLE;
    void *mapped=NULL;
    VkResult result=VK_SUCCESS;
    const char *stage="init";
    int ok=0, submitted=0;
    uint32_t family=UINT32_MAX,count=0;
    VkMemoryPropertyFlags buffer_flags=0;
    unsigned colored=0,clear=0,other=0;
    uint32_t api_version=0;
    int center_ok=0,corners_ok=0;
#define TRY(label,call) do { stage=(label); result=(call); if(result!=VK_SUCCESS) goto done; } while(0)
#define NEED(label,condition) do { stage=(label); if(!(condition)){result=VK_ERROR_INITIALIZATION_FAILED;goto done;} } while(0)
    VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="Black QA synthetic triangle",.apiVersion=VK_API_VERSION_1_0};
    VkInstanceCreateInfo ici={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app};
    TRY("instance",vkCreateInstance(&ici,NULL,&instance));
    TRY("enumerate_count",vkEnumeratePhysicalDevices(instance,&count,NULL));
    NEED("physical_count",count>0 && count<=32);
    devices=calloc(count,sizeof(*devices));
    NEED("physical_alloc",devices!=NULL);
    TRY("enumerate_devices",vkEnumeratePhysicalDevices(instance,&count,devices));
    for(uint32_t d=0;d<count && physical==VK_NULL_HANDLE;d++){
        VkImageFormatProperties fp;
        if(vkGetPhysicalDeviceImageFormatProperties(devices[d],VK_FORMAT_R8G8B8A8_UNORM,
             VK_IMAGE_TYPE_2D,VK_IMAGE_TILING_OPTIMAL,
             VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT,0,&fp)!=VK_SUCCESS) continue;
        uint32_t n=0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[d],&n,NULL);
        if(!n || n>128) continue;
        VkQueueFamilyProperties *q=calloc(n,sizeof(*q));
        if(!q) continue;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[d],&n,q);
        for(uint32_t j=0;j<n;j++) if(q[j].queueCount && (q[j].queueFlags&VK_QUEUE_GRAPHICS_BIT)){
            physical=devices[d];family=j;break;
        }
        free(q);
    }
    NEED("graphics_queue_and_format",physical!=VK_NULL_HANDLE);
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical,&props);
    api_version=props.apiVersion;
    float priority=1.0f;
    VkDeviceQueueCreateInfo qi={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=family,.queueCount=1,.pQueuePriorities=&priority};
    VkDeviceCreateInfo di={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi};
    TRY("device",vkCreateDevice(physical,&di,NULL,&device));
    vkGetDeviceQueue(device,family,0,&queue);
    VkImageCreateInfo ii={.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.imageType=VK_IMAGE_TYPE_2D,
        .format=VK_FORMAT_R8G8B8A8_UNORM,.extent={W,H,1},.mipLevels=1,.arrayLayers=1,
        .samples=VK_SAMPLE_COUNT_1_BIT,.tiling=VK_IMAGE_TILING_OPTIMAL,
        .usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
        .sharingMode=VK_SHARING_MODE_EXCLUSIVE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
    TRY("image",vkCreateImage(device,&ii,NULL,&image));
    VkMemoryRequirements mr;
    vkGetImageMemoryRequirements(device,image,&mr);
    uint32_t type=memory_type(physical,mr.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,NULL);
    if(type==UINT32_MAX) type=memory_type(physical,mr.memoryTypeBits,0,NULL);
    NEED("image_memory_type",type!=UINT32_MAX);
    VkMemoryAllocateInfo mi={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=mr.size,.memoryTypeIndex=type};
    TRY("image_memory",vkAllocateMemory(device,&mi,NULL,&image_mem));
    TRY("bind_image",vkBindImageMemory(device,image,image_mem,0));
    VkImageViewCreateInfo vi={.sType=VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=image,.viewType=VK_IMAGE_VIEW_TYPE_2D,
        .format=VK_FORMAT_R8G8B8A8_UNORM,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
    TRY("image_view",vkCreateImageView(device,&vi,NULL,&view));
    VkBufferCreateInfo bi={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=BYTES,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .sharingMode=VK_SHARING_MODE_EXCLUSIVE};
    TRY("readback_buffer",vkCreateBuffer(device,&bi,NULL,&buffer));
    vkGetBufferMemoryRequirements(device,buffer,&mr);
    type=memory_type(physical,mr.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,&buffer_flags);
    if(type==UINT32_MAX) type=memory_type(physical,mr.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,&buffer_flags);
    NEED("readback_memory_type",type!=UINT32_MAX);
    mi.allocationSize=mr.size;mi.memoryTypeIndex=type;
    TRY("readback_memory",vkAllocateMemory(device,&mi,NULL,&buffer_mem));
    TRY("bind_readback",vkBindBufferMemory(device,buffer,buffer_mem,0));

    VkAttachmentDescription attachment={.format=VK_FORMAT_R8G8B8A8_UNORM,.samples=VK_SAMPLE_COUNT_1_BIT,
        .loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,.storeOp=VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE,.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout=VK_IMAGE_LAYOUT_UNDEFINED,.finalLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
    VkAttachmentReference ref={.attachment=0,.layout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub={.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS,.colorAttachmentCount=1,.pColorAttachments=&ref};
    VkSubpassDependency deps[2]={
        {.srcSubpass=VK_SUBPASS_EXTERNAL,.dstSubpass=0,.srcStageMask=VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
         .dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT},
        {.srcSubpass=0,.dstSubpass=VK_SUBPASS_EXTERNAL,.srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
         .dstStageMask=VK_PIPELINE_STAGE_TRANSFER_BIT,.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
         .dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT}};
    VkRenderPassCreateInfo ri={.sType=VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,.attachmentCount=1,.pAttachments=&attachment,
        .subpassCount=1,.pSubpasses=&sub,.dependencyCount=2,.pDependencies=deps};
    TRY("render_pass",vkCreateRenderPass(device,&ri,NULL,&pass));
    VkFramebufferCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,.renderPass=pass,.attachmentCount=1,
        .pAttachments=&view,.width=W,.height=H,.layers=1};
    TRY("framebuffer",vkCreateFramebuffer(device,&fi,NULL,&fb));
    VkShaderModuleCreateInfo si={.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.codeSize=sizeof(vertex_words),.pCode=vertex_words};
    TRY("vertex_shader",vkCreateShaderModule(device,&si,NULL,&vs));
    si.codeSize=sizeof(fragment_words);si.pCode=fragment_words;
    TRY("fragment_shader",vkCreateShaderModule(device,&si,NULL,&fs));
    VkPushConstantRange range={.stageFlags=VK_SHADER_STAGE_FRAGMENT_BIT,.offset=0,.size=sizeof(rgba)};
    VkPipelineLayoutCreateInfo li={.sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.pushConstantRangeCount=1,.pPushConstantRanges=&range};
    TRY("pipeline_layout",vkCreatePipelineLayout(device,&li,NULL,&layout));
    VkPipelineShaderStageCreateInfo shaders[2]={
        {.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_VERTEX_BIT,.module=vs,.pName="main"},
        {.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_FRAGMENT_BIT,.module=fs,.pName="main"}};
    VkPipelineVertexInputStateCreateInfo vertex={.sType=VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo assembly={.sType=VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkViewport vp={.x=0,.y=0,.width=W,.height=H,.minDepth=0,.maxDepth=1};
    VkRect2D scissor={{0,0},{W,H}};
    VkPipelineViewportStateCreateInfo viewport={.sType=VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,.viewportCount=1,
        .pViewports=&vp,.scissorCount=1,.pScissors=&scissor};
    VkPipelineRasterizationStateCreateInfo raster={.sType=VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode=VK_POLYGON_MODE_FILL,.cullMode=VK_CULL_MODE_NONE,.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE,.lineWidth=1.0f};
    VkPipelineMultisampleStateCreateInfo ms={.sType=VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT};
    VkPipelineColorBlendAttachmentState blend_attachment={.colorWriteMask=VK_COLOR_COMPONENT_R_BIT|VK_COLOR_COMPONENT_G_BIT|VK_COLOR_COMPONENT_B_BIT|VK_COLOR_COMPONENT_A_BIT};
    VkPipelineColorBlendStateCreateInfo blend={.sType=VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,.attachmentCount=1,.pAttachments=&blend_attachment};
    VkGraphicsPipelineCreateInfo pi={.sType=VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,.stageCount=2,.pStages=shaders,
        .pVertexInputState=&vertex,.pInputAssemblyState=&assembly,.pViewportState=&viewport,.pRasterizationState=&raster,
        .pMultisampleState=&ms,.pColorBlendState=&blend,.layout=layout,.renderPass=pass,.subpass=0};
    TRY("graphics_pipeline",vkCreateGraphicsPipelines(device,VK_NULL_HANDLE,1,&pi,NULL,&pipeline));
    VkCommandPoolCreateInfo pci={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.queueFamilyIndex=family};
    TRY("command_pool",vkCreateCommandPool(device,&pci,NULL,&pool));
    VkCommandBufferAllocateInfo cai={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=pool,
        .level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
    TRY("command_buffer",vkAllocateCommandBuffers(device,&cai,&cmd));
    VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    TRY("begin_commands",vkBeginCommandBuffer(cmd,&begin));
    VkClearValue cv={.color={{0,0,0,1}}};
    VkRenderPassBeginInfo rb={.sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,.renderPass=pass,.framebuffer=fb,
        .renderArea={{0,0},{W,H}},.clearValueCount=1,.pClearValues=&cv};
    vkCmdBeginRenderPass(cmd,&rb,VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
    vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(rgba),rgba);
    vkCmdDraw(cmd,3,1,0,0);
    vkCmdEndRenderPass(cmd);
    VkBufferImageCopy copy={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={W,H,1}};
    vkCmdCopyImageToBuffer(cmd,image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,buffer,1,&copy);
    VkBufferMemoryBarrier barrier={.sType=VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT,
        .srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.buffer=buffer,.offset=0,.size=VK_WHOLE_SIZE};
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,0,NULL,1,&barrier,0,NULL);
    TRY("end_commands",vkEndCommandBuffer(cmd));
    VkFenceCreateInfo fci={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    TRY("fence",vkCreateFence(device,&fci,NULL,&fence));
    VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cmd};
    TRY("submit",vkQueueSubmit(queue,1,&submit,fence));submitted=1;
    TRY("fence_wait",vkWaitForFences(device,1,&fence,VK_TRUE,UINT64_C(20000000000)));submitted=0;
    TRY("map_readback",vkMapMemory(device,buffer_mem,0,VK_WHOLE_SIZE,0,&mapped));
    if(!(buffer_flags&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)){
        VkMappedMemoryRange mm={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,.memory=buffer_mem,.offset=0,.size=VK_WHOLE_SIZE};
        TRY("invalidate_readback",vkInvalidateMappedMemoryRanges(device,1,&mm));
    }
    const uint8_t *pixels=mapped;
    for(unsigned p=0;p<W*H;p++){
        if(matches(pixels+4*p,target)) colored++;
        else if(memcmp(pixels+4*p,black,4)==0) clear++;
        else other++;
    }
    center_ok=matches(pixels+4*((H/2)*W+W/2),target);
    corners_ok=!memcmp(pixels,black,4)&&!memcmp(pixels+4*(W-1),black,4)
        &&!memcmp(pixels+4*((H-1)*W),black,4)&&!memcmp(pixels+4*(W*H-1),black,4);
    NEED("pixel_oracle",center_ok && corners_ok && colored>=260 && colored<=310 &&
         clear+colored==W*H && other==0);
    ok=1;stage="pixel_oracle_pass";
done:
    printf("{\"role\":\"%s\",\"stage\":\"%s\",\"vkResult\":%d,\"apiVersion\":%u,"
           "\"width\":%d,\"height\":%d,\"trianglePixels\":%u,\"clearPixels\":%u,\"otherPixels\":%u,"
           "\"centerMatches\":%s,\"cornersClear\":%s,\"drawReadbackVerified\":%s}\n",
           argv[1],stage,(int)result,api_version,W,H,colored,clear,other,
           center_ok?"true":"false",corners_ok?"true":"false",ok?"true":"false");
    fflush(stdout);
    /* After an unresolved GPU wait, do not destroy objects still in use. Exit the isolated process. */
    if(submitted) return 1;
    if(device){
        if(mapped) vkUnmapMemory(device,buffer_mem);
        if(fence) vkDestroyFence(device,fence,NULL);
        if(pool) vkDestroyCommandPool(device,pool,NULL);
        if(pipeline) vkDestroyPipeline(device,pipeline,NULL);
        if(layout) vkDestroyPipelineLayout(device,layout,NULL);
        if(fs) vkDestroyShaderModule(device,fs,NULL);
        if(vs) vkDestroyShaderModule(device,vs,NULL);
        if(fb) vkDestroyFramebuffer(device,fb,NULL);
        if(pass) vkDestroyRenderPass(device,pass,NULL);
        if(buffer) vkDestroyBuffer(device,buffer,NULL);
        if(buffer_mem) vkFreeMemory(device,buffer_mem,NULL);
        if(view) vkDestroyImageView(device,view,NULL);
        if(image) vkDestroyImage(device,image,NULL);
        if(image_mem) vkFreeMemory(device,image_mem,NULL);
        vkDestroyDevice(device,NULL);
    }
    free(devices);
    if(instance) vkDestroyInstance(instance,NULL);
    return ok?0:1;
}
